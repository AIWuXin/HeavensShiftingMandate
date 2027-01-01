#pragma once
#include "realms.hpp"
#include <optional>
#include <span>

namespace mandate {
// Natural regions exist before any survivors return. Neither the region IDs
// nor their names have any relationship to political or market districts.
enum class Terrain { Plain,Basin,Valley,Hills,Mountains,Plateau,Desert,Forest,Shore,Islands,Tundra,Count };
struct Region {
    Direction anchor;
    Terrain kind{};
    int name{};
    double extent{}; // square degrees on a unit sphere
    int floor=10000,peak=0;
    std::vector<std::array<Direction,2>> outline;
};
struct Landforms {
    static constexpr int stride=4,columns=512,rows=256;
    std::vector<Region> regions;
    std::vector<int> membership,priority;
    void delineate(const WorldMap&,std::span<const float> water,std::span<const int> outlet);
    int at(int pixel)const;
};
enum class Ground { Meadow,Wood,Steppe,Frost,Crag,Snow,Beach,Count };
enum class Access { Market,Frontier,Remote,Isolated,Count };
enum class Mineral { Iron,Copper,Tin,Coal,Count };
enum class Water { River,Stream,Brook,Rain,Scarce,Frozen,Count };
enum class Hazard { Dry,ShortSeason,Flood,Beasts,Pressure,Steep,Remote,Balanced,Count };
struct Resources {
    static constexpr double waterRadius=1.5,fieldRadius=3.2,oreRadius=5.;
    int woods{},rain{},heat{},season{},flood{},beasts{},competition{},neighbours{},shore{};
    int mines[int(Mineral::Count)]{};
    double waterDistance=-1.;
    Direction source{};
    Water water=Water::Scarce;
    Hazard risk=Hazard::Balanced;
    bool flowing()const{return waterDistance>=0.;}
    int kinds()const{return (mines[0]>0)+(mines[1]>0)+(mines[2]>0)+(mines[3]>0);}
};
struct FreeSite {
    Direction point;
    int region{},metres{},arable{},ore{},burden{},partner=-1;
    int civilization=-1,province=-1;
    Ground ground{};
    Access access{};
    Resources resources;
};
// Price the specific constraints at a site. The camera never enters this calculation.
int assessLand(const WorldMap&,FreeSite&,int pixel,int resources,int wood,int land,int total);
std::optional<FreeSite> inspect(const WorldMap&,Direction,int resources);
}
