#include "presentation.hpp"
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace mandate {
namespace {
using namespace meridian::d3d11;
using namespace meridian::pixels;
using std::sin;
using std::cos;
constexpr int firstJoin=1844,secondJoin=3674;
constexpr int width=secondJoin+1921,height=818;
using namespace loom;

unsigned channel(uint32_t c,int shift){return (c>>shift)&255u;}

// Image coordinates are in the weaver's plane. Bring the two ridgelines
// together along a slightly crooked seam. Leave the loose yarn over real gaps.
Image hanging(){
    Image result{width,height,{}};
    result.data.resize(width*height);
    constexpr int offsets[]{0,firstJoin,secondJoin};
    for(unsigned panel=0;panel<3;panel++){
        auto strip=Image::embedded(106+panel);
        if(strip.w<1921 || strip.h<height)throw std::runtime_error("Brocade strip too small");
        for(unsigned y=0;y<height;y++){
            const double seam=(panel==1?32.:26.)+6.*sin(y*.031)+2.*sin(y*.095)+noise(y)*3.;
            // Broken weft retreats irregularly from the two surviving ends.
            const double tear=57.+26.*sin(y*.016)+11.*sin(y*.049)+16.*noise(y/6)+17.*noise(y);
            for(unsigned x=0;x<1921;x++){
                auto& dst=result.data[y*width+x+offsets[panel]];
                const auto c=strip.data[y*strip.w+x];
                if(panel && x<60 && x<seam-11.)continue;
                const auto r=channel(c,0),g=channel(c,8),b=channel(c,16);
                if((panel==0 && x<tear*.66) || (panel==2 && width-x-offsets[panel]<tear)){
                    dst=0;continue;
                }
                // Below the selvedge the remaining gold fibres cast through
                // onto the stone. Dark navy cloth above stays opaque.
                const bool fringe=y>746 || (panel==2 && x>1260 && x+.64*y>1880);
                if((fringe && r<25 && b<19) || (r<7 && g<6 && b<6)){
                    dst=0;continue;
                }
                if(panel && x<60 && x<seam+11.){
                    const auto k=smooth(seam-11.,seam+11.,x);
                    auto blend=[&](int s){return uint32_t(mix(channel(dst,s),channel(c,s),k));};
                    dst=0xff000000|(blend(16)<<16)|(blend(8)<<8)|blend(0);
                }else dst=c;
            }
        }
    }
    return result;
}

// A sprite bank holds 16 colours. Split a histogram along its widest
// colour axis, then bake the disjoint banks once to a single filtered layer.
// This keeps the scroll on the GPU; only geometry and lighting move per frame.
struct Bin {
    unsigned count=0;
    unsigned sum[3]{};
    int rgb[3]{};
    unsigned index=0;
};
unsigned binOf(uint32_t c){return ((c&252u)<<10)|((c&0xfc00u)>>4)|((c&0xfc0000u)>>18);}
SpriteLayer bake(Renderer& gpu,const Image& src,unsigned banks){
    std::vector<Bin> hist(64*64*64);
    for(auto c:src.data)if(c>>24){
        auto& p=hist[binOf(c)];
        ++p.count;
        for(int j=0;j<3;j++)p.sum[j]+=channel(c,j*8);
    }
    std::vector<Bin*> colors;
    for(auto& p:hist)if(p.count){
        for(int j=0;j<3;j++)p.rgb[j]=int(p.sum[j]/p.count);
        colors.push_back(&p);
    }
    std::vector<Palette> palettes(banks);
    auto divide=[&](auto& self,auto begin,auto end,unsigned start,unsigned slots)->void{
        if(begin==end)return;
        if(slots==1 || end-begin==1){
            uint64_t sums[3]{},weight=0;
            for(auto i=begin;i!=end;i++){
                auto& p=**i;
                p.index=start;
                weight+=p.count;
                for(int j=0;j<3;j++)sums[j]+=p.sum[j];
            }
            palettes[start/16][start%16]=0xff000000u|uint32_t(sums[0]/weight)|
                uint32_t(sums[1]/weight)<<8|uint32_t(sums[2]/weight)<<16;
            return;
        }
        int axis=0,range=-1;
        for(int j=0;j<3;j++){
            int lo=255,hi=0;
            for(auto i=begin;i!=end;i++){
                lo=std::min(lo,(*i)->rgb[j]);hi=std::max(hi,(*i)->rgb[j]);
            }
            if(hi-lo>range){range=hi-lo;axis=j;}
        }
        std::sort(begin,end,[axis](const Bin* a,const Bin* b){return a->rgb[axis]<b->rgb[axis];});
        // Retain dark tones while reserving space for rare bright threads.
        double half=0;
        for(auto i=begin;i!=end;i++)half+=std::sqrt(double((*i)->count))*.5;
        auto mid=begin;
        do{half-=std::sqrt(double((*mid++)->count));}while(half>0 && mid!=end-1);
        self(self,begin,mid,start,slots/2);
        self(self,mid,end,start+slots/2,slots/2);
    };
    divide(divide,colors.begin(),colors.end(),0,banks*16);
    for(auto p:colors){
        int best=3*256*256;
        for(unsigned j=0;j<banks*16;j++){
            const auto c=palettes[j/16][j%16];
            if(!c)continue;
            int distance=0;
            for(int k=0;k<3;k++){
                int d=p->rgb[k]-int(channel(c,k*8));
                distance+=d*d;
            }
            if(distance<best){best=distance;p->index=j;}
        }
    }
    const auto plane=src.data.size();
    std::vector<uint8_t> indexed(plane*banks,clear);
    for(size_t i=0;i<plane;i++)if(src.data[i]>>24){
        const auto ix=hist[binOf(src.data[i])].index;
        indexed[plane*(ix/16)+i]=uint8_t(ix%16);
    }
    std::vector<Instance> passes;
    for(unsigned b=0;b<banks;b++)
        passes.push_back({0,0,float(src.w),float(src.h),{0,b*src.h,src.w,src.h},b,1});
    gpu.palettes(palettes);
    gpu.atlas(src.w,src.h*banks,indexed);
    return gpu.bake({src.w,src.h},passes);
}

// A second, finer weave appears when the lens is close enough to resolve
// it. Draw gilt highlights only over warm thread from the original artwork.
SpriteLayer filaments(Renderer& gpu,const Image& silk){
    constexpr unsigned side=1024;
    Palette yarn{};
    for(unsigned i=0;i<8;i++){
        yarn[i]=rgba(0x1b0d08,uint8_t(i*13));
        yarn[i+8]=rgba(0xffedac,uint8_t(i*17));
    }
    std::vector<uint8_t> cloth(side*side);
    for(unsigned y=0;y<side;y++)for(unsigned x=0;x<side;x++){
        const double u=2*(x+.5)/side-1,v=2*(y+.5)/side-1;
        const int tx=int(planetX+u*globeRadius),ty=int(planetY+v*globeRadius);
        const auto c=silk.data[ty*width+tx];
        const double gold=std::clamp((double(channel(c,0))-channel(c,16))*.009,0.,1.);
        const unsigned warp=x/6,weft=y/5;
        const bool over=(warp+weft)%2==0;
        const double slope=over?(int(x%6)-2.5)/2.5:(int(y%5)-2)/2.;
        const double sheen=(over?.48:.71)*(.25+.75*gold);
        const double amount=(.70+.30*noise(int(239*weft+warp)))*sheen;
        cloth[y*side+x]=uint8_t(slope<0?8+std::round(7*amount*(-slope)):std::round(6*amount*slope));
    }
    gpu.palettes({&yarn,1});gpu.atlas(side,side,cloth);
    const Instance stamp{0,0,side,side,{0,0,side,side},0,1};
    return gpu.bake({side,side},{&stamp,1});
}

SpriteLayer binding(Renderer& gpu){
    const Palette fibres{rgba(0x120e0c),rgba(0x382418),rgba(0x62402b),rgba(0x926444)};
    std::array<uint8_t,8*64> pixels{};
    for(int y=0;y<64;y++)for(int x=1;x<=6;x++)
        pixels[y*8+x]=uint8_t((x>=3&&x<=5?2:1)+(((x+y)%6)<2?1:0));
    gpu.palettes({&fibres,1});gpu.atlas(8,64,pixels);
    const Instance fill{0,0,8,64,{0,0,8,64},0,1};
    return gpu.bake({8,64},{&fill,1});
}

// Interpolation along this ramp turns per-vertex lighting into a continuous
// translucent occlusion pass; no per-frame texture uploads are needed.
SpriteLayer shadows(Renderer& gpu){
    Palette ramp{};
    std::array<uint8_t,16*16> mask{};
    for(unsigned i=0;i<16;i++)ramp[i]=rgba(0x050609,uint8_t(i*17));
    for(unsigned i=0;i<mask.size();i++)mask[i]=uint8_t(i%16);
    gpu.palettes({&ramp,1});
    gpu.atlas(16,16,mask);
    const Instance fill{0,0,16,16,{0,0,16,16},0,1};
    return gpu.bake({16,16},{&fill,1});
}

void quad(std::vector<LayerVertex>& out,LayerVertex tl,LayerVertex tr,LayerVertex bl,LayerVertex br){
    out.insert(out.end(),{tl,tr,bl,bl,tr,br});
}

struct Stop {double time,x,speed,y,zoom;};
// Track a point to the right of the buttons. Velocity is in cloth texels/s.
// The last shot tracks through a missing strip to the next surviving copy.
constexpr std::array stops{
    Stop{ 0,planetX,  0,346,1.04}, Stop{ 5, 864, 45,352,1.09},
    Stop{13, 1430, 78,459,1.29}, Stop{20, 2070,104,430,1.36},
    Stop{28, 2755, 50,399,1.47}, Stop{32, 2970, 79,361,1.51},
    Stop{38, 3710,130,338,1.38}, Stop{43, 4115, 50,359,1.31},
    // Spread the crossing of the ridge over both shots. Match the pan
    // velocities before the crest and ease into the lantern procession.
    Stop{48, 4390, 66,421,1.40}, Stop{52, 4685, 76,440,1.46},
    Stop{57, 5026, 57,408,1.53}, Stop{62, 5260, 45,356,1.58},
    Stop{66, 5610,150,342,1.30}, Stop{69, 6155,172,334,1.06},
    Stop{72,planetX+period,0,346,1.04}
};

// A slow draught, wandering light and small turbulent flicks share a source.
struct Torch {
    double lean,heat,foot,x,y;
    explicit Torch(double t){
        lean=.51*sin(2.48*t+.75*sin(1.61*t))+.31*sin(4.37*t+.64)+.18*sin(7.85*t+sin(3.1*t));
        heat=std::clamp(.53*sin(3.94*t+.92*sin(1.47*t))+.36*sin(7.11*t+.5)
                        +.20*sin(11.7*t+.66*sin(5.1*t))+.08*sin(17.6*t),-1.,1.);
        foot=1582+95*sin(.77*t)+25*sin(1.6*t);
        x=1320+190*sin(.77*t)+254*lean+48*heat;
        y=805+118*sin(1.76*t+lean)-96*heat;
    }
};

} // namespace

Brocade::Brocade(Renderer& gpu)
    :stones_(bake(gpu,Image::embedded(109),8)),cord_(binding(gpu)),shade_(shadows(gpu)){
    const auto fabric=hanging();
    silk_=bake(gpu,fabric,8);
    threads_=filaments(gpu,fabric);
    clothMesh_.reserve(60000);lighting_.reserve(60000);
}
Framing Brocade::opening(double reveal){
    return {mix(960.,focusX,reveal),mix(508.,focusY+(planetY-stops[0].y)*stops[0].zoom,reveal),
            mix(282./globeRadius,stops[0].zoom,reveal)};
}
Framing loom::camera(double seconds){
    const auto t=std::fmod(std::max(0.,seconds),Tide::length);
    auto b=std::upper_bound(stops.begin(),stops.end(),t,[](double v,const Stop& s){return v<s.time;});
    const auto& a=*(b-1);
    const double dt=b->time-a.time,u=(t-a.time)/dt,k=u*u*(3-2*u);
    const auto x=mix(a.x,b->x,k)+dt*u*(1-u)*((1-u)*a.speed-u*b->speed);
    return {x,mix(a.y,b->y,k),mix(a.zoom,b->zoom,k)};
}

void Brocade::draw(Renderer& gpu,const Layout& l,const UI& ui,double reveal){
    const double t=ui.time;
    const auto match=opening(reveal);
    auto shot=ui.inSky()?ui.trip.cloth(ui.scrollTime):camera(ui.scrollTime);
    if(ui.screen==Screen::Intro)
        shot={planetX+(focusX-match.x)/match.scale,planetY+(focusY-match.y)/match.scale,match.scale};
    const double zoom=shot.scale;
    const double left=960-l.w/(2*l.scale),right=1920-left;
    const double top=540-l.h/(2*l.scale),bottom=1080-top;
    auto vertex=[&](double x,double y,double u,double v){
        return LayerVertex{float(l.dx+x*l.scale),float(l.dy+y*l.scale),float(u),float(v)};
    };
    // The stone is behind the hanging, so it moves a little more slowly.
    const double parallax=.87;
    const double wallScale=1+(zoom-1)*parallax;
    const double span=period*parallax*wallScale/2;
    const double wx=focusX+(132.-shot.x)*wallScale*parallax;
    const double wy=focusY+(390.-shot.y)*wallScale*parallax;
    const double half=std::max(644.*wallScale,(bottom-top)*.55);
    clothMesh_.clear();lighting_.clear();
    for(int i=int(std::floor((left-wx)/span));i<=int(std::floor((right-wx)/span));i++){
        const double x=wx+i*span,u=i&1;
        quad(clothMesh_,vertex(x,wy-half,u,0),vertex(x+span,wy-half,1-u,0),
                        vertex(x,wy+half,u,1),vertex(x+span,wy+half,1-u,1));
        // Thread two bindings through each remaining bronze ring. Draw
        // behind the cloth so that the top hem hides the ends of the ties.
        for(double ring:{.152,.500,.848}){
            const double hook=x+ring*span,eye=wy-half*.63;
            const double hem=focusY+(20.-shot.y)*zoom;
            if(hem<eye)continue;
            for(int side:{-1,1}){
                const double tip=hook+side*zoom*22.;
                const double knot=hook+side*2.;
                quad(lighting_,vertex(knot-2.5,eye,0,0),vertex(knot+2.5,eye,1,0),
                               vertex(tip-3.,hem,0,1),vertex(tip+3.,hem,1,1));
            }
        }
    }
    gpu.composite(stones_,clothMesh_);
    if(!lighting_.empty())gpu.composite(cord_,lighting_,.82f);

    // A hanging sheet is pinned along a scalloped upper hem. Its free end
    // responds most to a draught. Derive normals from the same depth field
    // as the projection so light stays on the crests as the cloth sways.
    constexpr int rows=50,columns=350;
    constexpr double step=double(width)/columns;
    const Torch fire(t);
    const auto age=Tide(ui.scrollTime);
    const double rewinding=ui.inSky()?smooth(0.,ui.trip.rewind,ui.trip.age):0.;
    const double lightLevel=1-.40*phase(age.t,62,65.9,66.5,70.3)*(1-rewinding);
    const double flicker=-3.3*fire.lean+.7*sin(2.8*t);
    const double power=(.95+.29*fire.heat)*lightLevel;
    struct Row {double wind,ripple,drift,edge,fade,seam;};
    std::array<Row,rows+1> row{};
    for(int j=0;j<=rows;j++){
        const double v=double(j)/rows;
        const double q=2*v-1,q2=q*q;
        row[j]={.77*t+2.32*v+.32*sin(.71*t-1.8*v),.48*sin(.31*t+v*3.)+.55*v,
                3.6*sin(.69*t+v*1.2),1-.19*q2*q2*q2,1-smooth(.93,1.,v),5*sin(v*11.)};
    }
    clothMesh_.clear();lighting_.clear();
    auto shadow=[&](LayerVertex point,double opacity){
        point.u=float((.5+15.*std::clamp(opacity,0.,1.))/16);point.v=.5f;return point;
    };
    const double first=shot.x+(left-focusX)/zoom-110;
    const double last=shot.x+(right-focusX)/zoom+110;
    for(int copy=int(std::floor(first/period));copy<=int(std::floor(last/period));copy++){
        const double shift=period*copy;
        const int a=std::clamp(int((first-shift)/step),0,columns);
        const int b=std::clamp(int((last-shift)/step)+1,0,columns);
        std::array<LayerVertex,rows+1> prev{},dark{};
        for(int i=a;i<=b;i++){
            const double x=i*step;
            // Keep the gold outline registered to the eclipse throughout the match.
            const double flex=mix(.11,1.,smooth(225,448,std::abs(x-planetX)));
            const double sag=sin(x*std::numbers::pi/465.);
            const double foldSlope=1.46+.34*sin(.011*x+t*.37);
            const double ends=smooth(0.,134.,std::min(x,width-x));
            LayerVertex above{},aboveLeft{},shadeAbove{},shadeLeft{};
            for(int j=0;j<=rows;j++){
                const double v=double(j)/rows;
                const auto& r=row[j];
                const double wind=.022*x+r.wind,fold=.041*x+foldSlope*v,ripple=.089*x+r.ripple;
                const double sw=sin(wind),cw=cos(wind),cf=cos(fold);
                const double depth=flex*(9.*sin(fold)+2.7*sin(ripple)+v*v*13.*sw);
                const double nx=-flex*(.37*cf+.24*cos(ripple)+v*v*.286*cw);
                const double ny=-flex*(.016*cf+v*.038*sw+v*v*.036*cw);
                const double scale=zoom*2150./(2150.-depth*zoom);
                const double drag=v*v*flex*(r.drift+1.76*sw);
                const double bow=flex*(9*sag*sag+v*v*4.5*sw+.38*depth);
                const double sx=focusX+(shift+x-shot.x+drag)*scale;
                const double sy=focusY+(v*height-shot.y+bow)*scale;
                const auto point=vertex(sx,sy,x/width,v);
                const double dx=(fire.x-sx)/535.,dy=(fire.y-sy)/730.;
                const double distance=1+dx*dx+dy*dy;
                const double diffuse=std::max(0.,(1.+nx*dx+ny*dy)/std::sqrt(distance*(1+nx*nx+ny*ny)));
                const double glint=nx-.46*dx+.11*fire.lean;
                const double gloss=std::max(0.,1-13.*glint*glint);
                const double rippleShade=sin(.008*sx+dy*2.4+flicker);
                const double cast=1.-.32*smooth(.29,1.,rippleShade)*smooth(.05,.9,dy);
                const double light=power*(.71*diffuse+.29*gloss)/std::sqrt(distance);
                double brightness=(.36+cast*light)*r.edge*(.54+.46*ends);
                // The old joins sit in narrow, deep creases.
                for(const double seam:{firstJoin+31.,secondJoin+24.}){
                    const double d=(x-seam+r.seam)/36.;
                    brightness*=1-.49/(1+d*d);
                }
                const auto sg=shadow(point,(1.-brightness)*ends*r.fade);
                if(j>0 && i>a){
                    quad(clothMesh_,aboveLeft,above,prev[j],point);
                    quad(lighting_,shadeLeft,shadeAbove,dark[j],sg);
                }
                aboveLeft=prev[j];shadeLeft=dark[j];
                prev[j]=above=point;dark[j]=shadeAbove=sg;
            }
        }
    }
    if(!clothMesh_.empty()){
        gpu.composite(silk_,clothMesh_);
        gpu.composite(shade_,lighting_);
    }

    // Light falls away towards the viewer's left. Keep the type anchored
    // even while bright towers and the red moon pass behind it.
    if(maskWidth_==l.w && maskHeight_==l.h){
        gpu.composite(shade_,vignette_);
        return;
    }
    constexpr int nx=64,ny=32;
    vignette_.clear();
    auto shadeAt=[&](int i,int j){
        const double x=mix(left,right,double(i)/nx),y=mix(top,bottom,double(j)/ny);
        const double veil=.90*(1-smooth(405,1060,x));
        const double rim=.93*smooth(605.,1030.,std::abs(y-525.))+.24*smooth(353.,570.,std::abs(y-525.));
        const double edge=.66*smooth(670,1220,std::abs(x-1240));
        return shadow(vertex(x,y,0,0),1-(1-veil)*(1-rim)*(1-edge));
    };
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)
        quad(vignette_,shadeAt(i,j),shadeAt(i+1,j),shadeAt(i,j+1),shadeAt(i+1,j+1));
    maskWidth_=l.w;maskHeight_=l.h;
    gpu.composite(shade_,vignette_);
}

// A small window on the very same woven farms that passed during rewind.
void Brocade::inset(Renderer& gpu,const Layout& l,Pos center,double opacity){
    auto v=[&](double dx,double dy){
        return LayerVertex{float(l.dx+l.scale*(center.x+240.*dx)),
                           float(l.dy+l.scale*(center.y+83.33*dy)),
                           float((1430.+415.*dx)/width),float((500.+144.*dy)/height)};
    };
    clothMesh_.clear();
    quad(clothMesh_,v(-1,-1),v(1,-1),v(-1,1),v(1,1));
    gpu.composite(silk_,clothMesh_,float(opacity));
}

void Brocade::embroidery(Renderer& gpu,const Layout& l,const Journey& trip,double opacity){
    if(opacity<.001)return;
    const auto s=trip.globe();
    const double time=trip.emerge();
    const double rise=smooth(.68,2.8,time);
    auto v=[&](double angle,double r){
        const double x=cos(angle)*r,y=sin(angle)*r;
        // Project the same silk into a shallow dome, pinning the outline.
        const double depth=std::sqrt(std::max(0.,1.-r*r));
        const double curve=1.-.065*rise*depth;
        const double drift=rise*depth*.012*sin(13*y+2*time);
        return LayerVertex{float(l.dx+(s.x+x*s.scale)*l.scale),float(l.dy+(s.y+y*s.scale)*l.scale),
            float((planetX+globeRadius*(x*curve+drift))/width),float((planetY+globeRadius*y*curve)/height)};
    };
    clothMesh_.clear();
    constexpr int segments=144;
    for(int i=0;i<segments;i++){
        const double a=i*(2*std::numbers::pi/segments),b=(i+1)*(2*std::numbers::pi/segments);
        LayerVertex left=v(a,0),right=v(b,0);
        for(int j=1;j<=22;j++){
            auto p=v(a,j/22.),q=v(b,j/22.);
            quad(clothMesh_,left,right,p,q);left=p;right=q;
        }
    }
    gpu.composite(silk_,clothMesh_,float(opacity));
    for(auto& vtx:clothMesh_){
        vtx.u=float(.5+(vtx.u*width-planetX)/(2*globeRadius));
        vtx.v=float(.5+(vtx.v*height-planetY)/(2*globeRadius));
    }
    gpu.composite(threads_,clothMesh_,float(opacity*phase(time,.21,1.35,1.87,2.84)));
}

void Presentation::world(const UI& ui,double reveal){
    brocade_.draw(renderer_,layout_,ui,reveal);
    const double t=ui.time;
    const Torch fire(t);
    const double w=layout_.w/layout_.scale,h=layout_.h/layout_.scale;
    const double flare=.73+.26*fire.heat;
    const double floor=540+h*.5;
    put(art::TorchWash,fire.x,fire.y,1470,1340,.16*flare);
    // The fire stays outside the frame. A broad reflection reaches the
    // bottom ledge, and a few isolated embers drift into view.
    const double base=fire.foot+48*fire.lean;
    put(art::TorchWash,base,floor+255,1670,1310,.46*flare);
    for(int i=0;i<87;i++){
        const double seed=noise(i+120);
        const bool ember=i<19;
        const double life=fract(noise(i)+t*(ember?.19+.26*seed:.022+.036*seed));
        const double start=floor+2+44*noise(i+353);
        const double px=(ember?fire.foot-112+(510+life*352)*(noise(i+341)-.5)+31*fire.lean:460+1490*noise(i+341))+
                        sin(t*(ember?1.22:.4)+i*4.1+life*2.)*47+life*life*(ember?-112:92);
        const double py=start-life*(ember?165+302*seed:h+150);
        const double a=phase(life,0,.12,.5,1.)*(ember?.42+.5*seed:.08+.32*seed);
        const double s=1.+seed*seed*(ember?4.:2.);
        image(ember?art::Fire:art::GoldGlow,px,py,s*(ember?6:4),a*.60);
        put(art::Spark,px,py,s,s*(ember?1.6:1.),a);
    }
    if(ui.screen==Screen::Intro)
        put(art::Black,960,540,w,h,1-smooth(6.27,8.14,t));
}
} // namespace mandate
