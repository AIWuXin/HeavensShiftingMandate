#include "world.hpp"
#include <algorithm>
#include <cmath>

namespace mandate {
namespace {
using namespace meridian::planet;
constexpr int nx=WorldMap::poolWidth,ny=WorldMap::poolHeight;
int bucket(Direction p){
    const int k=WorldMap::address(p);
    return (k/WorldMap::width*ny/WorldMap::height)*nx+(k%WorldMap::width)*nx/WorldMap::width;
}
int percent(double fraction){
    return std::clamp(int(std::lround(fraction*100.)),0,100);
}
bool onLand(const WorldMap& world,Direction point){
    // The interpolated shoreline can cross a source texel. Away from
    // mixed cells skip the more expensive sub-pixel relief calculation.
    const int k=WorldMap::address(point);
    const int x=k%WorldMap::width,y=k/WorldMap::width;
    for(int v=std::max(0,y-1);v<=std::min(y+1,WorldMap::height-1);v++){
        for(int u=x-1;u<=x+1;u++){
            if(!world.metres[v*WorldMap::width+(u&(WorldMap::width-1))])
                return world.ground(point).elevation>0;
        }
    }
    return true;
}
}

void WorldMap::indexWater(){
    catchments.clear();catchments.resize(nx*ny);
    for(int k=0;k<int(streams.size());k++)catchments[bucket(streams[k].a)].push_back(k);
    for(int k=0;k<int(tributaries.size());k++)catchments[bucket(tributaries[k].a)].push_back(-1-k);
}

void WorldMap::nearestWater(FreeSite& site)const{
    auto& r=site.resources;
    const auto p=site.point;
    r.water=r.rain<30?Water::Scarce:Water::Rain;
    if(site.ground==Ground::Snow){r.water=Water::Frozen;return;}
    const int base=bucket(p),ix=base%nx,iy=base/nx;
    // Buckets are much wider than the longest reach plus the survey radius.
    // Grow the longitude span towards the poles and visit each bucket once.
    const double lat=std::asin(std::clamp(std::abs(p.y),0.,1.));
    const double span=2.2*rad;
    const auto lng=std::asin(std::min(1.,std::sin(span)/std::max(.0001,std::cos(lat))));
    const int columns=lat+span>=std::numbers::pi*.5?nx/2:int(std::ceil(lng/(2*std::numbers::pi/nx)));
    double best=2.*(1.-std::cos(Resources::waterRadius*rad));
    float flow=0;
    for(int y=std::max(0,iy-1);y<=std::min(ny-1,iy+1);y++){
        for(int x=ix-columns;x<=ix+std::min(columns,nx-1-columns);x++){
            for(int key:catchments[y*nx+((x+nx)%nx)]){
                const auto& segment=key<0?tributaries[-1-key]:streams[key];
                const auto offset=p-segment.a;
                if(dot(offset,offset)>.0015)continue;
                const auto line=segment.b-segment.a;
                const double t=std::clamp(dot(offset,line)/std::max(1.e-18,dot(line,line)),0.,1.);
                const auto q=unit(segment.a+line*t);
                const double d=dot(q-p,q-p);
                if(d>best || (d==best && segment.discharge<=flow))continue;
                // Do not borrow drinking water from a river across a strait,
                // or from the part of its stroke painted offshore.
                if(!onLand(*this,q))continue;
                bool crosses=false;
                const auto steps=int(std::ceil(std::sqrt(d)/(.08*rad)));
                for(int n=1;n<steps;n++)if(!onLand(*this,unit(p*double(steps-n)+q*double(n)))){
                    crosses=true;break;
                }
                if(crosses)continue;
                best=d;flow=segment.discharge;
                r.source=q;
                r.water=key<0?Water::Brook:flow<150?Water::Stream:Water::River;
            }
        }
    }
    if(!flow)return;
    r.waterDistance=2.*std::asin(.5*std::sqrt(best))/rad;
    // Relative height above this particular river distinguishes a terrace
    // from the adjacent floodplain, even at the same global elevation.
    const double lift=std::max(0.,site.metres-double(ground(r.source).elevation));
    r.flood=percent(std::clamp(.11+flow/205.,0.,1.)*
        std::max(0.,1.-r.waterDistance/.88)*std::max(0.,1.-lift/75.));
}

int assessLand(const WorldMap& m,FreeSite& site,int pixel,int resources,int wood,int land,int total){
    auto& r=site.resources;
    r.woods=std::min(100-site.arable,percent(double(wood)/std::max(1,land)));
    r.shore=percent(1.-double(land)/total);
    const auto weather=m.climate[pixel];
    const auto temp=1.8*weather.heat/255.-.4+(int(m.metres[pixel])-site.metres)*.000084;
    r.heat=percent(temp);
    r.rain=percent(1.4*weather.rain/255.);
    m.nearestWater(site);
    // Twelve equal parts of a year. Estimate the usable season from the
    // generated heat field, axial tilt and supply of freshwater.
    const double swing=.025+.011*m.rules.tilt*std::abs(site.point.y);
    for(int month=0;month<12;month++){
        const double t=temp+swing*std::cos(month*2*std::numbers::pi/12.);
        const int need=t>.86?34:t>.70?22:13;
        if(site.ground!=Ground::Snow && t>=.39 && t<1.08 && (r.flowing() || r.rain>=need))++r.season;
    }
    const auto& atlas=m.realms(resources);
    double pressure=0.;
    for(const auto& a:atlas.countries){
        if(a.wild())continue;
        const double cosD=dot(a.point,site.point);
        if(cosD<std::cos(8.*rad))continue;
        ++r.neighbours;
        pressure+=std::min(1.,a.people/80000.)*std::max(0.,(cosD-std::cos(8.*rad))/(1.-std::cos(8.*rad)));
    }
    r.competition=percent(pressure*.85);
    const double isolation=site.access==Access::Isolated?.59:site.access==Access::Remote?.32:
                           site.access==Access::Frontier?.12:0.;
    r.beasts=percent(.06+isolation+.0044*r.woods-.003*r.competition);
    const int drought=r.water==Water::Scarce?9:r.water==Water::Frozen?5:r.water==Water::Rain?2:0;
    const int shortSeason=std::max(0,8-r.season);
    const int flood=r.flood/11,beasts=r.beasts/15;
    int worst=2;
    const auto issue=[&](Hazard risk,int severity){
        if(severity>worst){r.risk=risk;worst=severity;}
    };
    issue(Hazard::Flood,flood);
    issue(Hazard::Dry,drought);
    issue(Hazard::ShortSeason,shortSeason);
    issue(Hazard::Beasts,beasts);
    issue(Hazard::Steep,site.metres/480);
    issue(Hazard::Pressure,r.competition/15+(site.access==Access::Market?2:0));
    issue(Hazard::Remote,site.access==Access::Isolated?5:site.access==Access::Remote?3:0);
    const int supply=r.water==Water::River?5:r.water==Water::Stream?4:r.water==Water::Brook?3:0;
    return drought+shortSeason+flood+beasts+r.competition/30-supply-(r.woods>=28?2:0)-std::max(0,r.kinds()-1);
}
}
