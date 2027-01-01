#pragma once
#include <meridian/planet.hpp>
#include <array>
#include <vector>
#include <cstdint>

namespace meridian { class Executor; }

namespace mandate {
struct WorldMap;
enum class MapLayer { Relief,Realms,Trade };
enum class LandKind { Basin,Valleys,Ports,Plain,Wild,Count };
enum class OriginKind { March,Core,Pass,Deep,Coast,Glade,Count };
enum class Passage { Road,Sea,River };
using Direction=meridian::planet::Vec;

struct Reach {
    Direction a,b;
    float discharge;
};
struct TradeWay {
    Passage mode;
    int a,b; // indices into settlements. A river can end at a landing (-1).
    std::vector<Direction> line;
    std::vector<double> distances;
    double effort{}; // travel cost before a route is occupied
    int opened{};    // first year of regular traffic
    std::vector<bool> ties; // yearly record, empty for a one-ended landing
    bool binds(int year=-1)const{
        return !ties.empty() && (year<0?ties.back():ties[year]);
    }
    double distance()const{return distances.empty()?0.:distances.back();}
    void measure();
    Direction at(double t)const;
};
// Snapshots for watching the settlement process. The simulation itself is
// annual. Population counts include the surrounding farms and hamlets.
constexpr int historyKeyStep=5;
using Census=std::vector<int>;
struct Settlement {
    Direction point;
    float strength;
    int population,firstYear,habitat;
    Census history;
    // The representative habitat only identifies a group within a single
    // census. It is never a terrain index or a predetermined cultural centre.
    Census community;
    std::vector<int8_t> hues; // -1 for an independent settlement
    double populationAt(double year)const;
};
struct Civilization {
    int towns{},states{},people{},heart=-1,name=-1,tint{};
    // A broad network can be a major centre even in a populous world.
    bool major()const{return towns>=12;}
};
struct Foothold {
    Direction point;
    OriginKind kind{};
    int burden{};
};
struct Country {
    Direction point; // principal town or an open tract in the wilderness
    int town=-1;
    int name{},people{},civilization=-1,tint{};
    int firstYear{};
    LandKind kind{};
    int towns{},roads{},sails{},ports{},lowlands{};
    std::array<int,3> mines{};
    int burden{};
    std::array<Foothold,3> origins{};
    int originCount{};
    int province=-1;
    // A seat governing other settlements, a city, or a village community.
    int rank()const{return towns>1?0:people>=12000?1:2;}
    bool wild()const{return town<0;}
};
struct Province {
    int civilization{},seat{},region{},towns{},people{};
    std::vector<int> members;
    std::vector<std::array<Direction,2>> boundary;
};
struct Realms {
    // A civilisation joins trading polities. Wild tracts and isolated
    // hamlets are selectable even when they belong to no civilisation.
    static constexpr int firstNames=48,lastNames=48,nameCount=firstNames*lastNames;
    std::vector<Settlement> towns;
    std::vector<Civilization> civilizations;
    std::vector<Province> provinces;
    std::vector<Country> countries;
    std::vector<int> affiliation;
    // A click on empty land follows the cheapest walk to a map pin. This
    // lookup is for navigation only and confers no territorial ownership.
    std::vector<int> approach;
    // Retain the actual travel field, before mixing in wilderness pins.
    struct Market {int town=-1;float effort{};};
    static constexpr float hinterland=8.f;
    std::vector<Market> markets;
    Market marketAt(const WorldMap&,Direction)const;
    std::vector<TradeWay> ways;
    std::vector<Direction> ruins;
    Census people,inhabited,civilizationCount,independent;
    int years{},migrants{},growth{};
    static void generate(WorldMap&,meridian::Executor&);
    int nearest(Direction p,bool settledOnly=false)const;
    int reachable(Direction p)const;
    int recommend(Direction p)const;
};
}
