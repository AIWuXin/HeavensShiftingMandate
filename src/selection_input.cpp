#include "menu.hpp"
#include "world.hpp"

namespace mandate {
int UI::optionCount()const{
    const auto* a=trip.country();
    if(!a || !trip.closeView)return 0;
    int n=0;
    for(int k=0;k<a->originCount;k++)if(!trip.occupied(a->origins[k].point))++n;
    return n;
}
const Foothold* UI::outskirt(int i)const{
    auto* a=trip.country();
    for(int k=0;a && k<a->originCount;k++)
        if(!trip.occupied(a->origins[k].point) && !i--)return &a->origins[k];
    return nullptr;
}
Action UI::toggleOptions(){
    if(!canOrbit() || !optionCount())return Action::None;
    preparing=scoreOpen=false;chooser=!chooser;
    selected=chooser?firstOption:nearButton;
    return Action::Tick;
}
Action UI::chooseOption(int id){
    if(!chooser || id<firstOption)return Action::None;
    const auto* option=outskirt(id-firstOption);
    if(!option)return Action::None;
    const auto p=option->point;
    if(markSite(p)==Action::None)return Action::None;
    trip.focus(p,1.3);return Action::Accept;
}
Action UI::lookAround(){
    if(!onMap() || !canOrbit() || trip.watching() || confirmed)return Action::None;
    scenery=!scenery;closeMenus();selected=6;
    return Action::Tick;
}
Action UI::skipDive(){
    if(screen!=Screen::Provinces || !trip.closeView || trip.dive>=1.)return Action::None;
    trip.dive=1.;trip.panel=0.;return Action::Accept;
}
Action UI::markSite(Direction p){
    if(scenery || confirmed || !trip.mark(p))return Action::None;
    if(folio==Folio::Towns)folio=Folio::Map;
    closeMenus();evidence=false;
    trip.glide=1.;selected=6;
    return Action::Accept;
}
Action UI::browseTown(int state,int town){
    if(!trip.observe(state))return Action::None;
    if(folio!=Folio::Towns)returnPage=folio==Folio::Directory?folio:Folio::Map;
    resetPage(Folio::Towns);townPage=0;
    if(town>=0){
        auto pos=std::find(trip.members.begin(),trip.members.end(),town);
        if(pos!=trip.members.end()){
            const auto row=int(pos-trip.members.begin());
            townPage=row/Journey::pageSize;selected=firstCulture+row%Journey::pageSize;
        }
    }
    return Action::Accept;
}
int UI::highlightedCulture()const{
    if(trip.closeView || trip.watching())return -1;
    if(!dropdown() && !scenery){
        if(selected>=firstPin && !trip.geography() && selected-firstPin<int(trip.areas.size()))
            return trip.areas[selected-firstPin].civilization;
        if(folio==Folio::Directory && selected>=firstCulture && selected<firstCulture+Journey::pageSize){
            const int i=trip.listPage*Journey::pageSize+selected-firstCulture;
            if(i<trip.listed())return trip.cultures[i].id;
        }
    }
    return trip.culture();
}
bool UI::supports(int i)const{
    const auto* c=trip.profile();
    if(!c || i<0)return false;
    const auto& a=trip.atlas();
    if(a.affiliation[i]<0 || trip.areas[a.affiliation[i]].civilization!=c->id)return false;
    const auto& t=a.towns[i];
    switch(c->type){
    case Livelihood::Farming:return trip.world->lowland(WorldMap::address(t.point));
    case Livelihood::Canals:
        if(trip.world->habitats[t.habitat].runoff>=55)return true;
        break;
    case Livelihood::Mining:
        for(const auto& o:trip.world->ores)if(WorldMap::rich(o,trip.rules.resources) &&
            dot(o.point,t.point)>std::cos(Resources::oreRadius*rad))return true;
        return false;
    default:break;
    }
    const auto mode=c->type==Livelihood::Caravan?Passage::Road:
                    c->type==Livelihood::Canals?Passage::River:Passage::Sea;
    for(const auto& w:a.ways)if((i==w.a || i==w.b) && w.mode==mode && (w.b>=0 || mode==Passage::River))return true;
    return false;
}
std::vector<int> UI::mapItems()const{
    std::vector<int> items;
    if(!canOrbit() || scenery)return items;
    if(confirmed)return {6};
    if(scoreOpen)return {scoreInfo};
    if(preparing){
        for(int k=0;k<planCount();k++)items.push_back(firstPlan+k);
        return items;
    }
    if(chooser){
        for(int k=0;k<optionCount();k++)items.push_back(firstOption+k);
        return items;
    }
    if(trip.watching())return {historyButton};
    items={0,1,2,3,namesButton,scoreInfo,bookButton,indexButton,sceneryButton};
    if(offersHistory())items.push_back(historyButton);
    if(trip.closeView)items.push_back(searchButton);
    else if(trip.profile())items.push_back(evidenceButton);
    if(folio==Folio::Directory || folio==Folio::Towns){
        if(folio==Folio::Towns){if(optionCount())items.push_back(nearButton);}
        else if((trip.closeView && !trip.geography()) ||
               (!trip.closeView && trip.featured && trip.featured<int(trip.cultures.size()))){
            items.push_back(majorTab);items.push_back(allTab);
            if(trip.closeView && !rows())items.push_back(reliefButton);
        }
        for(int k=0;k<Journey::pageSize && pageNumber()*Journey::pageSize+k<rows();k++)
            items.push_back(firstCulture+k);
        if(pages()>1){items.push_back(prevPage);items.push_back(nextPage);}
    }else if(folio==Folio::Search){
        for(int k=0;k<Prospecting::filters;k++)items.push_back(firstCriterion+k);
        items.push_back(prospectButton);items.push_back(resetCriteria);
        for(int i=0;i<int(search.results.size());i++)items.push_back(firstResult+i);
    }else if(trip.closeView && folio==Folio::Record){
        if(!trip.reference || trip.comparing())items.push_back(storeSite);
        if(trip.comparing())items.push_back(swapSite);
        if(trip.reference)items.push_back(forgetSite);
    }
    items.push_back(previousPlan);items.push_back(planValue);items.push_back(nextPlan);
    if(trip.site){items.push_back(homeButton);items.push_back(6);}
    return items;
}
Pos UI::mapAt(int id,double extra)const{
    if(confirmed && id==6)return {960.,747.};
    if(id==indexButton && dock())return {274.,174.};
    if(preparing && id>=firstPlan && id<firstPlan+planCount())
        return {1508.,(trip.closeView?843.:800.)+extra-(planCount()-1-(id-firstPlan))*72.};
    if(chooser && id>=firstOption && id<firstOption+optionCount())
        return {1590.,794.+extra-(optionCount()-1-(id-firstOption))*78.};
    return row(screen,id,extra);
}
int UI::mapHit(Pos p,double extra,double margin)const{
    if(!canOrbit() || scenery)return -1;
    for(int id:mapItems()){
        const auto at=mapAt(id,extra);
        const bool arrow=id==prevPage || id==nextPage || id==previousPlan || id==nextPlan;
        const bool criterion=id>=firstCriterion && id<firstCriterion+Prospecting::filters;
        const bool plan=id>=firstPlan && id<firstPlan+6;
        const bool result=id>=firstResult && id<firstResult+3;
        const double w=id==reliefButton?144.:id==indexButton?228.:id==nearButton?184.:
            id==evidenceButton?276.:id==sceneryButton?77.:id==0?120.:id==6?138.:
            id==historyButton || id==searchButton?167.:arrow?34.:
            id==planValue?116.:id==bookButton || id==homeButton?116.:
            id==scoreInfo?177.:id==storeSite?89.:id==swapSite || id==forgetSite?62.:
            id==prospectButton?125.:id==resetCriteria?76.:criterion?158.:result?244.:
            plan?370.:id>=firstOption?278.:id>=firstCulture?240.:
            id==namesButton?125.:id==majorTab || id==allTab?111.:84.;
        const double h=id==6?46.:id==planValue || arrow?26.:
            id==scoreInfo?47.:criterion?25.:plan?34.:result?35.:id>=firstCulture?37.:34.;
        if(std::abs(p.x-at.x)<w && std::abs(p.y-at.y)<h)return id;
    }
    if(dropdown())return dismiss;
    if(coversMap(p,extra) || atCursor(p))return -1;
    for(const auto& mark:annotations(extra,margin)){
        if(mark.id!=waterMark && std::hypot(p.x-mark.label.x,p.y-mark.label.y)<26.)return mark.id;
    }
    for(const auto& pin:pins(extra,margin)){
        const bool natural=trip.geography() || pin.id>=int(trip.areas.size());
        if(std::abs(p.x-pin.label.x)<(natural?93.:123.) &&
           std::abs(p.y-pin.label.y)<(natural?24.:33.))return firstPin+pin.id;
    }
    return -1;
}
bool UI::coversMap(Pos p,double extra)const{
    if(!onMap() || scenery)return false;
    if(confirmed || scoreOpen || dropdown())return true;
    if(trip.watching())return p.y<105.-extra || p.y>915.+extra;
    return (dock() && p.x<543.) || (p.y<110.-extra && p.x>=0. && p.x<=1920.) ||
        p.y>838.+extra || (p.x<521 && p.x>0 && p.y<209.-extra) ||
        (p.y<206.-extra && p.x>640 && p.x<1870) ||
        (trip.geography() && p.y>747.+extra && p.x>1170.);
}
bool UI::atCursor(Pos p)const{
    if(scenery || confirmed || !trip.site || trip.watching() || !onMap() || !canOrbit())return false;
    const auto f=trip.frame();const auto s=trip.globe();
    const auto q=trip.target();
    if(dot(q,f.center())<=.21)return false;
    return std::hypot(p.x-s.x-s.scale*dot(q,f.right()),p.y-s.y+s.scale*dot(q,f.up()))<32.;
}
Action UI::chooseRegion(int id){
    if(!onMap() || !canOrbit() || trip.watching() || (trip.closeView && !trip.geography()) || !trip.showNames || !trip.world)return Action::None;
    const auto& regions=trip.world->landforms.regions;
    if(id<0 || id>=int(regions.size()))return Action::None;
    const auto& region=regions[id];
    trip.regionFocus=id;
    trip.focus(region.anchor,std::clamp(19./std::sqrt(std::max(.01,region.extent)),
         trip.closeView?.85:.75,trip.closeView?1.75:1.49));
    selected=6;return Action::Accept;
}
Action UI::selectCulture(int index){
    if(!onMap() || !canOrbit() || trip.watching() || index<0 || index>=trip.entries())return Action::None;
    if(!trip.closeView){trip.chooseCulture(index);evidence=false;trip.regionFocus=-1;}
    else if(trip.byProvince){
        if(!trip.visitZone(trip.zones()[index]))return Action::None;
    }else return changeArea(trip.districts()[index],true);
    selected=6;return Action::Accept;
}
Action UI::flip(int direction){
    if(!canOrbit() || !onMap() || trip.watching())return Action::None;
    if(dropdown())return navigate(direction);
    if(folio!=Folio::Directory && folio!=Folio::Towns)return Action::None;
    const int n=pages();
    if(n<2)return Action::None;
    auto& page=folio==Folio::Towns?townPage:trip.pageIndex();
    page=(page+n+direction)%n;
    if(selected>=firstCulture && selected<firstPin)selected=firstCulture;
    return Action::Tick;
}
Action UI::mapActivate(double,double){
    if(!canOrbit() || scenery)return Action::None;
    if(confirmed){if(selected==6 || selected==dismiss)return back();return Action::None;}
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
    if(selected>=firstPin){
        const int id=selected-firstPin;
        if(trip.geography())return chooseRegion(id);
        if(id>=int(trip.areas.size()))return chooseRegion(id-int(trip.areas.size()));
        return changeArea(id,true);
    }
    if(selected==indexButton){
        if(folio==Folio::Towns)return back();
        return openBook(Folio::Directory);
    }
    if(selected==nearButton)return toggleOptions();
    if(selected==reliefButton)return setLayer(0);
    if(selected==sceneryButton)return lookAround();
    if(selected==evidenceButton && !trip.closeView){
        evidence=!evidence;
        if(evidence){trip.layer=MapLayer::Trade;trip.frameCulture(trip.culture());}
        return Action::Tick;
    }
    if(selected>=bookButton)return bookAction(selected);
    if(folio==Folio::Towns && selected>=firstCulture && selected<firstCulture+Journey::pageSize){
        return trip.inspectTown(townPage*Journey::pageSize+selected-firstCulture)?Action::Accept:Action::None;
    }
    if(folio==Folio::Directory && selected>=firstCulture && selected<firstCulture+Journey::pageSize)
        return selectCulture(trip.pageIndex()*Journey::pageSize+selected-firstCulture);
    if(selected==prevPage || selected==nextPage)return flip(selected==prevPage?-1:1);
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
        confirmed=true;selected=6;
        return Action::Accept;
    }
    trip.approachCountry();
    show(Screen::Provinces,6);
    return Action::Accept;
}

std::vector<UI::Pin> UI::terrainPins(double extra,double margin)const{
    std::vector<Pin> result;
    if(!trip.showNames || !trip.world || (trip.closeView && !trip.geography()))return result;
    const auto& land=trip.world->landforms;
    const auto f=trip.frame();const auto s=trip.globe();
    const auto project=[&](Direction p){return Pos{s.x+dot(p,f.right())*s.scale,s.y-dot(p,f.up())*s.scale};};
    const double left=dock()?652.:137.-margin,right=1785.+margin;
    const double top=251.-extra,bottom=706.+extra;
    const int chosen=trip.regionFocus>=0?trip.regionFocus:trip.site?trip.site->region:-1;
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
