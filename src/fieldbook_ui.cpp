#include "presentation.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mandate {
namespace {
static_assert(std::size(art::Sustenance)==size_t(Livelihood::Count));
static_assert(std::size(art::Heritage)==size_t(Craft::Count));
static_assert(std::size(art::RecordCraft)==size_t(Craft::Count));
static_assert(std::size(art::Cargo)==size_t(Supply::Count));
static_assert(std::size(art::Vein)==size_t(Mineral::Count));
static_assert(std::size(art::SourceNames)==size_t(Water::Count));
static_assert(std::size(art::RiskText)==size_t(Hazard::Count));
static_assert(std::size(art::MainRisk)==size_t(Hazard::Count));
static_assert(std::size(art::WaterReq)==Prospecting::choices[0] && std::size(art::MineReq)==Prospecting::choices[1]);
static_assert(std::size(art::FarmReq)==Prospecting::choices[2] && std::size(art::TradeReq)==Prospecting::choices[3]);
static_assert(std::size(art::RiskReq)==Prospecting::choices[4] && std::size(art::Requirement)==Prospecting::filters);
static_assert(std::size(art::RelaxHint)==Prospecting::filters);
constexpr std::array grades{art::Grade0,art::Grade1,art::Grade2,art::Grade3,art::Grade4};
}

void Presentation::fieldKey(Rect key,Rect title,Pos p,bool hot,double a){
    if(hot)put(art::GoldGlow,p.x,p.y,311,110,a*.67);
    const auto x=p.x-title.width*.345-8.;
    image(art::MapKey,x,p.y,43,a);
    word(key,x,p.y,a);word(title,p.x+27,p.y,a);
}
void Presentation::folioFrame(double x,double y,double w,double h,double a){
    put(art::FolioWash,x,y,w,h,a*.988);
    for(int sign:{-1,1}){
        put(art::TimelineInk,x,y+sign*h*.5,w,2,a*.84);
        put(art::TimelineInk,x+sign*w*.5,y,2,h,a*.54);
        for(int edge:{-1,1})image(art::Marker,x+edge*w*.5,y+sign*h*.5,19,a);
    }
}
void Presentation::changeNumber(int value,double x,double y,double a){
    if(value)image(value<0?art::MinusMark:art::PlusMark,x-28,y,32,a);
    mapNumber(std::abs(value),x,y,a);
}
void Presentation::meter(int value,int maximum,double x,double y,double width,double a,bool danger){
    put(art::SoftBar,x+width*.5,y,width,6,a*.75);
    const auto v=std::clamp(double(value)/maximum,0.,1.)*width;
    if(v>0.)put(danger?art::ScarletBar:art::MintBar,x+v*.5,y,v,6,a);
}
void Presentation::mineralLine(const FreeSite& site,double x,double y,double step,double a,bool full){
    // The compact columns only enumerate veins that are present. Keep
    // the footer's full legend, including zeros, for reading the map.
    if(!full){
        const auto n=site.resources.kinds();
        if(!n){word(art::NoneKnown,x,y,a*.72);return;}
        step=std::min(step,176./n);
        x-=(n-1)*step*.5+10.;
    }
    for(int k=0;k<int(Mineral::Count);k++){
        const int count=site.resources.mines[k];
        if(!full && !count)continue;
        const double ink=a*(count?1.:.64);
        if(full || step<53.)image(art::Vein[k],x,y,full?39.:24.,ink);
        else word(art::OreNames[k],x,y,ink);
        if(full)word(art::OreNames[k],x+35,y,ink);
        mapNumber(count,x+(full?74.:step<53.?20.:27.),y,ink);
        x+=step;
    }
}
void Presentation::recordPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto* profile=j.profile();
    const auto& at=*j.site;
    if(!profile){
        image(art::Etching[int(Livelihood::Count)],274,354,172,a);
        word(art::OutsideTitle,274,487,a);
        word(at.partner<0?art::EmptyLand:art::SeatOnly,274,553,a);
        if(at.partner>=0){
            word(art::NextMarket,180,610,a);
            stateName(j.areas[at.partner],326,610,a);
        }
        image(art::Rule,274,677,475,a*.48);
        word(art::OutsideCraft,274,742,a);word(art::OwnMeans,274,799,a);
        return;
    }
    const auto& c=*profile;
    const auto& domain=j.atlas().civilizations[c.id];
    const auto& land=j.world->landforms.regions[c.heartRegion];
    image(art::Insignia[c.emblem],68,258,60,a);
    regionRoot(domain.name,152,258,a);
    word(art::DomainName,254,258,a);
    mapNumber(domain.people,394,258,a);image(art::PopulationUnit,489,258,44,a);
    image(art::Rule,274,302,513,a*.42);
    word(art::MarkPlace,94,344,a);
    naturalName(land,237,344,a);
    mapNumber(domain.states,422,344,a);image(art::StatesUnit,471,344,44,a);
    const auto pair=[&](Rect left,int m,Rect right,int n,double y){
        word(left,115,y,a);mapNumber(m,223,y,a);
        image(art::Spark,274,y,6,a*.7);
        word(right,366,y,a);mapNumber(n,464,y,a);
    };
    pair(art::WetTowns,c.riverTowns,art::Mined,c.mineTowns,399.);
    pair(art::Trail,c.roads,art::Fluvial,c.rivers,450.);
    word(art::SailingRoutes,115,501,a);mapNumber(c.sea,223,501,a);
    image(art::Spark,274,501,6,a*.7);image(art::Havens,366,501,82,a);mapNumber(c.ports,464,501,a);
    image(art::Rule,274,541,511,a*.55);
    word(art::CivLevel,111,579,a);word(art::Stages[c.level()],300,579,a);
    mapNumber(c.development(),412,579,a);image(art::OutOf,481,579,94,a*.9);
    const int values[]{c.settlementScale,c.exchange,c.continuity},limits[]{40,35,25};
    for(int k=0;k<3;k++){
        const double y=635.+52*k;
        word(art::GaugeLabels[k],115,y,a);
        meter(values[k],limits[k],201,y,199,a);
        mapNumber(values[k],461,y,a);
    }
    word(art::AgeMean,115,811,a);mapNumber(c.meanAge,214,811,a);word(art::YearUnit,260,811,a);
    word(art::Links,372,811,a);mapNumber(c.partners,474,811,a);
}

void Presentation::comparisonPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const bool compare=j.comparing();
    const auto& s=*j.site;
    const double x=compare?244.:350.;
    const auto intensity=[&](int id){return ui.selected==id?a:.9*a;};
    if(compare){
        word(art::MapName,89,242,a);word(art::Impact,89,281,a);
        naturalName(j.world->landforms.regions[s.region],x,242,a);
        naturalName(j.world->landforms.regions[j.reference->site.region],437,242,a);
    }else{
        naturalName(j.world->landforms.regions[s.region],122,250,a);
        word(art::Impact,351,250,a);mapNumber(j.estimate(s).score(),451,250,a);
    }
    const auto printScore=[&](const FreeSite& p,double pos){
        const auto rating=j.estimate(p).score();
        image(grades[Difficulty{rating}.level()],pos-23,280,91,a);mapNumber(rating,pos+44,280,a);
    };
    if(compare){printScore(s,x);printScore(j.reference->site,437);}
    else word(j.reference?art::SavedHere:art::CompareHelp,274,291,a);
    image(art::Rule,274,312,501,.44*a);
    const Rect rows[]{art::LocalHeight,art::SourceLabel,art::Temperature,art::PeriodTitle,art::Cropland,art::ForestPct,
                      art::Orefield,art::Flood,art::Animals,art::Crowd,art::RouteAccess,art::Influence,art::RiskTitle};
    const auto baseline=[](int i){return 366.+33*i;};
    for(int i=0;i<int(std::size(rows));i++){
        const auto y=baseline(i-1);
        word(rows[i],compare?88.:108.,y,a*.91);
        if(i==2 || i==6 || i==9)image(art::Rule,274,y+16,498,a*.21);
    }
    const auto column=[&](const FreeSite& place,double cx){
        const auto& r=place.resources;
        mapNumber(place.metres,cx-17,baseline(-1),a);word(art::Meter,cx+39,baseline(-1),a);
        if(r.flowing()){
            word(art::SourceNames[int(r.water)],cx-41,baseline(0),a);
            word(art::WaterReach[r.waterDistance<.25?0:r.waterDistance<.8?1:2],cx+40,baseline(0),a);
        }else word(art::SourceNames[int(r.water)],cx,baseline(0),a);
        const bool mild=r.rain>=41 && r.rain<75;
        word(art::Warmth[r.heat<19?0:r.heat<40?1:r.heat<76?2:r.heat<94?3:4],cx-(mild?53.:40.),baseline(1),a);
        word(art::Rainfall[r.rain<22?0:r.rain<41?1:r.rain<75?2:3],cx+(mild?32.:40.),baseline(1),a);
        mapNumber(r.season,cx-27,baseline(2),a);word(art::Moons,cx+24,baseline(2),a);
        const auto pct=[&](int row,int value){
            const double left=compare?cx-61.:cx-128.;
            const auto y=baseline(row);
            meter(value,100,left,y,compare?56.:153.,a);
            mapNumber(value,cx+(compare?28.:72.),y,a);
            image(art::ZonePercent,cx+(compare?62.:111.),y,32,a);
        };
        pct(3,place.arable);pct(4,r.woods);
        mineralLine(place,cx,baseline(5),75.,a,false);
        const auto danger=[&](int row,int value){
            meter(value,100,cx-(compare?61.:128.),baseline(row),compare?75.:153.,a,value>=50);
            word(art::RiskGrades[value<33?0:value<66?1:2],cx+(compare?48.:80.),baseline(row),a);
        };
        danger(6,r.flood);danger(7,r.beasts);danger(8,r.competition);
        word(art::MarketAt[int(place.access)],cx,baseline(9),a);
        mapNumber(r.neighbours,cx-12,baseline(10),a);image(art::StatesUnit,cx+23,baseline(10),44,a);
        word(art::MainRisk[int(r.risk)],cx,baseline(11),a);
        if(compare){
            if(place.civilization<0)word(art::OutsideGroup,cx-53,768,a);
            else regionRoot(j.atlas().civilizations[place.civilization].name,cx-53,768,a,true);
            word(art::RecordCraft[int(j.craftAt(place))],cx+34,768,a);
        }
    };
    column(s,x);
    if(compare)column(j.reference->site,437.);
    word(compare?art::CompareLegend:art::NaturalScale,compare?88.:274.,767,a*.86);
    for(const int id:{UI::storeSite,UI::swapSite,UI::forgetSite}){
        const auto p=ui.mapAt(id,layout_.extra());
        if(!compare && id!=(j.reference?UI::forgetSite:UI::storeSite))continue;
        const auto opacity=intensity(id);
        put(id==UI::storeSite?art::RegionChosen:art::RegionLabel,p.x,p.y,id==UI::storeSite?194:134,50,a*.92);
        if(ui.selected==id)image(art::GoldGlow,p.x,p.y,184,a*.69);
        word(id==UI::storeSite?art::Booking:id==UI::swapSite?art::SwitchSite:art::ForgetSite,p.x,p.y,opacity);
    }
    if(!compare)word(art::OtherSpot,j.reference?199.:373.,814,a*.77);
}

void Presentation::searchPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& search=ui.search;
    const auto& v=search.criteria;
    word(art::LookAround,274,241,a);
    const bool wild=(search.surveyed?search.culture:j.culture())<0;
    const Rect selected[]{art::WaterReq[v[0]],art::MineReq[v[1]],art::FarmReq[v[2]],
                          wild && v[3]==4?art::SameRegion:art::TradeReq[v[3]],art::RiskReq[v[4]]};
    for(int k=0;k<Prospecting::filters;k++){
        const int id=UI::firstCriterion+k;
        const auto p=ui.mapAt(id,layout_.extra());
        word(art::Requirement[k],101,p.y,a);
        if(ui.selected==id)put(art::GoldGlow,333,p.y,407,83,.6*a);
        image(art::Less,p.x-138,p.y,29,.9*a);image(art::Arrow,p.x+138,p.y,29,.9*a);
        word(selected[k],p.x,p.y,a*(v[k]?1.:.74));
        if(k!=Prospecting::filters-1)image(art::Rule,274,p.y+26,487,a*.25);
    }
    for(const int id:{UI::prospectButton,UI::resetCriteria}){
        const auto p=ui.mapAt(id,layout_.extra());
        put(id==UI::prospectButton?art::RegionChosen:art::RegionLabel,p.x,p.y,id==UI::prospectButton?271:164,58,a);
        if(ui.selected==id)image(art::GoldGlow,p.x,p.y,295,a*.8);
        word(id==UI::prospectButton?art::SearchAction:art::ResetChoices,p.x,p.y,a);
    }
    if(search.results.empty()){
        image(art::Compass,274,715,244,a*.18);
        word(search.surveyed?art::ScanEmpty:art::ScanPrompt,274,676,a);
        word(search.relax>=0?art::RelaxHint[search.relax]:search.surveyed?art::TryAgain:art::ScanNote,274,751,a*.9);
        return;
    }
    for(int i=0;i<int(search.results.size());i++){
        const auto& p=search.results[i];
        const auto y=ui.mapAt(UI::firstResult+i,layout_.extra()).y;
        if(j.target()==p.point)image(art::CultureSelected,274,y,512,a);
        if(ui.selected==UI::firstResult+i)put(art::GoldGlow,274,y,562,114,a*.56);
        const auto score=j.estimate(p).score();
        image(art::ScoutTag,62,y,54,a);word(art::Ranking[i],62,y,a);
        naturalName(j.world->landforms.regions[p.region],167,y-16,a);
        word(art::SourceNames[int(p.resources.water)],292,y-16,a);
        word(art::CropHint,124,y+17,a);
        mapNumber(p.arable,175,y+17,a);image(art::ZonePercent,204,y+17,32,a);
        if(!p.ore)word(art::NoneKnown,282,y+17,a*.8);
        else for(int k=0,slot=0;k<int(Mineral::Count);k++)if(p.resources.mines[k])
            image(art::Vein[k],282.+(slot++-(p.resources.kinds()-1)*.5)*29.,y+17,31,a);
        image(grades[Difficulty{score}.level()],402,y-16,91,a);mapNumber(score,477,y-16,a);
        if(p.civilization>=0){
            regionRoot(j.atlas().civilizations[p.civilization].name,395,y+17,a,true);
            word(art::GroupSuffix,460,y+17,a);
        }else word(art::NoRegion,425,y+17,a);
        if(i!=int(search.results.size())-1)image(art::Rule,274,y+39,502,a*.25);
    }
}

void Presentation::fieldMarkers(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto f=j.frame();const auto s=j.globe();
    const auto pin=Pos{s.x+dot(j.target(),f.right())*s.scale,s.y-dot(j.target(),f.up())*s.scale};
    for(const auto& m:ui.annotations(layout_.extra(),layout_.margin())){
        const auto pos=m.label,at=m.anchor;
        if(m.id==UI::waterMark){
            const double distance=std::hypot(at.x-pin.x,at.y-pin.y);
            leaders_.clear();
            for(double t=30.;t+5.<distance-9.;t+=11.){
                const auto step=[&](double n){return Pos{mix(pin.x,at.x,n/distance),mix(pin.y,at.y,n/distance)};};
                stroke(leaders_,step(t),step(t+5.),3.8);
            }
            if(!leaders_.empty()){flush();renderer_.composite(riverInk_,leaders_,float(.98*a));}
            image(art::OpalMark,at.x,at.y,37,a);
            continue;
        }
        const double length=std::hypot(at.x-pos.x,at.y-pos.y);
        if(length>1.){
            const bool overPin=std::hypot(at.x-pin.x,at.y-pin.y)<31.;
            const auto step=[&](double n){return Pos{mix(at.x,pos.x,n/length),mix(at.y,pos.y,n/length)};};
            leaders_.clear();
            stroke(leaders_,step(overPin?29.:0.),step(length-22),2.4);
            flush();renderer_.composite(threadInk_,leaders_,float(.98*a));
            if(!overPin)image(art::Marker,at.x,at.y,18,a);
        }
        if(ui.selected==m.id)image(art::GoldGlow,pos.x,pos.y,120,a);
        if(m.id==UI::swapSite){
            image(art::MemoMark,pos.x,pos.y,57,a);word(art::ReferenceKey,pos.x,pos.y,a);
        }else{
            image(art::ScoutTag,pos.x,pos.y,56,a);
            word(art::Ranking[m.id-UI::firstResult],pos.x,pos.y,a);
        }
    }
}
void Presentation::preparationPanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto& site=*j.site;
    const bool near=j.closeView;
    const auto first=ui.mapAt(UI::firstPlan,layout_.extra());
    const auto count=ui.planCount();
    const double y=first.y-72.;
    folioFrame(first.x,y+count*36,752,(count+1)*72.+6.,a);
    word(near?art::CargoHeading:art::HeritageHeading,1294,y,a);
    word(art::AfterChoice,1776,y,a);
    auto rating=j.estimate(site);
    for(int i=0;i<count;i++){
        const int id=UI::firstPlan+i;
        const auto pos=ui.mapAt(id,layout_.extra());
        const auto choice=near?i:int(j.crafts()[i]);
        if(near)rating.supplies=j.supplyEffect(site,Supply(choice));
        else rating.heritage=j.craftEffect(site,Craft(choice));
        if(i==ui.planIndex())put(art::RegionChosen,pos.x,pos.y,734,69,.8*a);
        else put(art::Rule,pos.x,pos.y-36,720,3.5,a*.38);
        if(ui.selected==id)put(art::GoldGlow,pos.x,pos.y,850,117,a*.64);
        if(i==ui.planIndex())image(art::Marker,1163,pos.y,23,a);
        word(near?art::Cargo[choice]:art::Heritage[choice],1249,pos.y,a);
        word(near?art::CargoUse[choice]:art::Knowhow[choice],1503,pos.y,a);
        image(grades[Difficulty{rating.score()}.level()],1747,pos.y,91,a);
        mapNumber(rating.score(),1833,pos.y,a);
    }
}
void Presentation::scorePanel(const UI& ui,double a){
    const auto& j=ui.trip;
    const auto estimate=j.estimate(*j.site);
    const double y=169.-layout_.extra();
    folioFrame(1672,y+157,448,389,a);
    word(art::ScoreHeading,1672,y,a);
    const int values[]{estimate.base,estimate.land,estimate.heritage,estimate.supplies,estimate.score()};
    for(int k=0;k<5;k++){
        const auto row=y+64.+k*57.;
        word(art::ScoreRow[k],1560,row,a);
        if(k==2)word(art::Heritage[int(j.craft())],1712,row,a);
        if(k==3)word(art::Cargo[int(j.supply)],1712,row,a);
        if(k==0 || k==4)mapNumber(values[k],1842,row,a);
        else changeNumber(values[k],1842,row,a);
        if(k==3)image(art::Rule,1672,row+30,426,a*.72);
    }
}
}
