#include "world.hpp"
#include <meridian/executor.hpp>
#include <cmath>
#include <numbers>

namespace mandate {
namespace {
using Vec=WorldMap::Vec;
using Cover=WorldMap::Cover;
constexpr int W=WorldMap::width,H=WorldMap::height;
constexpr int index(int x,int y){return std::clamp(y,0,H-1)*W+(x&(W-1));}
constexpr float ease(float u){return u*u*(3.f-2.f*u);}
constexpr float straight(float a,float b,float t){return a+(b-a)*t;}
constexpr float clamp01(float f){return std::clamp(f,0.f,1.f);}

// Samples are evaluated in planet coordinates. Neighbouring cube faces,
// different page sizes, and the date line all see the same ridges.
const auto strata=[]{
    std::array<float,32768> out{};
    unsigned value=175833;
    for(auto& v:out){
        value=value*1664525u+1013904223u;
        v=float(value>>8)*(1.f/8388608.f)-1.f;
    }
    return out;
}();
struct Field {
    float x,y,z;
    uint32_t salt;
    float value(float f,uint32_t shift)const{
        const float a=f*x,b=f*y,c=f*z;
        const int i=int(std::floor(a)),j=int(std::floor(b)),k=int(std::floor(c));
        const float u=ease(a-i),v=ease(b-j),w=ease(c-k);
        const auto h=salt+shift+i+173*j+967*k;
        const auto row=[&](uint32_t s){return straight(strata[s&32767],strata[(s+1)&32767],u);};
        return straight(straight(row(h),row(h+173),v),straight(row(h+967),row(h+1140),v),w);
    }
    float ridges(float& grain,float& soil)const{
        const float a=value(174,17),b=value(433,4521);
        const float c=value(1050,408),d=value(2370,3111);
        grain=value(5110,13504);
        soil=.70f*b+.45f*c+.31f*d+.2f*grain;
        // Smaller folds turn the ridge lines, then carve side gullies.
        return .61f-std::abs(a+.49f*b+.19f*c+.083f*d)
            -.44f*std::abs(b+.48f*c+.17f*d)-.18f*std::abs(c+.40f*d)+.09f*d+.031f*grain;
    }
};
Field field(Vec p,unsigned seed){
    // Rotate the grid off the spin axis.
    return {float(.8*p.x+.6*p.z),float(.8*p.y+.36*p.x-.48*p.z),
            float(.64*p.z-.48*p.x+.6*p.y),seed*2654435761u^(seed>>11)};
}
}

void WorldMap::prepareRelief(meridian::Executor& workers){
    folds.resize(size);
    workers.run(size,4*width,[&](uint32_t,meridian::Range range){
        for(auto k=range.begin;k<range.end;k++)if(metres[k]){
            float grain,soil;
            folds[k]=field(sample(k%width,k/width),rules.seed).ridges(grain,soil);
        }
    });
}

WorldMap::GroundSample WorldMap::ground(Vec p)const{
    constexpr double density=H/std::numbers::pi;
    const double x=W*.5+density*std::atan2(p.x,p.z)-.5;
    const double y=H*.5-density*std::asin(std::clamp(p.y,-1.,1.))-.5;
    const int i=int(std::floor(x)),j=int(std::floor(y));
    float a=float(x-i),b=float(y-j);
    const int q[4]{index(i,j),index(i+1,j),index(i,j+1),index(i+1,j+1)};
    const int nearest=(a>=.5f)+2*(b>=.5f);
    const auto f=field(p,rules.seed);
    // Survey meridians converge at high latitude. Break up their narrow
    // straight bands between nodes while keeping every measurement fixed.
    const float polar=clamp01((float(std::abs(p.y))-.54f)*2.4f);
    if(polar>0){
        const float east=f.value(2840,344);
        const float north=f.value(2130,7941);
        a=clamp01(a+3.4f*a*(1.f-a)*polar*east);
        b=clamp01(b+2.7f*b*(1.f-b)*polar*north);
    }
    const float weights[4]{(1-a)*(1-b),a*(1-b),(1-a)*b,a*b};
    const auto ocean=[&](float mix){
        // The global illustration also contains painted surf and ice.
        // Use the original seabed, never magnified strokes from that map.
        float bed=0,ice=0;
        for(int k=0;k<4;k++)if(!metres[q[k]]){
            bed+=weights[k]*depth[q[k]];
            if(cover[q[k]]==Cover::Ice)ice+=weights[k];
        }
        const float waves=f.value(1180,1912)+.62f*f.value(3640,9124);
        const auto frozen=ice>(1.f-mix)*(.5f+.23f*waves);
        const auto type=frozen?Cover::Ice:bed>221.f?Cover::Ocean:Cover::Shelf;
        return GroundSample{q[nearest],0,mix,10.95f-bed*(7.8f/255.f),waves,type};
    };
    if(!(metres[q[0]]|metres[q[1]]|metres[q[2]]|metres[q[3]]))return ocean(0);
    float grain,soil;
    const float micro=f.ridges(grain,soil);
    float mass=0,base=0,reference=0,best=-1,rough=0;
    int node=q[nearest];
    for(int k=0;k<4;k++){
        const auto s=q[k];
        if(!metres[s])continue;
        const float w=weights[k];
        mass+=w;base+=w*metres[s];reference+=w*folds[s];
        // A mottled ecotone breaks up the square boundaries of biomes.
        const float affinity=w*std::max(.22f,1.f+(cover[s]==Cover::Wood?.89f:cover[s]==Cover::Grass?-.48f:
            cover[s]==Cover::Cold?-.85f:cover[s]==Cover::Shore?.64f:.19f)*soil);
        if(affinity>best){best=affinity;node=s;}
    }
    if(mass<.50f+.105f*soil)return ocean(mass);
    base/=mass;reference/=mass;
    for(int k=0;k<4;k++)
        if(metres[q[k]])rough+=weights[k]*std::abs(metres[q[k]]-base);
    const float rock=clamp01((base-380.f)/2180.f);
    const float amplitude=(15.f+175.f*rock+.52f*rough)*(.78f+.22f*rules.geology);
    const float taper=ease(clamp01((mass-.45f)*2.f));
    const float level=std::clamp(base*taper+amplitude*(micro-reference)*taper,1.f,9600.f);
    auto type=cover[node];
    if(mass<.73f && type!=Cover::Ice)type=Cover::Shore;
    return {metres[q[nearest]]?q[nearest]:node,level,mass,soil,grain,type};
}
}
