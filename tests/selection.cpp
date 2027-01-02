#include "menu.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>

namespace {
using namespace mandate;
using meridian::planet::dot;
using meridian::planet::length;
using Snapshot=std::shared_ptr<const WorldMap>;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
UI launch(const Snapshot& world,int resources){
    UI ui;
    ui.advance(duration+53.);ui.activate();ui.advance(6.);
    ui.trip.rules=world->rules;ui.trip.rules.resources=resources;
    ui.select(8);ui.activate();ui.advance(1.);
    require(ui.activate()==Action::Land,"departure");
    ui.trip.bind(world);ui.advance(2.);
    return ui;
}
void inspectLand(const WorldMap& m,bool verbose){
    const auto& land=m.landforms;
    std::set<std::pair<int,int>> names;
    std::array<int,size_t(Terrain::Count)> counts{};
    std::array<double,size_t(Terrain::Count)> areas{};
    const auto relief=m.hypsometry();
    int active=0,features=0;
    for(int i=0;i<int(land.regions.size());i++){
        const auto& region=land.regions[i];
        const int p=WorldMap::address(region.anchor);
        require(m.metres[p]>0 && land.at(p)==i,"geographic anchor is a member and on land");
        require(region.extent>0. && region.peak>=m.metres[p] && region.floor<=m.metres[p],"range of heights");
        require(region.name>=0 && region.name<Realms::nameCount,"geographic glyphs");
        require(names.emplace(int(region.kind),region.name).second,"unique natural names");
        counts[int(region.kind)]++;areas[int(region.kind)]+=region.extent;
        if(std::sqrt(region.extent)*rad*1540>=99.)active++;
        for(const auto& edge:region.outline){
            require(length(edge[0]-edge[1])<.024,"no long edges crossing longitude seam");features++;
        }
    }
    require(features>0 && active>0,"visible contours and labels");
    int samples=0,remote=0,coast=0;
    for(int p=0;p<WorldMap::size;p++){
        const int height=m.metres[p];
        if(!height){require(relief[p]<16,"ocean classified as sea");continue;}
        const int z=land.at(p);
        require(z>=0 && z<int(land.regions.size()),"every land texel has a named area");
        const int bank=height<200?1:height<400?2:height<750?3:height<1250?4:height<2000?5:height<3000?6:7;
        require(relief[p]/16==bank,"colour scale matches actual height");
        if(p%1693 && p%WorldMap::width!=0 && p%WorldMap::width!=WorldMap::width-1)continue;
        const auto q=WorldMap::sample(p%WorldMap::width,p/WorldMap::width);
        const auto place=inspect(m,q,m.rules.resources);
        require(place && place->point==q && place->metres==height && place->region==z,"free site is not snapped");
        require(place->arable>=0 && place->arable<=100 && place->ore>=0,"valid terrain indicators");
        require((place->partner<0)==(place->access==Access::Isolated),"access classified by travel");
        if(place->partner>=0)require(!m.realms().countries[place->partner].wild(),"market is inhabited");
        if(m.realms().reachable(q)<0)remote++;
        if(m.cover[p]==WorldMap::Cover::Shore)coast++;
        samples++;
    }
    require(samples>50 && remote>0,"remote terrain also selectable");
    if(verbose){
        std::printf("%08u: %zu regions, %d visible at base scale, %d shore / %d remote / %d samples\n",
            m.rules.seed,land.regions.size(),active,coast,remote,samples);
        for(int k=0;k<int(counts.size());k++)std::printf("  landform %2d: %3d   %7.1f sq deg\n",k,counts[k],areas[k]);
    }
}
void terrainDetail(const WorldMap& m,const WorldMap& duplicate){
    using namespace meridian::planet;
    int varied=0,subpixel=0;
    for(int k=0;k<WorldMap::size;k++){
        const auto p=WorldMap::sample(k%WorldMap::width,k/WorldMap::width);
        const auto base=m.ground(p);
        require(base.pixel==k && std::lround(base.elevation)==m.metres[k],"terrain preserves all survey nodes");
        if(!base.elevation || k%797!=0)continue;
        Frame frame(p);
        const auto q=unit(p+frame.up()*.0011);
        const auto fine=m.ground(q),repeated=duplicate.ground(q);
        require(fine.pixel==repeated.pixel && fine.elevation==repeated.elevation &&
            fine.material==repeated.material && fine.texture==repeated.texture && fine.cover==repeated.cover,
            "terrain is independent of resources and sampling order");
        if(!fine.elevation)continue;
        subpixel++;
        if(std::abs(fine.elevation-base.elevation)>.5f)varied++;
        const auto pin=inspect(m,q,1);
        require(pin && pin->point==q && pin->metres==std::lround(fine.elevation) && pin->region==m.landforms.at(fine.pixel),
            "inspection and rendering agree between survey nodes");
    }
    require(subpixel>400 && varied>subpixel*.70,"new relief between existing samples");
    for(int lat=-89;lat<=89;lat++){
        const auto v=Orbit{std::numbers::pi,lat*rad}.frame(0.).center();
        const auto x=m.ground(unit(v+Vec{1.e-10,0,0})),y=m.ground(unit(v-Vec{1.e-10,0,0}));
        require(std::abs(x.elevation-y.elevation)<.12 && std::abs(x.coast-y.coast)<.0001,
                "same relief across longitude seam");
    }
}

void checkSelection(const Snapshot& world,int resources,bool verbose){
    auto ui=launch(world,resources);
    auto& j=ui.trip;
    const auto& atlas=j.atlas();
    const auto& land=world->landforms;
    const auto people=atlas.people;
    const int count=int(j.cultures.size());
    require(j.directory() && j.site && !j.country() && j.cultures.size()==atlas.civilizations.size(),"one physical cursor at entry");
    const auto prior=j.target();
    auto click=[&](int id){
        const auto p=ui.mapAt(id);
        if(ui.hit(p)!=id)std::fprintf(stderr,"hit expected %d, received %d at (%.0f,%.0f) step %d\n",id,ui.hit(p),p.x,p.y,ui.step());
        require(ui.hit(p)==id,"control can be clicked at drawn location");
        return ui.click(p);
    };
    auto directory=[&]{
        if(ui.folio!=Folio::Directory)click(UI::indexButton);
        require(ui.folio==Folio::Directory,"expand directory");
    };
    auto row=[&](int index){
        directory();
        require(index>=0 && index<j.entries(),"valid directory index");
        while(j.pageIndex()<index/Journey::pageSize)click(UI::nextPage);
        while(j.pageIndex()>index/Journey::pageSize)click(UI::prevPage);
        require(click(UI::firstCulture+index%Journey::pageSize)==Action::Accept,"directory row actionable");
        ui.advance(.75);
    };
    auto descend=[&]{
        const auto point=j.target();
        const int burden=j.site->burden;
        click(6);ui.advance(1.5);
        require(ui.step()==4 && j.closeView && dot(j.frame().center(),point)>.999999 &&
                j.target()==point && j.site->burden==burden,"continuous descent to same site");
    };
    auto ascend=[&]{
        const auto point=j.departure->point;const auto layer=j.departureLayer;
        if(ui.folio!=Folio::Map)ui.back();
        ui.back();ui.advance(1.);
        require(ui.step()==3 && j.directory() && j.target()==point && !j.country() && j.layer==layer,"return to original starting point and layer");
    };
    auto freeChoice=[&](Direction point){
        require(j.mark(point) && j.target()==point && !j.country() && j.members.empty(),"free cursor releases polity");
        const auto here=inspect(*world,point,resources);
        require(here && j.site->burden==here->burden && j.culture()==here->civilization &&
            j.zone()==here->province,"free cursor uses local survey");
    };
    if(count){
        require(j.rank()>=0 && j.rank()<j.listed() && j.listPage==j.rank()/Journey::pageSize,"selected culture visible at entry");
        int last=INT_MAX,featured=0;bool major=true;
        std::set<int> seen;
        for(int i=0;i<count;i++){
            const auto& profile=j.cultures[i];
            const auto& group=atlas.civilizations[profile.id];
            require(group.major()==(group.towns>=12),"major based on connected settlement count");
            if(major && !group.major()){major=false;last=INT_MAX;}
            require(group.major()==major && group.people<=last,"primary then secondary, descending population");last=group.people;
            featured+=group.major();
            require(profile.districts.size()==size_t(group.states) && !profile.provinces.empty(),"list all polities and provinces");
            require(j.areas[profile.districts.front()].town==group.heart,"principal seat");
            require(profile.heartRegion==land.at(WorldMap::address(atlas.towns[group.heart].point)),"capital on same land");
            int population=0,settlements=0,states=0;
            for(const int id:profile.provinces){
                const auto& zone=atlas.provinces[id];
                require(zone.civilization==profile.id && !zone.members.empty() && zone.seat==zone.members.front(),"zone centre");
                int pop=0,towns=0;
                for(int district:zone.members){
                    const auto& a=j.areas[district];
                    require(!a.wild() && a.civilization==profile.id && a.province==id && seen.insert(district).second,
                            "exclusive province membership");
                    pop+=a.people;towns+=a.towns;states++;
                }
                require(pop==zone.people && towns==zone.towns,"province totals");
                population+=pop;settlements+=towns;
            }
            require(population==group.people && settlements==group.towns && states==group.states,"civilisation totals");
            if(verbose)std::printf("  %d  name %d  pop %d, %zu zones %d states %d towns %d ports\n",
                i,group.name,group.people,profile.provinces.size(),group.states,group.towns,profile.ports);
            if(verbose)std::printf("  type=%d  level=%d (%d+%d+%d) towns=%d low=%d rivers=%d mines=%d ports=%d ways=[%d,%d,%d] pairs=%d age=%d\n",
                int(profile.type),profile.level(),profile.settlementScale,profile.exchange,profile.continuity,group.towns,
                profile.lowlands,profile.riverTowns,profile.mineTowns,profile.ports,profile.roads,profile.rivers,
                profile.sea,profile.partners,profile.meanAge);
        }
        require(j.featured==featured && j.listed()==(featured?featured:count),"main list threshold");
        directory();if(featured && featured<count)click(UI::allTab);
        require(j.listed()==count && j.target()==prior,"showing minorities leaves pin alone");
        for(int index=0;index<count;index++){
            row(index);
            require(j.rank()==index && j.profile() && !j.country(),"choose culture, not a state");
            const auto& profile=*j.profile();
            require(!j.observe(profile.districts.front()) && ui.optionCount()==0,"state choice reserved for the next scale");
            descend();
            require(!j.byProvince && j.filter<0 && j.districts()==profile.districts && j.zones()==profile.provinces,"show all local seats");
            for(int k=0;k<int(profile.provinces.size());k++){
                const int id=profile.provinces[k];
                const auto& z=atlas.provinces[id];
                auto saved=j.target();directory();click(UI::allTab);
                require(j.byProvince && j.target()==saved,"list provinces without moving pin");
                row(k);
                require(j.filter==id && j.target()==saved && !j.byProvince && !j.country() && j.districts()==z.members,
                        "inspect province and restrict list to members");
                for(int n=0;n<int(z.members.size());n++){
                    row(n);
                    const auto& state=j.areas[z.members[n]];
                    require(j.country()==&state && j.target()==saved && j.filter==id,"browse state without moving");
                    require(j.members.size()==size_t(state.towns) && j.members.front()==state.town,"complete group, centre first");
                    for(const auto member:j.members)require(atlas.affiliation[member]==j.area,"every association reversible");
                    click(UI::firstCulture+std::min(1,state.towns-1));ui.advance(.85);
                    require(j.town>=0 && j.target()==saved && j.occupied(atlas.towns[j.town].point),"inspect an occupied settlement");
                    ui.back();require(j.town<0 && j.country()==&state,"one level up");
                    for(int t=0;t<ui.optionCount();++t)require(!j.occupied(ui.outskirt(t)->point),"only new land");
                    if(ui.optionCount()){
                        click(UI::nearButton);ui.back();
                        require(!ui.chooser && j.target()==saved && j.area==z.members[n],"cancel an outlying location");
                    }
                    ui.back();
                    require(!j.country() && j.target()==saved && ui.folio==Folio::Directory,"back to province");
                }
                saved=j.target();click(UI::majorTab);
                require(!j.byProvince && j.filter<0 && j.target()==saved && j.districts()==profile.districts,"return to complete list");
            }
            freeChoice(j.target());
            require(j.culture()==profile.id && ui.optionCount()==0,"free choice even on a capital");
            ascend();
        }
        if(featured && featured<count){
            const auto saved=j.target();directory();click(UI::majorTab);
            require(j.listed()==featured && j.listPage==0 && j.target()==saved,"filter without replacing custom selection");
        }
    }else require(!j.entries() && j.rank()<0 && j.geography(),"no invented civilisation when none emerged");
    if(ui.dock())ui.back();
    freeChoice(prior);
    ui.centerPlace();ui.advance(.75);
    for(int layer=0;layer<3;layer++){
        click(1+layer);
        require(int(j.layer)==layer && j.target()==prior,"same cursor on every layer");
        freeChoice(prior);
    }
    click(1);
    for(const auto& l:{Layout(1600,900),Layout(1024,768),Layout(3440,1440)}){
        const auto pins=ui.pins(l.extra(),l.margin());
        for(const auto& pin:pins){
            for(const double dx:{-89.,0.,89.})for(const double dy:{-22.,0.,22.}){
                const Pos text{pin.label.x+dx,pin.label.y+dy};
                const int hit=ui.hit(text,l.extra(),l.margin());
                if(hit!=UI::firstPin+pin.id)
                    std::fprintf(stderr,"%.0fx%.0f (%.0f,%.0f) expected label %d got %d\n",
                        l.w,l.h,text.x,text.y,UI::firstPin+pin.id,hit);
                require(hit==UI::firstPin+pin.id,"every drawn name responds");
            }
            for(const auto& other:pins)if(other.id!=pin.id)
                require(std::abs(pin.label.x-other.label.x)>=226 || std::abs(pin.label.y-other.label.y)>=96,"names do not intersect");
        }
    }
    const auto pins=ui.pins();
    require(!pins.empty(),"geographic name available at entry");
    const auto region=pins.back().id;
    ui.click(pins.back().label);
    ui.advance(.9);
    require(j.regionFocus==region && j.target()==prior && dot(j.frame().center(),land.regions[region].anchor)>.999999,
        "name click focuses the selected region");
    click(UI::namesButton);require(ui.pins().empty(),"can hide names for precision picking");
    click(UI::namesButton);
    const auto& h=world->metres;
    const int peak=int(std::max_element(h.begin(),h.end())-h.begin());
    const auto point=WorldMap::sample(peak%WorldMap::width,peak/WorldMap::width);
    const int sea=int(std::find(h.begin(),h.end(),0)-h.begin());
    require(j.mark(point) && j.site->point==point && j.site->metres==h[peak],"exact mountain placement");
    require(!j.mark(WorldMap::sample(sea%WorldMap::width,sea/WorldMap::width)) && j.site->point==point,"water preserves selection");
    ui.showHistory();ui.advance(.3);ui.back();
    require(j.site->point==point && j.geography() && !j.watching(),"history keeps exact site");
    click(6);ui.advance(1.5);
    require(j.closeView && dot(j.frame().center(),point)>.999999,"free province descent");
    const auto second=land.regions[land.priority.back()].anchor;
    require(j.mark(second) && j.site->point==second,"refine up close");
    ui.back();ui.advance(1.);require(j.site->point==point && !j.country() && j.directory(),"restore departure on retreat");
    auto offshore=land.priority.end();
    for(auto it=land.priority.begin();it!=land.priority.end();++it){
        const auto at=inspect(*world,land.regions[*it].anchor,resources);
        if(at && at->civilization<0){offshore=it;break;}
    }
    require(offshore!=land.priority.end(),"wilderness exists beyond the cultural centres");
    const auto outside=land.regions[*offshore].anchor;
    freeChoice(outside);descend();
    const auto plan=j.founding();
    require(plan && plan->point==outside && plan->homeland<0 && plan->craft==j.craft() && plan->supply==j.supply,"independent wilderness plan");
    click(6);require(ui.confirmed && j.target()==outside,"confirm location without a country");ui.back();
    require(j.culture()<0 && !j.profile() && !j.country() && j.districts()==j.nearby && j.zones()==j.landmarks,
            "same workflow in the wilderness");
    require(!j.landmarks.empty() && j.landmarks.front()==j.site->region,"current physical region listed first");
    for(const auto seat:j.nearby)require(!j.areas[seat].wild(),"no empty tract offered as a polity");
    if(j.nearby.empty()){
        directory();click(2);require(!ui.rows(),"empty state list beyond settlements");
        click(UI::reliefButton);require(j.geography() && j.target()==outside,"empty state list leads back to terrain");
    }
    require(j.geography() && j.byProvince,"outside begins with landforms");row(0);
    require(!j.country() && j.target()==outside && j.byProvince && j.regionFocus==j.site->region && j.filter<0,"inspect local terrain from outside");
    if(!j.nearby.empty()){
        const auto state=j.nearby.front();
        click(2);row(0);require(j.area==state && j.country() && j.target()==outside,"view neighbouring seat from outside");
        ui.back();
    }
    ascend();
    ui.back();ui.advance(1.3);ui.activate();j.bind(world);ui.advance(2.);
    require(j.site->point==outside && j.geography() && !j.country(),"return through scenario");
    require(people==atlas.people,"no history mutations");
}
void repeatability(const Snapshot& base){
    auto rules=base->rules;rules.resources=2;
    const auto other=std::make_shared<WorldMap>(rules);
    const auto& a=base->landforms;const auto& b=other->landforms;
    require(a.membership==b.membership && a.priority==b.priority,"terrain independent of ore");
    for(size_t i=0;i<a.regions.size();i++){
        const auto& x=a.regions[i];const auto& y=b.regions[i];
        require(x.name==y.name && x.anchor==y.anchor && x.kind==y.kind && x.outline==y.outline,"repeatable toponyms");
    }
    auto ui=launch(base,1);
    auto& j=ui.trip;
    for(int near=0;near<2;near++){
        if(near){ui.select(6);ui.activate();ui.advance(1.5);}
        auto& camera=near?j.province:j.region;
        for(double longitude:{37.,179.9,-179.9}){
            camera={longitude*rad,-.41,1.};j.zoomTo=1.;
            const Pos pointer{1633.,362.};
            const auto cursor=j.target(),ground=*j.directionAt(pointer);
            for(double change:{5.,-6.,1.}){
                j.zoomAt(change,pointer);
                for(int i=0;i<75;++i){
                    ui.advance(.015);
                    require(length(ground-*j.directionAt(pointer))<1.e-8 && j.target()==cursor,"wheel retains pointer location and pin");
                }
                require(camera.scale==j.zoomTo && !j.wheel,"wheel zoom finishes without a receding tail");
            }
        }
    }
    ui.back();ui.advance(1.);
    terrainDetail(*base,*other);
    const auto point=ui.trip.site->point;
    ui.trip.rules.resources=2;ui.trip.bind(other);
    require(ui.trip.site->point==point && ui.trip.site->ore==inspect(*other,point,2)->ore,"resurvey resource change");
    require(ui.trip.cultures.size()==other->realms().civilizations.size(),"resource-specific census");
}
}

int main(int argc,char** argv){
    try{
        const bool stress=argc>1 && std::string(argv[1])=="--stress";
        const WorldRules defaults{},sparse{69164606,85,1,0,0,0,45},dense{97098635,35,2,2,1,2,0};
        const WorldRules offsetLabel{93917567,35,2,2,0,0,0};
        WorldRules r;
        int total=0;
        for(int n=0;n<(stress?60:4);n++){
            if(stress){
                r.roll();r.ocean=n%4==0?35:85;r.tilt=n%2==0?0:45;r.form=n%3;
                r.geology=n/3%3;r.climate=n/9%3;
            }else r=n==0?defaults:n==1?sparse:n==2?dense:offsetLabel;
            const auto m=std::make_shared<WorldMap>(r);
            if(!stress && n==0){
                require(m->realms().towns.size()==137 && m->realms().people.back()==3028175 &&
                        m->realms().civilizations.size()==6 &&
                        std::count_if(m->realms().civilizations.begin(),m->realms().civilizations.end(),[](const auto& c){return c.major();})==4,"default history");
                repeatability(m);
            }
            if(!stress && n==1)require(m->realms().civilizations.empty(),"no civilisation fixture");
            if(!stress && n==2)require(m->realms().civilizations.size()==13,"many civilisations fixture");
            inspectLand(*m,!stress);
            for(int k=0;k<3;k++){
                try{checkSelection(m,k,!stress && k==r.resources);}
                catch(...){std::fprintf(stderr,"seed %08u, sample %d, resources %d\n",r.seed,n,k);throw;}
                total++;
            }
        }
        std::printf("Checked %d directories and terrain surveys.\n",total);
    }catch(const std::exception& error){std::fprintf(stderr,"%s\n",error.what());return 1;}
}
