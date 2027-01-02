#include "menu.hpp"
#include <array>

namespace mandate {
// Use the same badge locations for drawing, reserving space and picking.
// The gold pin has priority, including when it lies right next to a town.
std::vector<UI::Pin> UI::townTags()const{
    std::vector<Pin> result;
    if(!trip.country() || folio!=Folio::Towns || scenery || !trip.showNames)return result;
    const auto f=trip.frame();const auto lens=trip.globe();
    auto project=[&](Direction p){
        return Pos{lens.x+dot(p,f.right())*lens.scale,lens.y-dot(p,f.up())*lens.scale};
    };
    const auto gold=project(trip.target());
    const auto& towns=trip.atlas().towns;
    for(int id:trip.members){
        const auto base=project(towns[id].point);
        Pos best{base.x-4,base.y+31};
        int low=10000;
        for(Pos offset:std::array<Pos,9>{{{-4,31},{-42,36},{40,36},{-74,12},{74,12},{-84,-36},{84,-36},{0,69},{0,-95}}}){
            const Pos label{base.x+offset.x,base.y+offset.y};
            int cost=std::abs(gold.x-label.x)<86 && std::abs(gold.y-label.y)<61?50:0;
            for(const auto& tag:result)
                if(std::abs(tag.label.x-label.x)<101 && std::abs(tag.label.y-label.y)<48)cost+=7;
            for(int other:trip.members)if(other!=id){
                const auto p=project(towns[other].point);
                if(std::abs(p.x-label.x)<76 && std::abs(p.y-17-label.y)<42)cost+=3;
            }
            if(cost<low){low=cost;best=label;}
            if(!cost)break;
        }
        result.push_back({id,base,best,trip.town==id});
    }
    return result;
}
std::vector<UI::Pin> UI::pins(double extra,double margin)const{
    if(scenery || !trip.showNames || !trip.site || !onMap() || trip.watching())return {};
    if(trip.geography())return terrainPins(extra,margin);
    std::vector<Pin> list;
    const auto f=trip.frame();
    const auto s=trip.globe();
    const bool near=trip.closeView;
    const auto project=[&](Direction p){
        return Pos{s.x+dot(p,f.right())*s.scale,s.y-dot(p,f.up())*s.scale};
    };
    const auto marker=project(trip.target());
    const auto marks=annotations(extra,margin);
    const auto occupied=[](Pos a,Pos b,double w,double h){
        return std::abs(a.x-b.x)<w && std::abs(a.y-b.y)<h;
    };
    std::vector<Pos> towns;
    for(const auto& a:trip.areas)if(!a.wild() && dot(a.point,f.center())>.35)towns.push_back(project(a.point));
    // Keep the number and seal of every inspected town readable, even if
    // that town has no separate place label.
    const auto tags=townTags();
    for(const auto& tag:tags)towns.push_back(tag.anchor);
    const auto add=[&](int i,bool current){
        const auto& area=trip.areas[i];
        if(area.wild() || dot(area.point,f.center())<.38)return;
        const Pos place=project(area.point);
        const double left=dock()?573.:34.-margin;
        if(place.x<left || place.x>1895.+margin || place.y<224.-extra || place.y>755.+extra)return;
        const double side=place.x<1219.?-1.:1.;
        const std::array<Pos,12> choices{Pos{0,-133.},Pos{0,91.},Pos{side*184,-54},Pos{-side*184,-54},
             Pos{side*162,92},Pos{-side*162,92},Pos{0,-178},Pos{0,163},
             Pos{231,-124},Pos{-231,-124},Pos{236,117},Pos{-236,117}};
        for(auto q:choices){
            const Pos label{std::clamp(place.x+q.x,left+139.,1760.+margin),std::clamp(place.y+q.y,256.-extra,685.+extra)};
            if(occupied(label,place,165,81) || occupied(label,marker,172,77))continue;
            if(std::any_of(marks.begin(),marks.end(),[&](const auto& m){
                return occupied(label,m.label,175,65) || occupied(label,m.anchor,153,46);
            }))continue;
            if(std::any_of(towns.begin(),towns.end(),[&](auto pt){
                pt.y-=21.;return occupied(label,pt,173,77);
            }))continue;
            if(std::any_of(tags.begin(),tags.end(),[&](const Pin& t){return occupied(label,t.label,181,62);}))continue;
            bool conflict=false;
            for(auto& old:list){
                if(occupied(label,old.label,276,82) || occupied(label,old.anchor,159,76) ||
                   occupied(place,old.label,151,61)){conflict=true;break;}
            }
            if(conflict)continue;
            list.push_back({i,place,label,current});break;
        }
    };
    if(near){
        if(trip.area>=0)add(trip.area,true);
        for(int pass=0;pass<2;pass++)for(int i=0;i<int(trip.areas.size());i++){
            if(i==trip.area || (trip.areas[i].civilization==trip.culture())!=(pass==0))continue;
            add(i,false);
        }
    }else{
        // Only one label per civilisation on the wider map. A second centre
        // may stand in for the heart if the latter is beyond the horizon.
        auto group=[&](const CultureProfile& c){
            const auto count=list.size();
            for(int district:c.districts){
                add(district,c.id==trip.culture());
                if(count!=list.size())break;
            }
        };
        if(const auto* g=trip.profile())group(*g);
        for(auto& c:trip.cultures)if(c.id!=trip.culture())group(c);
        // Two quieter geographic references keep the landscape legible
        // between the civilisation banners. The relief layer has all names.
        int remaining=2;
        if(!evidence)for(auto pin:terrainPins(extra,margin)){
            if(pin.id!=trip.regionFocus && std::abs(pin.anchor.y-pin.label.y)>70.)continue;
            if(std::any_of(list.begin(),list.end(),[&](const auto& old){
                return occupied(pin.label,old.label,280,96) || occupied(pin.label,old.anchor,141,61);
            }))continue;
            pin.selected=pin.id==trip.regionFocus;
            // On a mixed map the geographic hits follow the district IDs.
            pin.id+=int(trip.areas.size());
            list.push_back(pin);
            if(!--remaining)break;
        }
    }
    return list;
}
Action UI::changeArea(int id,bool center){
    if(!canOrbit() || !onMap() || trip.watching() || id<0 || id>=int(trip.areas.size()))return Action::None;
    if(trip.closeView)return browseTown(id);
    const int group=trip.areas[id].civilization;
    for(int i=0;i<int(trip.cultures.size());++i)if(trip.cultures[i].id==group){
        trip.chooseCulture(i,center);selected=6;evidence=false;return Action::Accept;
    }
    return markSite(trip.areas[id].point);
}
Action UI::centerPlace(){
    if(!canOrbit() || !onMap() || trip.watching() || !trip.site)return Action::None;
    if(dropdown())selected=homeButton;
    closeMenus();
    trip.regionFocus=-1;
    trip.focus(trip.target());
    return Action::Accept;
}
Action UI::setLayer(int index){
    if(!onMap() || !canOrbit() || index<0 || index>2)return Action::None;
    if(scenery || confirmed || trip.watching())return Action::None;
    closeMenus();evidence=false;trip.regionFocus=-1;
    if(trip.closeView && trip.layer!=MapLayer(index)){
        if(folio==Folio::Towns)folio=Folio::Directory;
        trip.clearObservation();trip.byProvince=index==0;trip.filter=-1;
    }
    trip.layer=MapLayer(index);if(trip.closeView)trip.refreshLocal();selected=6;
    return Action::Tick;
}
Action UI::cycleArea(int delta,double,double){
    if(!canOrbit() || !onMap() || !canCycle())return Action::None;
    const int n=rows();
    if(folio==Folio::Towns){
        const auto it=std::find(trip.members.begin(),trip.members.end(),trip.town);
        const int next=((it==trip.members.end()?(delta<0?0:-1):int(it-trip.members.begin()))+n+delta)%n;
        townPage=next/Journey::pageSize;selected=firstCulture+next%Journey::pageSize;
        return trip.inspectTown(next)?Action::Accept:Action::None;
    }
    int current=trip.rank();
    if(trip.closeView){
        const auto& ids=trip.byProvince?trip.zones():trip.districts();
        const int id=trip.byProvince?(trip.terrainList()?trip.regionFocus:trip.filter):trip.area;
        const auto pos=std::find(ids.begin(),ids.end(),id);
        current=pos==ids.end()?-1:int(pos-ids.begin());
    }
    if(current<0 || current>=n)current=delta<0?0:-1;
    return selectCulture((current+delta+n)%n);
}
}
