#include "presentation.hpp"
#include <array>
#include <cmath>
#include <numbers>

namespace mandate {
namespace {
using namespace meridian::planet;
using std::sin;
using std::cos;
constexpr double pi=std::numbers::pi;
struct Fragment {
    double phase,radius,rate,lift,size,luma;
};
const auto rocks=[]{
    std::array<Fragment,3210> set{};
    for(int i=0;i<int(set.size());i++){
        const double distance=noise(i+124);
        const double width=i%4==0?.62:.24;
        const double radius=(1.51-width*.5)+width*distance;
        const double s=noise(i+12);
        set[i]={noise(i+20)*2*pi,radius,.037*std::pow(1.65/radius,1.5),
            (noise(i+982)-.5)*(.039+.168*std::pow(distance,8)),1.+4.5*std::pow(s,9),noise(i+56)};
    }
    return set;
}();
}

bool Presentation::land(UI& ui,bool wait){
    auto& j=ui.trip;
    globe_.update(renderer_,j.rules,wait);
    if(!globe_.ready(j.rules))return false;
    j.bind(globe_.map_);
    return true;
}

Action Presentation::pick(UI& ui,Pos at)const{
    auto& j=ui.trip;
    if(ui.scenery || ui.confirmed || !ui.onMap() || !ui.canOrbit() || !globe_.ready(j.rules))return Action::None;
    if(ui.coversMap(at,layout_.extra()))return Action::None;
    const auto s=j.globe();
    const auto f=j.frame();
    const auto p=j.directionAt(at);
    if(!p || j.watching())return Action::None;
    if(j.closeView && j.showNames && !j.geography() && !j.dragging && !ui.atCursor(at)){
        const auto& atlas=j.atlas();
        const auto size=std::clamp(std::sqrt(s.scale/1540.),.73,1.41);
        for(const auto& badge:ui.townTags())
            if(dot(atlas.towns[badge.id].point,f.center())>.38 &&
               std::abs(at.x-badge.label.x)<47. && std::abs(at.y-badge.label.y)<21.)
                return ui.browseTown(j.area,badge.id);
        double best=23.*size;
        int picked=-1;
        for(int i=0;i<int(atlas.towns.size());i++){
            const auto t=atlas.towns[i].point;
            if(dot(t,f.center())<.38)continue;
            const double dx=at.x-s.x-s.scale*dot(t,f.right());
            const double dy=at.y-s.y+s.scale*dot(t,f.up());
            if(atlas.affiliation[i]<0)continue;
            const auto& district=j.areas[atlas.affiliation[i]];
            const auto radius=district.town==i?(district.towns>=2 && district.people>=39000?46.:32.):21.;
            const double distance=std::hypot(dx,dy+radius*.65*size)*23./radius;
            if(distance<best){picked=i;best=distance;}
        }
        if(picked>=0)return ui.browseTown(atlas.affiliation[picked],picked);
    }
    return ui.markSite(*p);
}

void Presentation::fragments(const Journey& j,bool near,double opacity){
    if(opacity<.001)return;
    const auto s=j.globe();
    const RingPlane plane(j);
    const double t=j.emerge();
    const double peel=smooth(.47,2.89,t),open=smooth(.97,3.48,t);
    const double halo=phase(t,.31,1.45,2.15,3.85);
    for(const auto& r:rocks){
        const double theta=r.phase+j.skyTime*r.rate;
        if((sin(theta)>0)!=near)continue;
        const double dist=mix(1.61+.025*r.luma,r.radius,open);
        const auto p=plane.project(theta,dist,peel*r.lift);
        const double x=s.x+s.scale*p.x,y=s.y+s.scale*p.y;
        const double w=s.scale/373.*r.size*(.58+.57*r.luma);
        const double a=opacity*(.29+.69*r.luma)*(.81+.19*sin(theta*52+j.skyTime));
        put(art::Spark,x,y,w*1.37,w,a);
        if(w>3.4)image(art::GoldGlow,x,y,w*11,a*(.16+halo*.73));
        if(r.luma>.96 && w>2.3)image(art::Star,x,y,w*7,a*halo);
    }
}

void Presentation::sky(const UI& ui,bool wait){
    const auto& j=ui.trip;
    const double t=j.emerge();
    const double a=j.exposure(),d=j.descent();
    const double w=layout_.w/layout_.scale,h=layout_.h/layout_.scale;
    const auto s=j.globe();
    const double r=s.scale;
    if(a<1)world(ui,1.);
    if(j.words()>.001)menu(ui,j.words());
    // The same atlas is visible throughout the initial rewind. Fade the sky
    // over it only once the camera is again registered to the gold stitches.
    globe_.update(renderer_,j.rules,wait);
    if(t<=.0)return;
    const double spun=phase(t,.12,1.27,2.1,3.63);
    const double formation=smooth(1.34,3.27,t);
    const double rings=smooth(.72,2.95,t)*(1-smooth(.06,.76,d));
    const double scatter=smooth(.28,1.75,t)*(1-smooth(.08,.83,d));
    const double emergence=smooth(.54,1.69,t);
    if(a>.0001){
        image(art::Sky,960,540,std::max(w,h*16/9)+2,a);
        put(art::Black,960,540,w+2,h+2,a*.43);
        image(art::IceGlow,1460,360,2200,a*.24);
        for(int i=0;i<96;i++){
            const double x=960+w*(noise(i+739)-.5),y=540+h*(noise(i+555)-.5);
            const double pulse=.55+.35*sin(.61*j.skyTime+5*i);
            image(i%13==0?art::Star:art::Spark,x,y,i%13==0?12.:2.7,a*pulse);
        }
        const double moon=a*(1-smooth(.0,.47,d));
        const double mx=795.-37.*j.approach()-d*600,my=170.-12*j.approach()-245*d;
        image(art::IceGlow,mx,my,254,.36*moon);
        image(art::Moon,mx,my,73,.93*moon);
    }
    const double dawn=smooth(1.45,3.5,t)*(1.-d);
    image(art::Halo,s.x,s.y,r*1000./378.,dawn*.86);
    image(art::GoldGlow,s.x-r*.675,s.y-r*.72,r*2.46,dawn*.76+spun*.53);
    flush();
    globe_.ring(renderer_,layout_,j,false,rings);
    fragments(j,false,scatter);
    flush();
    brocade_.embroidery(renderer_,layout_,j,emergence*(1-smooth(2.88,3.29,t)));
    // Form a lit limb before the topography is fully exposed.
    globe_.surface(renderer_,layout_,j,formation,wait);
    settlementLights(j);
    image(art::Thread,s.x,s.y,r*1024./463.,.90*spun);
    for(int i=0;i<92 && spun>.001;i++){
        const double theta=noise(i+888)*2*pi+j.skyTime*.068;
        const double distance=r*(1+.077*noise(i+123)*spun);
        const double v=spun*std::pow(.5+.5*sin(2.48*t+i),3);
        image(art::Spark,s.x+cos(theta)*distance,s.y+sin(theta)*distance,2.7,v);
    }
    const double angle=-2.57+.46*smooth(.64,3.22,t);
    const double sunX=s.x+cos(angle)*r,sunY=s.y+sin(angle)*r;
    image(art::GoldGlow,sunX,sunY,770,spun*.85);
    image(art::Star,sunX,sunY,145,spun*.90);
    flush();
    globe_.ring(renderer_,layout_,j,true,rings);
    fragments(j,true,scatter);
    // The physical cursor changes scale before the UI hands over. Keep the
    // outgoing panel in its own layout until it has faded, in either direction.
    if(ui.onMap() && ui.scenery){controls(ui);return;}
    if(ui.onMap() && j.closeView!=(j.dive>=.5)){
        UI prior=ui;
        prior.trip.closeView=j.dive>=.5;
        if(!prior.trip.closeView && j.departure){
            prior.trip.layer=j.departureLayer;
            prior.trip.showNames=j.departureNames;
        }
        prior.show(prior.trip.closeView?Screen::Provinces:Screen::Rivers,6);
        controls(prior);headline(prior);
    }else{
        controls(ui);headline(ui);
    }
}

void Presentation::cartography(const Journey& j,double amount){
    constexpr std::array conifers{art::Grove0,art::Grove1,art::Grove2,art::Grove3};
    constexpr std::array heath{art::Heath0,art::Heath1,art::Heath2,art::Heath3};
    constexpr std::array hills{art::Peak0,art::Peak1,art::Peak2,art::Peak3};
    constexpr std::array peaks{art::Peak4,art::Peak5,art::Peak6,art::Peak7};
    const auto f=j.frame();
    const auto s=j.globe();
    const double scale=s.scale/1540.,w=layout_.w/layout_.scale/2,h=layout_.h/layout_.scale/2;
    const auto& world=globe_.map();
    for(const auto& mark:world.details){
        const double z=dot(mark.point,f.center());
        if(z<.29)continue;
        const double x=s.x+dot(mark.point,f.right())*s.scale;
        const double y=s.y-dot(mark.point,f.up())*s.scale;
        if(std::abs(x-960)>w+60 || std::abs(y-540)>h+60)continue;
        const auto size=mark.size*std::min(scale,2.65)*(.68+.32*z);
        auto alpha=amount*smooth(.29,.71,z);
        if(j.layer==MapLayer::Relief && mark.kind!=WorldMap::Feature::Wave)
            alpha*=mark.kind==WorldMap::Feature::Wood || mark.kind==WorldMap::Feature::Heath?.30:.62;
        const auto v=mark.variant%4;
        switch(mark.kind){
        case WorldMap::Feature::Wave:
            image(art::Ripple,x,y,size,alpha*(.38+.19*sin(j.skyTime*1.1+v*1.6+x*.006)));break;
        case WorldMap::Feature::Heath:
            image(heath[v],x,y,size,alpha*(.19+.49*smooth(1.,2.,scale)));break;
        case WorldMap::Feature::Wood:{
            const auto growth=smooth(1.55,3.86,scale);
            if(growth>.01){
                const auto cluster=mark.variant;
                const auto scale0=size*(.28+.50*((cluster>>4)&31)/31.);
                const auto angle=((cluster>>9)&255)*(.02454369260617);
                // The smaller clumps follow the direction of each grove
                // instead of repeating a straight row over the whole map.
                const auto grove=[&](double turn,double extent,int off){
                    image(conifers[(v+off)%4],x+scale0*cos(turn),y+scale0*sin(turn)-size*.17,
                          size*extent,alpha*growth*.84);
                };
                if(cluster&4)grove(angle,.56+((cluster>>17)&7)*.036,1);
                if(cluster&8)grove(angle+2.+((cluster>>20)&15)*.12,.68,3);
            }
            image(conifers[v],x,y-size*.27,size,alpha*.88);break;
        }
        case WorldMap::Feature::Crag:image(hills[v],x,y-size*.29,size,alpha*.88);break;
        case WorldMap::Feature::Summit:image(peaks[v],x,y-size*.29,size,alpha);break;
        }
    }
}
void Presentation::warmLettering(){
    // Rasterize the common glyph sizes while creating/resizing the window.
    // No draw call. The first appearance of the panel has no font work.
    UI initial;
    initial.show(Screen::Heavens);
    initial.trip.age=initial.trip.end();
    controls(initial);
    headline(initial);
    initial.show(Screen::Ages,1);
    initial.trip.page=1.;
    ages(initial,1.,true);
    headline(initial);
    initial.show(Screen::Rivers);
    headline(initial);
    initial.show(Screen::Provinces);
    initial.trip.closeView=true;
    headline(initial);
    warmMap();
    batch_.clear();
}
void Presentation::controls(const UI& ui){
    const auto& j=ui.trip;
    const auto& r=j.rules;
    const double a=j.labels()*(1.-smooth(.0,.48,j.page)),d=smooth(.48,1.,j.flight);
    const double story=j.labels()*smooth(.4,1.,j.page);
    const double w=layout_.w/layout_.scale,h=layout_.h/layout_.scale;
    const double margin=(w-1920.)*.5,top=layout_.extra();
    const auto s=j.globe();
    const auto frame=j.frame();
    const bool mineral=ui.selected==5 && a>0;
    const double hints=a*(1-smooth(1.08,1.31,j.orbit.scale));
    auto pin=[&](const WorldMap::Site& site,double width,double alpha,bool ore){
        const auto p=site.point;
        const double k=alpha*smooth(.13,.42,dot(p,frame.center()));
        if(k<.01)return;
        const double x=s.x+s.scale*dot(p,frame.right()),y=s.y-s.scale*dot(p,frame.up());
        if(x< -margin || x>w-margin || y< -top || y>h-top)return;
        image(art::Black,x,y,width*.32,k*.76);
        image(art::GoldGlow,x,y,width*2.54,k*.70);
        image(ore?art::Marker:art::Spark,x,y,width,k);
    };
    if(globe_.ready(r)){
        const auto& map=globe_.map();
        if(mineral)for(auto& site:map.ores)
            if(WorldMap::rich(site,r.resources))pin(site,15+5*site.strength,.97*a,true);
        if(d>0){cartography(j,d);mapScene(ui,d);}
        if(d>.001 && j.geography() && !ui.scenery){
            const double phase=j.closeView?smooth(.48,.98,j.dive):1.-smooth(.0,.46,j.dive);
            if(phase>.001)terrainNames(ui,d*phase);
        }
        if(ui.selected==3 && a>0)for(auto& site:map.volcanoes){
            if(dot(site.point,frame.center())<.25)continue;
            const double x=s.x+s.scale*dot(site.point,frame.right()),y=s.y-s.scale*dot(site.point,frame.up());
            image(art::RedGlow,x,y,68,a);image(art::Fire,x,y,29,a);
        }
    }
    // Keep the step and rating clear even over snow, settlement lights
    // and the lit limb at maximum zoom. Shade the map before the lettering.
    const double header=smooth(3.01,3.96,j.emerge());
    const double contrast=std::max(smooth(1.,1.22,j.orbit.scale),smooth(.0,.36,j.flight));
    if(!ui.scenery)put(art::OrbitShade,960,112.-top,w+2,226,header*mix(.41,1.,contrast));
    if(d>.001){
        if(!ui.scenery)mapControls(ui,d);
        return;
    }
    if(j.labels()<.001)return;
    if(margin>0){
        // Continue the ink colour of the panel into an ultrawide margin.
        auto edge=art::Penumbra;
        edge.width=1;
        put(edge,-margin*.5,540,margin+2,h+2,j.labels());
    }
    put(art::Penumbra,441,540,886,h+2,j.labels());
    if(story>.001)ages(ui,story);
    if(a<.001)return;
    image(art::Heavens,315,111,358,a);
    image(art::WorldSetup,315,190,281,a);
    image(art::Rule,315,227,520,a*.91);
    constexpr std::array names{art::TheSeed,art::Ratio,art::Form,art::Geology,art::Climate,
                                art::Minerals,art::Obliquity};
    constexpr std::array ratio{art::Sea0,art::Sea1,art::Sea2,art::Sea3,art::Sea4,art::Sea5,
                            art::Sea6,art::Sea7,art::Sea8,art::Sea9,art::Sea10};
    constexpr std::array shape{art::Mainlands,art::Isles,art::Fractured};
    constexpr std::array activity{art::Quiet,art::Normal,art::Active};
    constexpr std::array climate{art::Cold,art::Mild,art::Warm};
    constexpr std::array richness{art::Rare,art::Normal,art::Rich};
    constexpr std::array tilt{art::Tilt0,art::Tilt1,art::Tilt2,art::Tilt3,art::Tilt4,art::Tilt5,
        art::Tilt6,art::Tilt7,art::Tilt8,art::Tilt9,art::Tilt10,art::Tilt11,art::Tilt12,art::Tilt13,art::Tilt14,art::Tilt15};
    constexpr std::array digits{art::Digit0,art::Digit1,art::Digit2,art::Digit3,art::Digit4,
                            art::Digit5,art::Digit6,art::Digit7,art::Digit8,art::Digit9};
    const std::array values{art::Digit0,ratio[(r.ocean-35)/5],shape[r.form],activity[r.geology],
                          climate[r.climate],richness[r.resources],tilt[r.tilt/3]};
    const bool selected=ui.screen==Screen::Heavens;
    for(int i=0;i<7;i++){
        const bool hot=selected && ui.selected==i;
        const double row=UI::row(Screen::Heavens,i).y;
        if(hot){
            put(art::GoldGlow,279,row,1420,220,.51*a);
            image(art::Marker,64,row,31,a);
        }
        const double b=hot?a:a*.88;
        const auto name=names[i];
        image(name,91+name.width*.339,row,name.width*.68,b);
        image(art::Less,311,row,29,b*(hot?1.:.65));
        image(art::Arrow,541,row,29,b*(hot?1.:.65));
        if(i==0){
            auto number=j.editing && j.digits?j.draft:r.seed;
            for(int k=7;k>=0;k--){
                const bool empty=j.editing && k<8-j.digits;
                image(digits[number%10],426+18.7*(k-3.5),row,23.5,b*(empty?.33:1.));
                number/=10;
            }
            if(j.editing)put(art::Spark,426,row+24,178,2,a);
        }else image(values[i],426,row,values[i].width*.657,b);
        if(i<6)image(art::Rule,315,row+40.5,520,a*.17);
    }
    image(art::Rule,315,809,520,.86*a);
    for(int i=7;i<=8;i++){
        const auto p=UI::row(Screen::Heavens,i);
        const bool hot=selected && ui.selected==i;
        if(hot)image(art::GoldGlow,p.x,p.y,471,a*.77);
        image(i==7?art::Bare:art::Inked,p.x,p.y,253,a*(hot?1.:.87));
        image(i==7?art::Roll:art::ChooseStory,p.x,p.y-1,194,a);
        if(hot)image(art::Marker,p.x,p.y+52,29,a);
    }
    if(selected && ui.selected==9)put(art::GoldGlow,146,1003,718,169,a*.58);
    image(art::Escape,79,1003,58,a*.84);
    image(art::ToMenu,193,1003,155,a*.97);
    if(j.editing)image(art::SeedGuide,411,1004,266,a*.93);
    if(!globe_.ready(r))image(art::Weaving,1250,1002,211,a);
    else if(mineral){
        image(art::Marker,1155,1002,33,a);
        image(art::OreHint,1255,1002,159,a);
    }else{
        image(art::Drag,1061,1002,44,hints);
        image(art::DragHint,1162,1002,144,hints*.90);
        image(art::Wheel,1289,1002,44,hints);
        image(art::WheelHint,1385,1002,144,hints*.9);
    }
}
}

