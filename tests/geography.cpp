#include "prehistory.hpp"
#include <numeric>
#include "menu.hpp"
#include <cstdio>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <unordered_map>

namespace {
using namespace mandate;
using namespace meridian::planet;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void passage(){
    for(double start:{0.,.20,3.,9.,30.,52.,59.,63.,69.,71.9,144.,299.}){
        UI ui;ui.advance(duration+start);
        const auto pose=loom::camera(ui.scrollTime);
        ui.activate();
        const auto& j=ui.trip;
        check(j.age==0 && j.from.x==pose.x && j.from.y==pose.y && j.from.scale==pose.scale,"take live pose");
        check(j.rewind<=1.5 && j.rewind>.0,"bound rewind");
        if(start<1 || start==71.9)check(j.rewind<.30,"adapt to short distance");
        if(start==52.)check(j.rewind==1.5,"long return");
        const auto origin=j.targetX;
        double distance=std::abs(origin-pose.x);
        for(int i=0;i<160;i++){
            ui.advance(j.rewind/160.);
            const auto b=j.cloth(ui.scrollTime);
            check(std::abs(origin-b.x)<=distance+1e-7,"no reversal or wrong copy of scroll");
            distance=std::abs(origin-b.x);
        }
        check(distance<.001,"reach star before pushing");
        for(int i=0;i<155;i++){
            const auto c=j.cloth(ui.scrollTime),p=j.globe();
            check(std::abs(loom::focusX+(origin-c.x)*c.scale-p.x)<.001 &&
                  std::abs(loom::focusY+(loom::planetY-c.y)*c.scale-p.y)<.001 &&
                  std::abs(loom::globeRadius*c.scale-p.scale)<.001,"registration through dissolve");
            ui.advance(.02);
        }
        ui.advance(1.);
        check(ui.screen==Screen::Heavens && j.labels()>.999,"open world settings");
        ui.back();ui.advance(2.6);
        check(ui.screen==Screen::Menu && ui.selected==0,"return to start");
    }
    UI ui;ui.advance(duration+40.);ui.activate();ui.advance(5.6);
    ui.trip.digit(3);ui.trip.digit(0);ui.trip.digit(7);
    ui.back();check(ui.trip.rules.seed==WorldRules::initialSeed,"discard draft");
    for(int k=0;k<12;k++)ui.trip.digit(9);
    ui.activate();check(ui.trip.rules.seed==99999999,"eight digit seed");
    ui.adjust(1);check(ui.trip.rules.seed==0,"seed wrap");
    ui.adjust(-1);check(ui.trip.rules.seed==99999999,"seed wrap back");
    for(int i=1;i<7;i++){ui.select(i);ui.adjust(-1);}
    auto r=ui.trip.rules;
    ui.select(7);ui.activate();
    check(r.seed!=ui.trip.rules.seed,"new seed");
    r.seed=ui.trip.rules.seed;
    check(ui.trip.rules==r,"keep rules on reroll");
    check(ui.step()==1,"heavens step");
    ui.select(8);ui.activate();
    check(ui.step()==2 && ui.screen==Screen::Ages && ui.trip.flight==0.,"separate scenario screen");
    check(ui.activate()==Action::None,"double click cannot skip the scenario");
    ui.advance(12.);
    check(ui.step()==2 && ui.screen==Screen::Ages && ui.trip.rules==r,"no auto-accept");
    ui.trip.orbit.lon=179*rad;
    ui.trip.orbit.lat=0;
    ui.trip.orbit.scale=1.24;
    const auto saved=ui.trip.orbit.frame(ui.trip.tilt);
    check(ui.activate()==Action::Land && ui.step()==3,"confirm start epoch");
    ui.trip.aim({-std::sin(rad),0,-std::cos(rad)});
    auto last=ui.trip.frame().center();
    for(int i=0;i<130;i++){
        ui.advance(.016);
        auto point=ui.trip.frame().center();
        check(dot(point,last)>.9999 && point.z<-.99,"short arc at date line");
        last=point;
    }
    ui.trip.move(50,80);ui.trip.zoom(3);ui.advance(.32);
    ui.back();ui.advance(1.1);
    check(ui.screen==Screen::Ages && ui.trip.orbit.scale==1.24 &&
          dot(saved.center(),ui.trip.frame().center())>.999999,"restore orbital pose");
    ui.back();ui.advance(1.);
    check(ui.step()==1 && ui.trip.rules==r,"return through each step");
    ui.prefs.motion=false;ui.back();ui.advance(4.);
    ui.activate();ui.advance(6.);check(ui.screen==Screen::Heavens,"start with menu motion disabled");
}

void checkLabels(){
    const auto map=std::make_shared<WorldMap>(WorldRules{});
    UI ui;
    auto& j=ui.trip;
    ui.advance(duration+53);ui.activate();ui.advance(6.);
    ui.select(8);ui.activate();ui.advance(1.);
    ui.activate();j.bind(map);ui.advance(2.);
    check(j.site && !j.country() && j.culture()>=0,"arrive with a free cursor in a civilisation");
    auto labels=[&](const Layout& l){
        const auto pins=ui.pins(l.extra(),l.margin());
        bool selected=false;
        for(const auto& a:pins){
            selected|=a.selected;
            if(ui.hit(a.label,l.extra(),l.margin())!=UI::firstPin+a.id)
                std::fprintf(stderr,"%.0fx%.0f, step %d label %d at %.1f,%.1f hit %d\n",l.w,l.h,ui.step(),a.id,a.label.x,a.label.y,ui.hit(a.label,l.extra(),l.margin()));
            check(ui.hit(a.label,l.extra(),l.margin())==UI::firstPin+a.id,"drawn pin clickable");
            for(const auto& b:pins)if(b.id!=a.id)
                check(std::abs(a.label.x-b.label.x)>=270 || std::abs(a.label.y-b.label.y)>=82,"distinct place labels");
        }
        return selected;
    };
    for(int i=0;i<int(j.areas.size());i++){
        const auto& area=j.areas[i];
        ui.changeArea(i,true);ui.advance(.8);
        check(!j.country() && (area.wild() || j.culture()==area.civilization),"wide label chooses civilisation");
        check(j.mark(area.point),"aim freely on the wide map");ui.centerPlace();ui.advance(.8);
        for(auto l:{Layout(1600,900),Layout(900,820),Layout(1580,700)})labels(l);
        ui.select(6);ui.activate();ui.advance(1.5);
        check(ui.step()==4 && !j.country() && j.target()==area.point,"descend in place");
        if(area.wild())check(!j.observe(i),"wilderness cannot be a polity");
        else{
            ui.changeArea(i,true);ui.advance(.8);
            check(j.country()==&area && j.members.size()==size_t(area.towns) && j.occupied(j.target()) && !j.founding(),"an existing settlement cannot be founded again");
            for(auto l:{Layout(1600,900),Layout(900,820),Layout(1580,700)})labels(l);
            for(int k=0;k<int(j.members.size());k++){
                check(j.inspectTown(k),"choose a related settlement");ui.advance(.8);
                check(dot(j.frame().center(),j.atlas().towns[j.town].point)>.999999 && j.target()==area.point,"visit a town without moving the gold pin");
            }
            ui.back();ui.back();
            for(int k=0;k<area.originCount;k++){
                check(j.mark(area.origins[k].point),"local origin on land");
                ui.centerPlace();ui.advance(.8);
                check(dot(j.frame().center(),area.origins[k].point)>.999999,"recenter origin");
            }
        }
        const auto prev=area.point;
        ui.back();ui.advance(1.);
        check(ui.step()==3 && j.target()==prev && !j.country(),"return with exact placement");
    }
    j.mark(j.areas[0].point);ui.setLayer(1);ui.back();ui.advance(1.1);
    ui.activate();j.bind(map);ui.advance(2.);
    check(j.target()==j.areas[0].point && j.layer==MapLayer::Realms,"revisit same point and layer");
    ui.back();ui.advance(1.1);ui.back();ui.advance(.9);
    j.rules.adjust(5,1);check(j.country()==nullptr,"new mineral setting uses its own history");
    j.rules.roll();check(j.country()==nullptr,"new seed invalidates old selections");
}

void checkRealms(){
    const WorldRules standard{};
    const WorldMap first(standard);
    const auto& atlas=first.realms();
    int wrapped=0,shoreErrors=0;
    auto validate=[&](const WorldMap& map){
        const auto& r=map.realms();
        const int count=int(map.realms().towns.size());
        check(int(r.affiliation.size())==count && !r.countries.empty(),"region index covers settlements");
        std::vector<int> totals(r.countries.size()),ports(totals.size()),road(totals.size()),ship(totals.size());
        std::vector<bool> served(count);
        std::array<bool,Realms::nameCount> used{};
        for(auto group:r.affiliation){
            if(group<0)continue;
            check(group<int(totals.size()),"affiliation in range");
            totals[group]++;
        }
        for(int k=0;k<count;k++)
            check(r.reachable(r.towns[k].point)==r.affiliation[k],"a market selects its actual polity");
        const auto land=[&](Direction v){return map.metres[WorldMap::address(v)]>0;};
        std::unordered_multimap<int,const Reach*> channels;
        for(const auto& reach:map.streams)channels.emplace(WorldMap::address(reach.a),&reach);
        for(const auto& way:r.ways){
            check(way.a>=0 && way.a<count && way.b>=-1 && way.b<count && way.a!=way.b,"route endpoints");
            check(way.line.size()>=2 && way.distances.size()==way.line.size() && way.distance()>.0,"measured path");
            const bool sea=way.mode==Passage::Sea;
            if(sea){
                check(way.b>=0 && !land(way.at(0.)) && !land(way.at(1.)),"both ports reach the sea");
                served[way.a]=served[way.b]=true;
            }else{
                check(dot(way.at(0.),map.realms().towns[way.a].point)>.999999,"departure from town");
                if(way.b>=0)check(dot(way.at(1.),map.realms().towns[way.b].point)>.999999,"arrival at town");
            }
            const int from=r.affiliation[way.a],to=way.b<0?-1:r.affiliation[way.b];
            auto& touch=way.mode==Passage::Road?road:ship;
            if(from>=0)touch[from]++;
            if(to>=0 && to!=from)touch[to]++;
            for(size_t k=1;k<way.line.size();k++){
                const auto a=way.line[k-1],b=way.line[k];
                check(way.distances[k]>way.distances[k-1] && dot(a,b)>.999,"continuous travel");
                if(std::abs(WorldMap::address(a)%WorldMap::width-WorldMap::address(b)%WorldMap::width)>WorldMap::width/2)++wrapped;
                if(way.mode==Passage::River){
                    const auto [lo,hi]=channels.equal_range(WorldMap::address(a));
                    check(std::any_of(lo,hi,[&](auto entry){
                        return dot(entry.second->a,a)>.999999999 && dot(entry.second->b,b)>.999999999;
                    }),"each river voyage follows the drawn channel");
                    continue;
                }
                for(int s=0;s<=24;s++){
                    if(land(unit(a+(b-a)*(s/24.)))!=sea)continue;
                    ++shoreErrors;break;
                }
            }
            check(std::abs(length(way.at(.375))-1.)<1e-8,"moving caravan stays on sphere");
        }
        for(int i=0;i<count;i++)if(served[i] && r.affiliation[i]>=0)ports[r.affiliation[i]]++;
        for(int i=0;i<int(r.countries.size());i++){
            const auto& a=r.countries[i];
            check(a.name>=0 && a.name<int(used.size()) && !used[a.name],"distinct district names");
            used[a.name]=true;
            check(land(a.point) && r.nearest(a.point)==i && r.reachable(a.point)==i,"locatable district");
            check(totals[i]==a.towns && ports[i]==a.ports && road[i]==a.roads && ship[i]==a.sails,"district counts match network");
            check(a.mines[0]<=a.mines[1] && a.mines[1]<=a.mines[2],"ore abundance local effect");
            if(a.wild())check(!a.towns && !a.ports && !a.roads && !a.sails && a.kind==LandKind::Wild,"empty wilds");
            else check(a.town<count && r.affiliation[a.town]==i && a.towns>0,"settled capital");
            check(a.originCount>=1 && a.originCount<=3,"viable origins");
            for(int j=0;j<a.originCount;j++){
                const auto p=a.origins[j].point;
                check(land(p) && dot(p,a.point)>.99,"nearby origin on terrain");
                for(int k=0;k<j;k++)
                    check(dot(p,a.origins[k].point)<.999 && a.origins[k].kind!=a.origins[j].kind,"distinct origin choices");
                if(a.origins[j].kind==OriginKind::March)
                    check(a.civilization>=0 && map.lowland(WorldMap::address(p)),"a frontier needs a real civilisation and usable land");
                if(a.origins[j].kind==OriginKind::Glade)
                    check(map.cover[WorldMap::address(p)]==WorldMap::Cover::Wood,"a woodland origin needs actual forest");
            }
        }
        for(auto ruin:r.ruins)check(land(ruin),"ruin on land");
    };
    validate(first);
    const WorldMap second(standard);validate(second);
    const auto& other=second.realms();
    check(other.affiliation==atlas.affiliation && other.countries.size()==atlas.countries.size() &&
          other.ways.size()==atlas.ways.size(),"same inputs keep affinities and routes");
    for(size_t i=0;i<atlas.ways.size();i++){
        const auto& a=atlas.ways[i];const auto& b=other.ways[i];
        check(a.mode==b.mode && a.a==b.a && a.b==b.b && a.distances==b.distances &&
              dot(a.at(.3),b.at(.3))>.999999,"deterministic course");
    }
    for(auto r:{WorldRules{0,35,0,0,1,0,0},WorldRules{99999999,85,1,2,0,0,45},
                WorldRules{42,65,2,1,2,2,18},WorldRules{4200201}})validate(WorldMap(r));
    check(wrapped>0,"a route crosses the date line");
    if(shoreErrors)std::fprintf(stderr,"%d legs cross shorelines\n",shoreErrors);
    check(!shoreErrors,"coastal travel on correct surface");
    checkLabels();
}

// Reconstruct each historical society solely from the contacts the player
// can see at that date. Test the annual record, not just the final frame.
void checkCensuses(const Realms& atlas){
    const int n=int(atlas.towns.size());
    const auto years=size_t(atlas.years+1);
    check(atlas.civilizationCount.size()==years && atlas.independent.size()==years,"annual societies");
    check(atlas.civilizationCount.front()==0 && atlas.independent.front()==atlas.inhabited.front(),
          "survivors do not inherit sovereign or cultural boundaries");
    check(atlas.civilizationCount.back()==int(atlas.civilizations.size()),"last census matches the map");
    for(const auto& town:atlas.towns)
        check(town.community.size()==years && town.hues.size()==years,"location has a full record");
    for(const auto& path:atlas.ways)
        check(path.b<0?path.ties.empty():path.ties.size()==years,"only inhabited routes can create ties");
    std::vector<std::vector<int>> edges(n);
    std::vector<bool> seen(n);
    std::vector<int> queue;
    for(int year=0;year<=atlas.years;year++){
        for(auto& paths:edges)paths.clear();
        for(const auto& path:atlas.ways)if(path.binds(year)){
            check(year>=path.opened && atlas.towns[path.a].history[year] && atlas.towns[path.b].history[year],
                  "no lasting bond without settlement and open traffic");
            edges[path.a].push_back(path.b);edges[path.b].push_back(path.a);
        }
        int count=0,alone=0;
        std::fill(seen.begin(),seen.end(),false);
        for(int i=0;i<n;i++){
            if(seen[i])continue;
            const auto& here=atlas.towns[i];
            const auto hue=here.hues[year];
            if(edges[i].empty()){
                alone+=here.history[year]>0;
                check(here.community[year]<0 && hue<0,"isolated or unoccupied land cannot inherit a society");
                continue;
            }
            const bool cultural=here.community[year]>=0;
            count+=cultural;
            queue.assign(1,i);seen[i]=true;
            for(size_t j=0;j<queue.size();j++){
                const auto& site=atlas.towns[queue[j]];
                if(cultural)check(site.community[year]==here.habitat && site.hues[year]==hue && hue>=0 && hue<4,
                      "the visible component and its historical colour agree");
                else{
                    check(site.community[year]<0 && site.hues[year]<0,"a local trading network stays local");
                    ++alone;
                }
                for(auto k:edges[queue[j]])if(!seen[k]){seen[k]=true;queue.push_back(k);}
            }
            if(cultural)check(queue.size()>=4,"a pair of towns is not a cultural world");
        }
        check(atlas.civilizationCount[year]==count && atlas.independent[year]==alone,
              "the replay reports this year's actual communities and isolated towns");
    }
}

void checkCrossings(){
    // Keep the same five fertile valleys and starting populations. Only
    // lengthen the crossing between the two pairs of neighbouring ports.
    WorldMap patch({});
    patch.habitats.resize(5);patch.ores.clear();
    for(auto& site:patch.habitats){
        site.heat=.70f;site.moisture=.71f;site.farmland=.9f;site.runoff=150;site.shelter=.5f;
    }
    std::vector<TradeWay> lanes;
    for(int i=0;i<3;i++)lanes.push_back({Passage::Sea,i,i+1,{},{},5.});
    const auto near=SettlementHistory::evolve(patch,lanes,1,200);
    check(near.civilizationCount.back()==1 && near.independent.back()==1,"short crossings connect four ports");
    check(near.contacts[0].opened>0 && !near.contacts[0].ties[near.contacts[0].opened],
          "opening a route alone does not create a civilisation");
    lanes[1].effort=40.;
    const auto far=SettlementHistory::evolve(patch,lanes,1,200);
    check(near.people.front()==far.people.front() && far.contacts[1].opened>0 && !far.contacts[1].ties.back(),
          "sparse interregional trade leaves two distinct communities");
    check(!far.civilizationCount.back() && far.independent.back()==5 &&
          far.contacts[0].ties.back() && far.contacts[2].ties.back(),
          "two prosperous pairs are trading partners, not two civilisations");
    auto sameValley=patch;
    for(auto& site:sameValley.habitats)site.point=patch.habitats[0].point;
    lanes[1].effort=5.;
    check(!SettlementHistory::evolve(sameValley,lanes,1,200).civilizationCount.back(),
          "several ports in one valley do not make a regional civilisation");
    lanes[1].effort=40.;
    for(int y:{0,25,60,120}){
        const auto early=SettlementHistory::evolve(patch,lanes,1,y);
        check(early.people.back()==far.people[y] && early.civilizationCount.back()==far.civilizationCount[y],
              "a shorter run agrees with the same census of a longer run");
        for(size_t k=0;k<early.locations.size();k++)
            check(early.locations[k].community.back()==far.locations[k].community[y],"no future influence");
    }
}
void checkHistory(){
    auto validate=[](const WorldMap& m,int minerals){
        const auto& final=m.realms(minerals);
        checkCensuses(final);
        check(final.years==scenarios.front().year && final.people.size()==size_t(final.years+1),
              "simulated until the scenario opening");
        check(final.people.front()>0 && final.people.front()<=500000,"shelters limited globally");
        check(final.people.front()+final.growth==final.people.back(),"migration cannot create population");
        check(final.towns.size()<=m.habitats.size() && final.inhabited.back()==int(final.towns.size()),"occupied, not potential, sites");
        std::vector<int> first(final.countries.size(),final.years),counts(final.countries.size());
        std::vector<int> totals(final.civilizations.size()),states(totals.size()),towns(totals.size());
        Census people(final.people.size()),occupied(people.size());
        for(int i=0;i<int(final.towns.size());i++){
            const auto& t=final.towns[i];
            const int area=final.affiliation[i];
            check(area>=0 && area<int(counts.size()),"each settlement belongs to one district");
            check(t.population==t.history.back() && t.history.size()==people.size() && t.firstYear>=0,"full population record");
            check(t.populationAt(final.years)==t.population && (t.firstYear==0 || t.populationAt(t.firstYear-.2)==0),
                  "replay cannot reveal a settlement before arrival");
            check(dot(t.point,m.habitats[t.habitat].point)>.999999,"town stays at its geographical location");
            first[area]=std::min(first[area],t.firstYear);counts[area]+=t.population;
            for(size_t k=0;k<people.size();k++){
                check((t.history[k]>0)==(int(k)>=t.firstYear),"founding year and census agree");
                people[k]+=t.history[k];occupied[k]+=t.history[k]>0;
            }
        }
        check(people==final.people && occupied==final.inhabited,"all settlement censuses add up");
        std::vector<std::vector<int>> links(final.towns.size());
        for(const auto& route:final.ways){
            check(route.opened<=final.years && route.opened>=final.towns[route.a].firstYear,"no road before its origin");
            if(route.b>=0)check(route.opened>=final.towns[route.b].firstYear,"no route to empty territory");
            if(!route.binds())continue;
            const auto& a=final.countries[final.affiliation[route.a]];
            const auto& b=final.countries[final.affiliation[route.b]];
            check(a.civilization==b.civilization,"long contact connects societies or local networks");
            links[route.a].push_back(route.b);links[route.b].push_back(route.a);
        }
        for(int i=0;i<int(final.countries.size());i++){
            const auto& place=final.countries[i];
            check(place.people==counts[i],"district population from resident sites");
            if(!place.wild())check(first[i]==place.firstYear,"district date");
            if(place.civilization<0)continue;
            const int id=place.civilization;
            check(id<int(totals.size()) && !place.wild(),"no wilderness in a civilisation");
            totals[id]+=place.people;states[id]++;towns[id]+=place.towns;
        }
        std::vector<bool> seen(final.towns.size());
        for(int i=0;i<int(totals.size());i++){
            const auto& group=final.civilizations[i];
            check(group.name>=0 && group.towns==towns[i] && group.states==states[i] && group.people==totals[i],
                  "civilisation totals count every polity exactly once");
            std::vector<int> frontier{group.heart};seen[group.heart]=true;
            for(size_t k=0;k<frontier.size();k++){
                for(auto neighbor:links[frontier[k]])if(!seen[neighbor]){
                    frontier.push_back(neighbor);seen[neighbor]=true;
                }
            }
            check(int(frontier.size())==group.towns && group.towns>=4,"no geographically painted civilisations");
        }
    };
    checkCrossings();
    const WorldMap main({});
    for(int k=0;k<3;k++)validate(main,k);
    const auto& base=main.realms();
    check(base.migrants>0 && base.inhabited.back()>base.inhabited.front() && base.inhabited.back()<int(main.habitats.size()),
          "peopled frontiers and unoccupied valleys coexist");
    check(main.realms(0).people.front()==main.realms(2).people.front() &&
          main.realms(0).people.back()!=main.realms(2).people.back(),"minerals affect subsequent growth");
    for(int k=0;k<3;k++){
        const auto& atlas=main.realms(k);
        std::vector<bool> active(atlas.towns.size());
        for(const auto& way:atlas.ways)if(way.b>=0)active[way.a]=active[way.b]=true;
        const auto served=std::count(active.begin(),active.end(),true);
        check(std::abs(main.survey.neighbours[k]*main.habitats.size()-served)<1.e-6,
              "difficulty counts inhabited markets on the selected history");
    }
    const auto noRoutes=SettlementHistory::evolve(main,{},1,base.years);
    check(noRoutes.migrants==0 && noRoutes.inhabited.front()==noRoutes.inhabited.back(),"no spontaneous settlement without travel");
    check(noRoutes.civilizationCount.back()==0 && noRoutes.independent.back()==noRoutes.inhabited.back(),
          "no communities without contact");
    for(const auto& p:noRoutes.locations)check(!p.population || p.arrival==0,"isolated site needs a founder");
    const auto repeat=WorldMap({}).realms();
    check(base.people==repeat.people && base.inhabited==repeat.inhabited && base.affiliation==repeat.affiliation &&
          base.civilizationCount==repeat.civilizationCount && base.independent==repeat.independent,"reproducible history");
    for(size_t i=0;i<base.towns.size();i++)
        check(base.towns[i].community==repeat.towns[i].community && base.towns[i].hues==repeat.towns[i].hues,
              "deterministic membership and hues");
    for(int climate:{0,2}){
        WorldRules changed;changed.climate=climate;
        const WorldMap other(changed);
        validate(other,1);
        for(int i=0;i<WorldMap::size;i++)check((main.metres[i]>0)==(other.metres[i]>0),"same coastline");
        check(other.realms().people!=base.people && other.realms().affiliation!=base.affiliation &&
              other.realms().civilizationCount!=base.civilizationCount,"climate changes settlement history");
    }
    for(auto rules:{WorldRules{42,85,1,2,0,0,45},WorldRules{99999999,35,2,0,2,2,0}})
        validate(WorldMap(rules),rules.resources);
}

void stressHistory(){
    WorldRules r;
    WorldRules least,mostDiverse;
    int fewest=INT_MAX,most=0,leastSites=INT_MAX,fewestAreas=INT_MAX,mostAreas=0;
    for(int n=0;n<60;n++){
        r.roll();
        r.ocean=n%4==0?35:85;r.tilt=n%2==0?0:45;r.form=n%3;
        r.geology=n/3%3;r.climate=n/9%3;
        WorldMap map(r);
        for(int k=0;k<3;k++){
            const auto& result=map.realms(k);
            checkCensuses(result);
            check(!result.countries.empty() && !result.towns.empty(),"a sparse planet has no opening location");
            check(result.people.back()==result.growth+result.people.front(),"population conserved across stress test");
            fewest=std::min(fewest,result.people.back());most=std::max(most,result.people.back());
            leastSites=std::min(leastSites,int(result.towns.size()));
            const int groups=result.civilizationCount.back();
            if(groups<fewestAreas){fewestAreas=groups;least=r;least.resources=k;}
            if(groups>mostAreas){mostAreas=groups;mostDiverse=r;mostDiverse.resources=k;}
            for(auto& a:result.countries){
                check(a.name>=0 && a.name<Realms::nameCount && a.originCount>0,"all districts are usable");
                for(int i=0;i<a.originCount;i++){
                    check(map.metres[WorldMap::address(a.origins[i].point)]>0,"stress origin on land");
                    check(a.origins[i].kind!=OriginKind::March || a.civilization>=0,"no frontier without a society");
                }
            }
        }
    }
    std::printf("180 histories, smallest %d, largest %d, minimum occupied sites %d, civilizations %d to %d\n",
        fewest,most,leastSites,fewestAreas,mostAreas);
    for(const auto& sample:{least,mostDiverse}){
        const WorldMap world(sample);
        const auto& result=world.realms();
        std::printf("seed=%08u ocean=%d form=%d geology=%d climate=%d resources=%d tilt=%d: people=%d sites=%d independent=%d civilizations=%d\n",
            sample.seed,sample.ocean,sample.form,sample.geology,sample.climate,sample.resources,sample.tilt,
            result.people.back(),result.inhabited.back(),result.independent.back(),result.civilizationCount.back());
    }
}
void showHistory(){
    auto show=[](const char* kind,const WorldMap& map,int minerals){
        const auto& a=map.realms(minerals);
        int major=0,seats=0,wild=0,largest=0,people=0;
        for(const auto& r:a.civilizations){
            largest=std::max(largest,r.people);
            major+=r.major();
            people+=r.people;
        }
        for(auto& place:a.countries){seats+=!place.wild();wild+=place.wild();}
        std::printf("%-13s %08u %3d %3d %3d %3d %3d %3d %8d %8d %8d %8d %3d %3d %3d %3d %6zu\n",
            kind,map.rules.seed,map.rules.ocean,map.rules.form,map.rules.climate,minerals,a.inhabited.front(),
            a.inhabited.back(),a.people.front(),a.people.back(),largest,people,int(a.civilizations.size()),major,seats,wild,a.ways.size());
    };
    std::puts("type          seed     sea fmt cli ore  y0 y2h     pop0   pop200  largest  inClust all big pol wld  paths");
    WorldMap main({});
    for(int k=0;k<3;k++)show("base",main,k);
    for(int row:{1,2,3,4,6})for(int delta:{-1,1}){
        WorldRules r;
        r.adjust(row,delta*(row==1?4:row==6?5:1));
        show(("row"+std::to_string(row)).c_str(),WorldMap(r),1);
    }
    WorldRules r;
    for(int i=0;i<5;i++){
        r.roll();
        show("varied",WorldMap(r),1);
    }
}

void inspectRealms(){
    const WorldMap map({});
    const auto& atlas=map.realms();
    const auto& list=atlas.countries;
    int types[3]{};
    for(auto& w:atlas.ways)types[int(w.mode)]++;
    std::printf("towns %zu, areas %zu, roads %d, sea %d, rivers %d, reaches %zu, ruins %zu\n",map.realms().towns.size(),list.size(),types[0],types[1],types[2],map.streams.size(),atlas.ruins.size());
    std::printf("candidates=%zu cultures=%zu migrants=%d\n",map.habitats.size(),atlas.civilizations.size(),atlas.migrants);
    for(size_t i=0;i<atlas.people.size();i+=50)
        std::printf("Y%03zu people=%d sites=%d civilizations=%d independent=%d\n",
            i,atlas.people[i],atlas.inhabited[i],atlas.civilizationCount[i],atlas.independent[i]);
    std::vector<int> populations;
    for(auto& g:atlas.civilizations)populations.push_back(g.people);
    std::sort(populations.rbegin(),populations.rend());
    for(auto pop:populations)std::printf("%d ",pop);
    std::puts("");
    for(const auto& group:atlas.civilizations){
        std::printf("  %4d (%6d) %2d towns %2d seats, provinces:",group.name,group.people,group.towns,group.states);
        for(const auto& zone:atlas.provinces)if(zone.civilization==int(&group-atlas.civilizations.data()))
            std::printf(" %zu",zone.members.size());
        std::puts("");
    }
    const auto wilderness=std::find_if(list.begin(),list.end(),[](const auto& c){return c.wild();});
    if(wilderness!=list.end()){
        const auto p=wilderness->point;
        std::printf("outer location %.3f %.3f, %d\n",std::atan2(p.x,p.z)/rad,std::asin(p.y)/rad,WorldMap::address(p));
    }
    const auto focus=Orbit{.055,12*rad,1.}.frame(15).center();
    const auto center=list[atlas.recommend(focus)].point;
    const Frame f(center);
    for(int i=0;i<int(list.size());i++){
        const auto& a=list[i];
        if(dot(a.point,center)<.80)continue;
        std::printf("pop=%d culture=%d since=%d ",a.people,a.civilization,a.firstYear);
        auto xy=[&](Vec p){std::printf(" (%.0f,%.0f)",1219+1540*dot(p,f.right()),500-1540*dot(p,f.up()));};
        std::printf("%2d name=%2d type=%d towns=%d ports=%d roads=%d sails=%d burden=%d",i,a.name,int(a.kind),a.towns,a.ports,a.roads,a.sails,a.burden);xy(a.point);
        for(int j=0;j<a.originCount;j++){xy(a.origins[j].point);std::printf(" %d",int(a.origins[j].kind));}
        std::puts("");
    }
}
void showSurvey(){
    auto row=[](const char* label,WorldRules r){
        const WorldMap map(r);
        const auto& m=map.survey;
        const auto rating=m.assess(r,scenarios.front());
        std::printf("%-11s %08u %5zu %5zu %4.2f %4.2f %4.2f %4.2f %4.2f %2d %2d %2d\n",label,r.seed,
            map.realms().towns.size(),map.ores.size(),m.lowlands,m.neighbours[r.resources],m.localOre[0],m.localOre[1],m.localOre[2],
            rating.score,int(rating.first),int(rating.second));
    };
    std::puts("preset          seed sites  ores soil near low  mid high score factors");
    WorldRules r;
    for(int n=0;n<12;n++){row("mainland",r);r.roll();}
    for(int s=1;s<7;s++)for(int delta:{-1,1}){
        WorldRules v;v.adjust(s,delta);
        row((std::string("setting-")+std::to_string(s)+(delta>0?"+":"-")).c_str(),v);
    }
}
void checkDifficulty(){
    const WorldRules standard;
    const auto story=scenarios.front();
    auto assess=[&](WorldRules r){
        const WorldMap map(r);
        const auto result=map.survey.assess(r,story);
        check(result.score>=1 && result.score<=100,"difficulty range");
        check(result.first!=result.second,"distinct explanations");
        return result;
    };
    const auto normal=assess(standard);
    check(story.baseDifficulty==50 && normal.level()==2,"scenario baseline, normal mainland world");
    check(assess(standard)==normal,"reproducible difficulty");
    const auto survey=WorldMap(standard).survey;
    auto otherStory=story;
    otherStory.baseDifficulty+=10;
    check(survey.assess(standard,otherStory).score==normal.score+10,"apply scenario baseline");

    // Change one setting at a time on the illustrated world.
    for(int row=1;row<=6;row++)for(int direction:{-1,1}){
        auto rules=standard;
        rules.adjust(row,direction);
        const auto result=assess(rules);
        const bool harder=row==2 || row==4 || (row==5?direction<0:direction>0);
        check(harder?result.score>normal.score:result.score<normal.score,"setting effect");
        if(row==5){
            check(standard.sameTerrain(rules) && result==survey.assess(rules,story),
                "instant mineral change matches a fresh generation");
            check(result.first==(direction<0?Factor::Poor:Factor::Rich),"mineral explanation");
        }
    }
    auto alternate=standard;alternate.roll();
    check(assess(alternate)!=normal,"actual terrain contributes to estimates");
    check(survey.assess(alternate,story)==normal,"no arbitrary seed bonus");
    const WorldRules easy{standard.seed,35,0,0,1,2,0},hard{standard.seed,85,1,2,0,0,45};
    check(assess(easy).level()==0 && assess(hard).level()==4,"playable extremes");
    auto worst=story;worst.baseDifficulty=100;
    auto best=story;best.baseDifficulty=0;
    check(survey.assess(easy,best).score==1 && survey.assess(hard,worst).score==100,"score limits");
    constexpr std::array boundaries{1,26,42,59,75,101};
    for(int k=0;k<5;k++){
        check(Difficulty{boundaries[k]}.level()==k && Difficulty{boundaries[k+1]-1}.level()==k,
            "grade transitions");
    }
}
void checkMap(){
    const WorldRules r;
    const WorldMap base(r);
    auto valid=[](const WorldMap& map){
        check(!map.ores.empty() && !map.realms().towns.empty(),"ore and habitable regions");
        check(std::abs(map.oceanFraction-.01*map.rules.ocean)<.0015,"area-weighted ocean percentage");
        check(std::all_of(map.colors.begin(),map.colors.end(),[](auto c){return c<128;}),"palette");
        for(const auto& site:map.realms().towns){
            check(map.metres[WorldMap::address(site.point)]!=0,"origin on land");
            const auto key=Cell::locate(site.point,18).key();
            check(dot(site.point,Cell::from_key(key).sample())>.999999,"planet address round trip");
        }
        auto p=map.nearestValley({0,0,1});
        check(map.metres[WorldMap::address(p)]>0,"valley not ocean");
    };
    valid(base);
    WorldMap copy(r);
    check(base.colors==copy.colors && base.metres==copy.metres,"reproducible relief");
    const auto sizeOf=[&](int abundance){
        return std::count_if(base.ores.begin(),base.ores.end(),[&](auto& s){return WorldMap::rich(s,abundance);});
    };
    check(sizeOf(0)<sizeOf(1) && sizeOf(1)<sizeOf(2),"monotone mineral distribution");
    for(int i=0;i<7;i++){
        auto b=r;
        if(i==0)b.roll();
        else b.adjust(i,1);
        const WorldMap variant(b);
        valid(variant);
        if(i==5){
            check(variant.colors==base.colors && variant.metres==base.metres,"resources do not move a coast");
        }else check(variant.colors!=base.colors,"visual feedback");
        if(i==3 || i==4 || i==6){
            for(int p=0;p<WorldMap::size;p++)
                check((variant.metres[p]==0)==(base.metres[p]==0),"non-geographic controls preserve coasts");
        }else if(i!=5)check(variant.metres!=base.metres,"different topography");
    }
    for(int ocean:{35,85}){
        auto extreme=r;extreme.ocean=ocean;extreme.form=2;
        extreme.climate=0;extreme.geology=0;extreme.tilt=45;
        valid(WorldMap(extreme));
    }
}
}
int main(int argc,char** argv){
    try{
        if(argc==2 && std::string(argv[1])=="--flight")passage();
        else if(argc==2 && std::string(argv[1])=="--regions")inspectRealms();
        else if(argc==2 && std::string(argv[1])=="--history")showHistory();
        else if(argc==2 && std::string(argv[1])=="--stress-history")stressHistory();
        else if(argc==2 && std::string(argv[1])=="--check-history")checkHistory();
        else if(argc==2 && std::string(argv[1])=="--realms")checkRealms();
        else if(argc==2 && std::string(argv[1])=="--survey")showSurvey();
        else if(argc==2 && std::string(argv[1])=="--difficulty")checkDifficulty();
        else checkMap();
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
