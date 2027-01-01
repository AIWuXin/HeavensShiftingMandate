#include "prehistory.hpp"
#include <meridian/executor.hpp>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <utility>

namespace mandate {
using meridian::planet::dot;
using meridian::planet::unit;
using meridian::planet::length;
double Settlement::populationAt(double year)const{
    if(year<0. || history.empty())return population;
    if(year<firstYear)return 0.;
    const auto i=size_t(year);
    if(i+1>=history.size())return population;
    const double k=year-i;
    return history[i]+(history[i+1]-history[i])*k;
}
void TradeWay::measure(){
    distances.resize(line.size());
    if(line.empty())return;
    distances[0]=0;
    for(size_t i=1;i<line.size();i++)distances[i]=distances[i-1]+length(line[i]-line[i-1]);
}
Direction TradeWay::at(double t)const{
    if(line.empty())return {};
    if(t<=0.)return line.front();
    if(t>=1.)return line.back();
    const double d=t*distance();
    const auto k=size_t(std::upper_bound(distances.begin(),distances.end(),d)-distances.begin());
    if(k>=line.size())return line.back();
    return unit(line[k-1]+(line[k]-line[k-1])*((d-distances[k-1])/(distances[k]-distances[k-1])));
}
int Realms::nearest(Direction p,bool settledOnly)const{
    int result=-1;
    double best=-2;
    for(int i=0;i<int(countries.size());i++){
        if(settledOnly && countries[i].wild())continue;
        const double v=dot(p,countries[i].point);
        if(v>best){best=v;result=i;}
    }
    return result;
}

int Realms::recommend(Direction p)const{
    // A camera suggestion only. Never feed the player's heading back into
    // the history, or move an existing town to suit the composition.
    int choice=-1;
    double best=-4.;
    for(int i=0;i<int(countries.size());i++){
        const auto& a=countries[i];
        if(a.wild())continue;
        const auto available=a.origins[0].kind==OriginKind::March;
        const double v=dot(p,a.point)+.008*std::min(a.towns,4)+.014*(a.ports>0)+
            .017*(a.civilization>=0)+.009*available-.0022*std::max(0,a.burden);
        if(v>best){best=v;choice=i;}
    }
    return choice>=0?choice:nearest(p);
}

namespace {
constexpr int W=WorldMap::width,H=WorldMap::height;
constexpr int stride=4,nx=W/stride,ny=H/stride,n=nx*ny;
constexpr int dx[]{1,0,1,-1,-1,0,-1,1},dy[]{0,1,1,1,0,-1,-1,-1};
constexpr int address(int i){return (i/nx*W+i%nx)*stride;}
constexpr int next(int x,int y){return y*nx+(x&(nx-1));}
Direction point(int i){return WorldMap::sample(i%nx*stride,i/nx*stride);}
int cell(Direction p){
    const int i=WorldMap::address(p);
    return i/W/stride*nx+(i%W)/stride;
}
using Cover=WorldMap::Cover;
Cover biome(const WorldMap& map,int i){return map.cover[address(i)];}
bool fertile(const WorldMap& map,int i){return map.lowland(address(i));}
struct Link {
    int a,b,from,to;
    float cost;
};
struct Field {
    std::vector<int> parent,owner;
    std::vector<float> time;
    Field():parent(n,-1),owner(n,-1),time(n,1.e8f){}
};
// Two cost fields share the equirectangular grid. Horizontal steps shrink
// towards the poles. Check intermediate coast pixels even on diagonals.
struct Network {
    const WorldMap& m;
    const int count;
    std::vector<float> penalty;
    std::vector<unsigned char> edges;
    std::array<float,ny> east{};
    std::vector<int> harbour;
    std::vector<std::vector<std::pair<int,float>>> neighbours;
    explicit Network(const WorldMap& world):m(world),count(int(m.habitats.size())),
        penalty(n),edges(n),harbour(count,-1),neighbours(count){
        for(int y=0;y<ny;y++)east[y]=float(std::max(.065,std::sin((y*stride+.5)*std::numbers::pi/H)));
        for(int i=0;i<n;i++){
            const auto p=address(i);
            const int h=m.metres[p];
            const auto b=biome(m,i);
            const bool shore=h>0;
            const float terrain=b==Cover::Wood?.26f:b==Cover::Dry?.55f:
                b==Cover::Cold || b==Cover::Rock || b==Cover::Ice?1.4f:0.f;
            penalty[i]=shore?1.f+std::min(6.f,h*h*.00000054f)+terrain:
                b==Cover::Ice?8.f:b==Cover::Ocean?1.38f:1.f;
            for(int dir=0;dir<4;dir++){
                const int x=i%nx,y=i/nx;
                if(y+dy[dir]>=ny)continue;
                const int j=next(x+dx[dir],y+dy[dir]);
                if((m.metres[address(j)]>0)!=shore)continue;
                const int sx=dx[dir],sy=dy[dir];
                auto matches=[&](int u,int v){
                    const int mid=(y*stride+sy*v)*W+((x*stride+sx*u)&(W-1));
                    return (m.metres[mid]>0)==shore;
                };
                int k=1;
                // A diagonal also touches the two cells beside each
                // corner. A shoal or a strait there closes the shortcut.
                for(;k<=stride;k++){
                    if(!matches(k,k))break;
                    if(sx && sy && (!matches(k-1,k) || !matches(k,k-1)))break;
                }
                if(k>stride){
                    edges[i]|=static_cast<unsigned char>(1<<dir);
                    edges[j]|=static_cast<unsigned char>(1<<(dir+4));
                }
            }
        }
    }
    float cost(int i,int j,int dir)const{
        const float e=east[(i/nx+j/nx)/2];
        const float len=dx[dir]==0?1.f:dy[dir]==0?e:std::sqrt(1+e*e);
        return len*(360.f/nx)*.5f*(penalty[i]+penalty[j]);
    }
    // Grow all towns at once. The first contact between their catchments
    // yields a candidate pass, including a route back to each endpoint.
    Field flood(const std::vector<int>& start,float limit)const{
        using Step=std::pair<float,int>;
        std::priority_queue<Step,std::vector<Step>,std::greater<>> q;
        Field f;
        for(int k=0;k<int(start.size());k++){
            int i=start[k];
            if(i<0 || f.owner[i]>=0)continue;
            q.emplace(0.f,i);f.time[i]=0;f.owner[i]=k;
        }
        while(!q.empty()){
            const auto [t,i]=q.top();q.pop();
            if(t!=f.time[i])continue;
            for(int dir=0;dir<8;dir++){
                if(!(edges[i]&(1<<dir)))continue;
                const int j=next(i%nx+dx[dir],i/nx+dy[dir]);
                if(f.time[j]<=t)continue;
                const auto v=t+cost(i,j,dir);
                if(v>=limit || v>=f.time[j])continue;
                f.time[j]=v;f.parent[j]=i;f.owner[j]=f.owner[i];q.emplace(v,j);
            }
        }
        return f;
    }
    std::vector<Link> links(const Field& f,float limit)const{
        std::vector<int> index(count*count,-1);
        std::vector<Link> out;
        for(int i=0;i<n;i++){
            const int a=f.owner[i];
            if(a<0)continue;
            for(int dir=0;dir<4;dir++){
                if(!(edges[i]&(1<<dir)))continue;
                const int j=next(i%nx+dx[dir],i/nx+dy[dir]),b=f.owner[j];
                if(b<0 || a==b)continue;
                const auto v=f.time[i]+f.time[j]+cost(i,j,dir);
                if(v>limit)continue;
                const Link link{a,b,i,j,v};
                auto& slot=index[std::min(a,b)*count+std::max(a,b)];
                if(slot<0){slot=int(out.size());out.push_back(link);}
                else if(v<out[slot].cost)out[slot]=link;
            }
        }
        std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){
            if(a.cost!=b.cost)return a.cost<b.cost;
            return a.from<b.from;
        });
        return out;
    }
    void connect(std::vector<TradeWay>& ways,const Field& f,Passage mode,
                 const std::vector<float>& toQuay={}){
        const bool sea=mode==Passage::Sea;
        const auto routes=links(f,sea?66.f:23.f);
        for(auto& l:routes){
            const int a=l.a,b=l.b;
            if(l.cost<1.15f)continue;
            const bool valley=!sea && m.habitats[a].basin==m.habitats[b].basin;
            const auto effort=sea?l.cost+toQuay[a]+toQuay[b]:l.cost*(valley?.70f:1.f);
            const auto v=sea?effort*.81f+4.f:effort;
            // A second track is worth building only if a detour through a
            // neighbour is appreciably longer. No quota on a town's links.
            bool redundant=false;
            for(auto [via,costA]:neighbours[a]){
                if(via==b && costA<=v*1.2f){redundant=true;break;}
                for(auto [other,costB]:neighbours[b])
                    if(other==via && costA+costB<=v*1.25f){redundant=true;break;}
                if(redundant)break;
            }
            if(redundant)continue;
            TradeWay way{mode,a,b,{},{}};
            for(int i=l.from;i>=0;i=f.parent[i])way.line.push_back(point(i));
            std::reverse(way.line.begin(),way.line.end());
            for(int i=l.to;i>=0;i=f.parent[i])way.line.push_back(point(i));
            way.measure();
            if(way.distance()<(sea?.043:.022))continue;
            way.effort=effort;
            ways.push_back(std::move(way));
            neighbours[a].emplace_back(b,v);neighbours[b].emplace_back(a,v);
        }
    }
    // Relax grid bends on the sphere, with sub-texel occupancy checks.
    // Both the stroke and the moving ship use this exact corrected path.
    void roundTurns(TradeWay& r)const{
        auto& path=r.line;
        auto project=[](Direction a){
            return Pos{(.5+std::atan2(a.x,a.z)/(2*std::numbers::pi))*W,
                (.5-std::asin(std::clamp(a.y,-1.,1.))/std::numbers::pi)*H};
        };
        // Supercover the path in unwrapped atlas coordinates. A fixed
        // sample count can jump a tiny sliver of coast close to a corner.
        const bool sea=r.mode==Passage::Sea;
        auto clear=[&](Pos a,Pos b){
            if(b.x-a.x>W/2)b.x-=W;
            if(b.x-a.x<-W/2)b.x+=W;
            constexpr double guard=.085;
            const int x0=int(std::floor(std::min(a.x,b.x)-guard)),x1=int(std::floor(std::max(a.x,b.x)+guard));
            const int y0=int(std::floor(std::min(a.y,b.y)-guard)),y1=int(std::floor(std::max(a.y,b.y)+guard));
            if(y0<0 || y1>=H)return false;
            const double u=b.x-a.x,v=b.y-a.y;
            const double limit=(.5+guard)*(std::abs(u)+std::abs(v));
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                if(std::abs(u*(y+.5-a.y)-v*(x+.5-a.x))>limit)continue;
                if((m.metres[y*W+(x&(W-1))]==0)!=sea)return false;
            }
            return true;
        };
        std::vector<Pos> pixels;
        pixels.reserve(path.size());
        for(auto p:path)pixels.push_back(project(p));
        constexpr int passes=6;
        for(int nPass=0;nPass<passes;nPass++){
            for(size_t j=1;j+1<path.size();j++){
                const size_t k=nPass%2?path.size()-1-j:j;
                const auto a=path[k-1],b=path[k],d=path[k+1];
                const auto v=unit(b*.50+(a+d)*.25);
                const auto p=project(v);
                if(clear(pixels[k-1],p) && clear(p,pixels[k+1])){path[k]=v;pixels[k]=p;}
            }
        }
        r.measure();
    }
    void drawRoutes(std::vector<TradeWay>& ways,meridian::Executor& workers){
        for(const auto& r:ways)if(r.b>=0){
            neighbours[r.a].emplace_back(r.b,float(r.effort));
            neighbours[r.b].emplace_back(r.a,float(r.effort));
        }
        std::vector<int> sites(count);
        for(int i=0;i<count;i++)sites[i]=cell(m.habitats[i].point);
        const Field land=flood(sites,16.f);
        connect(ways,land,Passage::Road);
        // Walk from a settlement to its closest reachable quay. No ship
        // ever follows the land part of this journey.
        std::vector<float> best(count,3.5f);
        std::vector<int> pier(count,-1);
        for(int i=0;i<n;i++){
            const int a=land.owner[i];
            if(a<0 || land.time[i]>=best[a])continue;
            for(int dir:{0,1,4,5}){
                int y=i/nx+dy[dir];
                if(y<0 || y>=ny)continue;
                int j=next(i%nx+dx[dir],y);
                if(!m.metres[address(j)] && edges[j] && biome(m,j)!=Cover::Ice){
                    best[a]=land.time[i];pier[a]=i;harbour[a]=j;break;
                }
            }
        }
        const Field water=flood(harbour,39.f);
        connect(ways,water,Passage::Sea,best);
        std::vector<bool> used(count);
        for(auto& w:ways)if(w.mode==Passage::Sea)used[w.a]=used[w.b]=true;
        for(int a=0;a<count;a++){
            if(!used[a]){harbour[a]=-1;continue;}
            if(best[a]<.85f)continue;
            TradeWay access{Passage::Road,a,-1,{},{}};
            for(int i=pier[a];i>=0;i=land.parent[i])access.line.push_back(point(i));
            std::reverse(access.line.begin(),access.line.end());access.measure();
            ways.push_back(std::move(access));
        }
        // Connectivity is settled. Each path now owns its own stroke.
        workers.run(uint32_t(ways.size()),4,[&](uint32_t,meridian::Range range){
            for(auto i=range.begin;i<range.end;i++)if(ways[i].mode!=Passage::River)roundTurns(ways[i]);
        });
    }
};
double angularDistance(Direction a,Direction b){
    // Chord length in degrees, used only for scoring nearby sites.
    return std::sqrt(std::max(0.,2.-2.*dot(a,b)))/rad;
}
struct Patch {
    Direction p;
    OriginKind kind;
    int burden;
    double quality;
};
void survey(const WorldMap& m,const Realms& atlas,Country& a,int abundance,const Field& market){
    const auto center=a.point;
    const int y0=cell(center)/nx;
    std::vector<Patch> patch;
    double low=0,high=0,total=0;
    std::array<double,3> ore{};
    for(const auto& mineral:m.ores){
        const auto v=dot(center,mineral.point);
        if(v<std::cos(10*rad))continue;
        for(int k=0;k<3;k++)if(WorldMap::rich(mineral,k)){
            a.mines[k]++;ore[k]+=v>std::cos(6*rad)?1.:.36;
        }
    }
    for(int y=std::max(0,y0-15);y<=std::min(ny-1,y0+15);y++){
        const int span=std::min(nx/2,int(16./std::max(.03,std::sin((y+.5)*std::numbers::pi/ny)))+1);
        const int x0=cell(center)%nx;
        const double weight=std::max(.004,std::sin((y+.5)*std::numbers::pi/ny));
        for(int x=x0-span;x<x0+span;x++){
            const int i=next(x,y);
            const auto h=m.metres[address(i)];
            if(!h)continue;
            const auto p=point(i);
            const auto range=angularDistance(center,p);
            if(range>10.4)continue;
            total+=weight;
            if(h>1300)high+=weight;
            if(fertile(m,i))low+=weight;
            if(h>1250 || range<.64 || range>5.65 || biome(m,i)==Cover::Ice || (x&1 && y&1))continue;
            bool shore=false;
            for(int k:{0,1,4,5}){
                const int yy=y+dy[k];
                if(yy>=0 && yy<ny && !m.metres[address(next(x+dx[k],yy))])shore=true;
            }
            const int partner=market.owner[i];
            const double walk=std::min(15.f,market.time[i]);
            const bool arable=fertile(m,i);
            auto quality=1.25*arable-h*.00055;
            OriginKind kind;
            int exposure=0;
            if(a.wild()){
                if(walk<6.)continue;
                kind=shore?OriginKind::Coast:biome(m,i)==Cover::Wood?OriginKind::Glade:OriginKind::Deep;
                exposure=int(walk)-(shore?15:kind==OriginKind::Glade?9:6);
                quality-=.23*std::abs(range-3.9);
            }else{
                // A strait or ridge can put a nearby field outside the
                // market's reach. Never fill a preset slot across that gap.
                if(partner<0 || &atlas.countries[atlas.affiliation[partner]]!=&a || walk<1.1)continue;
                const auto& home=atlas.towns[partner];
                const auto pressure=std::min(10,home.population/5500+a.towns/2);
                if(walk<3.3){
                    kind=OriginKind::Core;
                    exposure=(a.civilization<0?3:10)+pressure;
                    quality-=.7*std::abs(walk-2.2);
                }else if(a.civilization>=0 && walk<5.8 && arable){
                    kind=OriginKind::March;
                    exposure=std::max(0,pressure-7);
                    quality-=.6*std::abs(walk-4.7);
                }else{
                    kind=OriginKind::Pass;
                    exposure=10+int(walk);
                    quality-=.31*std::abs(walk-6.5);
                }
            }
            patch.push_back({p,kind,exposure+(arable?0:4),quality});
        }
    }
    low/=std::max(.001,total);high/=std::max(.001,total);
    a.lowlands=int(std::lround(low*100.));
    if(a.wild())a.kind=LandKind::Wild;
    else if(a.ports>=2 && a.ports*3>=a.towns)a.kind=LandKind::Ports;
    else if(high>.14 || low<.54)a.kind=LandKind::Valleys;
    else if(m.habitats[atlas.towns[a.town].habitat].runoff>=55)a.kind=LandKind::Basin;
    else a.kind=LandKind::Plain;
    {
        // Contacts improve trade. The richest, crowded cores take their
        // separate land pressure cost only if chosen in the next step.
        double risk=(.68-low)*17.+(high-.10)*14.;
        risk+=std::clamp((1.3-ore[abundance])*1.6,-3.,3.);
        if(a.wild())risk+=31.;
        else{
            risk+=7.-std::min(12.,(a.roads+a.sails)*1.16+a.ports*.52);
            const auto& site=m.habitats[atlas.towns[a.town].habitat];
            risk+=std::clamp((.56-site.farmland)*16.,-4.,6.);
            risk+=std::min(9.,high*38.);
            if(a.civilization<0)risk+=9.;
            if(a.ports==1 && a.sails>a.roads)risk+=4.;
            if(!a.ports && a.roads<2)risk+=3.;
        }
        a.burden=std::clamp(int(std::lround(risk)),-12,41);
    }
    // Surface up to three distinct situations that actually occur nearby.
    // An isolated hamlet has no civilisation frontier. An inland valley
    // has no coastal start. Keep the easiest available approach first.
    std::array<bool,size_t(OriginKind::Count)> shown{};
    while(a.originCount<int(a.origins.size())){
        const Patch* found=nullptr;
        double best=-1e9;
        for(const auto& b:patch){
            if(shown[size_t(b.kind)])continue;
            double d=30;
            for(int k=0;k<a.originCount;k++)d=std::min(d,angularDistance(b.p,a.origins[k].point));
            if(d<2.9)continue;
            const double v=b.quality-.35*b.burden+.20*std::min(d,9.);
            if(v>best){best=v;found=&b;}
        }
        if(!found)break;
        const auto& b=*found;
        shown[size_t(b.kind)]=true;
        a.origins[a.originCount++]={b.p,b.kind,b.burden};
    }
    if(!a.originCount)a.origins[a.originCount++]={center,a.wild()?OriginKind::Deep:OriginKind::Core,a.wild()?0:14};
}
// Name the geography only after the population, connections and districts
// have been resolved. All naming is decorative, never an input to history.
void placeNames(const WorldMap& m,Realms& atlas){
    std::array<bool,Realms::nameCount> taken{};
    for(auto& a:atlas.countries){
        int cellIndex=WorldMap::address(a.point);
        const unsigned salt=unsigned(cellIndex)*2654435761u+unsigned(m.metres[cellIndex])*6367u;
        const int group=a.wild()?4:int(a.kind);
        const int tail=group*8+int((salt>>17)%8);
        int index=int(salt%Realms::firstNames)*Realms::lastNames+tail;
        for(int k=0;taken[index];k++){
            index=(index+Realms::lastNames+(k%Realms::firstNames==Realms::firstNames-1))%Realms::nameCount;
        }
        taken[index]=true;a.name=index;
        if(a.civilization>=0 && atlas.civilizations[a.civilization].heart==a.town)
            atlas.civilizations[a.civilization].name=index;
    }
}

void wilderness(const WorldMap& m,Realms& atlas){
    struct OpenSite{Direction p;double score;};
    std::vector<OpenSite> outside;
    for(int y=9;y<ny-8;y+=3)for(int x=(y*17)%3;x<nx;x+=3){
        const int i=next(x,y);
        if(!fertile(m,i))continue;
        const auto p=point(i);
        double near=-1.;
        for(const auto& s:atlas.towns)near=std::max(near,dot(p,s.point));
        if(near>std::cos(8.5*rad))continue;
        const auto h=m.metres[address(i)];
        const auto desirability=.5*std::min(.12,1.-near)+.018*(1.-h/1050.)+(biome(m,i)==Cover::Grass?.02:0.);
        outside.push_back({p,desirability});
    }
    std::stable_sort(outside.begin(),outside.end(),[](auto a,auto b){return a.score>b.score;});
    // Only declutter selectable survey pins. This never creates people,
    // borders, roads, ruins or political control on the intervening land.
    for(auto& o:outside){
        if(std::any_of(atlas.countries.begin(),atlas.countries.end(),[&](const Country& a){
            return dot(o.p,a.point)>std::cos((a.wild()?17.:13.)*rad);
        }))continue;
        Country a;a.point=o.p;
        atlas.countries.push_back(a);
    }
}

// Choose colours only after the simulation. Prefer the colour of a group's
// largest existing settlement, even if a new link changed its representative.
// This also keeps earlier frames independent of the eventual political seats.
void colourHistory(Realms& atlas,int habitats){
    std::vector<int> largest(habitats),tint(habitats),active;
    auto& towns=atlas.towns;
    for(auto& town:towns)town.hues.reserve(atlas.years+1);
    for(int year=0;year<=atlas.years;year++){
        std::fill(largest.begin(),largest.end(),-1);
        active.clear();
        for(int i=0;i<int(towns.size());i++){
            const int id=towns[i].community[year];
            if(id<0)continue;
            auto& leader=largest[id];
            if(leader<0)active.push_back(id);
            if(leader<0 || towns[leader].history[year]<towns[i].history[year])leader=i;
        }
        for(int id:active){
            const auto& seat=towns[largest[id]];
            std::array<double,4> cost{};
            if(year && seat.hues.back()>=0)cost[seat.hues.back()]-=.70;
            for(int other:active){
                if(id==other)break;
                const auto distance=dot(seat.point,towns[largest[other]].point);
                cost[tint[other]]+=std::pow(.5+.5*distance,12);
            }
            tint[id]=int(std::min_element(cost.begin(),cost.end())-cost.begin());
        }
        for(auto& town:towns){
            const int id=town.community[year];
            town.hues.push_back(int8_t(id<0?-1:tint[id]));
        }
    }
}

// A province is a regional community inside a cultural world. Expand from
// the busiest seats along enduring contacts, stopping at expensive passes.
// A sea crossing has to exist in the same history as the port it serves.
void provinces(const WorldMap& m,Realms& atlas){
    auto& states=atlas.countries;
    const int count=int(states.size());
    std::vector<std::vector<std::pair<int,double>>> neighbours(count);
    std::vector<int> order,land(count);
    for(int i=0;i<count;i++)if(states[i].civilization>=0){
        order.push_back(i);
        land[i]=m.landforms.at(WorldMap::address(states[i].point));
    }
    for(const auto& leg:atlas.ways)if(leg.b>=0 && leg.binds()){
        const int a=atlas.affiliation[leg.a],b=atlas.affiliation[leg.b];
        if(a==b || states[a].civilization<0 || states[a].civilization!=states[b].civilization)continue;
        const double inland=angularDistance(states[a].point,atlas.towns[leg.a].point)
                           +angularDistance(states[b].point,atlas.towns[leg.b].point);
        // Port access and terrain are already paid by the simulated leg.
        // Frequent travel inside each polity discounts the trip from the
        // market to its seat. Keep the extra friction of changing boats.
        const double crossing=leg.effort+(leg.mode==Passage::Sea?2.:0.);
        const double distance=(crossing+.30*inland)*(land[a]==land[b]?.78:1.);
        neighbours[a].emplace_back(b,distance);neighbours[b].emplace_back(a,distance);
    }
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return states[a].people>states[b].people;});
    using Entry=std::pair<double,int>;
    for(int start:order)if(states[start].province<0){
        const int id=int(atlas.provinces.size());
        auto& province=atlas.provinces.emplace_back();
        province.seat=start;province.civilization=states[start].civilization;province.region=land[start];
        std::priority_queue<Entry,std::vector<Entry>,std::greater<>> queue;
        queue.emplace(0.,start);
        while(!queue.empty()){
            auto [travel,i]=queue.top();queue.pop();
            auto& a=states[i];
            if(a.province>=0)continue;
            a.province=id;
            province.members.push_back(i);
            province.people+=a.people;province.towns+=a.towns;
            for(const auto& [other,cost]:neighbours[i])
                if(states[other].province<0 && travel+cost<=20.)queue.emplace(travel+cost,other);
        }
    }
    // Mid-edge contours of accessible market land only. Wilderness and
    // open water never acquire an owner by nearest geographic distance.
    const auto district=[&](int node){
        const auto& s=atlas.markets[node];
        if(s.town<0 || s.effort>Realms::hinterland)return -1;
        return states[atlas.affiliation[s.town]].province;
    };
    for(int y=0;y<ny-1;y++)for(int x=0;x<nx;x++){
        const int nodes[]{next(x,y),next(x+1,y),next(x+1,y+1),next(x,y+1)};
        int ids[4];
        for(int i=0;i<4;i++)ids[i]=district(nodes[i]);
        if(ids[0]==ids[1] && ids[0]==ids[2] && ids[0]==ids[3])continue;
        for(int k=0;k<4;k++){
            const int id=ids[k];
            if(id<0 || std::find(ids,ids+k,id)!=ids+k)continue;
            std::array<Direction,4> p;
            int nPoints=0;
            for(int a=0;a<4;a++){
                const int b=(a+1)%4;
                if((ids[a]==id)!=(ids[b]==id))p[nPoints++]=unit(point(nodes[a])+point(nodes[b]));
            }
            auto& edges=atlas.provinces[id].boundary;
            if(nPoints==4 && ids[0]==id)std::swap(p[0],p[2]);
            for(int i=0;i<nPoints;i+=2)edges.push_back({p[i],p[i+1]});
        }
    }
}

void publish(const WorldMap& m,Realms& atlas,const std::vector<TradeWay>& paths,int abundance,const Network& network){
    auto history=SettlementHistory::evolve(m,paths,abundance,scenarios.front().year);
    atlas.years=history.years;
    atlas.people=std::move(history.people);atlas.inhabited=std::move(history.inhabited);
    atlas.civilizationCount=std::move(history.civilizationCount);
    atlas.independent=std::move(history.independent);
    atlas.migrants=history.migrants;atlas.growth=history.growth;
    const int count=int(m.habitats.size());
    std::vector<int> town(count,-1),district(count,-1),culture(count,-1);
    for(int i=0;i<count;i++){
        auto& p=history.locations[i];
        if(!p.population)continue;
        town[i]=int(atlas.towns.size());
        const auto strength=float(.39+.16*std::sqrt(std::min(1.,p.population/41000.)));
        atlas.towns.push_back({m.habitats[i].point,strength,p.population,p.arrival,i,
                               std::move(p.counts),std::move(p.community),{}});
    }
    colourHistory(atlas,count);
    for(int i=0;i<count;i++){
        const auto& p=history.locations[i];
        if(p.polity!=i)continue;
        Country a;
        a.point=m.habitats[i].point;a.town=town[i];a.firstYear=p.arrival;
        const int groupKey=atlas.towns[a.town].community.back();
        if(groupKey>=0){
            auto& id=culture[groupKey];
            if(id<0){id=int(atlas.civilizations.size());atlas.civilizations.emplace_back();}
            auto& group=atlas.civilizations[id];
            a.civilization=id;group.states++;
            group.tint=atlas.towns[a.town].hues.back();
            if(group.heart<0 || p.population>atlas.towns[group.heart].population)group.heart=town[i];
        }
        district[i]=int(atlas.countries.size());atlas.countries.push_back(a);
    }
    for(int i=0;i<count;i++){
        if(town[i]<0)continue;
        const auto& p=history.locations[i];
        const int id=district[p.polity];
        auto& a=atlas.countries[id];
        a.towns++;a.people+=p.population;a.firstYear=std::min(a.firstYear,p.arrival);
        atlas.affiliation.push_back(id);
        if(a.civilization>=0){
            auto& group=atlas.civilizations[a.civilization];
            group.towns++;group.people+=p.population;a.tint=group.tint;
        }else a.tint=-1;
    }
    std::vector<int> port(count,-1);
    for(int k=0;k<int(paths.size());k++){
        const auto& w=paths[k];
        const auto opened=history.contacts[k].opened;
        if(w.mode!=Passage::Sea || opened<0)continue;
        for(int a:{w.a,w.b})port[a]=port[a]<0?opened:std::min(opened,port[a]);
    }
    for(int i=0;i<count;i++)if(port[i]>=0)atlas.countries[atlas.affiliation[town[i]]].ports++;
    for(int k=0;k<int(paths.size());k++){
        auto& w=paths[k];
        if(town[w.a]<0)continue;
        int started=history.contacts[k].opened;
        if(w.mode==Passage::River && w.b<0)started=history.locations[w.a].arrival+5;
        else if(w.b<0)started=port[w.a];
        if(started<0 || started>atlas.years)continue;
        auto& path=atlas.ways.emplace_back(w);
        path.a=town[w.a];path.b=w.b<0?-1:town[w.b];path.opened=started;
        path.ties=std::move(history.contacts[k].ties);
        const int from=atlas.affiliation[path.a],to=path.b<0?-1:atlas.affiliation[path.b];
        auto include=[&](int i){
            if(i<0)return;
            auto& a=atlas.countries[i];
            if(path.mode==Passage::Road)a.roads++;
            else a.sails++;
        };
        include(from);if(to!=from)include(to);
    }
    wilderness(m,atlas);
    std::vector<int> occupied;
    for(const auto& t:atlas.towns)occupied.push_back(cell(t.point));
    auto market=network.flood(occupied,15.f);
    for(auto& a:atlas.countries)survey(m,atlas,a,abundance,market);
    std::vector<int> wild(atlas.countries.size(),-1);
    for(int k=0;k<int(wild.size());k++)if(atlas.countries[k].wild())wild[k]=cell(atlas.countries[k].point);
    const auto unclaimed=network.flood(wild,15.f);
    atlas.markets.resize(n);
    for(int i=0;i<n;i++){
        const int closest=market.owner[i];
        atlas.markets[i]={closest,market.time[i]};
        market.owner[i]=closest<0 || unclaimed.time[i]<market.time[i]?unclaimed.owner[i]:atlas.affiliation[closest];
    }
    atlas.approach=std::move(market.owner);
    provinces(m,atlas);
    // Candidate ranking selects a variety of situations. Once selected,
    // apply exactly the same local survey as a hand-picked coordinate.
    for(auto& a:atlas.countries)for(int k=0;k<a.originCount;k++){
        auto& origin=a.origins[k];
        const auto place=inspect(m,origin.point,abundance);
        if(place)origin.burden=place->burden-a.burden;
    }
    placeNames(m,atlas);
    // Ruined towers are older than the present settlements.
    for(int y=13;y<ny-10;y+=7)for(int x=(y*19)%7;x<nx;x+=7){
        const int i=next(x,y),h=m.metres[address(i)];
        if(h<250 || h>1650 || biome(m,i)==Cover::Ice || biome(m,i)==Cover::Shore ||
            (unsigned(i)*127u+m.rules.seed)%17u>1u)continue;
        const auto p=point(i);
        double near=-1;
        for(auto& s:m.habitats)near=std::max(near,dot(p,s.point));
        for(auto r:atlas.ruins)near=std::max(near,dot(p,r));
        if(near<std::cos(4.7*rad))atlas.ruins.push_back(p);
    }
}
} // namespace

int Realms::reachable(Direction p)const{
    return approach.empty()?-1:approach[cell(p)];
}

Realms::Market Realms::marketAt(const WorldMap& m,Direction p)const{
    // The clicked texel may be between road nodes, on the other shore of
    // a narrow inlet. Walk only to adjacent nodes we can reach on dry land.
    const int pixel=WorldMap::address(p);
    if(!m.metres[pixel] || markets.empty())return {};
    const int x=pixel%W,y=pixel/W;
    Market result{-1,15.f};
    for(int v=y/stride;v<=std::min(ny-1,(y+stride-1)/stride);v++){
        for(int u=x/stride;u<=(x+stride-1)/stride;u++){
            const int i=next(u,v);
            const auto candidate=markets[i];
            if(candidate.town<0 || candidate.effort>=result.effort)continue;
            const int endX=u*stride,endY=v*stride;
            const int count=std::max(std::abs(endX-x),std::abs(endY-y));
            int peak=0;
            bool pass=true;
            int priorX=x,priorY=y;
            for(int k=0;k<=count;k++){
                const auto coord=[&](int a,int b){
                    return a+int(std::round((b-a)*double(k)/std::max(1,count)));
                };
                const int px=coord(x,endX)&(W-1),py=coord(y,endY);
                const int h=m.metres[py*W+px];
                if(!h || !m.metres[py*W+priorX] || !m.metres[priorY*W+px]){pass=false;break;}
                priorX=px;priorY=py;
                peak=std::max(peak,h);
            }
            if(!pass)continue;
            const float effort=candidate.effort+float(angularDistance(WorldMap::sample(x,y),point(i)))*
                (1.f+std::min(6.f,peak*peak*.00000054f));
            if(effort<result.effort)result={candidate.town,effort};
        }
    }
    return result;
}

void Realms::generate(WorldMap& m,meridian::Executor& workers){
    Network network(m);
    auto paths=std::move(m.riverWays);
    network.drawRoutes(paths,workers);
    // Routes and physical geography are now immutable. Each survey reads
    // its own abundance's markets and writes only that same history.
    workers.run(uint32_t(m.histories.size()),1,[&](uint32_t,meridian::Range range){
        for(auto k=range.begin;k<range.end;k++)publish(m,m.histories[k],paths,int(k),network);
    });
}
}
