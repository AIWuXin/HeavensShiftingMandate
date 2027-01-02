#include "presentation.hpp"
#include <array>

namespace mandate {
namespace {
constexpr std::array numerals{art::LocalDigit0,art::LocalDigit1,art::LocalDigit2,art::LocalDigit3,art::LocalDigit4,
                              art::LocalDigit5,art::LocalDigit6,art::LocalDigit7,art::LocalDigit8,art::LocalDigit9};
constexpr std::array icons{art::SurveyIcon0,art::SurveyIcon1,art::SurveyIcon2};

static_assert(std::size(art::NameFirst)==Realms::firstNames && std::size(art::NameLast)==Realms::lastNames);
static_assert(std::size(art::PlaceKinds)==size_t(LandKind::Count));
static_assert(std::size(art::OriginNames)==size_t(OriginKind::Count));
constexpr double nameWidth=98.;
}
void Presentation::mapNumber(int n,double cx,double y,double alpha){
    int count=1;
    for(int i=n;i>=10;i/=10)count++;
    for(int i=0;i<count;i++,n/=10)
        image(numerals[n%10],cx+16*((count-1)*.5-i),y,22,alpha);
}
void Presentation::breakdown(const Journey& j,int adjusted,double y,double alpha){
    const int world=globe_.map().survey.assess(j.rules,scenarios[size_t(j.scenario)]).score;
    const int base=world;
    const int delta=adjusted-base;
    image(art::WorldBase,1568,y,80,alpha);
    mapNumber(base,1637,y,alpha);
    image(art::Spark,1690,y,7,alpha);
    image(art::NearEffect,1755,y,80,alpha);
    if(delta==0){image(art::StableScore,1834,y,80,alpha);return;}
    image(delta<0?art::MinusMark:art::PlusMark,1803,y,32,alpha);
    mapNumber(std::abs(delta),1840,y,alpha);
}
void Presentation::regionRoot(int code,double x,double y,double alpha,bool small){
    const int first=code/Realms::lastNames,last=code%Realms::lastNames;
    const double w=small?35.:50.,shift=small?15.:22.;
    image(small?art::NameFirstSmall[first]:art::NameFirst[first],x-shift,y,w,alpha);
    image(small?art::NameLastSmall[last]:art::NameLast[last],x+shift,y,w,alpha);
}
void Presentation::stateName(const Country& state,double x,double y,double a,bool provincial){
    regionRoot(state.name,x-21,y,a);
    image(provincial?art::ProvinceWord:art::PolityType[state.rank()],x+43,y,50,a);
}
void Presentation::chronicleBar(const UI& ui,double y,double top,double d){
    const auto& j=ui.trip;
    const auto x0=UI::row(ui.screen,UI::historyButton,top).x;
    put(art::RegionChosen,x0,y,367,66,d);
    if(ui.selected==UI::historyButton)put(art::GoldGlow,x0,y,429,109,d*.67);
    image(art::MapKey,x0-107,y,43,d);
    image(art::HistoryKey,x0-107,y,39,d);
    image(j.watching()?art::HistoryStop:art::HistoryStart,x0+29,y,j.watching()?163:188,d);
    if(!j.watching())return;
    const auto& atlas=globe_.map().realms(j.rules.resources);
    const auto year=std::min(int(j.replay),atlas.years);
    const int population=atlas.people[year],homes=atlas.inhabited[year];
    const auto row=965.+top;
    image(art::HistoryPeople,486,row,168,d);
    mapNumber(population,661,row,d);
    image(art::PopulationUnit,744,row,44,d);
    image(art::Spark,805,row,8,d);
    image(art::HistoryHomes,891,row,88,d);
    mapNumber(homes,989,row,d);
    image(art::Spark,1050,row,8,d);
    image(art::CultureUnit,1143,row,111,d);
    mapNumber(atlas.civilizationCount[year],1246,row,d);
    image(art::Spark,1307,row,8,d);
    image(art::LoneVillage,1415,row,159,d);
    mapNumber(atlas.independent[year],1540,row,d);
    const double t=std::min(1.,j.replay/atlas.years),x=UI::timelineLeft+t*UI::timelineWidth;
    const auto barY=UI::timelineY+top;
    put(art::TimelineInk,960,barY,UI::timelineWidth,2,d*.38);
    put(art::TimelineInk,(UI::timelineLeft+x)*.5,barY,UI::timelineWidth*t,3,d);
    for(int i=0;i<=4;i++)image(art::Spark,UI::timelineLeft+UI::timelineWidth*i/4.,barY,8,d);
    image(art::GoldGlow,x,barY,119,d);image(art::SurveyPin,x,barY,30,d);
    image(j.paused?art::ScrubResume:art::ScrubHelp,1717,995.+top,364,d);
    image(art::HistoryHelp,194,995.+top,268,d);
}
void Presentation::warmMap(){
    warmSelection();
    for(const auto& digit:numerals)image(digit,0,0,22);
    for(auto r:icons)image(r,0,0,157);
    for(auto r:art::NameFirst)image(r,0,0,50);
    for(auto r:art::NameLast)image(r,0,0,50);
    for(auto r:art::NameFirstSmall)image(r,0,0,35);
    for(auto r:art::NameLastSmall)image(r,0,0,35);
    for(auto r:art::PlaceKinds)image(r,0,0,nameWidth);
    for(auto r:art::OriginNames)image(r,0,0,nameWidth);
    for(auto r:art::PlaceNature)image(r,0,0,397);
    for(auto r:{art::WorldBase,art::RegionBase,art::ZoneEffect,art::NearEffect})image(r,0,0,80);
    for(auto r:{art::Provinces,art::Rivers})image(r,0,0,307);
    for(auto r:{art::IntoProvince,art::FindPlace})image(r,0,0,194);
    for(auto r:{art::SeatKey,art::VillageKey,art::MineKey,art::GameLand,art::GameSea})image(r,0,0,77);
    for(auto r:{art::ZoneFarms,art::ZoneOre,art::Towns,art::Havens})image(r,0,0,82);
    image(art::ZonePercent,0,0,32);
    image(art::RuinKey,0,0,138);
    image(art::StableScore,0,0,80);
    image(art::MapGuide,0,0,344);image(art::KeyHelp,0,0,621);
    image(art::EpochFour,0,0,314);
    image(art::HistoryEpoch,0,0,145);image(art::HistoryYear,0,0,43);
    image(art::HistoryDawn,0,0,203);image(art::HistoryLinks,0,0,396);
    image(art::HistoryKey,0,0,39);image(art::HistoryStart,0,0,188);image(art::HistoryStop,0,0,163);
    image(art::ScrubHelp,0,0,364);image(art::ScrubResume,0,0,364);
    image(art::HistoryPeople,0,0,168);image(art::HistoryHomes,0,0,88);image(art::HistoryHelp,0,0,268);
    image(art::HamletAge,0,0,397);image(art::Solitude,0,0,397);
    image(art::PopulationUnit,0,0,44);image(art::StatesUnit,0,0,44);image(art::OriginDate,0,0,111);
    image(art::CultureUnit,0,0,111);image(art::LoneVillage,0,0,159);image(art::SinceDawn,0,0,230);
    image(art::ThisSite,0,0,86);
}
void Presentation::mapControls(const UI& ui,double d){
    const double top=layout_.extra(),w=layout_.w/layout_.scale;
    const auto& j=ui.trip;
    if(!j.site || !j.world)return;
    const bool local=j.closeView;
    const double phase=local?smooth(.47,.96,j.dive):1.-smooth(.02,.52,j.dive);
    const double a=d*phase;
    const int layer=int(j.layer);
    if(a>.001 && !j.geography() && !j.watching()){
        const auto labels=ui.pins(top,layout_.margin());
        const auto markAlpha=a*smooth(.63,.91,j.flight);
        leaders_.clear();
        for(auto& pin:labels){
            if(pin.id>=int(j.areas.size()))continue;
            const auto p=pin.anchor,end=pin.label;
            const double dx=end.x-p.x,dy=end.y-p.y;
            const double t=std::min(1.,std::min(110./std::max(1.,std::abs(dx)),29./std::max(1.,std::abs(dy))));
            if(1.-t>.25)stroke(leaders_,{p.x+.25*dx,p.y+.25*dy},{end.x-t*dx,end.y-t*dy},2.6);
        }
        if(!leaders_.empty()){
            flush();renderer_.composite(threadInk_,leaders_,float(markAlpha*.94));
        }
        for(const auto& pin:labels){
            const bool over=ui.selected==UI::firstPin+pin.id;
            const auto b=pin.label;
            if(pin.id>=int(j.areas.size())){
                const auto& region=j.world->landforms.regions[pin.id-j.areas.size()];
                const bool hot=over || pin.selected;
                put(hot?art::RegionChosen:art::MapNameShade,b.x,b.y,219,54,markAlpha*(hot?.89:.64));
                naturalName(region,b.x,b.y,markAlpha*(hot?1.:.84));
                continue;
            }
            const auto& area=j.areas[pin.id];
            if(over)image(art::GoldGlow,b.x,b.y,326,markAlpha*.58);
            put(pin.selected?art::RegionChosen:art::RegionLabel,b.x,b.y,294,65,markAlpha);
            if(local)image(art::StateSeal[j.seals[pin.id]],b.x-87,b.y,45,markAlpha);
            const double intensity=markAlpha*(pin.selected || over?1.:.90);
            if(!local && area.civilization>=0){
                for(const auto& c:j.cultures)if(c.id==area.civilization)
                    image(art::Insignia[c.emblem],b.x-105,b.y,60,intensity);
                regionRoot(j.atlas().civilizations[area.civilization].name,b.x-26,b.y,intensity);
                word(art::DomainName,b.x+71,b.y,intensity);
            }else stateName(area,b.x+(local?17:0),b.y,intensity);
        }
    }
    if(j.watching()){
        put(art::MapCorner,180,71.-top,994,597,d);
        put(art::MapBase,960,1080+top-167,w+2,336,d);
        image(art::Rivers,199,106-top,307,d);
        if(j.replay<1.)image(art::HistoryDawn,175,187-top,203,d);
        else{
            image(art::HistoryEpoch,135,187-top,145,d);
            image(art::Spark,221,187-top,6,d);
            mapNumber(std::min(int(j.replay),j.year()),272,187-top,d);
            image(art::HistoryYear,317,187-top,43,d);
        }
        put(art::RegionLabel,276,861.+top,477,53,d*.78);
        image(art::HistoryLinks,276,861.+top,396,d);
        chronicleBar(ui,UI::row(ui.screen,UI::historyButton,top).y,top,a);
        return;
    }
    const auto bar=UI::row(ui.screen,2,top);
    put(art::LayerBar,bar.x,bar.y,638,77,d);
    for(int i=0;i<3;i++){
        const auto at=UI::row(ui.screen,i+1,top);
        const bool hovered=ui.selected==i+1,active=i==layer;
        if(active || hovered)put(art::GoldGlow,at.x,at.y,329,142,d*(active?.46:.28));
        if(i==1 && !local)word(art::CultureLayer,at.x,at.y,d*(active||hovered?1.:.79));
        else image(icons[i],at.x,at.y,157,d*(active||hovered?1.:.79));
        if(active){
            image(art::Spark,at.x,at.y+37,11,d);
            put(art::Rule,at.x,at.y+36,169,6,d);
        }
    }
    if(ui.offersHistory())chronicleBar(ui,UI::row(ui.screen,UI::historyButton,top).y,top,a);
    if(!j.watching() && a>.001){
        if(j.closeView)fieldMarkers(ui,a);
        directoryPanel(ui,a);
        mapModes(ui,a);
        if(ui.chooser)optionPanel(ui,a);
        if(ui.preparing)preparationPanel(ui,a);
        if(ui.scoreOpen)scorePanel(ui,a);
        if(ui.confirmed)foundingPanel(ui,a);
    }
}
}
