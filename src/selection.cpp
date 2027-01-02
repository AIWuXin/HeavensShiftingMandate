#include "world.hpp"
#include <algorithm>

namespace mandate {
std::optional<Direction> Journey::directionAt(Pos at)const{
    const auto s=globe();
    const auto f=frame();
    const auto x=(at.x-s.x)/s.scale,y=(s.y-at.y)/s.scale;
    const auto zz=1.-x*x-y*y;
    if(zz<0)return {};
    return f.center()*std::sqrt(zz)+f.right()*x+f.up()*y;
}
void Journey::zoomAt(double steps,Pos at){
    // Keep the geography under the pointer stationary through every eased
    // wheel step. The selected gold pin is independent of the zoom pivot.
    if(glide<1.){glide=1.;zoomTo=closeView?province.scale:region.scale;}
    zoom(steps);
    if(flight!=1. || ascending || watching() || dragging)return;
    if(const auto point=directionAt(at))wheel=WheelAnchor{*point,at};
}
void Journey::followWheel(){
    if(flight!=1. || ascending || watching() || glide<1.){wheel.reset();return;}
    auto& view=closeView?province:region;
    const auto s=globe();
    const auto p=wheel->location;
    const double x=(wheel->screen.x-s.x)/s.scale,y=(s.y-wheel->screen.y)/s.scale;
    const double zz=1.-x*x-y*y;
    // At the limb or across a pole a north-up projection may have no
    // solution. Retain the current heading instead of flipping the globe.
    if(zz<.045 || p.y*p.y+x*x>.998){wheel.reset();return;}
    const double z=std::sqrt(zz);
    const auto lat=std::asin(p.y/std::sqrt(1.-x*x))-std::atan2(y,z);
    const auto lon=std::atan2(p.x,p.z)-std::atan2(x,z*std::cos(lat)-y*std::sin(lat));
    const auto turn=std::remainder(lon-view.lon,2.*std::numbers::pi);
    if(std::abs(lat)<88*rad && std::abs(turn)<.8){view.lat=lat;view.lon+=turn;}
    else wheel.reset();
    if(std::abs(view.scale-zoomTo)<1.e-8)wheel.reset();
}

const Realms& Journey::atlas()const{return world->realms(rules.resources);}

int Journey::rank()const{
    if(culture()<0)return -1;
    for(int i=0;i<int(cultures.size());i++)if(cultures[i].id==culture())return i;
    return -1;
}
const CultureProfile* Journey::profile()const{
    const int i=rank();
    return i>=0?&cultures[i]:nullptr;
}
void Journey::revealSelection(){
    const int i=rank();
    if(i<0)return;
    if(i>=listed())allCultures=true;
    listPage=i/pageSize;
}
const std::vector<int>& Journey::districts()const{
    if(const auto* g=profile())return filter<0?g->districts:atlas().provinces[filter].members;
    return nearby;
}
const std::vector<int>& Journey::zones()const{
    if(!terrainList())if(const auto* g=profile())return g->provinces;
    return landmarks;
}
void Journey::refreshLocal(){
    if(!site)return;
    if(geography())byProvince=true;
    const auto p=target();
    if(culture()<0 || geography()){
        filter=-1;nearby.clear();landmarks.clear();
        // Include independent seats and frontier neighbours of any culture.
        // The list describes proximity. It does not confer ownership.
        std::vector<std::pair<double,int>> sorted;
        std::vector<double> distance(areas.size(),2.);
        for(int t=0;t<int(atlas().towns.size());t++){
            if(atlas().affiliation[t]<0)continue;
            auto& best=distance[atlas().affiliation[t]];
            best=std::min(best,-dot(p,atlas().towns[t].point));
        }
        for(int i=0;i<int(areas.size());i++)
            if(distance[i]<=-std::cos(15.*rad) || site->partner==i || area==i)sorted.emplace_back(distance[i],i);
        std::sort(sorted.begin(),sorted.end());
        for(auto item:sorted)nearby.push_back(item.second);
        const auto& land=world->landforms;
        sorted.clear();
        for(int k:land.priority){
            const double near=dot(p,land.regions[k].anchor);
            if(k==site->region || near>=std::cos(21.*rad))sorted.emplace_back(k==site->region?-2.:-near,k);
        }
        std::sort(sorted.begin(),sorted.end());
        for(auto item:sorted)landmarks.push_back(item.second);
    }else if(zone()!=filter)filter=-1;
    const auto& list=byProvince?zones():districts();
    const auto id=byProvince?(terrainList()?site->region:zone()):area;
    const auto match=std::find(list.begin(),list.end(),id);
    localPage=match==list.end()?0:int(match-list.begin())/pageSize;
}
bool Journey::mark(Direction p){
    if(!world || rules!=areaRules)return false;
    auto chosen=inspect(*world,p,rules.resources);
    if(!chosen){waterNotice=1.65;return false;}
    const int old=culture();
    clearObservation();
    site=chosen;waterNotice=0.;
    if(old!=culture()){
        filter=-1;byProvince=closeView && geography();
        if(!closeView)revealSelection();
    }
    if(closeView)refreshLocal();
    return true;
}
bool Journey::occupied(Direction p)const{
    // No inferred border or exclusion radius. Only the settlement anchors
    // themselves are occupied at this scale. A precise camp comes later.
    for(const auto& t:atlas().towns)if(dot(t.point,p)>1.-1e-12)return true;
    return false;
}
void Journey::approachCountry(){
    if(!site || closeView)return;
    departure=site;departureLayer=layer;departureNames=showNames;
    departurePage=listPage;departureAll=allCultures;
    clearObservation();
    wheel.reset();closeView=true;glide=1.;dragging=false;waterNotice=0.;
    const auto* home=profile();
    layer=home && !home->districts.empty()?MapLayer::Realms:MapLayer::Relief;
    province=lookAt(target(),std::clamp(region.scale*.83,.70,1.15));
    zoomTo=province.scale;
    byProvince=geography();filter=-1;localPage=0;refreshLocal();
}
void Journey::retreat(){
    wheel.reset();clearObservation();
    closeView=false;dragging=false;glide=1.;zoomTo=region.scale;waterNotice=0.;
    if(departure){
        site=departure;layer=departureLayer;showNames=departureNames;
        listPage=departurePage;allCultures=departureAll;departure.reset();
    }
    byProvince=false;filter=-1;
}

// Enclose associated settlements in a common north-up spherical frame.
// Average unit vectors, never longitudes (a group can straddle the seam).
static Orbit fitted(std::span<const Direction> pts,double radius,double maximum){
    Direction axis{};
    for(auto p:pts)axis=axis+p;
    axis=dot(axis,axis)>1.e-8?unit(axis):pts.front();
    double best=0.;Direction center=axis;
    for(int pass=0;pass<5;pass++){
        const meridian::planet::Frame f(axis);
        double l=0.,r=0.,t=0.,b=0.;
        for(const auto p:pts){
            l=std::min(l,dot(p,f.right()));r=std::max(r,dot(p,f.right()));
            t=std::min(t,dot(p,f.up()));b=std::max(b,dot(p,f.up()));
        }
        const auto scale=std::min({maximum,520./(radius*std::max({.001,-l,r})),
                                        225./(radius*std::max({.001,-t,b}))});
        if(scale>best){best=scale;center=axis;}
        axis=unit(axis+f.right()*((l+r)*.5)+f.up()*((b+t)*.5));
    }
    return Journey::lookAt(center,std::max(1.e3/radius,best));
}
void Journey::frameCulture(int id){
    if(id<0)return;
    std::vector<Direction> pts{target()};
    for(size_t i=0;i<atlas().towns.size();++i){
        const auto p=atlas().towns[i].point;
        if(atlas().affiliation[i]>=0 && areas[atlas().affiliation[i]].civilization==id && dot(target(),p)>.83)pts.push_back(p);
    }
    const auto frame=fitted(pts,regionalScale,1.);
    focus(frame.frame(0.).center(),std::max(.70,frame.scale));
}
void Journey::fitGroup(){
    if(members.empty())return;
    std::vector<Direction> pts;
    for(auto i:members)pts.push_back(atlas().towns[i].point);
    const auto frame=fitted(pts,regionalScale*provinceRatio,1.32);
    focus(frame.frame(0.).center(),frame.scale);town=-1;
}
bool Journey::observe(int polity){
    if(!closeView || polity<0 || polity>=int(areas.size()) || areas[polity].wild())return false;
    clearObservation();area=polity;
    const auto& data=atlas();
    for(int i=0;i<int(data.towns.size());++i)if(data.affiliation[i]==area)members.push_back(i);
    std::stable_sort(members.begin(),members.end(),[&](int a,int b){
        const auto seat=areas[area].town;
        if((a==seat)!=(b==seat))return a==seat;
        return data.towns[a].population>data.towns[b].population;
    });
    fitGroup();
    return true;
}
bool Journey::inspectTown(int index){
    if(!closeView || index<0 || index>=int(members.size()))return false;
    town=members[index];
    focus(atlas().towns[town].point,1.72);return true;
}
bool Journey::visitZone(int id){
    if(!closeView || std::find(zones().begin(),zones().end(),id)==zones().end())return false;
    const bool outer=terrainList();
    clearObservation();localPage=0;
    if(outer){
        regionFocus=id;
        focus(world->landforms.regions[id].anchor,1.36);
    }else{
        byProvince=false;filter=id;
        const auto& z=atlas().provinces[id];
        std::vector<Direction> centers;
        for(int member:z.members)centers.push_back(areas[member].point);
        const auto frame=fitted(centers,regionalScale*provinceRatio,1.1);
        focus(frame.frame(0.).center(),frame.scale);
    }
    return true;
}
void Journey::chooseCulture(int index,bool center){
    if(closeView || index<0 || index>=int(cultures.size()))return;
    const auto& g=cultures[index];
    const auto& seat=areas[g.districts.front()];
    // Both the map label and the register take an explicit choice to the
    // same heartland, even if the initial orbital approach was far away.
    // Prefer nearby vacant land that really is part of this culture.
    bool found=false;
    for(int k=0;k<seat.originCount && !found;k++){
        const auto p=seat.origins[k].point;
        found=!occupied(p) && mark(p) && culture()==g.id;
    }
    if(!found)mark(seat.point);
    revealSelection();
    if(center)frameCulture(g.id);
}
Direction Journey::target()const{
    return site?site->point:region.frame(0.).center();
}
void Journey::bind(std::shared_ptr<const WorldMap> snapshot){
    const bool same=world && rules==areaRules && site;
    const auto previous=rules.sameTerrain(areaRules)?site:std::nullopt;
    const auto heading=previous?previous->point:orbit.frame(tilt).center();
    world=std::move(snapshot);
    const auto& census=atlas();
    areas=census.countries;
    areaRules=rules;
    departure.reset();clearObservation();glide=1.;dive=0.;closeView=false;replay=-1.;waterNotice=0.;
    if(!same){
        reference.reset();
        if(!previous){pioneer=Craft::Foraging;supply=Supply::Grain;}
        cultures.clear();
        cultures.resize(census.civilizations.size());
        listPage=0;featured=0;allCultures=false;showNames=true;
        for(int i=0;i<int(cultures.size());i++){
            const auto& group=census.civilizations[i];
            auto& entry=cultures[i];
            entry.id=i;
            entry.firstYear=census.years;
            entry.heartRegion=world->landforms.at(WorldMap::address(census.towns[group.heart].point));
            if(group.major())++featured;
        }
        for(int i=0;i<int(areas.size());i++){
            const auto& a=areas[i];
            if(a.civilization<0)continue;
            auto& entry=cultures[a.civilization];
            entry.districts.push_back(i);
            entry.ports+=a.ports;entry.lowlands+=a.lowlands;
            entry.firstYear=std::min(entry.firstYear,a.firstYear);
        }
        for(int i=0;i<int(census.towns.size());i++){
            const int id=areas[census.affiliation[i]].civilization;
            if(id>=0 && !census.towns[i].firstYear)cultures[id].foundingSites++;
        }
        // Count a shared trade leg once, even if both of its ends are in
        // the same civilisation. A town's road to its quay is not a second
        // overland trade partner.
        for(const auto& path:census.ways){
            if(path.b<0 && path.mode==Passage::Road)continue;
            const int a=areas[census.affiliation[path.a]].civilization;
            const int b=path.b<0?-1:areas[census.affiliation[path.b]].civilization;
            auto visit=[&](int id){
                if(id<0)return;
                auto& c=cultures[id];
                if(path.mode==Passage::Sea)c.sea++;
                else if(path.mode==Passage::River)c.rivers++;
                else c.roads++;
            };
            visit(a);if(a!=b)visit(b);
        }
        for(int i=0;i<int(census.provinces.size());i++)
            cultures[census.provinces[i].civilization].provinces.push_back(i);
        for(auto& c:cultures){
            c.lowlands/=int(c.districts.size());
            c.characterize(*world,rules.resources);
            const int heart=census.civilizations[c.id].heart;
            std::stable_sort(c.districts.begin(),c.districts.end(),[&](int a,int b){
                if((areas[a].town==heart)!=(areas[b].town==heart))return areas[a].town==heart;
                return areas[a].people>areas[b].people;
            });
        }
        std::stable_sort(cultures.begin(),cultures.end(),[&](auto& a,auto& b){
            if(census.civilizations[a.id].major()!=census.civilizations[b.id].major())
                return census.civilizations[a.id].major();
            return census.civilizations[a.id].people>census.civilizations[b.id].people;
        });
        // Distinct silhouettes on each page, regardless of name collisions.
        std::array<bool,8> motifs{};
        // A seat keeps its device on the map, in the full register and in
        // the province subset. Provinces use the taller hanging banners.
        seals.resize(areas.size());
        banners.resize(census.provinces.size());
        for(int i=0;i<int(areas.size());i++)seals[i]=(areas[i].name*11+i)%16;
        const auto devices=[&](const std::vector<int>& ids,std::vector<int>& shapes,int seed){
            for(int n=0;n<int(ids.size());n++)
                shapes[ids[n]]=(seed+n*5)%16;
        };
        for(int i=0;i<int(cultures.size());i++){
            if(i%pageSize==0)motifs.fill(false);
            auto& c=cultures[i];
            const int name=census.civilizations[c.id].name;
            int shape=(name*13+name/48*7)%16;
            while(motifs[shape%8])shape=(shape+5)%16;
            motifs[shape%8]=true;c.emblem=shape;
            devices(c.districts,seals,name*11+3);
            devices(c.provinces,banners,name*7);
        }
        clearObservation();site.reset();filter=-1;byProvince=false;localPage=0;
        layer=MapLayer::Trade;
        const int suggested=census.recommend(heading);
        if(previous)mark(previous->point);
        if(!site && !cultures.empty()){
            const int group=suggested>=0?areas[suggested].civilization:-1;
            int choice=0;
            for(int i=0;i<listed();i++)if(cultures[i].id==group)choice=i;
            chooseCulture(choice,false);
            if(group>=0 && culture()==group){
                const auto& a=areas[suggested];
                mark(a.origins[0].point);
                if(culture()!=group)mark(a.point);
            }
        }
        if(!site){
            layer=MapLayer::Relief;
            const auto& land=world->landforms;
            if(suggested>=0)mark(areas[suggested].point);
            else if(!land.priority.empty())mark(land.regions[land.priority.front()].anchor);
        }
    }
    panel=0.;
    revealSelection();
    if(site)aim(target());
}
}
