#include "prehistory.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace mandate {
namespace {
double fraction(double x){return std::clamp(x,0.,1.);}

struct Corridor {
    int a,b,key;
    double waiting{}; // people preparing to leave, still counted at home
};
struct Home {
    int capacity{}; // places available in the previous era's refuges
    double survival{},remainder{};
};
struct Communities {
    std::vector<int> parent,size;
    explicit Communities(int count):parent(count),size(count){}
    void reset(){
        std::iota(parent.begin(),parent.end(),0);
        std::fill(size.begin(),size.end(),1);
    }
    int root(int i){
        while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}
        return i;
    }
    void join(int i,int j){
        const int a=root(i),b=root(j);
        if(a==b)return;
        parent[std::max(a,b)]=std::min(a,b);
        size[std::min(a,b)]+=size[std::max(a,b)];
    }
};
}

SettlementHistory SettlementHistory::evolve(const WorldMap& m,std::span<const TradeWay> routes,int abundance,int years,
                                           meridian::Tick window,meridian::WindowStats* stats){
    if(years<0 || !window)throw std::invalid_argument("invalid history interval");
    SettlementHistory result;
    result.years=years;
    const auto samples=size_t(years)+1;
    result.people.reserve(samples);result.inhabited.reserve(samples);
    result.civilizationCount.reserve(samples);result.independent.reserve(samples);
    auto& places=result.locations;
    auto& visits=result.contacts;
    const int n=int(m.habitats.size());
    places.resize(n);visits.resize(routes.size());
    std::vector<Home> homes(n);
    std::vector<Corridor> links;
    std::vector<int> changes(n);
    // The warmest latitudes can be too hot. A reliable river mitigates
    // drought but cannot replace suitable land or a growing season.
    for(int i=0;i<n;i++){
        const auto& site=m.habitats[i];
        auto& here=places[i];
        const auto growing=fraction(1.15-1.72*std::abs(site.heat-.70));
        const auto water=fraction(site.runoff/128.);
        const auto rain=fraction(1.06-1.21*std::abs(site.moisture-.71));
        const auto crop=growing*(.22+.55*rain+.23*water);
        const auto fields=std::sqrt(site.farmland);
        here.livelihood=fraction(.09+.67*crop*fields+.12*fields+.12*water);
        here.safety=fraction(.48*std::sqrt(site.shelter)+.27*water+.25*crop);
        for(const auto& mine:m.ores){
            if(!WorldMap::rich(mine,abundance))continue;
            const auto d=dot(mine.point,site.point);
            if(d>std::cos(7*rad))here.ore+=fraction((d-std::cos(7*rad))/(1.-std::cos(7*rad)));
        }
        here.ore=1.-std::exp(-here.ore);
        here.capacity=1400.+96500.*here.livelihood*here.livelihood*(1.+.17*here.ore);
        here.counts.reserve(samples);here.community.reserve(samples);
    }
    std::vector<std::vector<int>> neighbours(n);
    for(int k=0;k<int(routes.size());k++){
        const auto& route=routes[k];
        if(route.b<0)continue;
        const int a=route.a,b=route.b;
        const bool sea=route.mode==Passage::Sea;
        visits[k].access=(sea?.74:1.)*std::exp(-route.effort/(sea?17.:14.));
        visits[k].ties.reserve(samples);
        visits[k].ties.push_back(false);
        links.push_back({a,b,k});
        // Neighbouring valleys that could reach the same shelter pooled
        // their evacuation. A distant sea lane cannot do this.
        if(!sea && route.effort<12.){
            neighbours[a].push_back(b);neighbours[b].push_back(a);
        }
    }
    // 500,000 is the *global capacity* of the refuges, not a headcount,
    // a quota for a particular nation or an enforced post-disaster total.
    int capacity=0;
    std::vector<int> refuges(n);
    std::iota(refuges.begin(),refuges.end(),0);
    std::stable_sort(refuges.begin(),refuges.end(),[&](int a,int b){return places[a].safety>places[b].safety;});
    for(int i:refuges){
        const auto& p=places[i];
        if(p.safety<.47 || p.livelihood<.29)continue;
        // A nearby valley can only replace this shelter if people could
        // actually survive there and it has not itself been passed over.
        if(std::any_of(neighbours[i].begin(),neighbours[i].end(),[&](int j){return homes[j].capacity>0;}))continue;
        auto& h=homes[i];
        h.capacity=int(2600.+8600.*p.safety);
        h.survival=.39+.42*p.livelihood+.12*p.safety;
        capacity+=h.capacity;
    }
    const double allocation=std::min(1.,500000./std::max(1,capacity));
    for(int i=0;i<n;i++){
        auto& p=places[i];
        p.population=int(homes[i].capacity*allocation*homes[i].survival);
        if(p.population)p.arrival=0;
    }
    Communities groups(n);
    // A market confederation can be as small as a pair of towns. A shared
    // cultural world needs several lasting centres across local regions.
    // Count generations spent in contact, not the date of the first road.
    std::vector<double> continuity(n),reach(n);
    std::vector<int> homeland(n),first(n);
    std::vector<bool> spans(n);
    for(int i=0;i<n;i++)
        homeland[i]=m.landforms.at(WorldMap::address(m.habitats[i].point));
    auto census=[&]{
        // Rebuild from this year's enduring contacts. If an important pass
        // falls out of use its two sides can become separate again.
        groups.reset();
        for(const auto& link:links)if(visits[link.key].ties.back())groups.join(link.a,link.b);
        std::fill(reach.begin(),reach.end(),0.);
        std::fill(first.begin(),first.end(),-1);
        std::fill(spans.begin(),spans.end(),false);
        for(int i=0;i<n;i++){
            const int root=groups.root(i);
            auto& lifetime=continuity[i];
            const auto strength=groups.size[root]>1?fraction(places[i].population/18000.):0.;
            lifetime+=(strength-lifetime)/30.;
            reach[root]+=lifetime;
            if(lifetime<.35)continue;
            if(first[root]<0)first[root]=homeland[i];
            else if(first[root]!=homeland[i])spans[root]=true;
        }
        int population=0,settled=0,areas=0,independent=0;
        for(int i=0;i<n;i++){
            auto& p=places[i];
            population+=p.population;settled+=p.population>0;
            p.counts.push_back(p.population);
            const int root=groups.root(i);
            const bool shared=p.population && spans[root] && reach[root]>=3.5;
            p.community.push_back(shared?root:-1);
            areas+=shared && root==i;
            independent+=p.population && !shared;
        }
        result.people.push_back(population);result.inhabited.push_back(settled);
        result.civilizationCount.push_back(areas);result.independent.push_back(independent);
    };
    census();
    auto advanceYear=[&](int year){
        // Use last year's census for every decision. No party can jump
        // through several unoccupied valleys in the same time step.
        for(int i=0;i<n;i++){
            auto& p=places[i];
            p.traffic=0.;
            const double support=std::min(.16,p.trade/(1.+year*p.population));
            const double annual=.002+.020*p.livelihood+.002*p.ore+.01*support;
            const double pressure=p.population/(p.capacity*(1.+support));
            const double net=p.population*(annual*(1.-pressure)-.007*fraction((.39-p.livelihood)*4.));
            const double total=homes[i].remainder+net;
            changes[i]=int(total);
            homes[i].remainder=total-changes[i];
            result.growth+=changes[i];
        }
        for(auto& link:links){
            auto& c=visits[link.key];
            auto& a=places[link.a];auto& b=places[link.b];
            c.flow=0.;
            if(!a.population && !b.population)continue;
            int from=link.a,to=link.b;
            if(a.population && b.population){
                // Only sustained two-way exchanges can bind a cultural area.
                // Open paths cross political and cultural frontiers, too.
                c.flow=std::sqrt(double(a.population)*b.population)*.014*c.access*
                    (1.+.24*std::abs(a.ore-b.ore))*(c.ties.back()?1.12:1.);
                a.traffic+=c.flow;b.traffic+=c.flow;
                if(c.flow>=1.){
                    if(++c.seasons==5)c.opened=year;
                }
                else if(c.opened<0)c.seasons=0;
                const double gap=a.population/a.capacity-b.population/b.capacity;
                if(gap<0)std::swap(from,to);
                const int move=int(std::abs(gap)*c.access*.003*places[from].population);
                if(move && places[from].population+changes[from]>move+300){
                    changes[from]-=move;changes[to]+=move;result.migrants+=move;
                }
                continue;
            }
            if(!a.population)std::swap(from,to);
            const auto& home=places[from];const auto& target=places[to];
            // Families wait for a viable party before trying a new frontier.
            // The whole group is subtracted from its home on departure.
            const auto appeal=fraction((target.livelihood-.19)*1.4+.13*target.ore);
            const int party=int(340+260*(1.-appeal));
            link.waiting+=std::max(0,home.population-1700)*.00225*c.access*appeal*
                (1.+home.population/home.capacity);
            if(link.waiting<party || home.population+changes[from]<party+1150)continue;
            changes[from]-=party;changes[to]+=party;
            c.migrants+=party;result.migrants+=party;link.waiting=0.;
        }
        // Use both endpoints' *complete* yearly traffic. A little trade
        // across a distant pass must not unite two large trading networks.
        // Affinity has about a generation of memory. Established links take
        // longer to disappear than a single poor trading season.
        for(const auto& link:links){
            auto& c=visits[link.key];
            const auto& a=places[link.a];const auto& b=places[link.b];
            const double share=c.flow/std::sqrt((1.+a.traffic)*(1.+b.traffic));
            const double contact=c.flow/(c.flow+6.)*std::sqrt(c.access)*fraction(share/.27);
            c.affinity+=.03*(contact-c.affinity);
            const auto threshold=c.ties.back()?.32:.40;
            c.ties.push_back(c.opened>=0 && c.affinity>=threshold);
        }
        for(int i=0;i<n;i++){
            auto& p=places[i];
            p.trade+=p.traffic;
            p.population+=changes[i];
            if(p.population>0 && p.arrival<0)p.arrival=year;
        }
        census();
    };

    // One trajectory owns all its temporary state. Nothing outside the
    // trajectory observes or supplies input between the two censuses at
    // its boundaries. A shorter batch runs exactly the same annual prefix.
    constexpr meridian::ResourceId records=1;
    constexpr meridian::SystemId settlements=1;
    meridian::Runtime sim({.seed=m.rules.seed,.rules=WorldMap::version,.lanes=1});
    sim.channel(records);
    auto advance=[&](const meridian::StepView& view){
        view.require(records,true);
        const auto end=view.end();
        for(auto tick=view.tick();tick<end;++tick)advanceYear(int(tick)+1);
    };
    sim.system({settlements,{},{records}},advance);
    sim.declare_window(settlements,[](const meridian::BoundaryView&,meridian::Tick end){
        return meridian::WindowHint{end,meridian::WindowMode::batch};
    },advance);
    sim.start();
    const auto target=meridian::Tick(years);
    meridian::WindowResult commit;
    while(sim.now()<target){
        sim.advance_window_into(commit,std::min(window,target-sim.now()));
        if(!commit.steps)throw std::logic_error("history stopped before the scenario opening");
    }
    if(stats)*stats=sim.stats().windows;

    // Estimate political seats within the societies that exist at the
    // scenario opening. Their later power never determines earlier ties.
    std::vector<double> pull(n);
    for(int i=0;i<n;i++)if(places[i].population){
        auto& p=places[i];
        p.polity=i;
        pull[i]=p.population+.42*p.trade+.05*p.capacity*p.ore;
    }
    const auto strength=pull;
    for(const auto& link:links){
        const auto& c=visits[link.key];
        if(!c.ties.back())continue;
        // Within each connected community a market can attract the weaker
        // towns around it. Equally powerful neighbours keep distinct seats.
        for(auto k:{link.a,link.b}){
            const int other=k==link.a?link.b:link.a;
            const double influence=strength[other]*(.45+.50*c.access);
            if(influence>pull[k]){places[k].polity=other;pull[k]=influence;}
        }
    }
    for(int i=0;i<n;i++){
        auto& p=places[i];
        if(!p.population)continue;
        while(p.polity!=places[p.polity].polity)p.polity=places[p.polity].polity;
    }
    return result;
}
}

