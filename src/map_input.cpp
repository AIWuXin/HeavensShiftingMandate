#include "menu.hpp"
#include <array>

namespace mandate {
std::vector<UI::Pin> UI::pins(double extra,double margin)const{
    if(!trip.showNames || !trip.site || !onMap() || trip.watching())return {};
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
    const auto add=[&](int i,bool current){
        const auto& area=trip.areas[i];
        if(area.wild() || dot(area.point,f.center())<.38)return;
        const Pos place=project(area.point);
        if(place.x<573. || place.x>1895.+margin || place.y<224.-extra || place.y>755.+extra)return;
        const double side=place.x<1219.?-1.:1.;
        const std::array<Pos,8> choices{Pos{0,-133.},Pos{0,91.},Pos{side*184,-54},Pos{-side*184,-54},
             Pos{side*162,92},Pos{-side*162,92},Pos{0,-178},Pos{0,163}};
        for(auto q:choices){
            const Pos label{std::clamp(place.x+q.x,694.,1774.+margin),std::clamp(place.y+q.y,256.-extra,685.+extra)};
            if(occupied(label,place,165,81) || occupied(label,marker,172,77))continue;
            if(std::any_of(marks.begin(),marks.end(),[&](const auto& m){
                return occupied(label,m.label,175,65) || occupied(label,m.anchor,153,46);
            }))continue;
            if(std::any_of(towns.begin(),towns.end(),[&](auto pt){
                pt.y-=24.;return occupied(label,pt,173,67);
            }))continue;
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
        for(int i=0;i<int(trip.areas.size());i++)if(trip.areas[i].civilization<0)add(i,false);
    }
    return list;
}
Action UI::changeArea(int id,bool center){
    if(!canOrbit() || !onMap() || trip.watching() || id<0 || id>=int(trip.areas.size()))return Action::None;
    if(trip.closeView){
        if(!trip.place(id))return Action::None;
    }else if(!trip.mark(trip.areas[id].point))return Action::None;
    selected=6;
    if(center)return centerPlace();
    return Action::Accept;
}
Action UI::centerPlace(){
    if(!canOrbit() || !onMap() || trip.watching() || !trip.site)return Action::None;
    if(dropdown())selected=homeButton;
    closeMenus();
    trip.focus(trip.target());
    return Action::Accept;
}
Action UI::setLayer(int index){
    if(!onMap() || !canOrbit() || index<0 || index>2)return Action::None;
    closeMenus();trip.replay=-1.;trip.layer=MapLayer(index);selected=6;
    return Action::Tick;
}
Action UI::cycleArea(int delta,double,double){
    if(!canOrbit() || !onMap() || !canCycle())return Action::None;
    const int n=trip.entries();
    int current=trip.rank();
    if(trip.closeView){
        const auto& ids=trip.byProvince?trip.zones():trip.districts();
        const int id=trip.byProvince?(trip.culture()<0?trip.site->region:trip.zone()):trip.area;
        const auto pos=std::find(ids.begin(),ids.end(),id);
        current=pos==ids.end()?-1:int(pos-ids.begin());
    }
    if(current<0 || current>=n)current=delta<0?0:-1;
    return selectCulture((current+delta+n)%n);
}
}
