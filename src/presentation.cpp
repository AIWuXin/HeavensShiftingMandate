#include "presentation.hpp"
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace mandate {
using namespace std::numbers;
using std::sin;
using std::cos;
namespace {
unsigned origin(meridian::pixels::Rect r){return r.x | (r.y<<16);}
}
Presentation::Presentation(meridian::d3d11::Config cfg)
    :renderer_(cfg),globe_(renderer_),brocade_(renderer_),layout_(cfg.viewport.width,cfg.viewport.height){
    const Image atlas=Image::embedded(101);
    renderer_.canvas(atlas.w,atlas.h,atlas.data);
    for(auto r:art::Lettering)lettering_.emplace(origin(r),Print{atlas.crop(r)});
    batch_.reserve(8000);
    preparePaths();
    globe_.update(renderer_,WorldRules{},true);
    warmLettering();
}
void Presentation::resize(unsigned w,unsigned h){
    if(w==layout_.w&&h==layout_.h)return;
    renderer_.resize({w,h});layout_=Layout(w,h);
    warmLettering();
}
void Presentation::put(Rect r,double x,double y,double w,double h,double a){
    if(a<.001||w<=0||h<=0)return;
    const double s=layout_.scale;
    batch_.push_back({float(layout_.dx+(x-w*.5)*s),float(layout_.dy+(y-h*.5)*s),
                      float(w*s),float(h*s),r,0,float(std::min(a,1.))});
}
void Presentation::image(Rect r,double x,double y,double w,double a){
    if(a<.001)return;
    const double h=w*r.height/r.width;
    auto found=lettering_.find(origin(r));
    if(found==lettering_.end()){put(r,x,y,w,h,a);return;}
    // Reuse each sprite's reserved rectangle. Only refresh on a size change.
    auto& glyph=found->second;
    const auto s=layout_.scale;
    const auto dw=std::max(1L,std::lround(w*s)),dh=std::max(1L,std::lround(h*s));
    r.width=std::min(r.width,unsigned(dw));
    r.height=std::min(r.height,unsigned(dh));
    if(glyph.width!=r.width || glyph.height!=r.height){
        renderer_.update_canvas(r,glyph.source.shrink(r.width,r.height));
        glyph.width=r.width;glyph.height=r.height;
    }
    batch_.push_back({float(std::round(layout_.dx+x*s-dw*.5)),float(std::round(layout_.dy+y*s-dh*.5)),
                     float(dw),float(dh),r,0,float(a)});
}
void Presentation::film(const UI& ui){
    const double t=ui.time;
    if(t<3.85){
        const double alpha=phase(t,0,.8,2.78,3.62);
        const double u=smooth(.16,2.87,t);
        image(art::IceGlow,960,459,1170,.38*alpha);
        // Streak traverses an inclined orbit and traces the meridian.
        for(int i=0;i<134;i++){
            const double f=u-i*.00258;
            if(f<0)continue;
            const double a=f*2*pi-pi*.62;
            const double x=241*cos(a),y=54*sin(a);
            const double px=960+x*cos(.35)+y*sin(.35),py=432-x*sin(.35)+y*cos(.35);
            image(art::Spark,px,py,4,alpha*(1.-i/134.)*phase(t,.09,.53,2.,2.83));
            if(!i){
                image(art::IceGlow,px,py,172,alpha*(1-u));
                image(art::Star,px,py,85,alpha*(1-u));
            }
        }
        image(art::Meridian,960,432,330+20*u,phase(t,.42,1.41,2.83,3.58));
        image(art::Brand,960,651-11*u,588,phase(t,.86,1.7,2.86,3.53));
        image(art::Star,960,321,60,phase(t,1.13,1.61,1.75,2.67));
        for(int i=0;i<135;i++){
            const double a=noise(i)*pi*2,r=(330+noise(i+384)*690)*(1-u*.49);
            image(art::Spark,960+cos(a)*r,452+sin(a)*r*.52,1.5+noise(i+47)*3,alpha*noise(i+59)*.5);
        }
    }else{
        const double come=smooth(6.25,9.32,t),sun=phase(t,3.88,4.98,6.52,8.11);
        if(t>6.25)world(ui,come);
        const auto match=Brocade::opening(come);
        const double x=match.x,y=match.y;
        const double k=(.81+.19*smooth(3.9,6.25,t))*match.scale*Brocade::globeRadius/282.;
        image(art::Eclipse,x,y,850*k,sun);
        const double a=-2.8+1.24*smooth(3.87,6.64,t);
        const auto fx=x+282*k*cos(a),fy=y+282*k*sin(a);
        image(art::GoldGlow,fx,fy,1240,sun);
        put(art::GoldGlow,fx,fy,1810,38,sun);
        image(art::Star,fx,fy,128,sun);
        for(int i=1;i<=105;i++){
            const double q=noise(i)*pi*2,dist=(282+noise(i+34)*225)*k;
            image(art::Spark,x+cos(q)*dist,y+sin(q)*dist,noise(i+7)*4+1,sun*(.5+.4*sin(i+t)));
        }
        const double quote=phase(t,4.57,5.27,6.32,6.91);
        image(art::Adage,960,510,822,quote);
        const double words=smooth(7.35,8.63,t);
        if(words>0)menu(ui,words);
        const double height=layout_.h/layout_.scale,width=layout_.w/layout_.scale;
        const double bars=(height-898)*.5*(1-come);
        put(art::Black,960,540-(height-bars)*.5,width,bars);
        put(art::Black,960,540+(height-bars)*.5,width,bars);
    }
    const double a=phase(t,.32,1,7.35,7.96);
    image(art::Escape,1679,1007,60,a*.84);image(art::Skip,1790,1006,153,a*.79);
}
void Presentation::button(Rect normal,Rect focus,Pos p,double selected,double opacity){
    if(selected>.001)image(art::Choice,p.x,p.y,586,opacity*selected);
    if(selected<1)image(normal,p.x,p.y,251,opacity*(1-selected));
    if(selected>.001)image(focus,p.x,p.y,263,opacity*selected);
}
void Presentation::menu(const UI& ui,double alpha){
    const bool opening=ui.screen==Screen::Intro;
    const bool main=opening || ui.screen==Screen::Menu || ui.screen==Screen::Transit;
    const double x=397-(1-alpha)*54,y=263;
    image(art::Compass,x,y,645,alpha*.095);
    image(art::GoldGlow,x,y,1380,.068*alpha);
    image(art::Title,x,y,696,alpha);
    image(art::Latin,x,y+135,586,alpha);
    constexpr std::array off{art::Start,art::Prefs,art::Replay,art::Quit};
    constexpr std::array on{art::StartHi,art::PrefsHi,art::ReplayHi,art::QuitHi};
    for(int i=0;i<4;i++){
        const double v=opening?smooth(7.87+i*.17,8.69+i*.17,ui.time):alpha;
        auto p=UI::row(Screen::Menu,i);
        p.y+=14*(1-v);
        button(off[i],on[i],p,i==ui.selected&&main?1.:0.,v);
        if(i==ui.selected&&main){
            const double glow=v*(.56+.09*sin(ui.time*2));
            image(art::GoldGlow,p.x-149,p.y,102,glow);
            image(art::GoldGlow,p.x+149,p.y,102,glow);
        }
    }
    image(art::Version,98,1023,125,.65*alpha);
    if(ui.keyboard&&main&&!opening)image(art::Hint,397,1019,425,.98*alpha);
}
void Presentation::dialog(const UI& ui){
    const bool settings=ui.screen==Screen::Settings;
    put(art::Black,960,540,layout_.w/layout_.scale,layout_.h/layout_.scale,.71);
    image(art::Board,960,540,768);
    image(settings?art::Options:art::Leave,960,284,366);
    if(!settings){
        image(art::Question,960,445,539);
        button(art::Yes,art::YesHi,UI::row(ui.screen,0),ui.selected==0,1);
        button(art::No,art::NoHi,UI::row(ui.screen,1),ui.selected==1,1);
        return;
    }
    constexpr std::array levels{art::Volume0,art::Volume1,art::Volume2,art::Volume3,
        art::Volume4,art::Volume5,art::Volume6,art::Volume7,art::Volume8,art::Volume9,art::Volume10};
    const auto& p=ui.prefs;
    const std::array names{art::Display,art::Sound,art::Music,art::Motion,art::Opening};
    const std::array values{p.fullscreen?art::Full:art::Window,levels[p.volume],
                         levels[p.music],p.motion?art::On:art::Off,p.intro?art::On:art::Off};
    for(int i=0;i<5;i++){
        const auto y=UI::row(ui.screen,i).y;
        const auto a=ui.selected==i?1.:.74;
        if(ui.selected==i)put(art::GoldGlow,960,y,1680,238,.62);
        image(names[i],800,y,211,a);
        image(values[i],1110,y,values[i].width*.9,a);
        image(art::Arrow,1232,y,35,a);
        image(art::Less,988,y,35,a);
    }
    button(art::Done,art::DoneHi,UI::row(ui.screen,5),ui.selected==5,1);
    image(art::Last,960,848,417,.83);
}
void Presentation::flush(){
    if(!batch_.empty()){renderer_.overlay(batch_);batch_.clear();}
}
void Presentation::draw(const UI& ui,bool wait){
    batch_.clear();
    renderer_.begin(meridian::pixels::rgba(0x02040a));
    if(ui.screen==Screen::Intro)film(ui);
    else if(ui.inSky())sky(ui,wait);
    else{
        world(ui,1);menu(ui,1);
        if(ui.screen!=Screen::Menu)dialog(ui);
    }
    flush();
}
}

