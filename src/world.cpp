#include "world.hpp"
#include <meridian/executor.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <queue>
#include <thread>
#include <utility>

namespace mandate {
namespace {
using meridian::planet::Vec;
using Cover=WorldMap::Cover;
using std::numbers::pi;
constexpr int W=WorldMap::width,H=WorldMap::height,N=W*H;
constexpr int spacing=4,columns=W/spacing,rows=H/spacing;
constexpr float sat(float v){return std::clamp(v,0.f,1.f);}
constexpr float lerp(float a,float b,float k){return a+(b-a)*k;}
constexpr float cubic(float k){return k*k*(3-2*k);}
constexpr int offset(int x,int y){return std::clamp(y,0,H-1)*W+(x&(W-1));}
constexpr int band(int start,float value){return start+std::clamp(int(value),0,15);}
uint32_t scatter(uint32_t x){
    x ^= x >> 16;x *= 0x7feb352du;x ^= x >> 15;x *= 0x846ca68bu;return x^(x>>16);
}
float unitNoise(uint32_t index){return float(scatter(index)>>8)*(1.f/16777216.f);}
Vec direction(double x,double y){
    const double lat=(.5-y/H)*pi,lon=(x/W-.5)*2*pi;
    return {std::sin(lon)*std::cos(lat),std::sin(lat),std::cos(lon)*std::cos(lat)};
}

// Sample a 3-D field on the sphere. The date line never becomes a seam in
// the continents, the weather or the mountain chains.
struct Noise {
    std::vector<float> values;
    explicit Noise(uint32_t seed):values(65536){
        for(unsigned i=0;i<values.size();++i)values[i]=2*unitNoise(seed+i)-1;
    }
    float at(float x,float y,float z)const{
        const int a=int(std::floor(x)),b=int(std::floor(y)),c=int(std::floor(z));
        const float u=cubic(x-a),v=cubic(y-b),w=cubic(z-c);
        const int k=a+173*b+877*c;
        auto line=[&](int i){return lerp(values[i&65535],values[(i+1)&65535],u);};
        return lerp(lerp(line(k),line(k+173),v),lerp(line(k+877),line(k+1050),v),w);
    }
    float sample(Vec p,double f,float offset=0)const{
        return at(float(p.x*f)+offset,float(p.y*f)+offset*2,float(p.z*f)-offset);
    }
};

// On the illustrated seed only, the north cape, two peninsulas and the
// southern island rise beneath their embroidery. Small-scale terrain,
// slopes and drainage use the same generator as every other seed.
float woven(Vec p,float raw,float warp,const Noise& n){
    static const auto frame=Orbit{}.frame(15.);
    const float facing=float(dot(p,frame.center()));
    if(facing<=0.f)return raw;
    const float x=float(dot(p,frame.right()))+.093f*warp+.044f*n.sample(p,15,23)+.014f*n.sample(p,64,6);
    const float y=float(-dot(p,frame.up()))+.069f*raw+.059f*n.sample(p,13,27)+.019f*n.sample(p,55,18);
    auto oval=[&](float cx,float cy,float rx,float ry,float slope){
        float a=(x-cx)/rx,b=(y-cy+(x-cx)*slope)/ry;
        return (1-a*a-b*b)*std::min(rx,ry);
    };
    float coast=std::max({oval(-.30f,-.49f,.71f,.31f,.13f),oval(.26f,-.64f,.54f,.235f,.05f),
          oval(-.54f,-.06f,.30f,.27f,.10f),oval(-.70f,.05f,.11f,.25f,-.6f),
          oval(-.34f,.23f,.13f,.39f,1.44f),oval(.12f,-.27f,.14f,.31f,1.2f),
          oval(.28f,.62f,.44f,.215f,.2f),oval(.11f,.74f,.31f,.13f,.33f),
          oval(.47f,-.22f,.043f,.10f,1.f),oval(.68f,.30f,.135f,.05f,-.7f),
          oval(.80f,-.50f,.085f,.25f,.93f),oval(.32f,.15f,.065f,.023f,.55f)});
    coast=std::min(coast,-oval(-.097f,-.013f,.137f,.145f,-.3f));
    coast=std::min(coast,-oval(.42f,.46f,.063f,.107f,.32f));
    coast=std::min(coast,-oval(-.88f,-.073f,.094f,.146f,.48f));
    return lerp(raw,std::clamp(3.65f*coast,-.67f,.88f)+.11f+.15f*warp+.16f*raw,
                cubic(sat(facing*2.6f)));
}

struct Field{
    float height,fold,wet,detail;
    Field blend(Field b,float k) const{
        return {lerp(height,b.height,k),lerp(fold,b.fold,k),lerp(wet,b.wet,k),lerp(detail,b.detail,k)};
    }
};
// Only write disjoint rows. Every phase finishes before a neighbour is
// sampled. Area-weighted sums and ordered river walks keep their old order.
template<class F>
void parallelRows(meridian::Executor& workers,int height,const F& row){
    workers.run(height,4,[&](uint32_t,meridian::Range range){
        for(int y=int(range.begin);y<int(range.end);y++)row(y);
    });
}
std::vector<Field> buildField(const WorldRules& rules,const Noise& n,meridian::Executor& workers){
    std::vector<Field> field(columns*(rows+1));
    const auto node=[&](int x,int y){
        const Vec p=direction(x*spacing,y*spacing);
        const Vec warp{n.sample(p,4.,6),n.sample(p,4.,29),n.sample(p,4.,11)};
        const Vec q=p+warp*.115;
        const float low=n.sample(q,2.18,7),mid=n.sample(q,5.7,19),high=n.sample(q,14,53);
        const float b=n.sample(q,33,43),detail=n.sample(p,84,57);
        float v=.82f*low+.45f*mid+.216f*high;
        if(rules.form==1)v=.31f*low+.4f*mid+.53f*high+.29f*b;
        if(rules.form==2)v=.52f*low+.69f*mid+.35f*high-.38f*std::abs(n.sample(q,12,45));
        if(rules.seed==WorldRules::initialSeed && rules.form==0)v=woven(p,v,mid,n);
        v+=.111f*b+.077f*detail+.046f*n.sample(p,174,32);
        // Ridged noise concentrates uplift into long belts between plates.
        const float plate=n.sample(q,3.63,12)+.24f*n.sample(p,11.,28)+.081f*b;
        const float ridge=sat(1.f-std::abs(plate)*4.75f);
        const float rock=std::abs(n.sample(q,22.,8)+detail*.29f);
        const float fold=ridge*ridge*(.55f+.45f*sat(1.f-rock*1.9f))*(.90f+.23f*high);
        const float wet=n.sample(q,4.45,36)+.37f*n.sample(q,12.8,8)+.16f*b;
        field[y*columns+x]={v,fold,wet,detail+.5f*b};
    };
    parallelRows(workers,rows+1,[&](int y){
        for(int x=0;x<columns;x++)node(x,y);
    });
    return field;
}

// Distribute water by spherical area, not a percentage of rectangular texels.
struct Relief {
    std::vector<float> land;
    explicit Relief(WorldMap& world,const std::vector<Field>& field):land(N){
        constexpr int bins=16384;
        std::array<double,bins> histogram{};
        double area=0;
        for(int y=0,i=0;y<H;y++){
            const auto weight=std::sin(pi*(y+.5)/H);
            area+=weight*W;
            const int start=y/spacing*columns;
            const float t=(y%spacing)*(1.f/spacing);
            for(int x=0;x<W;x+=spacing){
                const int a=start+x/spacing,b=start+(x/spacing+1)%columns;
                const float h=lerp(field[a].height,field[a+columns].height,t);
                const float e=lerp(field[b].height,field[b+columns].height,t);
                for(int j=0;j<spacing;j++,i++){
                    float v=lerp(h,e,j*(1.f/spacing))+(unitNoise(i+world.rules.seed)-.5f)*.039f;
                    land[i]=v;
                    histogram[std::clamp(int((v+2)*4096),0,bins-1)]+=weight;
                }
            }
        }
        int level=0;
        double sum=0;
        while(level<bins && sum<area*world.rules.ocean/100.)sum+=histogram[level++];
        world.oceanFraction=sum/area;
        const float cut=level/4096.f-2;
        for(auto& h:land)h-=cut;
    }
};

struct Weather {
    float warmth,dryness;
    Weather(const WorldRules& r,int y){
        const float latitude=float(std::abs((y+.5)/H-.5)*2);
        warmth=1.08f-latitude+.18f*(r.climate-1)-.0029f*(r.tilt-15)*latitude;
        dryness=.35f*std::max(0.f,1-6*std::abs(latitude-.28f))+.115f*(r.climate-1);
    }
    float rain(float wet,float grain)const{return .646f+wet*.47f+.13f*grain-dryness;}
    float heat(float metres,float grain)const{return warmth+grain*.058f-metres*.000084f;}
};

void terrain(WorldMap& world,const std::vector<Field>& field,const Relief& terrain,meridian::Executor& workers){
    const auto& r=world.rules;
    const auto& land=terrain.land;
    auto* ink=world.colors.data();
    const float relief=.38f+r.geology*.68f;
    parallelRows(workers,H,[&](int y){
        int i=y*W;
        const Weather weather(r,y);
        const float t=(y%spacing)*(1.f/spacing);
        for(int x=0;x<W;x+=spacing){
            const int a=y/spacing*columns+x/spacing,b=y/spacing*columns+(x/spacing+1)%columns;
            const auto west=field[a].blend(field[a+columns],t);
            const auto east=field[b].blend(field[b+columns],t);
            for(int j=0;j<spacing;j++,i++){
                const auto f=west.blend(east,j*(1.f/spacing));
                const float rough=unitNoise(i+0x72651u)-.5f;
                const float h=land[i],grain=f.detail+.38f*rough;
                const int l=offset(x+j-1,y),u=offset(x+j,y-1),v=offset(x+j+1,y),d=offset(x+j,y+1);
                const float lo=std::min(std::min(land[l],land[u]),std::min(land[v],land[d]));
                const float hi=std::max(std::max(land[l],land[u]),std::max(land[v],land[d]));
                if(h<=0){
                    float depth=std::min(1.f,-h*2.8f);
                    world.depth[i]=uint8_t(std::lround(depth*255.f));
                    int c=band(0,10.1f-6.3f*depth+grain*1.65f+rough*.38f);
                    if(h>-.11f)c=band(0,11.8f+34*h+grain);
                    if(hi>0)c=land[d]>0?15:13;
                    const bool frozen=weather.heat(0,grain)<.113f;
                    world.cover[i]=frozen?Cover::Ice:depth>.87f?Cover::Ocean:Cover::Shelf;
                    if(frozen)c=band(96,7.f+4*grain+3*rough);
                    ink[i]=uint8_t(c);continue;
                }
                const float inland=sat(h*9.f);
                const float uplift=f.fold*relief*inland;
                const float mountain=std::max(.0f,uplift*(1+.27f*grain)+.063f*grain);
                const float metres=95.f+690.f*h+3400.f*mountain+240.f*grain*inland;
                world.metres[i]=uint16_t(std::clamp(metres,12.f,9300.f));
                const float wet=weather.rain(f.wet,grain);
                const float temp=weather.heat(metres,grain);
                world.climate[i]={uint8_t(std::lround(sat((temp+.4f)/1.8f)*255)),
                                  uint8_t(std::lround(sat(wet/1.4f)*255))};
                auto habitat=wet>.58f?Cover::Wood:wet<.22f?Cover::Dry:Cover::Grass;
                if(temp<.30f)habitat=Cover::Cold;
                if(mountain>.34f)habitat=Cover::Rock;
                if(temp<.19f || mountain>1.14f)habitat=Cover::Ice;
                if(lo<=0 && temp>.19f)habitat=Cover::Shore;
                else if(h<.038f && temp>.20f)habitat=Cover::Grass;
                world.cover[i]=habitat;
                const float slope=std::clamp((land[v]+land[d]-land[l]-land[u])*7.2f,-1.f,1.f);
                const float lum=7.7f+3.8f*grain+slope*2.7f+rough*1.7f;
                int c;
                switch(habitat){
                case Cover::Wood:c=band(16,lum+1.f-(wet-.58f)*10.f);break;
                case Cover::Dry:c=band(48,lum+1.f-6.f*wet);break;
                case Cover::Cold:c=band(64,lum-1.f);break;
                case Cover::Rock:c=band(80,lum-1.f+3.2f*slope);break;
                case Cover::Ice:c=band(96,lum+2.f+2.f*slope);break;
                case Cover::Shore:c=land[u]>0?115:119;break;
                default:c=band(32,h<.038f?11.f+grain*3:wet<.33f?lum+4.f-.5f*wet:lum+3.f-5.f*wet);
                }
                ink[i]=uint8_t(c);
            }
        }
    });
}

// Priority flood on a coarser grid. Fill local depressions from the sea,
// then collect runoff in reverse visiting order so tributaries join rivers.
void drainage(WorldMap& world,const std::vector<Field>& field){
    constexpr int cells=columns*rows;
    using Step=std::pair<int,int>;
    std::priority_queue<Step,std::vector<Step>,std::greater<>> frontier;
    std::vector<int> downstream(cells,-2),order;
    std::vector<float> water(cells),rain(cells),heat(cells);
    std::array<float,rows> area{};
    for(int y=0;y<rows;y++)area[y]=float(std::sin(pi*(y*spacing+.5)/H));
    order.reserve(cells);
    auto pixel=[](int i){return (i/columns)*spacing*W+(i%columns)*spacing;};
    for(int i=0;i<cells;i++){
        if(!world.metres[pixel(i)]){
            downstream[i]=-1;
            // Inland water is allowed to drain here, too.
            frontier.push({0,i});
        }else{
            const int p=pixel(i);
            const Weather weather(world.rules,i/columns*spacing);
            const float grain=field[i].detail+.38f*(unitNoise(p+0x72651u)-.5f);
            rain[i]=weather.rain(field[i].wet,grain);
            heat[i]=weather.heat(world.metres[p],grain);
            // Equal angles enclose less land near the poles. Runoff uses
            // the same rainfall and temperature that determine the crops.
            const auto evaporation=.23f*std::max(0.f,heat[i]-.70f);
            water[i]=area[i/columns]*std::clamp(.13f+1.55f*rain[i]-evaporation,.06f,2.f);
        }
    }
    while(!frontier.empty()){
        const auto [h,i]=frontier.top();frontier.pop();
        order.push_back(i);
        const int x=i%columns,y=i/columns;
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            if(y+dy<0 || y+dy>=rows)continue;
            const int k=(y+dy)*columns+((x+dx)&(columns-1));
            if(downstream[k]!=-2)continue;
            downstream[k]=i;
            const int slope=2+int(unitNoise(k)*7)+(dx&&dy?2:0);
            frontier.push({std::max(h+slope,int(world.metres[pixel(k)])),k});
        }
    }
    std::vector<int> feeder(cells,-1);
    for(auto it=order.rbegin();it!=order.rend();++it){
        const int i=*it,o=downstream[i];
        if(o<0)continue;
        water[o]+=water[i];
        if(water[i]<39 || world.metres[pixel(i)]>2600)continue;
        const int x=(i%columns)*spacing,y=(i/columns)*spacing;
        if(feeder[o]<0 || water[feeder[o]]<water[i])feeder[o]=i;
        const int dx=((o%columns-i%columns+columns+1)%columns)-1,dy=o/columns-i/columns;
        const int bend=unitNoise(i)<.5f?-1:1;
        for(int k=0;k<=spacing;k++){
            const int m=k==2?bend:0,xx=x+dx*k+dy*m,yy=y+dy*k-dx*m;
            const int p=offset(xx,yy),left=offset(xx-1,yy),right=offset(xx+1,yy);
            if(!world.metres[p] || world.cover[p]==Cover::Ice)continue;
            world.colors[p]=water[i]>105?10:8;
            if(world.metres[right] && world.colors[right]>=16)world.colors[right]=41;
            if(world.metres[left] && world.colors[left]>=16)world.colors[left]=water[i]>210?12:24;
        }
    }
    // A very sparse set of possible centres, preferentially on lowland
    // river banks. These are geographical candidates, not a game population.
    const auto at=[](int k){return WorldMap::sample(k%columns*spacing,k/columns*spacing);};
    std::vector<int> habitatAt(cells,-1);
    std::vector<std::pair<int,int>> landings;
    std::vector<int> basin(cells);
    // Priority flood visited each outlet before its tributaries.
    for(int i:order)basin[i]=downstream[i]<0?i:basin[downstream[i]];
    world.landforms.delineate(world,water,basin);
    struct Candidate {int cell;float value;};
    std::vector<Candidate> candidates;
    for(int i=0;i<cells;i++){
        const int p=pixel(i),height=world.metres[p];
        if(!height || height>1080 || world.cover[p]==Cover::Ice)continue;
        const auto waterSupply=sat(water[i]/68.f);
        const auto season=sat(1.2f-1.70f*std::abs(heat[i]-.70f));
        const auto crops=season*sat(1.1f-std::abs(rain[i]-.72f)+.20f*waterSupply);
        const float value=.18f*waterSupply+.22f*crops+.11f*sat(field[i].wet+.57f)+
            .048f*sat(field[i].detail+.5f)-height*.000075f;
        if(value>.315f)candidates.push_back({i,value});
    }
    // Primary market hinterlands overlap on a plain but not across ridges
    // and straits. Resolve nearby competing sites by their physical fitness,
    // without imposing one town per rectangular block of the atlas.
    std::stable_sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.value>b.value;});
    for(const auto& candidate:candidates){
        const int best=candidate.cell;
        const float suitability=candidate.value;
        const auto site=at(best);
        const auto separation=std::cos((7.6-6.5*(suitability-.315))*rad);
        const auto adjacent=std::any_of(world.habitats.begin(),world.habitats.end(),[&](const auto& near){
            const auto angle=dot(site,near.point);
            if(angle<separation)return false;
            if(angle>std::cos(3.75*rad) || near.basin==basin[best])return true;
            const auto mid=world.metres[WorldMap::address(meridian::planet::unit(site+near.point))];
            return mid>0 && mid<1350;
        });
        if(adjacent)continue;
        float farmland=0,shelter=0,weights=0;
        for(int u=-5;u<=5;u++)for(int v=-5;v<=5;v++){
            const int r=u*u+v*v,yNear=best/columns+v;
            if(r>25 || yNear<0 || yNear>=rows)continue;
            const float w=1.f-r/36.f;
            weights+=w;
            const auto k=pixel(yNear*columns+((best%columns+u)&(columns-1)));
            const int h=world.metres[k];
            const bool woods=world.cover[k]==Cover::Wood;
            if(!h)continue;
            if(world.lowland(k))farmland+=w*(woods?.78f:1.f);
            shelter+=w*(h>1000?1.f:woods?.42f:h>550?.22f:.04f);
        }
        const int town=int(world.habitats.size());
        habitatAt[best]=town;
        world.habitats.push_back({site,suitability,heat[best],rain[best],water[best],farmland/weights,shelter/weights,basin[best]});
        if(water[best]>=55)landings.emplace_back(town,best);
    }

    // A tributary and the main stem meet at the same point. Keep the
    // original first and last vertices at settlements and estuaries.
    using meridian::planet::unit;
    const auto centre=[&](int i){
        const int a=feeder[i],b=downstream[i];
        if(habitatAt[i]>=0 || a<0 || b<0 || !world.metres[pixel(b)])return at(i);
        return unit(at(i)*.66+(at(a)+at(b))*.17);
    };
    constexpr int pieces=4;
    const auto curve=[&](int i){
        const int o=downstream[i];
        const Vec a=centre(i),b=centre(o);
        const Vec start=feeder[i]<0?b-a:(b-centre(feeder[i]))*.5;
        const Vec end=downstream[o]<0?b-a:(centre(downstream[o])-a)*.5;
        std::array<Vec,pieces+1> path{};
        path[0]=a;path[pieces]=b;
        for(int n=1;n<pieces;n++){
            const double t=double(n)/pieces,s=1.-t;
            path[n]=unit(a*(s*s*(1.+2*t))+b*(t*t*(1.+2*s))+start*(s*s*t)-end*(t*t*s));
        }
        return path;
    };
    auto shown=[&](int i){
        return i>=0 && downstream[i]>=0 && water[i]>=55 && world.metres[pixel(i)]<=2600 &&
            world.cover[pixel(i)]!=Cover::Ice;
    };
    for(int i=0;i<cells;i++)if(shown(i)){
        const auto path=curve(i);
        for(int k=1;k<=pieces;k++)world.streams.push_back({path[k-1],path[k],water[i]});
    }
    // Show the smaller headwaters as the lens closes in. Walk from
    // outlets to sources so a brook always joins a river or the sea.
    // These are not shipping routes and create no new trade links.
    std::vector<int> inlet(cells,-1),brooks;
    std::vector<bool> channel(cells);
    std::vector<Vec> bed(cells);
    for(int i:order){
        const auto o=downstream[i];
        if(o<0 || shown(i)){channel[i]=true;continue;}
        if(!channel[o] || water[i]<9 || world.metres[pixel(i)]>2850 || world.cover[pixel(i)]==Cover::Ice)continue;
        if(downstream[o]<0 && water[i]<16)continue;
        channel[i]=true;
        if(inlet[o]<0 || water[inlet[o]]<water[i])inlet[o]=i;
        brooks.push_back(i);
    }
    const auto joint=[&](int i){return downstream[i]<0 || shown(i)?centre(i):bed[i];};
    for(int i:brooks){
        const auto a=at(i),b=joint(downstream[i]);
        if(habitatAt[i]>=0){bed[i]=a;continue;}
        const auto p=inlet[i]<0?a:unit(a*.70+(at(inlet[i])+b)*.15);
        const auto right=unit(cross(p,b));
        // Choose a low point across the slope. A tiny offset keeps
        // neighbouring catchments from sharing a straight grid line.
        double floor=1.e9;
        bed[i]=a;
        for(int k=-1;k<=1;k++){
            const auto q=unit(p+right*((k+.74*unitNoise(i)-.37)*.00275));
            const auto h=world.ground(q).elevation;
            if(h>0 && h<floor){floor=h;bed[i]=q;}
        }
    }
    for(int i:brooks){
        const int o=downstream[i],after=downstream[o];
        const Vec a=bed[i],b=joint(o),mid=unit(a+b),across=unit(cross(a,b));
        const auto length=meridian::planet::length(b-a);
        const auto start=inlet[i]<0?b-a:(b-bed[inlet[i]])*.5;
        const auto end=after<0 || shown(o)?b-a:(joint(after)-a)*.5;
        const double step=length*(.037+.067*unitNoise(i+22));
        const auto left=world.ground(unit(mid-across*step)),right=world.ground(unit(mid+across*step));
        const double bend=left.elevation<right.elevation?-step:step;
        constexpr int slices=9;
        Vec prior=a;
        for(int k=1;k<=slices;k++){
            const double t=double(k)/slices,s=1.-t;
            const auto delta=bend*(16.*s*s*t*t)*(1.+.48*std::sin(2*pi*t));
            const auto point=k==slices?b:unit(a*(s*s*(1.+2*t))+b*(t*t*(1.+2*s))+
                start*(s*s*t)-end*(t*t*s)+across*delta);
            const auto rise=inlet[i]<0?float(.3+.7*t):1.f;
            world.tributaries.push_back({prior,point,water[i]*rise});
            prior=point;
        }
    }
    // The river stroke, merchant boats and their dashed itinerary all
    // consume exactly the same curve, even after changing lenses.
    for(auto [town,first]:landings){
        TradeWay course{Passage::River,town,-1,{at(first)},{}};
        int k=first;
        for(int n=1;n<32 && shown(k) && world.metres[pixel(k)]<1500;n++){
            if(!world.metres[pixel(downstream[k])])break;
            const auto path=curve(k);
            course.line.insert(course.line.end(),path.begin()+1,path.end());
            k=downstream[k];
            if(habitatAt[k]>=0){course.b=habitatAt[k];break;}
        }
        if(course.line.size()>=5*pieces+1){
            course.measure();
            // The same navigable channel can carry settlers and later
            // bind two towns. A downstream landing alone does neither.
            course.effort=.62*course.distance()/rad;
            if(course.distance()>.052)world.riverWays.push_back(std::move(course));
        }
    }
}

// Trace the colour break of the same ocean mask used by the generator.
// A small binomial filter removes single-pixel specks. Shared edge samples
// give adjoining contours identical endpoints, including at longitude 180.
void coastlines(WorldMap& map,meridian::Executor& workers){
    std::vector<uint8_t> coverage(N);
    parallelRows(workers,H,[&](int y){
        for(int x=0;x<W;x++){
            const auto occupied=[&](int a,int b){return int(map.metres[offset(a,b)]>0);};
            const auto row=[&](int b){return occupied(x-1,b)+2*occupied(x,b)+occupied(x+1,b);};
            coverage[y*W+x]=uint8_t(row(y-1)+row(y)*2+row(y+1));
        }
    });
    map.coast.reserve(52000);
    for(int y=0;y<H-1;y++)for(int x=0;x<W;x++){
        const int i=y*W+x,j=offset(x+1,y);
        const int a=coverage[i],b=coverage[j],c=coverage[i+W],d=coverage[j+W];
        if((a<8)==(b<8) && (a<8)==(c<8) && (a<8)==(d<8))continue;
        if(map.colors[i]/16==6 && map.colors[j+W]/16==6)continue;
        std::array<Vec,4> edges{};
        int count=0;
        auto across=[&](int u,int v,int dx,int dy,bool horizontal){
            if((u<8)==(v<8))return;
            const double t=(7.5-u)/(v-u);
            edges[count++]=direction(x+.5+dx+(horizontal?t:0.),y+.5+dy+(horizontal?0.:t));
        };
        across(a,b,0,0,true);across(b,d,1,0,false);
        across(c,d,0,1,true);across(a,c,0,0,false);
        if(count==4 && a>=8)std::swap(edges[0],edges[2]);
        // Complete selectable island and coastal outlines with the actual
        // shoreline, not a row of square survey cells over the ocean.
        int region=-1;
        for(int p:{i,j,i+W,j+W})if(map.metres[p]){region=map.landforms.at(p);break;}
        for(int k=0;k<count;k+=2){
            map.coast.push_back({edges[k],edges[k+1]});
            if(region>=0)map.landforms.regions[region].outline.push_back(map.coast.back());
        }
    }
}

void ridges(WorldMap& world){
    const auto& m=world.metres;
    auto& ink=world.colors;
    // Shape individual conifers and high crests with a lit face and a shadow.
    for(int y=10;y<H-6;y++)for(int x=0;x<W;x++){
        int i=y*W+x;
        if(!m[i])continue;
        const float a=unitNoise(i+world.rules.seed*3);
        if(ink[i]>=16 && ink[i]<26 && a>.92f && m[i-W] && ink[i-W]>=16){
            ink[i]=17;ink[i-W]=26;
            const int sh=offset(x+1,y);
            if(m[sh] && ink[sh]>=16)ink[sh]=18;
        }
        if(m[i]<1500 || a<.944f || m[i]<m[i-2*W] || m[i]<m[i+2*W])continue;
        const int h=std::clamp(int(m[i]/560),3,12);
        const bool snowy=m[i]>2700 || ink[i]/16==6;
        for(int j=0;j<h;j++){
            const int w=int((j+.36f)*.85f+unitNoise(i+j)*.79f);
            const int spine=int(std::round((unitNoise(i-j)-.5)*j*.42));
            for(int k=-w;k<=w;k++){
                const int p=offset(x+k,y-h+j);
                if(!m[p] || ink[p]<16)continue;
                int shade=k>spine?3:12;
                if(k==spine)shade=9;
                shade+=int(unitNoise(p)*3)-1;
                if(j>h*.72f)shade-=2;
                ink[p]=uint8_t(band(snowy && j<h*.39f?96:80,float(shade)));
            }
        }
    }
    const Noise mineralBelt(scatter(world.rules.seed+71809u));
    for(int y=12;y<H-10;y+=30)for(int x=0;x<W;x+=30){
        int p=0;
        for(int j=y;j<std::min(y+30,H);j+=3)for(int k=x;k<std::min(x+30,W);k+=3)
            if(int i=j*W+k;m[i]>m[p] || p==0)p=i;
        if(m[p]<850 || unitNoise(p)<.34f)continue;
        const auto pt=direction(p%W+.5,p/W+.5);
        const float grade=.85f*unitNoise(p+415)+.15f*sat(m[p]/3200.f);
        // Nearby peaks tend to share a vein. Coal favours the lower ridges,
        // while tin and copper are more frequent in the high, active belts.
        const float vein=.73f*mineralBelt.sample(pt,13.5f,31.f)+.27f*(2.f*unitNoise(p+351)-1.f)
                        +.22f*(sat((m[p]-850)/2400.f)-.40f)+.045f*(world.rules.geology-1);
        const auto ore=vein<-.24f?Mineral::Coal:vein<.07f?Mineral::Iron:vein<.34f?Mineral::Copper:Mineral::Tin;
        world.ores.push_back({pt,grade,ore});
        if(world.rules.geology>0 && m[p]>3350 && grade>.69f)
            world.volcanoes.push_back({pt,grade});
    }
}
} // namespace

std::array<meridian::pixels::Palette,WorldMap::banks> WorldMap::palette(){
    // Hand-tuned ramps keep distant pixels related to the gold and jade silk.
    constexpr uint32_t stops[banks][4]{
        {0x0a1c38,0x103967,0x187f98,0xa6e5d1}, // shelf
        {0x0a3033,0x185144,0x407856,0xa2b961}, // wooded river basins
        {0x244c42,0x528151,0x92ae58,0xead282}, // grassland
        {0x6c453d,0xaf7047,0xdba55a,0xf6dc90}, // steppe and desert
        {0x20384a,0x3b5b56,0x728373,0xb2b5a2}, // boreal
        {0x222941,0x4a4651,0x9c775d,0xffd797}, // rock
        {0x435272,0x8396b0,0xc7d8df,0xfff7da}, // snow
        {0x75442c,0xe2a465,0xffecaa,0xfff3da}  // cliffs
    };
    std::array<meridian::pixels::Palette,banks> colors{};
    for(int j=0;j<banks;j++)for(int i=0;i<16;i++){
        const int a=std::min(2,i/5);
        uint32_t c=0;
        for(int shift:{0,8,16}){
            const auto s=(stops[j][a]>>shift)&255u,e=(stops[j][a+1]>>shift)&255u;
            c|=uint32_t(lerp(float(s),float(e),(i-5*a)*.2f))<<shift;
        }
        colors[j][i]=meridian::pixels::rgba(c);
    }
    return colors;
}

unsigned WorldMap::generationLanes(){
    // Leave headroom for presentation and the streaming regional map.
    return std::clamp(std::thread::hardware_concurrency()/2,1u,6u);
}
WorldMap::WorldMap(WorldRules inputs,unsigned lanes):rules(inputs),colors(size),depth(size),cover(size),climate(size),metres(size){
    meridian::Executor workers(lanes);
    const Noise n(scatter(inputs.seed));
    const auto field=buildField(inputs,n,workers);
    const Relief geometry(*this,field);
    terrain(*this,field,geometry,workers);
    prepareRelief(workers);
    drainage(*this,field);
    indexWater();
    ridges(*this);
    coastlines(*this,workers);
    // The same physical samples acquire smaller-scale details on approach.
    // Traverse north to south so foreground trees naturally overlap rocks.
    for(int y=1;y<H-1;y+=3)for(int x=0;x<W;x+=3){
        const int index=y*W+x;
        const auto v=scatter(index+rules.seed);
        const int i=offset(x+int(v%3),y+int((v>>8)%3));
        const int heightM=metres[i];
        const int hue=colors[i]/16;
        const float k=unitNoise(i+72);
        Feature kind;
        float extent=0;
        if(!heightM && colors[i]>=5 && colors[i]<12 && k>.975f){
            kind=Feature::Wave;extent=12.f+18.f*unitNoise(i);
        }else if(heightM>1450 && k>.59f){
            kind=heightM>2740||hue==6?Feature::Summit:Feature::Crag;
            extent=std::min(51.f,13.f+.0065f*heightM+6*unitNoise(i));
        }else if(heightM && hue==1 && k>.52f){
            kind=Feature::Wood;extent=10.f+12.f*unitNoise(i);
        }else if(heightM && (hue==2 || hue==3) && k>.69f){
            kind=Feature::Heath;extent=13.f+18.f*unitNoise(i);
        }else continue;
        details.push_back({direction(i%W+.5,i/W+.5),kind,extent,v});
    }
    Realms::generate(*this,workers);
    survey=Survey::measure(*this);
}
WorldMap::Vec WorldMap::sample(int x,int y){return direction(x+.5,y+.5);}
int WorldMap::address(Vec p){
    return offset(int((.5+std::atan2(p.x,p.z)/(2*pi))*W),
                  int((.5-std::asin(std::clamp(p.y,-1.,1.))/pi)*H));
}
WorldMap::Vec WorldMap::nearestValley(Vec p)const{
    double score=-2.;
    Vec target=p;
    for(const auto& site:realms().towns){
        double s=dot(p,site.point)+.11*site.strength;
        if(s>score){score=s;target=site.point;}
    }
    return target;
}

std::vector<uint8_t> cloudBelt(int width,int height){
    const Noise noise(126305);
    std::vector<uint8_t> clouds(width*height);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        Vec p=direction(double(x)*W/width,double(y)*H/height);
        const float curl=noise.sample(p,7.2);
        Vec q{p.x+.1*curl,p.y*2.9+.24*curl+noise.sample(p,16)*.078,p.z};
        const float v=.74f*noise.sample(q,6.8)+.41f*noise.sample(q,17.3,42)+
                       .32f*noise.sample(q,39,19)+.21f*noise.sample(q,81,56);
        const float density=sat((v-.295f)*1.63f)*sat(float(1-std::abs(p.y))*9.f);
        clouds[y*width+x]=uint8_t(std::round(15*density));
    }
    return clouds;
}
}

