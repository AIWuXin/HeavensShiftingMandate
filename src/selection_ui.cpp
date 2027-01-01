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
    const int id=j.site?j.site->region:-1;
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
        put(art::RegionLabel,1543,748+top,744,68,a*.94);
        word(art::AltitudeKey,1543,748+top,a);
        put(art::RegionLabel,840,748+top,511,61,a*.91);
        word(j.showNames?art::ChartHelp:art::MoveHelp,840,748+top,a);
    }else{
        put(art::RegionLabel,840,748+top,511,61,a*.91);
        word(art::MoveHelp,840,748+top,a);
    }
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
    put(art::DirectoryFoot,960,878+top,1922+2*margin,412,a);
    if(margin>0){
        auto edge=art::DirectoryInk;edge.width=1;
        put(edge,-margin*.5,540,margin+2,1082.+2*top,a);
    }
    put(art::DirectoryInk,341,540,686,1082.+2*top,a);
    put(art::DirectoryEdge,544,540,21,1010,a);
    image(local?art::Provinces:art::Rivers,274,103,307,a);
    if(local && ui.folio==Folio::Record && j.comparing()){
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
    if(ui.folio==Folio::Search)searchPanel(ui,a);
    else if(ui.folio==Folio::Record){
        if(local)comparisonPanel(ui,a);else recordPanel(ui,a);
    }else{
    const bool tabs=local || (j.featured>0 && j.featured<int(j.cultures.size()));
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
    }else{
        word(art::FullDirectory,244,253,a);mapNumber(int(j.cultures.size()),366,253,a);
    }
    if(!j.entries()){
        image(art::Compass,274,491,430,a*.24);
        word(local?art::EmptySeats:art::NoCivilizations,274,501,a);
        if(local)word(art::NoClaim,274,566,a);
    }
    const int entry=j.rank();
    for(int k=0;k<Journey::pageSize;k++){
        const int index=j.pageIndex()*Journey::pageSize+k;
        if(index>=j.entries())break;
        const int id=UI::firstCulture+k;
        const auto b=at(id);
        const bool regional=local && j.byProvince;
        const int item=local?(regional?j.zones():j.districts())[index]:j.cultures[index].id;
        const bool current=!local?index==entry:regional?item==(summary?j.zone():j.site->region):item==j.area;
        const auto opacity=a*(hover(id,594.) || current?1.:.86);
        if(current)image(art::CultureSelected,b.x,b.y,512,a);
        else image(art::Rule,b.x,b.y+40,520,a*.16);
        if(regional && !summary){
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
            regionRoot(g.name,169,b.y-14,opacity);
            word(art::ModeLine[int(j.cultures[index].type)],169,b.y+19,opacity);
            const int level=j.cultures[index].level();
            for(int n=0;n<4;++n)image(art::Marker,262.+18.*n,b.y+19,16,opacity*(n<=level?1.:.22));
            word(art::ListStage[level],400,b.y+19,opacity);
            number=g.states;population=g.people;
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
    if(!local && summary && j.entries()<=5){
        const auto& group=census.civilizations[summary->id];
        if(j.entries()<=4){
            word(art::MarkPlace,79,673,a);
            naturalName(j.world->landforms.regions[summary->heartRegion],188,673,a);
            image(art::Spark,274,674,6,a*.76);
            word(art::WorldShare,361,673,a);
            const double share=group.people*100./census.people.back();
            if(share<1.)word(art::ShareSmall,461,673,a);else mapNumber(int(std::round(share)),459,673,a);
            image(art::ZonePercent,492,673,32,a);
        }
        const bool dawn=summary->foundingSites>0;
        word(dawn?art::FoundingSettlers:art::FirstArrival,110,742,a);
        mapNumber(dawn?summary->foundingSites:summary->firstYear,213,742,a);
        word(dawn?art::EarlyTowns:art::NewTowns,dawn?288:313,742,a);
        if(dawn){
            image(art::Spark,351,742,6,a*.76);
            word(art::Today,405,742,a);
            mapNumber(group.towns,475,742,a);
        }
    }
    if(j.pageCount()>1){
        for(const int id:{UI::prevPage,UI::nextPage}){
            const auto b=at(id);const bool hot=hover(id,127);
            image(id==UI::prevPage?art::Less:art::Arrow,b.x,b.y,29,a*(hot?1.:.88));
        }
        mapNumber(j.pageIndex()+1,238,819,a);
        word(art::PageSlash,274,819,a);mapNumber(j.pageCount(),310,819,a);
    }else if(local)word(j.byProvince?(summary?art::AreaHint:art::LandHint):
                            !j.entries()?art::OuterHelp:art::StateHint,274,819,a*.94);
    else if(j.entries())word(tabs && !j.allCultures?art::MajorHint:art::SortHint,274,819,a*.91);
    }
    image(art::Rule,274,852,520,a*.57);
    hover(UI::homeButton,262.);
    put(art::MapKey,96,915,90,42,a);word(art::HomeHint,96,915,a);word(art::LocateShort,192,915,a);
    put(art::TimelineInk,267,915,1,34,a*.56);
    fieldKey(local?art::FolioR:art::FolioC,art::RecordTitle[ui.folio==Folio::Record?2:local?1:0],
             at(UI::bookButton),ui.selected==UI::bookButton,a);
    hover(0,350.);
    image(art::Escape,72,foot+11,58,a*.92);
    if(ui.dropdown() || ui.scoreOpen)word(ui.scoreOpen?art::Fewer:art::CloseChoices,187,foot+11,a);
    else if(ui.folio!=Folio::Directory)word(art::FindClose,187,foot+11,a);
    else image(local?art::ToRivers:art::ToAges,187,foot+11,145,a);
    pointPanel(ui,a);
    if(local)localPanel(ui,a);else portrait(ui,a);
}

void Presentation::portrait(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto* profile=j.profile();
    const auto& s=*j.site;
    const double y=layout_.extra();
    const int kind=profile?int(profile->type):int(Livelihood::Count);
    image(art::Etching[kind],673,900+y,172,a);
    if(profile){
        const auto& c=j.atlas().civilizations[profile->id];
        regionRoot(c.name,831,836+y,a);word(art::CultureTitle,942,836+y,a);
        image(art::Spark,1037,837+y,7,a);
        mapNumber(int(profile->provinces.size()),1082,837+y,a);
        word(art::TotalProvs,1115,837+y,a);
        mapNumber(c.towns,1170,837+y,a);word(art::TotalTowns,1223,837+y,a);
        word(art::CivKind,844,897+y,a);word(art::Sustenance[kind],1015,897+y,a);
        word(art::CivLevel,844,950+y,a);word(art::Stages[profile->level()],1015,950+y,a);
        for(int i=0;i<4;i++)image(art::Marker,1128+26.*i,950+y,23,a*(i<=profile->level()?1.:.21));
        word(art::Customs[kind],916,1020+y,a);
    }else{
        word(art::NoRegion,862,836+y,a);image(art::Spark,995,836+y,7,a);
        word(art::FreeTitle,1124,836+y,a);
        word(art::CivKind,844,897+y,a);word(s.partner<0?art::StateWild:art::CivOutside,1015,897+y,a);
        word(art::CustomTitle,844,950+y,a);word(art::HomeCraft,1015,950+y,a);
        word(art::Customs[s.partner<0?6:5],916,1020+y,a);
    }
}

void Presentation::localPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& s=*j.site;
    const auto& r=s.resources;
    const double top=layout_.extra();
    const double title=829+top;
    if(const auto* seat=j.country())stateName(*seat,667,title,a);
    else if(s.province>=0)stateName(j.areas[j.atlas().provinces[s.province].seat],667,title,a,true);
    else word(art::NoRegion,667,title,a);
    image(art::Spark,771,title,7,a);
    word(art::SurfaceAt[int(s.ground)],845,title,a);
    mapNumber(s.metres,960,title,a);word(art::Meter,1017,title,a);
    image(art::Spark,1065,title,7,a);
    word(art::FoodSeason,1115,title,a);mapNumber(r.season,1178,title,a);word(art::Moons,1233,title,a);
    const auto item=[&](int index,double x,double y,Rect key){
        image(art::BookIcon[index],x,y,35,a);word(key,x+54,y,a);
    };
    const double row=887+top;
    item(0,608,row,art::Moisture);word(art::SourceNames[int(r.water)],757,row,a);
    item(1,841,row,art::Till);mapNumber(s.arable,971,row,a);image(art::ZonePercent,1010,row,32,a);
    item(2,1074,row,art::Copse);mapNumber(r.woods,1198,row,a);image(art::ZonePercent,1235,row,32,a);
    item(4,608,945+top,art::Orefield);
    mineralLine(s,746,945+top,139,a,true);
    image(art::Rule,914,982+top,693,a*.45);
    image(art::BookIcon[r.risk==Hazard::Balanced?6:5],610,1018+top,35,a);
    word(art::RiskText[int(r.risk)],865,1018+top,a);
    word(art::LegacyBenefit,1104,1018+top,a);
    word(art::Heritage[int(j.craft())],1205,1018+top,a);
}
void Presentation::pointPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& s=*j.site;
    const auto& land=j.world->landforms.regions[s.region];
    const auto top=layout_.extra(),foot=UI::row(ui.screen,6,top).y;
    const bool local=j.closeView;
    const auto row=local?816.+top:824.+top;
    put(art::DirectoryEdge,1280,931+top,15,290,a);
    word(art::TargetLabel,1410,row,a);
    naturalName(land,1685,row,a,true);
    const auto spin=[&](int left,int center,int right,bool open){
        for(const int id:{left,right}){
            const auto p=ui.mapAt(id,top);
            if(ui.selected==id)image(art::GoldGlow,p.x,p.y,104,a);
            image(id==left?art::Less:art::Arrow,p.x,p.y,29,a);
        }
        const auto b=ui.mapAt(center,top);
        put(ui.selected==center || open?art::RegionChosen:art::RegionLabel,b.x,b.y,237,49,a*.98);
        const double sign=open?-1.:1.;
        leaders_.clear();
        stroke(leaders_,{b.x+83,b.y-4*sign},{b.x+91,b.y+4*sign},3.);
        stroke(leaders_,{b.x+91,b.y+4*sign},{b.x+99,b.y-4*sign},3.);
        flush();renderer_.composite(threadInk_,leaders_,float(.9*a));
    };
    if(local){
        const auto y=ui.mapAt(UI::originField,top).y;
        if(j.country()){
            word(art::ChooseOrigin,1398,y,a);
            if(ui.optionCount()>1)spin(UI::prevOrigin,UI::originField,UI::nextOrigin,ui.chooser);
            image(j.origin<0?art::SeatMain:art::OriginNames[int(j.country()->origins[j.origin].kind)],1681,y,98,a);
        }else{
            word(art::LocalChoice,1410,y,a);
            if(s.partner<0)word(art::IsolatedLand,1692,y,a);
            else{word(art::NextMarket,1584,y,a);stateName(j.areas[s.partner],1730,y,a);}
        }
    }
    const auto b=ui.mapAt(UI::planValue,top);
    word(local?art::PackTitle:art::CustomTitle,1410,b.y,a);
    spin(UI::previousPlan,UI::planValue,UI::nextPlan,ui.preparing);
    word(local?art::Cargo[int(j.supply)]:art::Heritage[int(j.craft())],1681,b.y,a);
    if(!local)word(art::Knowhow[int(j.craft())],1595,926+top,a);
    const auto assessment=j.estimate(s);
    word(art::Contribution[local?1:0],1377,foot,a);changeNumber(local?assessment.supplies:assessment.heritage,1481,foot,a);
    const bool hot=ui.selected==6;
    if(hot)image(art::GoldGlow,1710,foot,461,a*.63);
    image(art::Inked,1710,foot,268,a*(hot?1.:.91));
    if(local)word(ui.folio!=Folio::Record?(j.comparing()?art::MatchReports:art::LandReport):
        !j.reference?art::Booking:!j.comparing()?art::FindClose:art::SwitchSite,1710,foot-1,a);
    else image(art::IntoProvince,1710,foot-1,194,a);
}

void Presentation::optionPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& place=*j.country();
    const int count=ui.optionCount();
    const auto heading=ui.mapAt(UI::firstOption,layout_.extra()).y-78.;
    const auto height=(count+1)*78.+8.;
    const auto middle=heading+39.*count;
    put(art::MapWash,1590,middle,584,height,a*.975);
    for(int sign:{-1,1}){
        put(art::TimelineInk,1590,middle+sign*height*.5,585,2,a*.89);
        put(art::TimelineInk,1590+sign*292,middle,2,height,a*.54);
        for(int side:{-1,1})image(art::Marker,1590+sign*292,middle+side*height*.5,19,a);
    }
    word(art::ChooseOrigin,1423,heading,a);image(art::Estimate,1806,heading,159,a);
    constexpr std::array grades{art::Grade0,art::Grade1,art::Grade2,art::Grade3,art::Grade4};
    const auto base=j.world->survey.assess(j.rules,scenarios[size_t(j.scenario)]);
    for(int i=0;i<count;i++){
        const int row=UI::firstOption+i;
        const auto y=ui.mapAt(row,layout_.extra()).y;
        if(i==j.origin+1)image(art::CultureSelected,1590,y,512,a);
        else image(art::Rule,1590,y-39,520,a*.26);
        if(ui.selected==row)put(art::GoldGlow,1590,y,750,106,a*.69);
        const int kind=i?int(place.origins[i-1].kind):0;
        image(i?art::OriginNames[kind]:art::SeatMain,1432,y,98,a);
        word(i?art::ArrivalAdvice[kind]:art::LocalMarket,1612,y,a);
        auto survey=inspect(*j.world,i?place.origins[i-1].point:place.point,j.rules.resources);
        survey->civilization=place.civilization;
        auto estimate=base;
        estimate.score=j.estimate(*survey).score();
        image(grades[estimate.level()],1757,y,91,a);
        mapNumber(estimate.score,1832,y,a);
    }
}
}
