#include "world.hpp"
#include <cmath>
#include <numbers>

namespace mandate {
Survey Survey::measure(const WorldMap& map){
    Survey result;
    // Stratified samples with area weights, avoiding an exaggerated effect
    // from the poles in the equirectangular preview.
    double land=0,arable=0;
    constexpr int step=8;
    for(int y=step/2;y<WorldMap::height;y+=step){
        const auto area=std::sin(std::numbers::pi*(y+.5)/WorldMap::height);
        for(int x=step/2;x<WorldMap::width;x+=step){
            const auto i=y*WorldMap::width+x;
            if(!map.metres[i])continue;
            land+=area;
            if(map.lowland(i))arable+=area;
        }
    }
    result.lowlands=land>0?arable/land:0.;
    if(map.habitats.empty())return result;
    const auto miningLimit=std::cos(6.*rad);
    for(int k=0;k<3;k++){
        const auto& atlas=map.realms(k);
        // A nearby empty valley, or a harbour with no trading partner,
        // does not give the player access to another community.
        std::vector<bool> linked(atlas.towns.size());
        for(const auto& road:atlas.ways)if(road.b>=0)linked[road.a]=linked[road.b]=true;
        for(size_t i=0;i<atlas.towns.size();i++){
            result.neighbours[k]+=linked[i];
            for(const auto& mine:map.ores){
                if(WorldMap::rich(mine,k) && dot(atlas.towns[i].point,mine.point)>=miningLimit){
                    ++result.localOre[k];break;
                }
            }
        }
        result.neighbours[k]/=double(map.habitats.size());
        if(!atlas.towns.empty())result.localOre[k]/=double(atlas.towns.size());
    }
    return result;
}

Difficulty Survey::assess(const WorldRules& r,const Scenario& scenario)const{
    // The standard story contributes 50 before geographic effects. Terms
    // are additive and bounded. Use the two largest contributions as hints.
    double score=scenario.baseDifficulty;
    double a=0.,b=0.;
    Factor first=Factor::Mild,second=Factor::Balanced;
    auto include=[&](double impact,Factor adverse,Factor favourable){
        score+=impact;
        const auto reason=impact>0.?adverse:favourable;
        const double size=std::abs(impact);
        if(size<.9)return;
        if(size>a){
            b=a;second=first;
            a=size;first=reason;
        }else if(size>b){b=size;second=reason;}
    };
    include((r.ocean-65)*.50,Factor::Ocean,Factor::Land);
    if(r.form==1)include(8,Factor::Islands,Factor::Islands);
    if(r.form==2)include(5,Factor::Broken,Factor::Broken);
    include((r.geology-1)*6,Factor::Seismic,Factor::Calm);
    if(r.climate==0)include(9,Factor::Cold,Factor::Cold);
    if(r.climate==2)include(7,Factor::Hot,Factor::Hot);
    include((1-r.resources)*11,Factor::Poor,Factor::Rich);
    include((r.tilt-15)/3.,Factor::Seasons,Factor::Even);
    // References sampled from temperate mainland worlds. Compare mine
    // access with worlds of the same abundance to avoid charging twice
    // for a scarcity the player has already selected.
    constexpr std::array oreBaseline{.25,.48,.61};
    include(std::clamp((.68-lowlands)*34.,-6.,6.),Factor::Hills,Factor::Valleys);
    include(std::clamp((.78-neighbours[r.resources])*26.,-4.,4.),Factor::Remote,Factor::Neighbours);
    include(std::clamp((oreBaseline[r.resources]-localOre[r.resources])*17.,-4.,4.),Factor::FarMines,Factor::NearMines);
    if(b==0.)second=(r.climate==1 && a>0.)?Factor::Mild:Factor::Balanced;
    return {std::clamp(int(std::lround(score)),1,100),first,second};
}
}

