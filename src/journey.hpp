#pragma once
#include "tide.hpp"
#include "realms.hpp"
#include "landforms.hpp"
#include "scenarios.hpp"
#include <meridian/planet.hpp>
#include <cstdint>
#include <numbers>
#include <optional>
#include <memory>
#include <span>

namespace mandate {
struct Pos { double x{},y{}; };
struct Framing { double x,y,scale; };

// Cloth texels, common to the two sides of the eclipse and the return flight.
namespace loom {
constexpr double period=5736.,planetX=766.5,planetY=321.5,globeRadius=218.5;
constexpr double focusX=1280.,focusY=505.;
Framing camera(double scrollSeconds);
}

struct WorldRules {
    static constexpr uint32_t initialSeed=4200200,limit=100000000;
    uint32_t seed=initialSeed;
    int ocean=65, form=0, geology=1, climate=1, resources=1, tilt=15;
    bool operator==(const WorldRules&) const = default;
    bool sameTerrain(const WorldRules& b)const{
        return seed==b.seed && ocean==b.ocean && form==b.form && geology==b.geology &&
               climate==b.climate && tilt==b.tilt;
    }
    void roll(){
        // Full period modulo 10^8. Only this explicit command changes the seed.
        seed=uint32_t((seed*1664521ull+1013904223ull)%limit);
    }
    void adjust(int row,int delta){
        switch(row){
        case 0:seed=(seed+limit+delta)%limit;break;
        case 1:ocean=std::clamp(ocean+delta*5,35,85);break;
        case 2:form=(form+3+delta)%3;break;
        case 3:geology=std::clamp(geology+delta,0,2);break;
        case 4:climate=std::clamp(climate+delta,0,2);break;
        case 5:resources=std::clamp(resources+delta,0,2);break;
        case 6:tilt=std::clamp(tilt+delta*3,0,45);break;
        }
    }
};

constexpr double rad=std::numbers::pi/180;
struct Orbit {
    double lon=0,lat=12*rad,scale=1;
    meridian::planet::Frame frame(double tilt) const{
        using namespace meridian::planet;
        Frame f({std::sin(lon)*std::cos(lat),std::sin(lat),std::cos(lon)*std::cos(lat)});
        return f.rotated(f.center(),-tilt*rad);
    }
    void drag(double dx,double dy,double tilt,double radius){
        const double s=std::sin(tilt*rad),c=std::cos(tilt*rad);
        lon-=(dx*c-dy*s)/(radius*std::max(.25,std::cos(lat)));
        lat=std::clamp(lat+(dy*c+dx*s)/radius,-88*rad,88*rad);
    }
};

// Derived from the settlement record. A craft is the knowledge a starting
// party can draw on, not a switch that edits the civilisation's history.
enum class Livelihood { Farming,Canals,Mining,Caravan,Maritime,Count };
enum class Craft { Farming,Canals,Metal,Trade,Sailing,Foraging,Count };
enum class Supply { Grain,Implements,Wells,Mining,Arms,Banks,Count };
struct CultureProfile {
    int id=-1,ports{},roads{},rivers{},sea{},lowlands{},heartRegion=-1,emblem{};
    int foundingSites{},firstYear{};
    std::vector<int> districts,provinces;
    int riverTowns{},mineTowns{},partners{},meanAge{},settlementScale{},exchange{},continuity{};
    int development()const{return settlementScale+exchange+continuity;}
    int level()const{return development()<53?0:development()<61?1:development()<72?2:3;}
    Livelihood type{};
    std::vector<Craft> traditions;
    Craft craft{};
    void characterize(const WorldMap&,int resources);
};
struct Landmark { FreeSite site; };
// The entire decision handed to a future local-site picker. The observed
// state, government and existing population have no part in this choice.
struct Founding {
    Direction point;
    int homeland;
    Craft craft;
    Supply supply;
};
struct Estimate {
    int base{},land{},heritage{},supplies{};
    int score()const{return std::clamp(base+land+heritage+supplies,1,100);}
};

// All speeds are expressed in seconds. Moving between stages does not reset
// the celestial clock or regenerate a world. A reverse trip reuses the pose.
struct Journey {
    WorldRules rules;
    ScenarioId scenario=ScenarioId::HundredRealms;
    Orbit orbit,region,province;
    // A generation stays immutable while it is on screen. Holding a shared
    // snapshot also lets a map click use the very same DEM as the renderer.
    std::shared_ptr<const WorldMap> world;
    std::span<const Country> areas;
    WorldRules areaRules;
    MapLayer layer=MapLayer::Trade,priorLayer=MapLayer::Trade;
    std::vector<CultureProfile> cultures;
    std::vector<int> seals,banners;
    std::optional<FreeSite> site;
    Craft pioneer=Craft::Foraging;
    Supply supply=Supply::Grain;
    std::optional<Landmark> reference;
    bool comparing()const{return reference && site && reference->site.point!=site->point;}
    // A group brings its craft from the departure screen. A site describes
    // the ground only; neither a comparison nor a survey grants allegiance.
    std::optional<FreeSite> departure;
    MapLayer departureLayer{};
    bool departureNames=true;
    int departurePage{};
    bool departureAll{};
    int homeland()const{return closeView && departure?departure->civilization:culture();}
    bool occupied(Direction)const;
    bool occupied()const{return site && occupied(site->point);}
    std::optional<Founding> founding()const{
        if(!closeView || !site || occupied())return {};
        return Founding{target(),homeland(),craft(),supply};
    }
    Orbit beforeHistory{};
    bool sidebar=false;
    std::span<const Craft> crafts()const;
    Craft craft()const;
    Craft craftAt(const FreeSite&)const;
    void changeCraft(int delta);
    void changeSupply(int delta);
    bool remember();
    bool exchangeSites();
    Estimate estimate(const FreeSite&)const;
    int craftEffect(const FreeSite&,Craft)const;
    int supplyEffect(const FreeSite&,Supply)const;
    static constexpr int pageSize=6;
    int featured{},listPage{};
    bool allCultures=false,showNames=true;
    double panel{},waterNotice{};
    // There is one physical cursor, shared between both scales and every
    // layer. The lists are shortcuts to it, never a separate selection.
    bool directory()const{return !closeView && !watching();}
    bool geography()const{return layer==MapLayer::Relief && !watching();}
    int listed()const{return allCultures || !featured?int(cultures.size()):featured;}
    int pages()const{return (listed()+pageSize-1)/pageSize;}
    int rank()const;
    int culture()const{return site?site->civilization:-1;}
    int zone()const{return site?site->province:-1;}
    int localPage{},filter=-1;
    bool byProvince=false;
    std::vector<int> nearby,landmarks;
    const std::vector<int>& districts()const;
    const std::vector<int>& zones()const;
    bool terrainList()const{return closeView && (geography() || (byProvince && culture()<0));}
    int entries()const{return closeView?int((byProvince?zones():districts()).size()):listed();}
    int pageCount()const{return (entries()+pageSize-1)/pageSize;}
    int& pageIndex(){return closeView?localPage:listPage;}
    int pageIndex()const{return closeView?localPage:listPage;}
    void refreshLocal();
    bool observe(int polity);
    bool inspectTown(int index);
    void clearObservation(){area=town=regionFocus=-1;members.clear();}
    void fitGroup();
    void frameCulture(int id);
    int regionFocus=-1;
    std::vector<int> members;
    bool visitZone(int id);
    void revealSelection();
    const Realms& atlas()const;
    const CultureProfile* profile()const;
    void bind(std::shared_ptr<const WorldMap>);
    void chooseCulture(int index,bool center=true);
    bool mark(Direction);
    Direction target()const;
    // Area and town are a map inspection, never part of a founding site.
    int area=-1,town=-1;
    double dive{};
    bool closeView=false;
    double replay=-1.;
    bool paused=false;
    bool watching()const{return replay>=0.;}
    int year()const{return scenarios[size_t(scenario)].year;}
    void viewHistory(){
        wheel.reset();
        glide=1.;
        if(watching()){replay=-1.;layer=priorLayer;region=beforeHistory;zoomTo=region.scale;}
        else{beforeHistory=region;priorLayer=layer;layer=MapLayer::Realms;replay=0.;}
        paused=false;
    }
    void seek(double moment){
        if(watching()){replay=std::clamp(std::round(moment),0.,double(year()));paused=true;}
    }
    Orbit glideFrom{},glideTarget{};
    double glide=1.;
    const Country* country()const{
        return area>=0 && area<int(areas.size()) && rules==areaRules?&areas[area]:nullptr;
    }
    static Orbit lookAt(Direction p,double scale=1.){
        return {std::atan2(p.x,p.z),std::asin(std::clamp(p.y,-1.,1.)),scale};
    }
    void focus(Direction p,double scale=0.){
        wheel.reset();
        glideFrom=closeView?province:region;
        if(scale>0.)zoomTo=scale;
        glideTarget=lookAt(p,zoomTo);glide=0.;
    }
    void approachCountry();
    void retreat();
    double age{},rewind{},skyTime{},page{},flight{},still{},tilt=15;
    bool returning{},ascending{},dragging{},editing{},pending{};
    uint32_t draft{};
    int digits{};
    struct WheelAnchor { Direction location;Pos screen; };
    std::optional<WheelAnchor> wheel;
    Framing from{};
    double targetX{},zoomTo=1;
    double end()const{return rewind+4.;}
    double emerge()const{return age-rewind;}
    double approach()const{return smooth(0.,3.96,emerge());}
    double history()const{return smooth(0.,1.,page);}
    double descent()const{return smooth(0.,1.,flight);}
    double labels()const{return smooth(3.01,3.96,emerge())*(1.-smooth(0.,.42,flight));}
    double words()const{return 1.-smooth(0.,std::min(.53,rewind+.14),age);}
    double exposure()const{return smooth(.9,2.73,emerge());}
    void begin(double scroll){
        const auto saved=rules;
        const auto chosen=scenario;
        *this={};
        rules=saved;scenario=chosen;tilt=rules.tilt;
        setOrigin(scroll);
    }
    void setOrigin(double scroll){
        from=loom::camera(scroll);
        // The following copy is already in view in the gap at the torn end.
        targetX=loom::planetX+(from.x>loom::planetX+loom::period-820.?loom::period:0.);
        const double distance=std::abs(targetX-from.x);
        rewind=.19+1.31*std::min(1.,std::sqrt(distance/3150.));
    }
    void leave(double scroll,bool moving){
        returning=true;dragging=false;
        if(age<rewind)return;
        const double pushed=emerge();
        // Choose a single copy for the whole return, even across the 72 s
        // loop seam. Match the pose the playing score will reach on arrival.
        for(int i=0;i<3;i++){
            setOrigin(scroll+(moving?(pushed+rewind)/2.25:0.));
        }
        age=pushed+rewind;
    }
    Framing cloth(double scroll)const{
        if(age<=0.)return loom::camera(scroll);
        const auto start=from;
        const double dest=targetX;
        const double u=std::clamp(age/rewind,0.,1.);
        // Constant middle velocity with smooth acceleration and braking.
        constexpr double ramp=.245;
        const auto ease=[](double x){return x*x*x*(1.-.5*x);};
        const double k=(u<ramp?ramp*ease(u/ramp):u>1-ramp?
            1-ramp-ramp*ease((1-u)/ramp):u-ramp*.5)/(1-ramp);
        const double pull=std::min(1.,std::abs(start.x-dest)/2300.)*std::pow(std::sin(std::numbers::pi*u),2);
        const double push=smooth(.0,3.06,emerge());
        const double z=mix(start.scale,1.04,k)*(1.-.18*pull)+push*(373./loom::globeRadius-1.04);
        // In the push, move the *projected* woven centre to the orbital centre.
        const double y=loom::planetY+(loom::focusY-mix(479.52,521.,push))/z;
        return {mix(start.x,dest,k)+(loom::focusX-1250.)*push/z,
                mix(start.y,y,k),z};
    }
    static constexpr double provinceRatio=2.14,regionalScale=1540.;
    Framing globe() const{
        const double k=smooth(0.,3.06,emerge()),f=descent();
        const double magnify=mix(1.,orbit.scale,smooth(3.04,4.,emerge()));
        const double r=mix(loom::globeRadius*1.04,373.,k)*magnify*(1.+.072*history());
        const double center=960.+259.*panel;
        return {mix(mix(loom::focusX,1250.,k),center,f),mix(mix(479.52,521.,k),500.,f),
                r*std::pow(regionalScale*region.scale/r,f)*std::pow(provinceRatio*province.scale/region.scale,smooth(0.,1.,dive))};
    }
    meridian::planet::Frame frame()const{
        using namespace meridian::planet;
        auto current=orbit.frame(tilt);
        if(emerge()<3.92){
            // Align a previously tilted/dragged body with the embroidered
            // drawing before the real ring flattens into the cloth.
            const double p=smooth(1.37,3.92,emerge());
            const Orbit fit{p*std::remainder(orbit.lon,2*std::numbers::pi),
                            mix(12*rad,orbit.lat,p),1.};
            return fit.frame(mix(15.,tilt,p));
        }
        if(flight<=0.)return current;
        if(flight>=1.){
            if(dive<=0.)return region.frame(0.);
            if(dive>=1.)return province.frame(0.);
            Camera camera(1000000.,{1920,1080},Lens{},region.frame(0.));
            camera.set_zoom(14.);
            Flight path(camera,province.frame(0.),13.);
            path.sample(camera,smooth(0.,1.,dive));
            return camera.frame();
        }
        // Let the SDK parallel-transport the heading along the short arc,
        // including through the longitude seam.
        Camera camera(1000000.,{1920,1080},Lens{},current);
        camera.set_zoom(14.);
        Flight path(camera,region.frame(0.),13.);
        path.sample(camera,descent());
        return camera.frame();
    }
    void aim(meridian::planet::Vec p){
        wheel.reset();
        region=lookAt(p);
        zoomTo=1.;
    }
    void advance(double dt,bool inHistory){
        page=std::clamp(page+(inHistory?dt/.86:-dt/.64),0.,1.);
        waterNotice=std::max(0.,waterNotice-dt);
        panel=mix(panel,!watching() && sidebar?1.:0.,1.-std::exp(-dt*13.));
        if(panel<.0001)panel=0.;
        if(panel>.9999)panel=1.;
        if(watching() && !paused){
            replay+=dt*year()/11.;
            if(replay>year()+16.)viewHistory();
        }
        const double previous=emerge();
        if(returning)age=std::max(0.,age-2.25*dt);
        else age=std::min(end(),age+dt);
        if(returning)skyTime+=std::clamp((previous-1.2)/2.25,0.,dt);
        else skyTime+=std::clamp(previous+dt-1.2,0.,dt);
        const double zoomEase=1.-std::exp(-dt*15.);
        if(flight==0.)orbit.scale=mix(orbit.scale,zoomTo,zoomEase);
        else if(flight==1. && glide>=1. && dive==(closeView?1.:0.)){
            auto& scale=closeView?province.scale:region.scale;
            scale=mix(scale,zoomTo,zoomEase);
            // A subpixel tail still tells the tile planner we are pulling
            // back. Finish before releasing the wheel's geographic anchor.
            if(std::abs(scale-zoomTo)<1.e-6)scale=zoomTo;
        }
        if(wheel)followWheel();
        if(flight==1.)dive=std::clamp(dive+(closeView?dt/1.36:-dt/.87),0.,1.);
        if(glide<1.){
            auto& pose=closeView?province:region;
            glide=std::min(1.,glide+dt/.69);
            const auto k=smooth(0.,1.,glide);
            pose.lon=glideFrom.lon+k*std::remainder(glideTarget.lon-glideFrom.lon,2*std::numbers::pi);
            pose.lat=mix(glideFrom.lat,glideTarget.lat,k);
            pose.scale=mix(glideFrom.scale,zoomTo,k);
        }
        if(!pending && (flight>0 || ascending))flight=std::clamp(flight+(ascending?-dt/.99:dt/1.78),0.,1.);
        tilt=mix(tilt,rules.tilt,1.-std::exp(-dt*9.));
        still=std::max(0.,still-dt);
        // Integral of smoothstep, so jumps in offline captures and small
        // real-time steps reach the same orientation.
        auto turn=[](double t){
            if(t<1.4)return 0.;
            if(t>3.95)return t-2.675;
            const auto u=(t-1.4)/2.55;
            return 2.55*u*u*u*(1-.5*u);
        };
        const double spin=.018*(turn(previous+dt)-turn(previous))*(1.-.65*history());
        if(!dragging && !returning && flight==0. && !ascending)orbit.lon+=spin*(1-smooth(0.,1.,still));
    }
    void move(double dx,double dy){
        wheel.reset();
        glide=1.;
        if(flight<=0.){clearObservation();site.reset();} // explicit orbital pan chooses a new approach
        auto& view=closeView?province:(flight>=1.?region:orbit);
        view.drag(dx,dy,flight>=1.?0.:tilt,globe().scale);
        still=3.;
    }
    void zoom(double steps){
        wheel.reset();
        const double limit=flight>=1.?(closeView?2.45:1.90):1.57;
        // A wide survey can temporarily frame more ground than the usual
        // wheel limit. Zoom back into it continuously, without a jump.
        const auto lower=closeView?std::min(.70,zoomTo):.70;
        zoomTo=std::clamp(zoomTo*std::exp(.108*steps),lower,limit);still=2.;
    }
    std::optional<Direction> directionAt(Pos at)const;
    void zoomAt(double steps,Pos at);
    void followWheel();
    void beginEdit(){editing=true;draft=0;digits=0;}
    void digit(int n){
        if(!editing)beginEdit();
        if(digits<8){draft=draft*10+n;digits++;}
    }
    void commit(){
        if(editing && digits)rules.seed=draft;
        editing=false;
    }
};

// Project the ring basis once per frame. Its first ellipse is measured in
// the loom plane. The centre of that hand-drawn ellipse is deliberately
// eccentric relative to the circular planet.
struct RingPlane {
    double rise;
    Pos left,front,pole;
    explicit RingPlane(const Journey& trip):rise(smooth(1.29,3.38,trip.emerge())){
        using namespace meridian::planet;
        const auto f=trip.frame();
        const Vec north{0,1,0},east=unit(cross(north,f.center()));
        const auto projected=[&](Vec p){return Pos{dot(p,f.right()),-dot(p,f.up())};};
        left=projected(east);front=projected(cross(east,north));pole=projected(north);
    }
    Pos project(double theta,double radius,double height=0.)const{
        const double u=std::cos(theta),v=std::sin(theta);
        const double x=radius*(left.x*u+front.x*v)+pole.x*height;
        const double y=radius*(left.y*u+front.y*v)+pole.y*height;
        constexpr double c=.96982,s=.24385;
        const double a=u*351.3,b=v*66.1;
        return {mix((13.46+a*c+b*s)/loom::globeRadius,x,rise),
                mix((-9.17-a*s+b*c)/loom::globeRadius,y,rise)};
    }
};
}

