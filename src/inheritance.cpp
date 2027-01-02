#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mandate {
namespace {
const CultureProfile* owner(const Journey& j,const FreeSite& site){
    for(const auto& c:j.cultures)if(c.id==(j.closeView && j.departure?j.homeland():site.civilization))return &c;
    return nullptr;
}
}
void CultureProfile::characterize(const WorldMap& map,int resources){
    const auto& atlas=map.realms(resources);
    const auto& group=atlas.civilizations[id];
    const auto local=[&](int town){
        return town>=0 && atlas.countries[atlas.affiliation[town]].civilization==id;
    };
    // Tally the actual populations and connections of this group. Ports
    // serving only external trade are not counted as internal partners.
    int age=0;
    for(int i=0;i<int(atlas.towns.size());++i){
        if(!local(i))continue;
        const auto& town=atlas.towns[i];
        age+=atlas.years-town.firstYear;
        riverTowns+=map.habitats[town.habitat].runoff>=55;
        for(const auto& mine:map.ores){
            if(!WorldMap::rich(mine,resources) || dot(town.point,mine.point)<=std::cos(Resources::oreRadius*rad))continue;
            ++mineTowns;break;
        }
    }
    for(const auto& way:atlas.ways)if(local(way.a) && local(way.b) && way.binds())++partners;
    const auto n=double(group.towns);
    meanAge=int(std::lround(age/n));
    // Three bounded, inspectable proxies for the ability to pass on skills.
    settlementScale=std::min(40,int(std::lround(group.people/(n*1100.))));
    exchange=std::min(35,int(std::lround(16.*partners/n+std::min(10.,std::sqrt(n)*1.8))));
    continuity=std::min(25,meanAge/8);
    struct Trait { Livelihood type;Craft craft;double weight; };
    std::array list{
        Trait{Livelihood::Farming,Craft::Farming,.12+lowlands*.0105},
        Trait{Livelihood::Canals,Craft::Canals,(riverTowns+.45*rivers)/n},
        Trait{Livelihood::Mining,Craft::Metal,mineTowns/n*1.32},
        Trait{Livelihood::Caravan,Craft::Trade,roads/n*.59},
        Trait{Livelihood::Maritime,Craft::Sailing,(ports+.42*sea)/n*1.78}
    };
    std::stable_sort(list.begin(),list.end(),[](auto a,auto b){return a.weight>b.weight;});
    type=list.front().type;
    // Specialties require supporting settlements. All groups can transmit
    // cultivation and exchange; no shipping instruction without a port.
    for(const auto& t:list){
        if(t.craft==Craft::Sailing && !ports)continue;
        if(t.craft==Craft::Metal && !mineTowns)continue;
        if(t.craft==Craft::Canals && !riverTowns && !rivers)continue;
        traditions.push_back(t.craft);
    }
    craft=traditions.front();
}

std::span<const Craft> Journey::crafts()const{
    if(site)if(const auto* group=owner(*this,*site))return group->traditions;
    static constexpr std::array outside{Craft::Foraging,Craft::Farming};
    return outside;
}
Craft Journey::craft()const{
    return site?craftAt(*site):pioneer;
}
Craft Journey::craftAt(const FreeSite& place)const{
    if(const auto* group=owner(*this,place))return group->craft;
    return pioneer;
}
void Journey::changeCraft(int delta){
    const auto options=crafts();
    const auto n=int(options.size());
    auto& current=homeland()<0?pioneer:std::find_if(cultures.begin(),cultures.end(),
        [&](const auto& c){return c.id==homeland();})->craft;
    const int index=int(std::find(options.begin(),options.end(),current)-options.begin());
    current=options[(index+delta%n+n)%n];
}
void Journey::changeSupply(int delta){
    constexpr int n=int(Supply::Count);
    supply=Supply((int(supply)+n+delta%n)%n);
}
int Journey::craftEffect(const FreeSite& place,Craft choice)const{
    const auto& r=place.resources;
    const auto* group=owner(*this,place);
    const int skill=group?group->level()+1:1;
    const int affinity=group && group->traditions.front()==choice?2:0;
    const int power=3+skill+affinity;
    const bool wet=r.flowing();
    double use=0.;
    switch(choice){
    case Craft::Farming:use=(place.arable/100.)*std::min(1.,r.season/8.);break;
    case Craft::Canals:use=wet?std::min(1.,.43+r.flood*.008+place.arable*.003):0.;break;
    case Craft::Metal:use=place.ore>0?std::min(1.,.53+.20*place.ore+.08*r.kinds()):0.;break;
    case Craft::Trade:use=place.partner<0?0.:place.access==Access::Remote?.55:1.;break;
    case Craft::Sailing:use=r.shore>4 || place.ground==Ground::Beach?1.:r.water==Water::River?.7:0.;break;
    case Craft::Foraging:use=std::min(1.,.18+.011*r.woods+.002*r.beasts);break;
    default:break;
    }
    return -int(std::lround(power*use));
}
int Journey::supplyEffect(const FreeSite& place,Supply cargo)const{
    const auto& r=place.resources;
    switch(cargo){
    case Supply::Grain:return -std::min(8,2+(12-r.season)/3+(place.partner<0?2:0));
    case Supply::Implements:return -std::min(8,place.arable*std::min(10,r.season)/120);
    case Supply::Wells:return r.water==Water::Scarce?(place.ground==Ground::Crag?-3:-8):r.water==Water::Rain?-5:0;
    case Supply::Mining:return place.ore?-std::min(8,3+2*place.ore+r.kinds()):0;
    case Supply::Arms:return -std::min(8,(r.beasts+r.competition/2)/11);
    case Supply::Banks:return -std::min(8,r.flood/11);
    default:return 0;
    }
}
Estimate Journey::estimate(const FreeSite& place)const{
    const auto rating=world->survey.assess(rules,scenarios[size_t(scenario)]);
    return {rating.score,place.burden,craftEffect(place,craftAt(place)),supplyEffect(place,supply)};
}
bool Journey::remember(){
    if(!closeView || !site)return false;
    reference=Landmark{*site};
    return true;
}
bool Journey::exchangeSites(){
    if(!closeView || !site || !reference)return false;
    const auto restore=*reference;
    const Landmark current{*site};
    if(!mark(restore.site.point))return false;
    reference=current;
    focus(target());return true;
}
}
