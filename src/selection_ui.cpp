#include "presentation.hpp"

namespace mandate {
namespace {
static_assert(std::size(art::AtlasKind)==size_t(Terrain::Count));
static_assert(std::size(art::NaturalKind)==size_t(Terrain::Count));
static_assert(std::size(art::AtlasFirst)==Realms::firstNames);
static_assert(std::size(art::AtlasLast)==Realms::lastNames);
static_assert(std::size(art::MarketAt)==size_t(Access::Count));
static_assert(std::size(art::SurfaceAt)==size_t(Ground::Count));
static_assert(std::size(art::ArrivalAdvice)==size_t(OriginKind::Count));
}
void Presentation::warmSelection(){
    for(auto r:art::AtlasFirst)image(r,0,0,46);
    for(auto r:art::AtlasLast)image(r,0,0,46);
    for(auto r:art::AtlasKind)image(r,0,0,88);
    for(auto r:art::NaturalLast)image(r,0,0,35);
    for(auto r:art::NaturalKind)image(r,0,0,75);
    for(auto r:art::Insignia)image(r,0,0,60);
    for(auto r:art::StateSeal){image(r,0,0,60);image(r,0,0,45);}
    for(auto r:art::SurfaceAt)word(r,0,0,1);
    for(auto r:art::MarketAt)word(r,0,0,1);
    for(auto r:art::BookWords)word(r,0,0,1);
    for(auto r:art::BookIcon)image(r,0,0,35);
    for(auto r:art::Etching)image(r,0,0,172);
    for(auto r:art::ArrivalAdvice)word(r,0,0,1);
    for(auto r:art::PolityType)image(r,0,0,50);
    image(art::ProvinceWord,0,0,50);image(art::SeatMain,0,0,98);
    for(auto r:{art::MajorCultures,art::EveryCulture,art::FullDirectory,art::WorldShare,
          art::MajorHint,art::SortHint,art::CultureTitle,art::ChooseOrigin,
          art::FoundingSettlers,art::FirstArrival,art::ShareSmall,art::NoCivilizations,art::SeatLocation,
          art::PageSlash,art::HideGeo,art::ShowGeo,art::LandOnly,art::SiteTitle,
          art::Meter,art::FertileZone,art::NextMarket,art::IsolatedLand,art::ChartHelp,
          art::HotkeyG,art::AltitudeKey,art::DomainName,art::StateList,art::ZoneList,art::MoveHelp,
          art::NoRegion,art::SeatUnit,art::NeighbourList,art::LandList,art::SeatFocus,art::HomeHint,
          art::NoShelter,art::LocalShelter,art::EmptySeats,art::NoClaim,art::StateHint,art::AreaHint,
          art::Between,art::TargetLabel,art::LocalChoice,art::SeatHelp,art::LocalMarket,
          art::ZoneHelp,art::LandHint,art::OuterHelp})word(r,0,0,1);
}
void Presentation::naturalName(const Region& r,double x,double y,double a,bool ink){
    const int first=r.name/Realms::lastNames,last=r.name%Realms::lastNames;
    if(ink){
        image(art::AtlasFirst[first],x-59,y,46,a);
        image(art::AtlasLast[last],x-19,y,46,a);
        image(art::AtlasKind[int(r.kind)],x+42,y,88,a);
    }else{
        image(art::NameFirstSmall[first],x-47,y,35,a);
        image(art::NaturalLast[last],x-16,y,35,a);
        image(art::NaturalKind[int(r.kind)],x+32,y,75,a);
    }
}
void Presentation::terrainNames(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& world=*j.world;
    const auto f=j.frame();const auto s=j.globe();
    const auto project=[&](Direction p){return Pos{s.x+dot(p,f.right())*s.scale,s.y-dot(p,f.up())*s.scale};};
    const auto labels=ui.terrainPins(layout_.extra(),layout_.margin());
    const int hover=ui.selected>=UI::firstPin?ui.selected-UI::firstPin:-1;
    const int id=j.regionFocus>=0?j.regionFocus:j.site?j.site->region:-1;
    leaders_.clear();
    if(id>=0 || hover>=0)for(const auto& pin:labels){
        if(pin.id!=hover || pin.id==id)continue;
        for(const auto& edge:world.landforms.regions[pin.id].outline)
            if(dot(f.center(),edge[0])>.32)stroke(leaders_,project(edge[0]),project(edge[1]),3.5,.72);
    }
    if(id>=0)for(const auto& edge:world.landforms.regions[id].outline)
        if(dot(f.center(),edge[0])>.32)stroke(leaders_,project(edge[0]),project(edge[1]),4.2,.95);
    if(!leaders_.empty()){
        flush();renderer_.composite(threadInk_,leaders_,float(.91*a));
    }
    for(const auto& pin:labels){
        const auto b=pin.label;const bool hot=pin.selected || pin.id==hover;
        if(hot){
            put(art::RegionChosen,b.x,b.y,263,57,a*.95);
            image(art::Marker,b.x-98,b.y,30,a);
        }else put(art::MapNameShade,b.x,b.y,317,81,.91*a);
        naturalName(world.landforms.regions[pin.id],b.x,b.y,a*(hot?1.:.95),true);
    }
}

void Presentation::mapModes(const UI& ui,double a){
    const auto& j=ui.trip;const double top=layout_.extra();
    const auto b=ui.mapAt(UI::namesButton,top);
    put(art::RegionLabel,b.x,b.y,257,66,a);
    if(ui.selected==UI::namesButton)put(art::GoldGlow,b.x,b.y,320,123,.77*a);
    image(art::MapKey,b.x-69,b.y,43,a);word(art::HotkeyG,b.x-69,b.y,a);
    word(j.showNames?art::HideGeo:art::ShowGeo,b.x+27,b.y,a);
    if(j.closeView){
        const auto find=ui.mapAt(UI::searchButton,top);
        put(ui.folio==Folio::Search?art::RegionChosen:art::RegionLabel,find.x,find.y,367,66,a);
        fieldKey(art::FolioF,ui.folio==Folio::Search?art::FindClose:art::FindGround,find,ui.selected==UI::searchButton,a);
    }
    if(j.waterNotice>0.){
        const double alpha=a*smooth(0.,.35,j.waterNotice);
        put(art::RegionChosen,1219,272-top,410,64,alpha);
        word(art::LandOnly,1219,272-top,alpha);
    }
    if(j.geography()){
        put(art::RegionLabel,1515,787+top,755,61,a*.90);
        word(art::AltitudeKey,1515,787+top,a);
    }
    if(j.closeView && j.layer==MapLayer::Realms && j.filter>=0){
        put(art::RegionLabel,1665,789+top,365,55,a);
        word(art::OnlyTrade,1665,789+top,a);
    }
    const auto pos=ui.mapAt(UI::sceneryButton,top);
    put(art::RegionLabel,pos.x,pos.y,181,54,a*.88);
    word(art::SceneryKey[ui.prefs.sceneryKey-1],pos.x-38,pos.y,a);
    word(art::Scenery,pos.x+23,pos.y,a);
}

void Presentation::directoryPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto* summary=j.profile();
    const auto& census=j.atlas();
    const bool local=j.closeView;
    const double top=layout_.extra(),margin=layout_.margin();
    const double foot=UI::row(ui.screen,6,top).y;
    const auto at=[&](int id){return ui.mapAt(id,top);};
    const auto hover=[&](int id,double w=234.){
        if(ui.selected!=id)return false;
        auto p=at(id);put(art::GoldGlow,p.x,p.y,w,121,a*.66);return true;
    };
    put(art::DirectoryFoot,960,935+top,1922+2*margin,308,a);
    if(!ui.dock()){
        put(art::MapCorner,100,51-top,980,550,a);
        image(local?art::Provinces:art::Rivers,198,83-top,307,a);
        auto index=at(UI::indexButton);
        put(ui.selected==UI::indexButton?art::RegionChosen:art::RegionLabel,index.x-46,index.y,408,65,a);
        const auto label=!local?art::AtlasIndex:j.geography()?art::GeoIndex:j.profile()?art::AreaIndex:art::OpenSeat;
        if(!local && !summary && j.site){
            naturalName(j.world->landforms.regions[j.site->region],141,index.y,a);
            word(label,index.x+18,index.y,a);
        }else word(label,index.x-66,index.y,a);
        image(art::Arrow,index.x+89,index.y,27,a);
        image(art::Rule,960,847+top,1760,a*.54);
    }else{

    if(margin>0){
        auto edge=art::DirectoryInk;edge.width=1;
        put(edge,-margin*.5,540,margin+2,1082.+2*top,a);
    }
    put(art::DirectoryInk,341,540,686,1082.+2*top,a);
    put(art::DirectoryEdge,544,540,21,1010,a);
    image(local?art::Provinces:art::Rivers,274,103,307,a);
    image(art::Less,32,174,26,hover(UI::indexButton,445.)?a:.74*a);
    if(ui.folio==Folio::Towns && j.country()){
        const auto& place=*j.country();
        stateName(place,148,174,a);
        word(art::ReferenceOnly,367,174,a);
    }else if(local && ui.folio==Folio::Record && j.comparing()){
        word(art::RecordTitle[1],87,177,a);
        word(art::CurrentSpot,244,177,a);word(art::SavedSpot,437,177,a);
    }else if(ui.folio!=Folio::Directory){
        word(ui.folio==Folio::Search?art::FindGround:art::RecordTitle[local?1:0],274,177,a);
    }else if(!local)image(art::EpochFour,274,180,314,a);
    else if(!summary)word(art::NoRegion,274,177,a);
    else if(j.filter>=0){
        const auto& sub=census.provinces[j.filter];
        stateName(j.areas[sub.seat],209,173,a,true);
        image(art::Spark,304,173,7,a);
        mapNumber(int(sub.members.size()),347,173,a);image(art::StatesUnit,386,173,44,a);
    }else{
        regionRoot(census.civilizations[j.culture()].name,224,175,a);
        word(art::CultureTitle,337,175,a);
    }
    image(art::Rule,274,212,520,a*.69);
    if(ui.folio==Folio::Towns)townPanel(ui,a);
    else if(ui.folio==Folio::Search)searchPanel(ui,a);
    else if(ui.folio==Folio::Record){
        if(local)comparisonPanel(ui,a);else recordPanel(ui,a);
    }else{
    const bool tabs=local?!j.geography(): (j.featured>0 && j.featured<int(j.cultures.size()));
    if(tabs){
        for(int id:{UI::majorTab,UI::allTab}){
            const auto b=at(id);
            const bool first=id==UI::majorTab,chosen=first!=(local?j.byProvince:j.allCultures);
            const auto intensity=(hover(id,296) || chosen)?a:.66*a;
            if(chosen)put(art::RegionChosen,b.x,b.y,259,59,.87*a);
            const auto label=!local?(first?art::MajorCultures:art::EveryCulture):
                !summary?(first?art::NeighbourList:art::LandList):
                first?(j.filter>=0?art::EveryCulture:art::StateList):art::ZoneList;
            const int count=!local?(first?j.featured:int(j.cultures.size())):first?
                int(summary?summary->districts.size():j.nearby.size()):int(j.zones().size());
            word(label,b.x-22,b.y,intensity);
            mapNumber(count,b.x+(!local && first?77:local && !summary?65:42),b.y,intensity);
        }
    }else if(local && summary && summary->districts.empty()){
        word(art::NoOther,274,253,a);
    }else{
        word(local?art::LandList:art::FullDirectory,244,253,a);mapNumber(j.entries(),366,253,a);
    }
    if(!j.entries()){
        image(art::Compass,274,491,430,a*.24);
        word(local?art::NoKing:art::NoCivilizations,274,501,a);
        if(local && !j.geography()){
            const auto p=at(UI::reliefButton);
            put(ui.selected==UI::reliefButton?art::RegionChosen:art::RegionLabel,p.x,p.y,290,61,a);
            word(art::Noroad,p.x,p.y,a);
        }else if(local)word(art::NoClaim,274,566,a);
    }
    const int entry=j.rank();
    for(int k=0;k<Journey::pageSize;k++){
        const int index=j.pageIndex()*Journey::pageSize+k;
        if(index>=j.entries())break;
        const int id=UI::firstCulture+k;
        const auto b=at(id);
        const bool regional=local && j.byProvince;
        const int item=local?(regional?j.zones():j.districts())[index]:j.cultures[index].id;
        const bool current=!local?index==entry:regional?item==(j.terrainList()?j.regionFocus:j.filter):item==j.area;
        const auto opacity=a*(hover(id,594.) || current?1.:.86);
        if(current)image(art::CultureSelected,b.x,b.y,512,a);
        else image(art::Rule,b.x,b.y+40,520,a*.16);
        if(regional && j.terrainList()){
            const auto& geo=j.world->landforms.regions[item];
            image(art::SurveyPin,71,b.y,33,opacity);
            naturalName(geo,181,b.y,opacity);
            mapNumber(geo.floor,320,b.y,opacity);word(art::Between,373,b.y,opacity);
            mapNumber(geo.peak,425,b.y,opacity);word(art::Meter,484,b.y,opacity);
            continue;
        }
        int population,number;
        if(!local){
            const auto& g=census.civilizations[item];
            image(art::Insignia[j.cultures[index].emblem],79,b.y,60,opacity);
            regionRoot(g.name,172,b.y,opacity);
            word(art::Sustenance[int(j.cultures[index].type)],372,b.y,opacity);
            continue;
        }else{
            const int state=regional?census.provinces[item].seat:item;
            const auto& place=j.areas[state];
            if(regional){
                image(art::Insignia[j.banners[item]],69,b.y,60,opacity);
                number=int(census.provinces[item].members.size());population=census.provinces[item].people;
            }else{
                image(art::StateSeal[j.seals[state]],69,b.y,60,opacity);
                number=place.towns;population=place.people;
            }
            stateName(place,177,b.y,opacity,regional);
        }
        const auto y=local?b.y:b.y-14.;
        mapNumber(number,local?276:263,y,opacity);
        if(local && !regional)word(art::SeatUnit,313,y,opacity);
        else image(art::StatesUnit,local?313:303,y,44,opacity);
        mapNumber(population,401,y,opacity);image(art::PopulationUnit,490,y,44,opacity);
    }
    if(j.pageCount()>1){
        for(const int id:{UI::prevPage,UI::nextPage}){
            const auto b=at(id);const bool hot=hover(id,127);
            image(id==UI::prevPage?art::Less:art::Arrow,b.x,b.y,29,a*(hot?1.:.88));
        }
        mapNumber(j.pageIndex()+1,238,819,a);
        word(art::PageSlash,274,819,a);mapNumber(j.pageCount(),310,819,a);
    }else if(local)word(j.byProvince?(j.terrainList()?art::LandHint:art::AreaHint):
                            !j.entries()?art::OuterHelp:art::StateHint,274,819,a*.94);
    else if(j.entries())word(tabs && !j.allCultures?art::MajorHint:art::SortHint,274,819,a*.91);
    }
    image(art::Rule,274,852,520,a*.57);
    }
    hover(UI::homeButton,262.);
    put(art::MapKey,96,915+top,90,42,a);word(art::HomeHint,96,915+top,a);word(art::LocateShort,192,915+top,a);
    put(art::TimelineInk,267,915+top,1,34,a*.56);
    fieldKey(local?art::FolioR:art::FolioC,art::RecordTitle[ui.folio==Folio::Record?2:local?1:0],
             at(UI::bookButton),ui.selected==UI::bookButton,a);
    hover(0,350.);
    image(art::Escape,72,foot+11,58,a*.92);
    if(ui.dropdown() || ui.scoreOpen)word(ui.scoreOpen?art::Fewer:art::CloseChoices,187,foot+11,a);
    else if(ui.folio==Folio::Towns && j.town>=0)word(art::AllSeats,187,foot+11,a);
    else if(ui.dock() || ui.evidence)word(art::ReturnMap,187,foot+11,a);
    else image(local?art::ToRivers:art::ToAges,187,foot+11,145,a);
    word(j.geography()?art::LandSlide:local?art::FreeHover:art::MoveHelp,403,foot+11,a*.91);
    pointPanel(ui,a);
    if(local)localPanel(ui,a);else portrait(ui,a);
}

void Presentation::townPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    if(!j.country())return;
    const auto& data=j.atlas();
    if(ui.optionCount()){
        put(ui.selected==UI::nearButton?art::RegionChosen:art::RegionLabel,274,251,390,58,a);
        word(art::Roadside,267,250,a);
        image(art::Arrow,403,251,25,a);
    }else word(art::StartElsewhere,274,250,a);
    for(int k=0;k<Journey::pageSize;++k){
        const int slot=ui.townPage*Journey::pageSize+k;
        if(slot>=int(j.members.size()))break;
        const auto id=j.members[slot];
        const auto& t=data.towns[id];
        const int region=j.world->landforms.at(WorldMap::address(t.point));
        const auto y=ui.mapAt(UI::firstCulture+k).y;
        const bool hot=ui.selected==UI::firstCulture+k || j.town==id;
        if(hot)image(art::CultureSelected,274,y,512,a);
        else image(art::Rule,274,y+40,520,a*.26);
        put(art::RegionChosen,67,y,62,46,a*.75);
        mapNumber(slot+1,67,y,a);
        if(region>=0)naturalName(j.world->landforms.regions[region],185,y,a);
        word(slot?art::LinkedTown:art::CentralTown,320,y,a);
        mapNumber(t.population,420,y,a);image(art::PopulationUnit,497,y,44,a);
    }
    if(ui.pages()>1){
        for(int id:{UI::prevPage,UI::nextPage}){
            const auto p=ui.mapAt(id);
            image(id==UI::prevPage?art::Less:art::Arrow,p.x,p.y,29,ui.selected==id?a:.8*a);
        }
        mapNumber(ui.townPage+1,238,819,a);word(art::PageSlash,274,819,a);mapNumber(ui.pages(),310,819,a);
    }else word(art::TownHint,274,819,a);
}

void Presentation::portrait(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto* c=j.profile();
    const auto& s=*j.site;
    const double top=layout_.extra();
    const int kind=c?int(c->type):int(Livelihood::Count);
    image(art::Etching[kind],657,952+top,146,a);
    if(c){
        regionRoot(j.atlas().civilizations[c->id].name,809,903+top,a);
        word(art::DomainName,913,903+top,a);
        image(art::Spark,992,903+top,7,a);
        word(art::Sustenance[kind],1098,903+top,a);
        const int sentence=kind==0 && !c->lowlands?5:
            kind==1 && !c->rivers?8:kind==4 && c->ports<2?9:kind;
        const auto p=ui.mapAt(UI::evidenceButton,top);
        const bool glow=ui.selected==UI::evidenceButton || ui.evidence;
        put(glow?art::RegionChosen:art::RegionLabel,980,p.y,532,59,a*.90);
        word(art::CultureStory[sentence],927,p.y,a);
        word(ui.evidence?art::EndTrace:art::Inspect,1158,p.y,a);
        image(art::Arrow,1210,p.y,22,a);
    }else{
        naturalName(j.world->landforms.regions[s.region],844,904+top,a,true);
        word(art::Unsettled,1100,904+top,a);
        word(art::CultureStory[s.partner<0?7:6],989,975+top,a);
    }
}
void Presentation::localPanel(const UI& ui,double a){
    const auto& j=ui.trip;const auto& s=*j.site;const auto& r=s.resources;
    const double top=layout_.extra();
    if(ui.folio==Folio::Towns && j.country()){
        const auto& state=*j.country();
        image(art::StateSeal[j.seals[j.area]],650,942+top,60,a);
        stateName(state,800,906+top,a);
        mapNumber(state.towns,976,906+top,a);
        word(state.towns==1?art::SingleTown:art::RuledBy,1075,906+top,a);
        word(art::EstimateTies,946,976+top,a);
        return;
    }
    const int good=r.flowing()?0:s.arable>=65?2:r.woods>=50?1:s.ore?3:s.partner>=0?4:
                   r.season>=9?5:r.shore>4?7:6;
    image(art::SurveyPin,625,905+top,38,a);
    naturalName(j.world->landforms.regions[s.region],764,905+top,a,true);
    image(art::Spark,909,906+top,7,a);
    if(s.civilization>=0){
        regionRoot(j.atlas().civilizations[s.civilization].name,1005,905+top,a);
        word(art::DomainName,1111,905+top,a);
    }else word(art::Unsettled,1080,905+top,a);
    image(art::BookIcon[good==0?0:good==1?2:good==3?4:1],623,976+top,35,a);
    word(art::LocalGood[good],741,976+top,a);
    image(art::BookIcon[r.risk==Hazard::Balanced?6:5],888,976+top,35,a);
    word(art::RiskText[int(r.risk)],1073,976+top,a);
}
void Presentation::pointPanel(const UI& ui,double a){
    const auto& j=ui.trip;const auto top=layout_.extra();
    const bool local=j.closeView;
    put(art::DirectoryEdge,1280,957+top,14,224,a);
    const auto b=ui.mapAt(UI::planValue,top);
    for(int id:{UI::previousPlan,UI::nextPlan}){
        const auto p=ui.mapAt(id,top);
        if(ui.selected==id)image(art::GoldGlow,p.x,p.y,98,a);
        image(id==UI::previousPlan?art::Less:art::Arrow,p.x,p.y,29,a);
    }
    word(local?art::PackTitle:art::CustomTitle,1367,b.y,a);
    put(ui.selected==UI::planValue || ui.preparing?art::RegionChosen:art::RegionLabel,b.x,b.y,237,54,a);
    word(local?art::Cargo[int(j.supply)]:art::Heritage[int(j.craft())],b.x,b.y,a);
    const bool hot=ui.selected==6;
    const auto foot=UI::row(ui.screen,6,top).y;
    if(local)word(art::NewVillage,1425,foot,a);
    else word(art::OnlyRating,1425,foot,a);
    if(hot)image(art::GoldGlow,1710,foot,461,a*.61);
    image(art::Inked,1710,foot,268,a*(hot?1.:.94));
    if(local)word(art::FoundSite,1710,foot-1,a);
    else image(art::IntoProvince,1710,foot-1,194,a);
}

void Presentation::optionPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const int count=ui.optionCount();
    const auto heading=ui.mapAt(UI::firstOption,layout_.extra()).y-78.;
    folioFrame(1590,heading+39.*count,584,(count+1)*78.+8.,a);
    word(art::NearHint,1590,heading,a);
    for(int i=0;i<count;i++){
        const auto& option=*ui.outskirt(i);
        const auto y=ui.mapAt(UI::firstOption+i,layout_.extra()).y;
        if(ui.selected==UI::firstOption+i)image(art::CultureSelected,1590,y,512,a);
        const int kind=int(option.kind);
        image(art::OriginNames[kind],1420,y,98,a);
        word(art::ArrivalAdvice[kind],1605,y,a);
        if(auto place=inspect(*j.world,option.point,j.rules.resources))
            word(art::MainRisk[int(place->resources.risk)],1791,y,a);
    }
}

void Presentation::foundingPanel(const UI& ui,double a){
    const auto& j=ui.trip;const auto& s=*j.site;
    const auto block=!j.founding();
    put(art::Black,960,540,layout_.w/layout_.scale+4,layout_.h/layout_.scale+4,.50*a);
    folioFrame(960,524,764,586,a);
    word(block?art::CheckTown:art::ConfirmArea,960,286,a);
    image(art::Rule,960,329,682,a*.69);
    word(art::PlaceName,730,377,a);
    naturalName(j.world->landforms.regions[s.region],1087,377,a,true);
    word(art::Departed,730,438,a);
    if(j.homeland()>=0){
        regionRoot(j.atlas().civilizations[j.homeland()].name,1030,438,a);
        word(art::DomainName,1134,438,a);
    }else word(art::Unsettled,1086,438,a);
    word(art::LegacyAt,730,499,a);word(art::Heritage[int(j.craft())],1086,499,a);
    word(art::LocalPack,730,560,a);word(art::Cargo[int(j.supply)],1086,560,a);
    image(art::Rule,960,600,682,a*.5);
    word(block?art::StartElsewhere:j.homeland()!=j.culture()?art::CrossHome:art::ConfirmLater,960,634,a);
    word(!block && !j.estimate(s).heritage?art::LowerCraft:art::NoJoin,960,677,a);
    image(art::Inked,960,747,268,a);word(art::AdjustMark,960,746,a);
}
}
