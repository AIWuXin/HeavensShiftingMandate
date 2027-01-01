#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <utility>

namespace mandate {
namespace {
using Cover=WorldMap::Cover;
using meridian::planet::unit;
constexpr int W=WorldMap::width,H=WorldMap::height;
constexpr int S=Landforms::stride,X=Landforms::columns,Y=Landforms::rows,N=X*Y;
static_assert(S*X==W && S*Y==H);
constexpr double step=360./X;
constexpr int grid(int x,int y){return y*X+(x&(X-1));}
constexpr int texel(int x,int y){return std::clamp(y,0,H-1)*W+(x&(W-1));}
uint32_t hash(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
struct Cell {
    Direction p{};
    int pixel=-1,height{},count{},woods{},dry{},snow{},edge{};
    int rim{},relief{},flanks{};
    float merit{};
};
struct Summary {
    double area{},elevation{},mountains{},upland{},woods{},cold{},dry{},shore{},streams{},rough{};
    Direction sum{};
    double placement=-1.e8;
    int source=-1;
    bool island=false;
};
constexpr int dx[]{1,0,-1,0,1,-1,-1,1},dy[]{0,1,0,-1,1,1,-1,-1};

// Each landform has a vocabulary of its own. The two-character stem of
// a mountain does not end with the same word as the name of a range.
int toponym(Terrain kind,int pixel,uint32_t seed,std::vector<bool>& used){
    constexpr int tails[][10]{
        {1,3,6,7,14,19,21,26,29,32},  // plain
        {1,1,1,3,7,11,24,27,30,31},   // basin
        {1,3,7,11,14,21,24,27,30,34},  // valley
        {0,2,3,9,11,13,17,19,24,25},  // hills
        {2,4,5,8,10,11,14,15,17,35},  // mountains
        {0,2,4,5,6,9,10,15,43,24},    // plateau
        {4,6,8,10,11,13,15,17,23,36},  // desert
        {0,1,3,7,8,9,11,14,22,45},    // forest
        {2,5,8,12,16,18,20,26,28,37},  // shoreline
        {2,5,8,12,16,18,20,26,28,37},  // islands
        {4,6,8,10,11,13,15,17,23,36}
    };
    static_assert(std::size(tails)==size_t(Terrain::Count));
    const auto salt=hash(uint32_t(pixel)^hash(seed));
    constexpr int slots=Realms::firstNames*Realms::lastNames;
    const auto index=size_t(kind)*slots;
    int code=int(salt%Realms::firstNames)*Realms::lastNames+tails[int(kind)][(salt>>12)%10];
    // Even archipelagos with hundreds of isolated outcrops receive
    // distinct full names. The walk spans all 48 x 48 combinations.
    for(int k=0;k<slots && used[index+code];k++)
        code=(code+Realms::lastNames+(k%Realms::firstNames==Realms::firstNames-1))%slots;
    used[index+code]=true;
    return code;
}
}

int Landforms::at(int pixel)const{
    return membership[grid((pixel%W)/S,(pixel/W)/S)];
}

void Landforms::delineate(const WorldMap& m,std::span<const float> water,std::span<const int> outlet){
    // Include the whole 4x4 patch, down to the last islet at its edge. The
    // representative point of every cell and label must itself be dry land.
    std::vector<Cell> cells(N);
    std::array<double,Y> east{};
    std::vector<int> land;
    land.reserve(N);
    for(int y=0;y<Y;y++){
        east[y]=std::sin(std::numbers::pi*(y+.5)/Y);
        for(int x=0;x<X;x++){
            const int i=grid(x,y);
            auto& c=cells[i];
            int best=100;
            for(int v=0;v<S;v++)for(int u=0;u<S;u++){
                const int p=texel(x*S+u,y*S+v),h=m.metres[p];
                if(!h)continue;
                c.count++;c.height+=h;
                const auto b=m.cover[p];
                c.woods+=b==Cover::Wood;c.dry+=b==Cover::Dry;
                c.snow+=b==Cover::Ice || b==Cover::Cold;
                const int dist=(2*u-S+1)*(2*u-S+1)+(2*v-S+1)*(2*v-S+1);
                if(dist<best){c.pixel=p;best=dist;}
            }
            if(!c.count)continue;
            c.p=WorldMap::sample(c.pixel%W,c.pixel/W);
            c.height/=c.count;land.push_back(i);
        }
    }
    // Probe a ring in eight directions. Raised ground around a low, flat
    // centre is evidence of enclosure. A river by itself is not a basin.
    for(const int i:land){
        const int x=i%X,y=i/X;
        auto& c=cells[i];
        int low=c.height,high=c.height;
        for(int k=0;k<8;k++){
            int peak=0,raised=0;
            for(const int r:{1,3,6,9}){
                const double span=k<4?r:.7071*r;
                const int v=y+int(std::round(dy[k]*span));
                if(v<0 || v>=Y)break;
                const int u=x+int(std::round(dx[k]*span/std::max(.06,east[(y+v)/2])));
                const int h=cells[grid(u,v)].height;
                if(!h){
                    if(r<=3)c.edge++;
                    break;
                }
                peak=std::max(h,peak);
                raised+=r>=3 && h>=c.height+280;
                if(r<=6){low=std::min(low,h);high=std::max(high,h);}
            }
            c.rim+=raised>=2;
            c.flanks+=peak>c.height+360;
        }
        c.relief=high-low;
        const bool river=water[i]>=55 && c.height<2300;
        const float bowl=c.rim>=6 && c.height<1100?.37f:0.f;
        const float spine=c.height>=1400?.75f*std::min(1.f,(c.height-low)/1600.f):0.f;
        c.merit=bowl+spine+(river?.44f+.23f*std::min(1.f,water[i]/320.f):0.f)
            +.28f*c.count/(S*S)-.041f*c.edge+.24f*(hash(i^m.rules.seed)%1000)/1000.f;
    }
    std::sort(land.begin(),land.end(),[&](int a,int b){
        return cells[a].merit==cells[b].merit?a<b:cells[a].merit>cells[b].merit;
    });
    membership.assign(N,-1);
    std::vector<Summary> sums;
    using Step=std::pair<float,int>;
    std::priority_queue<Step,std::vector<Step>,std::greater<>> q;
    std::vector<float> costs(N,1.e9f);
    auto start=[&](int i,bool island){
        membership[i]=int(sums.size());costs[i]=0;q.emplace(0.f,i);
        auto& r=sums.emplace_back();r.source=i;r.island=island;
    };
    for(const int i:land){
        const auto& c=cells[i];
        if(c.count<10 || c.edge>5)continue;
        const double limit=std::cos(rad*(c.merit>.89f?8.8:c.merit>.58f?10.4:12.4));
        if(std::none_of(sums.begin(),sums.end(),[&](const Summary& r){
            return dot(c.p,cells[r.source].p)>limit;
        }))start(i,false);
    }
    // Watersheds, steep slopes and differences of elevation constrain the
    // expansion. Flat river channels are particularly easy to follow.
    auto grow=[&]{
        while(!q.empty()){
            const auto [d,i]=q.top();q.pop();
            if(costs[i]!=d)continue;
            const int x=i%X,y=i/X;
            const auto& a=cells[i];
            for(int k=0;k<8;k++){
                const int v=y+dy[k];
                if(v<0 || v>=Y)continue;
                const int b=grid(x+dx[k],v);
                if(!cells[b].count || costs[b]<=d)continue;
                if(k>=4 && !cells[grid(x,v)].count && !cells[grid(x+dx[k],y)].count)continue;
                const float width=float(east[y]);
                const float distance=k>=4?std::sqrt(width*width+1.f):dy[k]?1.f:width;
                const bool channel=outlet[i]==outlet[b] && water[i]>10 && water[b]>10;
                const float divide=outlet[i]!=outlet[b] && (water[i]>10 || water[b]>10)?.66f:0.f;
                const float slope=std::min(6.f,std::abs(a.height-cells[b].height)*.0035f);
                const auto cost=d+distance*((channel?.62f:1.f)+divide+slope);
                if(cost>=costs[b])continue;
                costs[b]=cost;membership[b]=membership[i];q.emplace(cost,b);
            }
        }
    };
    grow();
    // Detached islands have no terrestrial link to the mainland. Cluster
    // only neighbouring islands with one another, including polar specks.
    const int mainland=int(sums.size());
    for(int i:land)if(membership[i]<0){
        int group=-1;
        double best=std::cos(8.2*rad);
        for(int k=mainland;k<int(sums.size());k++){
            const double dist=dot(cells[i].p,cells[sums[k].source].p);
            if(dist>best){group=k;best=dist;}
        }
        if(group<0)start(i,true);
        else{membership[i]=group;costs[i]=0;q.emplace(0.f,i);}
        grow();
    }
    regions.resize(sums.size());
    for(int i:land){
        const int id=membership[i];
        auto& r=regions[id];auto& s=sums[id];
        const auto& c=cells[i];
        const double w=step*step*east[i/X]/(S*S),area=w*c.count;
        s.sum=s.sum+c.p*area;s.area+=area;s.elevation+=c.height*area;
        s.woods+=w*c.woods;s.cold+=w*c.snow;s.dry+=w*c.dry;
        s.shore+=area*(c.edge>0);s.mountains+=area*(c.height>=1450);s.upland+=area*(c.height>=750);
        s.streams+=area*(water[i]>=55 && c.height<2300);
        s.rough+=area*(c.relief>1050 && c.height>450);
        for(int y=0;y<S;y++)for(int x=0;x<S;x++){
            const int h=m.metres[texel(i%X*S+x,i/X*S+y)];
            if(h){r.floor=std::min(r.floor,h);r.peak=std::max(r.peak,h);}
        }
    }
    std::vector<bool> used(size_t(Terrain::Count)*Realms::nameCount);
    for(int k=0;k<int(sums.size());k++){
        auto& s=sums[k];auto& r=regions[k];const auto& c=cells[s.source];
        r.extent=s.area;s.sum=unit(s.sum);
        const auto proportion=[&](double v){return v/s.area;};
        const auto h=proportion(s.elevation);
        if(s.island || (s.area<34 && proportion(s.shore)>.51))r.kind=Terrain::Islands;
        else if(h>780 && proportion(s.upland)>.48 && proportion(s.mountains)<.10)r.kind=Terrain::Plateau;
        else if(proportion(s.mountains)>.24 || (c.height>=1700 && proportion(s.mountains)>.145))r.kind=Terrain::Mountains;
        else if(proportion(s.cold)>.64)r.kind=Terrain::Tundra;
        else if(proportion(s.dry)>.41)r.kind=Terrain::Desert;
        else if(c.rim>=6 && c.height<1100 && h>=c.height+160)r.kind=Terrain::Basin;
        else if(proportion(s.streams)>.011 && (proportion(s.rough)>.33 || c.flanks>=4))r.kind=Terrain::Valley;
        else if(proportion(s.shore)>.45)r.kind=Terrain::Shore;
        else if(proportion(s.rough)>.33 || h>715 || proportion(s.mountains)>.09)r.kind=Terrain::Hills;
        else if(proportion(s.woods)>.61)r.kind=Terrain::Forest;
        else r.kind=Terrain::Plain;
        // Avoid repeating the same terminal character on adjoining ranges.
        for(int attempt=0;attempt<6;attempt++){
            r.name=toponym(r.kind,c.pixel,m.rules.seed+attempt*107u,used);
            if(attempt==5 || std::none_of(regions.begin(),regions.begin()+k,[&](const Region& prev){
                const int old=int(&prev-regions.data());
                return prev.kind==r.kind && prev.name%Realms::lastNames==r.name%Realms::lastNames &&
                    dot(c.p,cells[sums[old].source].p)>std::cos(30.*rad);
            }))break;
            used[size_t(r.kind)*Realms::nameCount+r.name]=false;
        }
    }
    // Prefer a central, representative dry point (the bottom of a basin,
    // the spine of a range), even for concave or discontinuous regions.
    for(const int i:land){
        const auto& c=cells[i];
        auto& s=sums[membership[i]];auto& r=regions[membership[i]];
        double weight=dot(s.sum,c.p)-.0004*c.edge+.0005*c.count/(S*S);
        if(r.kind==Terrain::Mountains)weight+=.004*c.height/r.peak;
        if(r.kind==Terrain::Basin)weight+=.001*c.rim-.000004*c.height;
        if(r.kind==Terrain::Valley && water[i]>=55)weight+=.004;
        if(weight>s.placement){s.placement=weight;r.anchor=c.p;}
    }
    priority.resize(regions.size());
    std::iota(priority.begin(),priority.end(),0);
    std::stable_sort(priority.begin(),priority.end(),[&](int a,int b){
        return regions[a].extent>regions[b].extent;
    });
    // Join half-cell crossings. Both sides of a land boundary share the
    // same endpoints at the date line. The shoreline is drawn separately.
    for(int y=0;y<Y-1;y++)for(int x=0;x<X;x++){
        const int id[]{membership[grid(x,y)],membership[grid(x+1,y)],
                       membership[grid(x+1,y+1)],membership[grid(x,y+1)]};
        if(id[0]==id[1] && id[0]==id[2] && id[0]==id[3])continue;
        for(int k=0;k<4;k++){
            const int z=id[k];
            if(z<0 || std::find(id,id+k,z)!=id+k)continue;
            std::array<Direction,4> points{};
            int count=0;
            for(int j=0;j<4;j++){
                const int a=id[j],b=id[(j+1)%4];
                if(a<0 || b<0 || (a==z)==(b==z))continue;
                points[count++]=WorldMap::sample((x+1)*S+dy[j]*S/2,(y+1)*S-dx[j]*S/2);
            }
            if(count==1)points[count++]=WorldMap::sample((x+1)*S,(y+1)*S);
            for(int n=0;n+1<count;n+=2)regions[z].outline.push_back({points[n],points[n+1]});
        }
    }
    // Round the square sampling grid without moving a ridge junction or
    // the end of a boundary. Each side uses identical spherical midpoints.
    struct Neighbours { Direction sum{};int count{}; };
    std::vector<Neighbours> links((X*2)*(Y*2+1));
    const auto key=[](Direction p){
        const int i=WorldMap::address(p);
        return (i/W/(S/2))*2*X+(i%W)/(S/2);
    };
    for(auto& region:regions){
        for(const auto& e:region.outline)for(int k=0;k<2;k++){
            auto& n=links[key(e[k])];n.sum=n.sum+e[1-k];n.count++;
        }
        std::vector<std::array<Direction,2>> path;
        path.reserve(region.outline.size()*2);
        for(const auto& e:region.outline){
            const auto vertex=[&](Direction p){
                const auto& n=links[key(p)];
                return n.count==2?unit(p*6.+n.sum):p;
            };
            const auto mid=unit(e[0]+e[1]);
            path.push_back({vertex(e[0]),mid});path.push_back({mid,vertex(e[1])});
        }
        for(const auto& e:region.outline)for(auto p:e)links[key(p)]={};
        region.outline=std::move(path);
    }
}

std::optional<FreeSite> inspect(const WorldMap& m,Direction point,int resources){
    const auto local=m.ground(point);
    if(!local.elevation)return {};
    const int p=local.pixel;
    FreeSite site;
    site.point=point;site.region=m.landforms.at(p);site.metres=int(std::lround(local.elevation));
    const auto& atlas=m.realms(resources);
    const auto market=atlas.marketAt(m,WorldMap::address(point)==p?point:WorldMap::sample(p%W,p/W));
    site.partner=market.town<0?-1:atlas.affiliation[market.town];
    // A distant market reachable on foot does not put the site in its
    // cultural hinterland. In particular a frontier is not a state border.
    if(site.partner>=0 && market.effort<=Realms::hinterland){
        const auto& seat=atlas.countries[site.partner];
        site.civilization=seat.civilization;
        site.province=seat.province;
    }
    const auto b=local.cover;
    site.ground=b==Cover::Shore?Ground::Beach:b==Cover::Dry?Ground::Steppe:
        b==Cover::Cold?Ground::Frost:b==Cover::Wood?Ground::Wood:
        b==Cover::Ice?Ground::Snow:b==Cover::Rock?Ground::Crag:Ground::Meadow;
    // A small spherical disk, independent of projection, latitude and zoom.
    const meridian::planet::Frame frame(point);
    int good=0,wood=0,clearing=0,land=0,samples=0;
    for(int y=-10;y<=10;y++)for(int x=-10;x<=10;x++){
        if(x*x+y*y>100)continue;
        samples++;
        const auto q=unit(point+(frame.right()*x+frame.up()*y)*(Resources::fieldRadius*.1*rad));
        const int k=WorldMap::address(q);
        if(!m.metres[k])continue;
        ++land;
        // Only grassland can be tilled directly. Wooded lowland offers
        // future farmland after clearing, not a second use of today's land.
        const bool forest=m.cover[k]==Cover::Wood;
        wood+=forest;
        if(m.lowland(k)){good+=!forest;clearing+=forest;}
    }
    site.arable=int(std::round(good*100./std::max(1,land)));
    for(const auto& ore:m.ores)
        if(WorldMap::rich(ore,resources) && dot(point,ore.point)>std::cos(Resources::oreRadius*rad)){
            site.ore++;site.resources.mines[int(ore.mineral)]++;
        }
    double burden=(.65-(good+.45*clearing)/samples)*25.+std::min(24.,site.metres*.006);
    burden+=b==Cover::Ice?21.:b==Cover::Rock || b==Cover::Cold?12.:b==Cover::Dry?8.:0.;
    burden+=std::max(-4.,2.-2.*site.ore);
    if(site.partner<0){
        site.access=Access::Isolated;burden+=32.;
    }else{
        const auto& a=atlas.countries[site.partner];
        burden+=std::max(-5.,6.-1.1*(a.roads+a.sails))+(a.civilization<0?8.:0.);
        if(market.effort<3.3f){
            site.access=Access::Market;
            burden+=8.+std::min(12.,atlas.towns[market.town].population/4500.);
        }else if(market.effort<5.8f)site.access=Access::Frontier;
        else{
            site.access=Access::Remote;
            burden+=market.effort*1.42;
        }
    }
    burden+=assessLand(m,site,p,resources,wood,land,samples);
    site.burden=std::clamp(int(std::round(burden)),-19,73);
    return site;
}

std::array<meridian::pixels::Palette,WorldMap::banks> WorldMap::elevationPalette(){
    // Hypsometric tints in the same mineral palette as the illustrated map.
    // Each stop also has a full range of shadow and light for the relief.
    constexpr uint32_t tones[][3]{
        {0x091f39,0x14516f,0x70c8bc},
        {0x123f42,0x388565,0x86b879},
        {0x2a513d,0x7ca058,0xcdda84},
        {0x655638,0xc2ae66,0xf1db93},
        {0x65392e,0xbc7a46,0xf6c577},
        {0x4b2a2b,0x894b37,0xe2925b},
        {0x312638,0x725054,0xc99173},
        {0x344060,0x9eaeb3,0xfff6d5}
    };
    auto out=palette();
    for(int bank=0;bank<banks;bank++)for(int i=0;i<16;i++){
        const int t=i<8?0:1;
        uint32_t color=0;
        for(int shift:{0,8,16}){
            const auto first=(tones[bank][t]>>shift)&255u,last=(tones[bank][t+1]>>shift)&255u;
            color|=uint32_t(mix(first,last,(i-t*8)/double(8-t)))<<shift;
        }
        out[bank][i]=meridian::pixels::rgba(color);
    }
    return out;
}

std::vector<uint8_t> WorldMap::hypsometry()const{
    std::vector<uint8_t> out(size);
    for(int y=0;y<H;y++){
        const int east=std::clamp(int(std::round(1./std::sin(std::numbers::pi*(y+.5)/H))),1,6);
        for(int x=0;x<W;x++){
            const int i=y*W+x,h=metres[i];
            if(!h){out[i]=colors[i]<16?colors[i]:6;continue;}
            const int band=h<200?1:h<400?2:h<750?3:h<1250?4:h<2000?5:h<3000?6:7;
            const auto diff=[&](int u,int v){
                const int a=metres[texel(x-u,y-v)],b=metres[texel(x+u,y+v)];
                return (b?b:h)-(a?a:h);
            };
            const double slope=.50*diff(east,0)+.40*diff(0,1)+.16*diff(3*east,3);
            const auto tint=8.+6.*slope/(110.+std::abs(slope))+(colors[i]%16-7)*.14;
            out[i]=uint8_t(band*16+std::clamp(int(tint),0,15));
        }
    }
    return out;
}
}
