#include "presentation.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>

namespace mandate {
namespace {
using namespace meridian::d3d11;
using namespace meridian::planet;
using namespace meridian::pixels;
using std::cos;
using std::sin;
constexpr double tau=2.*std::numbers::pi;

// Bake the limited palette once. The SDK keeps the resulting mipmapped
// image on the device for the entire orbit, including both camera flights.
constexpr unsigned strips=8,rowsPerStrip=WorldMap::height/strips;
constexpr unsigned stripSize=WorldMap::width*rowsPerStrip;
std::vector<uint8_t> pack(std::span<const uint8_t> pixels){
    constexpr unsigned banks=WorldMap::banks;
    std::vector<uint8_t> atlas(WorldMap::size*banks,clear);
    for(unsigned i=0;i<strips;i++){
        auto* dst=atlas.data()+i*banks*stripSize;
        for(unsigned j=0;j<stripSize;j++){
            const auto c=pixels[i*stripSize+j];
            dst[(c/16)*stripSize+j]=c%16;
        }
    }
    return atlas;
}
SpriteLayer indexed(Renderer& renderer,unsigned w,unsigned h,std::span<const Palette> ramps,
                    std::span<const uint8_t> atlas){
    const auto banks=unsigned(ramps.size());
    renderer.palettes(ramps);
    renderer.atlas(w,h*banks,atlas);
    std::vector<Instance> layers;
    for(unsigned i=0;i<banks;i++)layers.push_back({0,0,float(w),float(h),{0,h*i,w,h},i,1});
    return renderer.bake({w,h},layers);
}

// Surface illumination varies on two axes, cosine of sunlight and air mass.
// The premultiplied ramp also provides a thin blue night-side silhouette.
SpriteLayer twilight(Renderer& gpu){
    std::array<Palette,16> palettes{};
    std::array<uint8_t,256> pixels{};
    for(int j=0;j<16;j++)for(int i=0;i<16;i++){
        const double light=i/15.,rim=j/15.;
        const double dark=.88*(1-smooth(.01,.90,light));
        const double day=.15*smooth(.67,1.,light);
        const double mist=rim*(.68+.32*light);
        const double alpha=mist+(1-mist)*(dark+day);
        const auto color=[&](double a,double b,double c,double d){
            const double glow=mix(c,d,smooth(.33,1.,light));
            return unsigned(std::clamp((mist*glow+(1-mist)*(a*dark+b*day))/std::max(.001,alpha),0.,255.));
        };
        auto r=color(7,255,40,238),g=color(13,204,145,252),b=color(35,109,240,226);
        palettes[j][i]=rgba((r<<16)|(g<<8)|b,uint8_t(alpha*255));
        pixels[j*16+i]=uint8_t(j*16+i);
    }
    // Rows 0..15 include index 255. Upload each as one line so the last
    // highlight cannot be confused with the transparent sentinel.
    for(auto& c:pixels)c&=15;
    gpu.palettes(palettes);gpu.atlas(16,16,pixels);
    std::array<Instance,16> rows{};
    for(unsigned i=0;i<16;i++)rows[i]={0,float(i),16,1,{0,i,16,1},i,1};
    return gpu.bake({16,16},rows);
}

SpriteLayer regolith(Renderer& gpu){
    constexpr int width=3072,height=256;
    std::vector<uint8_t> data(width*height);
    const Palette colors{
        rgba(0,0),rgba(0x807170,16),rgba(0x858294,27),rgba(0x908795,47),
        rgba(0x9b8b8e,63),rgba(0xb59e95,88),rgba(0xcdad92,106),rgba(0xffd89b,118),
        rgba(0xefd29f,142),rgba(0xf8dfaf,155),rgba(0xd1b696,191),rgba(0xffebbc,179),
        rgba(0xc6b6ae,210),rgba(0xe5c298,226),rgba(0xffdeae,240),rgba(0xfff2cf,252)};
    uint32_t rng=4715;
    auto rnd=[&](){rng=1664525*rng+1013904223u;return double(rng)/4294967296.;};
    for(int y=0;y<height;y++){
        const double r=y/double(height-1);
        const double base=phase(r,.0,.27,.33,.37)*.36+phase(r,.37,.41,.65,.68)*.65+
               phase(r,.683,.704,.716,.727)*.82+phase(r,.74,.78,.835,.85)*.52+
               phase(r,.858,.87,.89,.97)*.28+phase(r,.98,.984,.987,1)*.25;
        const double band=base*(.53+.49*rnd()+.12*sin(y*.81)+.15*sin(y*.25));
        for(int x=0;x<width;x++){
            const double theta=tau*x/width;
            const double glow=.88-.17*cos(theta);
            const double bits=rnd();
            const double level=glow*band*(.64+.63*rnd())+
                    (bits>.895?(bits-.895)*6.7*std::sqrt(base):0);
            data[y*width+x]=uint8_t(std::clamp(int(15*level+.5),0,15));
        }
    }
    return indexed(gpu,width,height,{&colors,1},data);
}

struct Projection {
    Frame frame;
    double x,y,r;
    Projection(const Layout& l,const Journey& j):frame(j.frame()){
        const auto g=j.globe();
        x=l.dx+g.x*l.scale;y=l.dy+g.y*l.scale;r=g.scale*l.scale;
    }
    LayerVertex project(Vec p,double radius,double u,double v)const{
        return {float(x+r*radius*dot(p,frame.right())),float(y-r*radius*dot(p,frame.up())),
                float(u),float(v),float(dot(p,frame.center()))};
    }
};
void quad(std::vector<LayerVertex>& mesh,LayerVertex a,LayerVertex b,LayerVertex c,LayerVertex d){
    mesh.insert(mesh.end(),{a,b,c,c,b,d});
}
bool visible(const LayerVertex& a,const LayerVertex& b,const LayerVertex& c,const LayerVertex& d,const Layout& l){
    if(a.facing<0 && b.facing<0 && c.facing<0 && d.facing<0)return false;
    return !((a.x<0 && b.x<0 && c.x<0 && d.x<0) || (a.x>l.w && b.x>l.w && c.x>l.w && d.x>l.w) ||
             (a.y<0 && b.y<0 && c.y<0 && d.y<0) || (a.y>l.h && b.y>l.h && c.y>l.h && d.y>l.h));
}

struct AxialVertex {LayerVertex surface,light;};
constexpr int lonSteps=224,latSteps=112;
struct Grid {
    std::array<Vec,(lonSteps+1)*(latSteps+1)> normals{};
    Grid(){
        for(int y=0;y<=latSteps;y++)for(int x=0;x<=lonSteps;x++){
            const auto t=tau*(x/double(lonSteps)-.5),a=tau*(.25-y/(2.*latSteps));
            normals[y*(lonSteps+1)+x]={sin(t)*cos(a),sin(a),cos(t)*cos(a)};
        }
    }
};
const Grid grid;
}

Globe::Prepared Globe::prepare(WorldRules rules){
    auto world=std::make_shared<WorldMap>(rules);
    auto atlas=pack(world->colors);
    auto relief=pack(world->hypsometry());
    return {std::move(world),std::move(atlas),std::move(relief)};
}

Globe::Globe(Renderer& renderer){
    building_=std::async(std::launch::async,prepare,WorldRules{});
    mesh_.reserve(lonSteps*latSteps*4);
    shading_.reserve(lonSteps*latSteps*4);
    lighting_=twilight(renderer);
    debris_=regolith(renderer);
    const auto vapour=cloudBelt(1024,512);
    Palette light{},dark{};
    for(int i=0;i<16;i++){
        light[i]=rgba(0xfff9e7,uint8_t(i*14));
        dark[i]=rgba(0x0b1831,uint8_t(i*6));
    }
    weather_=indexed(renderer,1024,512,{&light,1},vapour);
    shadow_=indexed(renderer,1024,512,{&dark,1},vapour);
}

void Globe::upload(Renderer& gpu){
    constexpr unsigned w=WorldMap::width,h=WorldMap::height,banks=WorldMap::banks;
    const bool terrain=strip_>=strips;
    const unsigned band=strip_%strips;
    auto& destination=terrain?nextRelief_:nextGround_;
    const auto source=std::span<const uint8_t>(terrain?pending_.relief:pending_.atlas).subspan(
        band*stripSize*banks,stripSize*banks);
    gpu.palettes(terrain?WorldMap::elevationPalette():WorldMap::palette());
    gpu.atlas(w,rowsPerStrip*banks,source);
    std::array<Instance,banks> layers{};
    const auto top=band*rowsPerStrip;
    for(unsigned i=0;i<banks;i++)
        layers[i]={0,float(top),float(w),float(rowsPerStrip),{0,i*rowsPerStrip,w,rowsPerStrip},i,1};
    if(!band)destination=gpu.bake({w,h},layers);
    else gpu.redraw(destination,{0,top,w,rowsPerStrip},layers);
    if(++strip_==2*strips){
        ground_=std::move(nextGround_);
        relief_=std::move(nextRelief_);
        map_=std::move(pending_.map);
        pending_={};strip_=0;
    }
}

void Globe::update(Renderer& gpu,const WorldRules& rules,bool wait){
    // Coalesce rapid changes. The old globe stays complete and interactive
    // until both sets of bands of its replacement are resident on the GPU.
    if(ready(rules))return;
    do{
        if(pending_.map && !pending_.map->rules.sameTerrain(rules)){pending_={};strip_=0;}
        if(!pending_.map){
            if(!building_.valid())building_=std::async(std::launch::async,prepare,rules);
            if(!wait && building_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
            pending_=building_.get();
            if(!pending_.map->rules.sameTerrain(rules))continue;
        }
        upload(gpu);
    }while(wait && !ready(rules));
}

void Globe::surface(Renderer& gpu,const Layout& l,const Journey& j,double opacity,bool wait){
    if(!map_)return;
    const Projection p(l,j);
    const double d=j.descent();
    const double dusk=j.history()*(1.-d);
    const auto sun=unit(p.frame.right()*(-.73+.37*d)+p.frame.up()*(.49-.18*d)+
                        p.frame.center()*(.5+.52*d-.49*dusk));
    const auto inverseSunY=std::abs(sun.y)>.00001?1./sun.y:0.;
    const double volume=smooth(1.,3.61,j.emerge());
    const double light=smooth(.83,2.97,j.emerge());
    const double shadowAmount=.39*(1-smooth(.13,.91,d));
    mesh_.clear();shading_.clear();
    std::array<AxialVertex,lonSteps+1> row{};
    AxialVertex diagonal{};
    for(int y=0;y<=latSteps;y++){
        const double v=double(y)/latSteps;
        const int offset=std::min(WorldMap::height-1,int(v*WorldMap::height))*WorldMap::width;
        for(int x=0;x<=lonSteps;x++){
            const double u=double(x)/lonSteps;
            const Vec n=grid.normals[y*(lonSteps+1)+x];
            const auto alt=map_->metres[offset+(int(u*WorldMap::width)%WorldMap::width)];
            // At selection scale, register coastline, sprites and clicks
            // against one unit sphere even on the flank of a high mountain.
            const double h=1.+alt*volume*(1.-d)/1000000.;
            auto a=p.project(n,h,u,v);
            auto b=a;
            if(a.facing>=-.05f){
                double sunlit=dot(n,sun);
                const double t=-n.y*inverseSunY;
                if(t>0 && t<3 && shadowAmount>.0001){
                    const auto q=n+sun*t;
                    const double dist=dot(q,q);
                    sunlit-=shadowAmount*(phase(dist,1.54,1.97,2.51,2.68)+
                                            .52*phase(dist,2.67,2.73,2.84,3.02));
                }
                const double rim=std::clamp(1.-a.facing,0.,1.);
                b.u=float((.5+15*std::clamp((sunlit+.45)/1.41,0.,1.))/16.);
                b.v=float((.5+15*rim*rim*rim*(1-d*.84))/16.);
            }
            const auto top=row[x];
            if(x && y && visible(diagonal.surface,top.surface,row[x-1].surface,a,l)){
                quad(mesh_,diagonal.surface,top.surface,row[x-1].surface,a);
                quad(shading_,diagonal.light,top.light,row[x-1].light,b);
            }
            diagonal=top;row[x]={a,b};
        }
    }
    const auto relief=j.layer==MapLayer::Relief?smooth(.54,.96,d):0.;
    if(opacity>.0001 && relief<1.)gpu.composite(ground_,mesh_,float(opacity));
    if(relief>.0001)gpu.composite(relief_,mesh_,float(opacity*relief));
    if(d>.40 && ready(j.rules))local_.draw(gpu,l,j,map_,opacity*smooth(.84,.996,d),wait);
    clouds(gpu,l,j,light*(1-.88*d)*(1.-relief));
    gpu.composite(lighting_,shading_,float(light));
}

void Globe::clouds(Renderer& gpu,const Layout& l,const Journey& j,double opacity){
    if(opacity<.001)return;
    Projection p(l,j);
    p.frame=p.frame.rotated({0,1,0},j.skyTime*.023);
    mesh_.clear();
    std::array<LayerVertex,lonSteps+1> row{};
    LayerVertex diagonal{};
    for(int y=0;y<=latSteps;y+=2)for(int x=0;x<=lonSteps;x+=2){
        auto n=grid.normals[y*(lonSteps+1)+x];
        auto a=p.project(n,1.0045,double(x)/lonSteps,double(y)/latSteps);
        const auto top=row[x];
        if(x && y && visible(diagonal,top,row[x-2],a,l))quad(mesh_,diagonal,top,row[x-2],a);
        diagonal=top;row[x]=a;
    }
    gpu.composite(weather_,mesh_,float(opacity*.89));
    // Cast a second, displaced impression in the direction away from the sun.
    for(auto& point:mesh_){point.x+=float(p.r*.009);point.y+=float(p.r*.006);}
    gpu.composite(shadow_,mesh_,float(opacity*.46));
}

void Globe::ring(Renderer& gpu,const Layout& l,const Journey& j,bool near,double opacity){
    if(opacity<.001)return;
    const Projection p(l,j);
    const RingPlane plane(j);
    const double opened=smooth(1.14,3.7,j.emerge());
    mesh_.clear();
    auto vertex=[&](double f,int edge){
        // Both halves lie in the same equatorial plane. The projected ellipse
        // naturally changes sign when the camera crosses the equator.
        const double theta=(f+(near?0:1))*tau*.5;
        const double radius=mix(edge?1.66:1.51,edge?1.77:1.131,opened);
        const auto pt=plane.project(theta,radius);
        return LayerVertex{float(p.x+pt.x*p.r),float(p.y+pt.y*p.r),
                           float((f+(near?0:1))*.5),float(edge)};
    };
    auto a=vertex(0,0),b=vertex(0,1);
    constexpr int segments=256;
    for(int i=1;i<=segments;i++){
        auto c=vertex(i/double(segments),0),d=vertex(i/double(segments),1);
        quad(mesh_,a,b,c,d);a=c;b=d;
    }
    gpu.composite(debris_,mesh_,float(opacity));
}
}

