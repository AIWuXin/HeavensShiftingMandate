#include "menu.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>

namespace {
using namespace mandate;
using namespace meridian::planet;
using Clock=std::chrono::steady_clock;
using Snapshot=std::shared_ptr<const WorldMap>;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}

UI start(const Snapshot& world,int resources){
    UI ui;
    ui.advance(duration+53.);ui.activate();ui.advance(6.);
    auto& j=ui.trip;
    j.rules=world->rules;j.rules.resources=resources;
    ui.select(8);ui.activate();ui.advance(1.);
    check(ui.activate()==Action::Land,"travel to selected world");
    j.bind(world);ui.advance(2.);
    check(j.site && ui.step()==3 && !j.country(),"start on land");
    return ui;
}
void click(UI& ui,int id){
    const auto at=ui.mapAt(id);
    check(ui.hit(at)==id && ui.click(at)!=Action::None,"visible control accepts a click");
}
void cultures(UI& ui){
    auto& j=ui.trip;
    const auto people=j.atlas().people;
    std::set<Livelihood> types;
    std::set<int> levels;
    if(j.featured && int(j.cultures.size())>j.featured){click(ui,UI::indexButton);click(ui,UI::allTab);click(ui,UI::indexButton);}
    for(int k=0;k<int(j.cultures.size());k++){
        j.chooseCulture(k);ui.advance(.8);
        const auto* c=j.profile();
        check(c && j.rank()==k && !j.country(),"culture focuses a region, no polity");
        types.insert(c->type);levels.insert(c->level());
        const auto options=j.crafts();
        const auto has=[&](Craft x){return std::find(options.begin(),options.end(),x)!=options.end();};
        check(options.size()>=2 && options.front()==j.craft() &&
            std::set<Craft>(options.begin(),options.end()).size()==options.size(),"initial craft and alternatives");
        check(has(Craft::Sailing)==(c->ports!=0) && has(Craft::Metal)==(c->mineTowns!=0) &&
            has(Craft::Canals)==(c->rivers+c->riverTowns>0),"skills supported by local geography");
        check(c->settlementScale<=40 && c->exchange<=35 && c->continuity<=25 && c->development()>=0 &&
              c->development()<=100 && c->level()>=0 && c->level()<4,"components and level");
        const auto point=j.target();
        const auto score=j.estimate(*j.site);
        click(ui,UI::bookButton);
        check(ui.folio==Folio::Record && ui.adjust(1)==Action::None && j.target()==point,"book does not rotate hidden list");
        click(ui,UI::planValue);
        check(ui.preparing && ui.planCount()==int(options.size()),"heritage chooser");
        click(ui,UI::firstPlan+1);
        const auto next=j.estimate(*j.site);
        check(!ui.preparing && j.craft()==options[1] && score.land==next.land && score.base==next.base &&
              score.supplies==next.supplies && next.heritage==j.craftEffect(*j.site,options[1]),"only heritage changed");
        click(ui,UI::scoreInfo);
        check(ui.scoreOpen && ui.back()==Action::Tick && !ui.scoreOpen && ui.folio==Folio::Record,"close top layer first");
        click(ui,0);
        check(ui.folio==Folio::Map && j.target()==point && j.atlas().people==people,"no change to the past");
    }
    if(j.rules==WorldRules{})check(types.size()>=3 && levels.size()>=3,"distinct default societies");
    for(int k=0;k<int(j.cultures.size());k++){
        j.chooseCulture(k);check(j.craft()==j.crafts()[1],"choices retained separately");
        j.changeCraft(-1);
    }
    if(!j.cultures.empty())j.chooseCulture(0);
    else{
        check(!j.profile() && j.crafts().size()==2 && j.craft()==Craft::Foraging,"no civilisation fallback");
        click(ui,UI::nextPlan);check(j.craft()==Craft::Farming,"outlying cultivation");
    }
    ui.advance(.8);
    const auto mark=j.target();
    const auto craft=j.craft();
    ui.back();ui.advance(1.3);ui.activate();j.bind(j.world);ui.advance(2.);
    check(j.target()==mark && j.craft()==craft && j.atlas().people==people,"same world keeps the expedition");
}

void validate(const Journey& j,const FreeSite& s){
    const auto& m=*j.world;
    const auto& r=s.resources;
    const auto estimate=j.estimate(s);
    check(estimate.score()==std::clamp(estimate.base+s.burden+estimate.heritage+estimate.supplies,1,100),"total");
    check(r.season>=0 && r.season<=12 && r.neighbours>=0,"seasons and neighbours");
    for(int n:{r.rain,r.heat,r.flood,r.beasts,r.competition,r.woods,r.shore,s.arable})
        check(n>=0 && n<=100,"bounded local percentage");
    check(r.woods+s.arable<=100,"woodland is not immediately available farmland");
    std::array<int,int(Mineral::Count)> counts{};
    for(const auto& m0:m.ores)if(WorldMap::rich(m0,j.rules.resources) &&
        dot(m0.point,s.point)>std::cos(Resources::oreRadius*rad))counts[int(m0.mineral)]++;
    check(std::equal(counts.begin(),counts.end(),r.mines) &&
          std::accumulate(counts.begin(),counts.end(),0)==s.ore,"per-type and total mineral count");
    check(r.flowing()==(r.water<=Water::Brook),"distinct land and river water");
    if(r.flowing()){
        check(m.ground(r.source).elevation>0 && r.waterDistance<=Resources::waterRadius+1e-8 &&
              std::abs(dot(s.point,r.source)-std::cos(rad*r.waterDistance))<1e-8,"mapped freshwater intake");
        const auto nmax=int(std::ceil(length(s.point-r.source)/(.08*rad)));
        for(int n=1;n<nmax;n++)
            check(m.ground(unit(s.point*double(nmax-n)+r.source*double(n))).elevation>0,"fresh water separated by sea");
    }else check(!r.flood,"no simulated river flood outside catchment");
    check(j.supplyEffect(s,Supply::Banks)==-std::min(8,r.flood/11) &&
        (j.supplyEffect(s,Supply::Mining)<0)==bool(s.ore) &&
        (j.supplyEffect(s,Supply::Wells)<0)==(r.water==Water::Scarce || r.water==Water::Rain),"equipment follows the site");
    check((j.craftEffect(s,Craft::Canals)<0)==r.flowing() &&
          (j.craftEffect(s,Craft::Metal)<0)==bool(s.ore),"craft follows the site");
}

void framed(const UI& ui){
    const auto& results=ui.search.results;
    for(const auto& layout:{Layout(1920,1080),Layout(900,820),Layout(2560,1080)}){
        const auto top=layout.extra(),edge=layout.margin();
        const auto visible=ui.annotations(top,edge);
        const auto names=ui.pins(top,edge);
        int found=0;
        for(const auto& m:visible){
            if(m.id<UI::firstResult)continue;
            ++found;
            check(ui.hit(m.label,top,edge)==m.id && !ui.coversMap(m.label,top) && !ui.atCursor(m.label),
                  "visible candidate has a matching hit target");
            for(const auto& n:names)check(std::abs(n.label.x-m.label.x)>123 || std::abs(n.label.y-m.label.y)>51,
                 "text avoids survey markers");
        }
        if(found!=int(results.size())){
            const auto f=ui.trip.frame();const auto s=ui.trip.globe();
            for(const auto& r:results)std::fprintf(stderr,"Candidate at (%.4f,%.4f), size=%.3f\n",
                s.x+dot(f.right(),r.point)*s.scale,s.y-dot(f.up(),r.point)*s.scale,s.scale);
            check(false,"all candidates fit the map");
        }
    }
}

// Verify the player-facing meaning of every filter independently of the
// production predicate, including a query re-run after an empty result.
void verifyCriteria(const Journey& j,const FreeSite& p,const std::array<int,Prospecting::filters>& q){
    const auto& r=p.resources;
    const bool water[]{true,r.flowing(),r.water==Water::River || r.water==Water::Stream,
                       r.flowing() && r.flood<33,r.shore>=5 || p.ground==Ground::Beach};
    const bool land[]{true,p.arable>=65,r.woods>=50,r.season>=9};
    const bool same=j.culture()<0?p.civilization<0 && p.region==j.site->region:p.civilization==j.culture();
    const bool neighbour[]{true,p.partner>=0,p.access==Access::Frontier,p.civilization<0,same};
    const bool safe[]{true,r.flood<33,r.beasts<33,r.competition<33,
                      r.flood<33 && r.beasts<33 && r.competition<33};
    const bool ore=q[1]==0 || (q[1]==1?p.ore>0:r.mines[q[1]-2]>0);
    check(water[q[0]] && ore && land[q[2]] && neighbour[q[3]] && safe[q[4]],"actual terms of all requested filters");
}

double survey(UI& ui,std::array<int,Prospecting::filters> criteria){
    auto& j=ui.trip;
    if(ui.folio!=Folio::Search)click(ui,UI::searchButton);
    click(ui,UI::resetCriteria);
    for(int k=0;k<Prospecting::filters;k++)for(int n=0;n<criteria[k];n++)click(ui,UI::firstCriterion+k);
    const auto pin=j.target();
    const auto before=Clock::now();
    click(ui,UI::prospectButton);
    const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-before).count();
    Prospecting serial;
    serial.criteria=criteria;
    serial.scan(j,1);
    check(serial.relax==ui.search.relax && serial.results.size()==ui.search.results.size(),
          "survey hints and result count must match a single lane");
    for(size_t k=0;k<serial.results.size();k++)
        check(serial.results[k].point==ui.search.results[k].point && serial.results[k].burden==ui.search.results[k].burden,
              "worker count changed survey order or burden");
    ui.advance(.9);
    check(ui.search.surveyed && ui.search.center==pin && j.target()==pin &&
          ui.search.results.size()<=3 && ui.search.criteria==criteria,"search keeps gold marker");
    for(const auto& candidate:ui.search.results){
        validate(j,candidate);
        verifyCriteria(j,candidate,criteria);
        check(ui.search.matches(candidate) && dot(candidate.point,pin)>=std::cos(Prospecting::radius*rad)-1e-10,
              "candidate meets conditions and radius");
        for(const auto& other:ui.search.results)if(&candidate!=&other)
            check(dot(candidate.point,other.point)<=std::cos(2.*rad),"separate candidates");
    }
    framed(ui);
    return ms;
}

void inspectSites(const Snapshot& world){
    auto ui=start(world,1);
    auto& j=ui.trip;
    std::set<Mineral> kinds;
    std::set<Water> waters;
    bool shortSeason=false,longSeason=false,change=false;
    int count=0,maxFlood=0,maxRisk=0;
    for(const auto& region:world->landforms.regions){
        const auto point=region.anchor;
        const auto site=inspect(*world,point,1).value();
        validate(j,site);
        for(int k=0;k<int(Mineral::Count);k++)if(site.resources.mines[k])kinds.insert(Mineral(k));
        waters.insert(site.resources.water);
        shortSeason|=site.resources.season<4;
        longSeason|=site.resources.season==12;
        maxFlood=std::max(maxFlood,site.resources.flood);
        maxRisk=std::max(maxRisk,site.resources.beasts);
        const auto lean=inspect(*world,point,0).value(),rich=inspect(*world,point,2).value();
        for(int k=0;k<int(Mineral::Count);k++)check(lean.resources.mines[k]<=site.resources.mines[k] &&
                site.resources.mines[k]<=rich.resources.mines[k],"richer world cannot remove a deposit");
        change|=lean.ore<rich.ore;
        check(lean.resources.water==rich.resources.water && lean.resources.season==rich.resources.season &&
              lean.resources.flood==rich.resources.flood && lean.metres==rich.metres,"resources leave physical terrain intact");
        ++count;
    }
    check(change && kinds.size()==size_t(Mineral::Count) && shortSeason && longSeason && waters.size()>=5 &&
          maxRisk>=60 && maxFlood>=33,"varied land conditions");
    std::printf("Surveyed %d geographic centres, %zu water types, %zu ore types, peak flood %d, peak beast risk %d.\n",
                count,waters.size(),kinds.size(),maxFlood,maxRisk);
}

void exercise(UI& ui,std::vector<double>& timings){
    auto& j=ui.trip;
    const auto at=j.target();
    const auto history=j.atlas().people;
    click(ui,6);ui.advance(1.5);
    check(j.closeView && j.target()==at,"same starting point in both steps");
    if(!j.geography() && !j.districts().empty())ui.selectCulture(0);
    ui.advance(.8);
    auto saved=*j.site;
    const auto skill=j.craft();const auto source=j.homeland();
    const auto rating=j.estimate(saved);
    click(ui,UI::bookButton);click(ui,UI::storeSite);
    check(j.reference && !j.comparing() && j.reference->site.point==saved.point && !j.country(),"geographical reference saved");
    timings.push_back(survey(ui,{}));
    check(!ui.search.results.empty(),"land near an inhabited or selected site");
    const auto places=ui.search.results;
    timings.push_back(survey(ui,{}));
    check(places.size()==ui.search.results.size(),"repeat survey");
    for(int k=0;k<int(places.size());k++)check(places[k].point==ui.search.results[k].point,"stable shortlist");
    if(j.rules==WorldRules{}){
        timings.push_back(survey(ui,{0,0,0,4,0}));
        check(!ui.search.results.empty(),"stay in own civilisation");
        for(const auto& p:ui.search.results)check(p.civilization==j.culture() && j.craftAt(p)==j.craft(),
            "culture constraint keeps knowledge");
        survey(ui,{});
    }
    const auto first=places.front();
    click(ui,UI::firstResult);ui.advance(.9);
    check(j.target()==first.point && j.area<0 && j.comparing() &&
        j.estimate(*j.site).score()==j.estimate(first).score(),"free candidate uses the previewed score");
    click(ui,UI::bookButton);
    for(int k=0;k<int(Supply::Count);k++){
        click(ui,UI::planValue);
        check(ui.planCount()==int(Supply::Count),"all supplies selectable");
        click(ui,UI::firstPlan+k);
        check(j.supply==Supply(k) && j.estimate(*j.site).supplies==j.supplyEffect(first,Supply(k)) &&
            j.estimate(j.reference->site).supplies==j.supplyEffect(saved,Supply(k)),"same pack, different benefits");
        check(j.reference->site.point==saved.point && j.target()==first.point,"configuration cannot move the sites");
    }
    click(ui,UI::nextPlan);
    click(ui,UI::swapSite);ui.advance(.8);
    check(j.target()==saved.point && !j.country() && j.homeland()==source && j.reference->site.point==first.point &&
          j.estimate(*j.site).score()==rating.score(),"two-way site reference");
    click(ui,UI::forgetSite);
    check(!j.reference && ui.folio==Folio::Record,"forget only the reference");
    if(j.rules==WorldRules{}){
        const auto pin=j.target();
        for(int k=0;k<4;k++){
            timings.push_back(survey(ui,{1,k+2,0,0}));
            for(const auto& result:ui.search.results)check(result.resources.mines[k] && result.resources.flowing(),
                "water and requested ore present");
            timings.push_back(survey(ui,{3,k+2,1,3}));
            for(const auto& result:ui.search.results)check(result.resources.flood<33 && result.resources.flowing() &&
               result.arable>=65 && result.resources.mines[k] && result.civilization<0,"four conditions applied together");
        }
        check(j.target()==pin,"repeated mixed searches preserve the pin");
        click(ui,UI::firstCriterion);
        check(!ui.search.surveyed && ui.search.results.empty(),"editing clears obsolete candidates");
        for(const auto conditions:std::array<std::array<int,Prospecting::filters>,3>{{{2,0,2,1,1},{4,0,3,2,2},{3,1,1,0,3}}})
            timings.push_back(survey(ui,conditions));
        timings.push_back(survey(ui,{0,0,0,0,4}));
        for(const auto& candidate:ui.search.results){
            const auto& v=candidate.resources;
            check(std::max({v.flood,v.beasts,v.competition})<33,"all three local risks low");
        }
    }
    // Also cover arbitrarily placed markers outside the named groups.
    bool wild=false;
    for(int k:j.world->landforms.priority){
        auto point=j.world->landforms.regions[k].anchor;
        if(!j.mark(point) || j.culture()>=0)continue;
        wild=true;check(!j.country() && j.craft()==skill && j.homeland()==source,"carry the selected skill into the wilderness");
        j.zoomTo=2.45;
        timings.push_back(survey(ui,{0,0,0,3}));
        for(const auto& p:ui.search.results)check(p.civilization<0,"beyond civilisation");
        if(j.rules==WorldRules{}){
            survey(ui,{0,0,0,4,0});
            for(const auto& p:ui.search.results)check(p.civilization<0 && p.region==j.site->region,"same wilderness");
        }
        break;
    }
    check(wild && j.atlas().people==history,"configuring doesn't alter history");
    const auto free=j.target();
    click(ui,UI::bookButton);click(ui,UI::storeSite);
    ui.back();ui.back();ui.advance(1.);
    check(ui.step()==3 && j.target()==at && j.reference && j.reference->site.point==free,"return keeps comparison");
    j.rules.resources=(j.rules.resources+1)%3;j.bind(j.world);
    check(j.site && j.target()==at && !j.reference,"fresh resource census invalidates old survey");
}

void seam(WorldMap& m){
    // Synthetic channels on a real land patch crossing longitude 180,
    // then a narrow strait between the pin and the intake.
    constexpr int w=WorldMap::width,h=WorldMap::height;
    for(int y=h/2-6;y<=h/2+6;y++)for(int x=-8;x<=8;x++)m.metres[y*w+(x&(w-1))]=100;
    const auto left=WorldMap::sample(w-3,h/2),right=WorldMap::sample(3,h/2);
    m.streams={{WorldMap::sample(3,h/2-1),WorldMap::sample(3,h/2+1),210.f}};
    m.tributaries.clear();m.indexWater();
    const auto locate=[&]{
        FreeSite s;s.point=left;s.metres=100;
        m.nearestWater(s);
        return s.resources;
    };
    const auto wet=locate();
    check(wet.water==Water::River && wet.flowing() && length(wet.source-right)<1.e-6,"water across date line");
    for(int y=h/2-5;y<=h/2+5;y++)m.metres[y*w]=0;
    const auto dry=locate();
    check(!dry.flowing() && dry.water==Water::Scarce,"water blocked by strait");
}
}

int main(int argc,char** argv){
    try{
        const bool stress=argc>1 && std::string(argv[1])=="--stress";
        std::vector<double> timings;
        WorldRules r;
        int runs=0;
        std::array<int,int(Livelihood::Count)> types{};
        std::array<int,4> levels{};
        int mixed=0,relaxed=0,empty=0;
        for(int i=0;i<(stress?60:3);i++){
            if(stress){
                r.roll();r.ocean=i%4==0?35:85;r.tilt=i%2==0?0:45;r.form=i%3;
                r.geology=i/3%3;r.climate=i/9%3;
            }else if(i==1)r={69164606,85,1,0,0,0,45};
            else if(i==2)r={97098635,35,2,2,1,2,0};
            const auto world=std::make_shared<WorldMap>(r);
            if(!i && !stress)inspectSites(world);
            for(int k=0;k<3;k++){
                try{
                    auto ui=start(world,k);
                    for(const auto& c:ui.trip.cultures){
                        ++types[int(c.type)];++levels[c.level()];
                    }
                    cultures(ui);
                    if(stress){
                        UI zoom=ui;
                        click(zoom,6);zoom.advance(1.5);
                        zoom.trip.zoomTo=2.45;
                        std::array<int,Prospecting::filters> q{};
                        for(int index=0;index<Prospecting::filters;index++)
                            q[index]=int((r.seed/(23u+31u*index)+k)%Prospecting::choices[index]);
                        // Include easy and moderately restrictive combinations.
                        for(int h=0;h<runs%4;h++)q[(runs+h)%Prospecting::filters]=0;
                        timings.push_back(survey(zoom,q));++mixed;
                        if(zoom.search.results.empty()){
                            ++empty;
                            if(zoom.search.relax>=0){
                                check(q[zoom.search.relax]!=0,"suggestion must refer to an active constraint");
                                q[zoom.search.relax]=0;
                                timings.push_back(survey(zoom,q));++relaxed;
                                check(!zoom.search.results.empty(),"advertised relaxation really finds a site");
                            }
                        }
                    }
                    exercise(ui,timings);++runs;
                }catch(...){std::fprintf(stderr,"World %08u, resources %d\n",r.seed,k);throw;}
            }
            if(!i){
                // Force an empty search without depending on the particular
                // locations of the procedural deposits in this seed.
                world->ores.clear();
                auto ui=start(world,1);
                click(ui,6);ui.advance(1.5);
                const auto point=ui.trip.target();
                survey(ui,{0,1,0,0});
                check(ui.search.surveyed && ui.search.results.empty() && ui.trip.target()==point && ui.search.relax==1,
                      "empty survey suggests relaxing ore filter and preserves the pin");
                seam(*world);
            }
        }
        std::sort(timings.begin(),timings.end());
        std::printf("Types (fields, rivers, mining, caravan, maritime) %d %d %d %d %d. Levels %d %d %d %d.\n",
                    types[0],types[1],types[2],types[3],types[4],levels[0],levels[1],levels[2],levels[3]);
        if(stress)std::printf("%d mixed surveys, %d empty results, %d verified hints.\n",mixed,empty,relaxed);
        std::printf("%d histories / %zu searches, median %.2f ms, p95 %.2f ms, max %.2f ms.\n",runs,timings.size(),
                    timings[timings.size()/2],timings[timings.size()*95/100],timings.back());
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
