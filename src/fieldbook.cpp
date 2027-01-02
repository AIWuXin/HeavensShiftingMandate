#include "menu.hpp"
#include "world.hpp"
#include <meridian/executor.hpp>
#include <algorithm>
#include <cmath>
#include <array>
#include <numbers>

namespace mandate {
bool Prospecting::matches(const FreeSite& place,int ignore)const{
    const auto& r=place.resources;
    if(ignore!=0)switch(criteria[0]){
    case 1:if(!r.flowing())return false;break;
    case 2:if(r.water!=Water::River && r.water!=Water::Stream)return false;break;
    case 3:if(!r.flowing() || r.flood>=33)return false;break;
    case 4:if(r.shore<=4 && place.ground!=Ground::Beach)return false;break;
    }
    const int mine=criteria[1];
    if(ignore!=1 && ((mine==1 && !place.ore) || (mine>=2 && !r.mines[mine-2])))return false;
    if(ignore!=2)switch(criteria[2]){
    case 1:if(place.arable<65)return false;break;
    case 2:if(r.woods<50)return false;break;
    case 3:if(r.season<9)return false;break;
    }
    if(ignore!=3)switch(criteria[3]){
    case 1:if(place.partner<0)return false;break;
    case 2:if(place.access!=Access::Frontier)return false;break;
    case 3:if(place.civilization>=0)return false;break;
    case 4:if(culture<0?(place.region!=region || place.civilization>=0):place.civilization!=culture)return false;break;
    }
    if(ignore!=4)switch(criteria[4]){
    case 1:if(r.flood>=33)return false;break;
    case 2:if(r.beasts>=33)return false;break;
    case 3:if(r.competition>=33)return false;break;
    case 4:if(std::max({r.flood,r.beasts,r.competition})>=33)return false;break;
    }
    return true;
}
void Prospecting::scan(const Journey& j,unsigned lanes){
    clear();
    if(!j.world || !j.site || !j.closeView)return;
    surveyed=true;center=j.target();culture=j.culture();region=j.site->region;
    const auto frame=meridian::planet::Frame(center);
    struct Option {FreeSite site;double cost;};
    std::vector<Option> options;
    std::array<int,filters> alternatives{};
    // A bounded spiral has even area per probe and crosses the date line
    // without a special case. No changes to the world or to the gold pin.
    constexpr int count=420;
    struct Probe {std::optional<FreeSite> site;double distance;};
    std::vector<Probe> probes(count);
    meridian::Executor workers(lanes);
    workers.run(count,12,[&](uint32_t,meridian::Range range){
        for(auto i=range.begin;i<range.end;i++){
            const auto angle=(i+1)*2.399963229728653;
            const auto distance=radius*std::sqrt((i+1.)/count);
            const auto axis=frame.right()*std::cos(angle)+frame.up()*std::sin(angle);
            const auto p=center*std::cos(distance*rad)+axis*std::sin(distance*rad);
            probes[i]={inspect(*j.world,p,j.rules.resources),distance};
        }
    });
    // Keep the spiral's original order for equal scores and filter hints.
    for(const auto& [site,distance]:probes){
        if(!site || j.occupied(site->point))continue;
        if(!matches(*site)){
            // Offer a specific way to broaden an empty search. Never
            // silently return a point that fails one of the five filters.
            if(options.empty())for(int k=0;k<filters;k++)
                alternatives[k]+=criteria[k]!=0 && matches(*site,k);
            continue;
        }
        const auto rating=j.estimate(*site);
        options.push_back({*site,double(rating.score())+distance*.45});
    }
    if(options.empty()){
        const auto best=std::max_element(alternatives.begin(),alternatives.end());
        if(*best)relax=int(best-alternatives.begin());
        return;
    }
    std::stable_sort(options.begin(),options.end(),[](const auto& a,const auto& b){return a.cost<b.cost;});
    for(const auto& item:options){
        if(std::any_of(results.begin(),results.end(),[&](const auto& prior){
            return dot(prior.point,item.site.point)>std::cos(2.*rad);
        }))continue;
        results.push_back(item.site);
        if(results.size()==3)break;
    }
}

int UI::planIndex()const{
    if(trip.closeView)return int(trip.supply);
    const auto list=trip.crafts();
    return int(std::find(list.begin(),list.end(),trip.craft())-list.begin());
}
Action UI::openBook(Folio page){
    if(!canOrbit() || !onMap() || trip.watching() || (page==Folio::Search && !trip.closeView))return Action::None;
    if(scenery || confirmed)return Action::None;
    if(folio==Folio::Towns)trip.clearObservation();
    closeMenus();
    folio=folio==page?Folio::Map:page;
    selected=folio==Folio::Search?firstCriterion:folio==Folio::Directory?indexButton:bookButton;
    if(dock() && trip.site && trip.glide>=1.){
        const auto f=trip.frame();const auto v=trip.target();const auto s=trip.globe();
        const auto x=s.x+dot(v,f.right())*s.scale;
        if(dot(v,f.center())>.3 && x>=0 && x<550.)trip.focus(v);
    }
    return Action::Accept;
}
Action UI::togglePlan(){
    if(!canOrbit() || !onMap() || trip.watching() || !trip.site)return Action::None;
    chooser=false;scoreOpen=false;preparing=!preparing;
    selected=preparing?firstPlan+planIndex():planValue;
    return Action::Tick;
}
Action UI::changePlan(int delta){
    if(!canOrbit() || !onMap() || trip.watching() || !trip.site)return Action::None;
    if(trip.closeView)trip.changeSupply(delta);
    else trip.changeCraft(delta);
    closeMenus();selected=planValue;
    return Action::Accept;
}
Action UI::adjustCriterion(int key,int delta){
    if(!canOrbit() || !trip.closeView || folio!=Folio::Search || key<0 || key>=Prospecting::filters)return Action::None;
    const int n=Prospecting::choices[key];
    search.criteria[key]=(search.criteria[key]+n+delta%n)%n;
    search.clear();return Action::Tick;
}
Action UI::bookAction(int id){
    if(!onMap() || !canOrbit() || trip.watching())return Action::None;
    if(id==bookButton)return openBook(Folio::Record);
    if(id==searchButton)return openBook(Folio::Search);
    if(id==previousPlan || id==nextPlan)return changePlan(id==previousPlan?-1:1);
    if(id==planValue)return togglePlan();
    if(id==scoreInfo){scoreOpen=!scoreOpen;return Action::Tick;}
    if(!trip.closeView)return Action::None;
    if(id==swapSite && trip.comparing()){
        if(!trip.exchangeSites())return Action::None;
        if(folio!=Folio::Record)return openBook(Folio::Record);
        return Action::Accept;
    }
    if(folio==Folio::Record){
        if(id==storeSite && trip.remember()){selected=6;return Action::Tick;}
        if(id==forgetSite && trip.reference){trip.reference.reset();selected=storeSite;return Action::Tick;}
    }
    if(folio!=Folio::Search)return Action::None;
    if(id>=firstCriterion && id<firstCriterion+Prospecting::filters)return adjustCriterion(id-firstCriterion,1);
    if(id==prospectButton){
        search.scan(trip,std::min(4u,WorldMap::generationLanes()));
        frameResults();return Action::Accept;
    }
    if(id==resetCriteria){search={};return Action::Tick;}
    if(id>=firstResult && id<firstResult+int(search.results.size())){
        const auto& place=search.results[id-firstResult];
        if(markSite(place.point)!=Action::None){
            trip.focus(place.point,std::max(1.,trip.zoomTo));return Action::Accept;
        }
    }
    return Action::None;
}

// Fit the gold pin and the short list in the part of the map clear of
// controls. Work in a tangent plane so a survey can span the date line.
void UI::frameResults(){
    if(search.results.empty())return;
    using namespace meridian::planet;
    auto best=search.center,axis=best;
    double scale=0.;
    for(int pass=0;pass<4;++pass){
        const Frame f(axis);
        double x0=dot(search.center,f.right()),x1=x0,y0=dot(search.center,f.up()),y1=y0;
        for(const auto& r:search.results){
            const double x=dot(r.point,f.right()),y=dot(r.point,f.up());
            x0=std::min(x0,x);x1=std::max(x1,x);
            y0=std::min(y0,y);y1=std::max(y1,y);
        }
        const double fit=std::min({trip.zoomTo,566./std::max({.001,-x0,x1})/(Journey::regionalScale*Journey::provinceRatio),
                                  163./std::max({.001,-y0,y1})/(Journey::regionalScale*Journey::provinceRatio)});
        if(fit>scale){scale=fit;best=axis;}
        if(fit>=trip.zoomTo)break;
        axis=unit(axis+f.right()*((x0+x1)*.5)+f.up()*((y0+y1)*.5));
    }
    trip.focus(best,scale);
}

std::vector<UI::SurveyMark> UI::annotations(double extra,double margin)const{
    std::vector<SurveyMark> out;
    if(!trip.closeView || !trip.site || trip.watching() || scenery)return out;
    const auto f=trip.frame();
    const auto s=trip.globe();
    const auto project=[&](Direction p){return Pos{s.x+dot(p,f.right())*s.scale,s.y-dot(p,f.up())*s.scale};};
    const auto gold=project(trip.target());
    const auto visible=[&](Pos p){
        return p.x>=(dock()?579.:34.-margin) && p.x<1888.+margin && p.y>=237.-extra && p.y<=676.+extra;
    };
    const auto& r=trip.site->resources;
    if((folio==Folio::Record || folio==Folio::Search) && r.flowing() && dot(f.center(),r.source)>.30){
        const auto at=project(r.source);
        if(visible(at) && std::hypot(at.x-gold.x,at.y-gold.y)>42.)out.push_back({waterMark,at,at});
    }
    // A displaced badge gets a thin leader back to its exact position.
    // Reserve enough space for dragging the pin even at the widest scale.
    const auto mark=[&](int id,Direction p){
        if(dot(p,f.center())<.3)return;
        const auto at=project(p);
        if(!visible(at))return;
        for(const auto offset:std::array<Pos,13>{{{0,0},{0,-72},{72,0},{-72,0},{0,72},
                           {57,-57},{-57,-57},{57,57},{-57,57},{102,0},{-102,0},{0,102},{0,-102}}}){
            const Pos label{at.x+offset.x,at.y+offset.y};
            if(!visible(label) || std::hypot(label.x-gold.x,label.y-gold.y)<67.)continue;
            if(std::any_of(out.begin(),out.end(),[&](const auto& other){
                return std::hypot(label.x-other.label.x,label.y-other.label.y)<59.;
            }))continue;
            out.push_back({id,at,label});break;
        }
    };
    if(folio==Folio::Search)for(int k=0;k<int(search.results.size());k++)mark(firstResult+k,search.results[k].point);
    if(trip.reference && trip.reference->site.point!=trip.target())mark(swapSite,trip.reference->site.point);
    return out;
}
}
