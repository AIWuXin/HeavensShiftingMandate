#include "menu.hpp"
#include "world.hpp"

namespace mandate {
int UI::optionCount()const{
    const auto* a=trip.country();
    if(!trip.closeView || !a)return 0;
    return 1+(a->originCount==1 && a->origins[0].point==a->point?0:a->originCount);
}
Action UI::toggleOptions(){
    if(!canOrbit() || optionCount()<=1)return Action::None;
    preparing=false;scoreOpen=false;chooser=!chooser;
    selected=chooser?firstOption+1+trip.origin:originField;
    return Action::Tick;
}
Action UI::chooseOption(int id){
    const int index=id-firstOption;
    if(!chooser || index<0 || index>=optionCount() || !trip.place(trip.area,index-1))return Action::None;
    chooser=false;selected=6;trip.focus(trip.target());
    return Action::Accept;
}
Action UI::cycleOrigin(int delta){
    const int n=optionCount();
    if(!canOrbit() || n<2)return Action::None;
    const int next=(trip.origin+1+delta+n)%n;
    if(!trip.place(trip.area,next-1))return Action::None;
    trip.focus(trip.target());
    return Action::Tick;
}
std::vector<int> UI::mapItems()const{
    std::vector<int> items;
    if(!canOrbit())return items;
    if(preparing){
        for(int k=0;k<planCount();k++)items.push_back(firstPlan+k);
        return items;
    }
    if(chooser){
        for(int k=0;k<optionCount();k++)items.push_back(firstOption+k);
        return items;
    }
    if(trip.watching())return {1,2,3,historyButton};
    items={0,1,2,3,namesButton,scoreInfo,bookButton};
    if(offersHistory())items.push_back(historyButton);
    if(trip.closeView)items.push_back(searchButton);
    if(folio==Folio::Directory){
        if(trip.closeView || (trip.featured && trip.featured<int(trip.cultures.size()))){
            items.push_back(majorTab);items.push_back(allTab);
        }
        const int total=trip.entries();
        for(int k=0;k<Journey::pageSize && trip.pageIndex()*Journey::pageSize+k<total;k++)
            items.push_back(firstCulture+k);
        if(trip.pageCount()>1){items.push_back(prevPage);items.push_back(nextPage);}
    }else if(folio==Folio::Search){
        for(int k=0;k<Prospecting::filters;k++)items.push_back(firstCriterion+k);
        items.push_back(prospectButton);items.push_back(resetCriteria);
        for(int i=0;i<int(search.results.size());i++)items.push_back(firstResult+i);
    }else if(trip.closeView){
        if(!trip.reference || trip.comparing())items.push_back(storeSite);
        if(trip.comparing())items.push_back(swapSite);
        if(trip.reference)items.push_back(forgetSite);
    }
    items.push_back(previousPlan);items.push_back(planValue);items.push_back(nextPlan);
    if(trip.site)items.push_back(homeButton);
    if(optionCount()>1){
        items.push_back(prevOrigin);items.push_back(originField);items.push_back(nextOrigin);
    }
    if(trip.site)items.push_back(6);
    return items;
}
Pos UI::mapAt(int id,double extra)const{
    if(preparing && id>=firstPlan && id<firstPlan+planCount())
        return {1508.,(trip.closeView?843.:800.)+extra-(planCount()-1-(id-firstPlan))*72.};
    if(chooser && id>=firstOption && id<firstOption+optionCount())
        return {1590.,794.+extra-(optionCount()-1-(id-firstOption))*78.};
    return row(screen,id,extra);
}
int UI::mapHit(Pos p,double extra,double margin)const{
    if(!canOrbit())return -1;
    for(int id:mapItems()){
        const auto at=mapAt(id,extra);
        const bool arrow=id==prevPage || id==nextPage || id==prevOrigin || id==nextOrigin || id==previousPlan || id==nextPlan;
        const bool criterion=id>=firstCriterion && id<firstCriterion+Prospecting::filters;
        const bool plan=id>=firstPlan && id<firstPlan+6;
        const bool result=id>=firstResult && id<firstResult+3;
        const double w=id==0?120.:id==6?138.:id==historyButton || id==searchButton?167.:arrow?34.:
            id==originField || id==planValue?116.:id==bookButton || id==homeButton?116.:
            id==scoreInfo?226.:id==storeSite?89.:id==swapSite || id==forgetSite?62.:
            id==prospectButton?125.:id==resetCriteria?76.:criterion?158.:result?244.:
            plan?370.:id>=firstOption?278.:id>=firstCulture?240.:
            id==namesButton?125.:id==majorTab || id==allTab?111.:84.;
        const double h=id==6?46.:id==originField || id==planValue || arrow?26.:
            id==scoreInfo?47.:criterion?25.:plan?34.:result?35.:id>=firstCulture?37.:34.;
        if(std::abs(p.x-at.x)<w && std::abs(p.y-at.y)<h)return id;
    }
    if(dropdown())return dismiss;
    if(coversMap(p,extra) || atCursor(p))return -1;
    for(const auto& mark:annotations(extra,margin)){
        if(mark.id!=waterMark && std::hypot(p.x-mark.label.x,p.y-mark.label.y)<26.)return mark.id;
    }
    for(const auto& pin:pins(extra,margin)){
        if(std::abs(p.x-pin.label.x)<(trip.geography()?93.:123.) &&
           std::abs(p.y-pin.label.y)<(trip.geography()?24.:33.))return firstPin+pin.id;
    }
    return -1;
}
bool UI::coversMap(Pos p,double extra)const{
    if(!onMap())return false;
    if(trip.watching())return p.y<105.-extra || p.y>915.+extra;
    return p.x<543. || p.y<111.-extra || p.y>790.+extra ||
        (p.y<206.-extra && p.x>640 && p.x<1870) ||
        (p.y>718.+extra && p.x>582. && p.x<1098.) ||
        (trip.geography() && p.y>707.+extra && p.x>1170.);
}
bool UI::atCursor(Pos p)const{
    if(!trip.site || trip.watching() || !onMap() || !canOrbit())return false;
    const auto f=trip.frame();const auto s=trip.globe();
    const auto q=trip.target();
    if(dot(q,f.center())<=.21)return false;
    return std::hypot(p.x-s.x-s.scale*dot(q,f.right()),p.y-s.y+s.scale*dot(q,f.up()))<32.;
}
Action UI::chooseRegion(int id){
    if(!canOrbit() || !trip.geography() || !trip.showNames || !trip.world)return Action::None;
    const auto& regions=trip.world->landforms.regions;
    if(id<0 || id>=int(regions.size()))return Action::None;
    const auto& region=regions[id];
    // A name focuses the current point if it is already inside that region.
    if((!trip.site || trip.site->region!=id) && !trip.mark(region.anchor))return Action::None;
    trip.focus(trip.target(),std::max(trip.zoomTo,trip.closeView?1.65:
        std::clamp(21./std::sqrt(region.extent),1.40,1.90)));
    selected=6;return Action::Accept;
}
Action UI::selectCulture(int index){
    if(!onMap() || !canOrbit() || trip.watching() || index<0 || index>=trip.entries())return Action::None;
    if(!trip.closeView)trip.chooseCulture(index);
    else if(trip.byProvince){
        if(!trip.visitZone(trip.zones()[index]))return Action::None;
    }else return changeArea(trip.districts()[index],true);
    selected=6;return Action::Accept;
}
Action UI::flip(int direction){
    if(!canOrbit() || !onMap() || trip.watching())return Action::None;
    if(dropdown())return navigate(direction);
    if(folio!=Folio::Directory)return Action::None;
    const int n=trip.pageCount();
    if(n<2)return Action::None;
    auto& page=trip.pageIndex();
    page=(page+n+direction)%n;
    if(selected>=firstCulture && selected<firstPin)selected=firstCulture;
    return Action::Tick;
}
Action UI::mapActivate(double,double){
    if(!canOrbit())return Action::None;
    if(selected!=scoreInfo)scoreOpen=false;
    if(preparing){
        if(selected>=firstPlan && selected<firstPlan+planCount())return changePlan(selected-firstPlan-planIndex());
        return togglePlan();
    }
    if(chooser)return selected>=firstOption && selected<firstPin?chooseOption(selected):toggleOptions();
    if(selected==historyButton || (trip.watching() && selected>3))return showHistory();
    if(selected==0)return back();
    if(selected<=3)return setLayer(selected-1);
    if(selected==homeButton)return centerPlace();
    if(selected==namesButton){
        trip.showNames=!trip.showNames;
        return Action::Tick;
    }
    if(selected>=firstPin)return trip.geography()?chooseRegion(selected-firstPin):changeArea(selected-firstPin,true);
    if(selected>=bookButton)return bookAction(selected);
    if(folio==Folio::Directory && selected>=firstCulture && selected<firstCulture+Journey::pageSize)
        return selectCulture(trip.pageIndex()*Journey::pageSize+selected-firstCulture);
    if(selected==prevPage || selected==nextPage)return flip(selected==prevPage?-1:1);
    if(selected==originField)return toggleOptions();
    if(selected==prevOrigin || selected==nextOrigin)return cycleOrigin(selected==prevOrigin?-1:1);
    if(folio==Folio::Directory && (selected==majorTab || selected==allTab)){
        if(trip.closeView){
            trip.byProvince=selected==allTab;trip.filter=-1;
            trip.refreshLocal();
        }else{
            trip.allCultures=selected==allTab;
            trip.listPage=trip.rank()>=0 && trip.rank()<trip.listed()?trip.rank()/Journey::pageSize:0;
        }
        return Action::Tick;
    }
    if(selected!=6 || !trip.site)return Action::None;
    if(screen==Screen::Provinces){
        if(folio!=Folio::Record){
            trip.focus(trip.target());
            return openBook(Folio::Record);
        }
        if(!trip.reference)return bookAction(storeSite);
        if(!trip.comparing())return openBook(Folio::Directory);
        return bookAction(swapSite);
    }
    trip.approachCountry();
    show(Screen::Provinces,6);
    return Action::Accept;
}

std::vector<UI::Pin> UI::terrainPins(double extra,double margin)const{
    std::vector<Pin> result;
    if(!trip.showNames || !trip.world || !trip.geography())return result;
    const auto& land=trip.world->landforms;
    const auto f=trip.frame();const auto s=trip.globe();
    const auto project=[&](Direction p){return Pos{s.x+dot(p,f.right())*s.scale,s.y-dot(p,f.up())*s.scale};};
    const double left=652.,right=1807.+margin;
    const double top=251.-extra,bottom=660.+extra;
    const int chosen=trip.site?trip.site->region:-1;
    const auto marker=project(trip.target());
    const auto marks=annotations(extra,margin);
    std::vector<Pos> symbols;
    const auto add=[&](Direction v,double rise){
        if(dot(v,f.center())<.38)return;
        auto p=project(v);p.y-=rise;
        if(p.x>left-152. && p.x<right+152. && p.y>top-58. && p.y<bottom+58.)symbols.push_back(p);
    };
    for(const auto& place:trip.atlas().towns)add(place.point,14.);
    for(const auto& point:trip.atlas().ruins)add(point,10.);
    for(const auto& m:trip.world->ores)if(WorldMap::rich(m,trip.rules.resources))add(m.point,0.);
    const auto place=[&](int id){
        const auto& region=land.regions[id];
        const auto v=region.anchor;
        if(dot(v,f.center())<.43)return;
        const auto p=project(v);
        if(p.x<left || p.x>right || p.y<top || p.y>bottom)return;
        if(id!=chosen && std::sqrt(region.extent)*rad*s.scale<99.)return;
        // Choose the nearest clear baseline, keeping the selected mark,
        // ruins, villages and ore symbols visible wherever space allows.
        double best=-1.e6;
        std::optional<Pos> baseline;
        for(double dy:{0.,-65.,65.,-111.,111.}){
            const Pos label{p.x,p.y+dy};
            if(label.y<top || label.y>bottom)continue;
            if(std::abs(label.x-marker.x)<130 && std::abs(label.y-marker.y)<59)continue;
            if(std::any_of(marks.begin(),marks.end(),[&](const auto& m){
                return (std::abs(label.x-m.label.x)<158. && std::abs(label.y-m.label.y)<62.) ||
                    (std::abs(label.x-m.anchor.x)<140. && std::abs(label.y-m.anchor.y)<40.);
            }))continue;
            if(std::any_of(result.begin(),result.end(),[&](const Pin& other){
                return std::abs(label.x-other.label.x)<226. && std::abs(label.y-other.label.y)<96.;
            }))continue;
            double score=-std::abs(dy);
            for(const auto& symbol:symbols){
                if(std::abs(symbol.x-label.x)<120. && std::abs(symbol.y-label.y)<46.)score-=170.;
            }
            if(score>best){best=score;baseline=label;}
            if(best==0.)break;
        }
        if(baseline)result.push_back({id,p,*baseline,id==chosen});
    };
    if(chosen>=0)place(chosen);
    for(int id:land.priority)if(id!=chosen)place(id);
    return result;
}
}
