#pragma once
#include "journey.hpp"
#include <array>

namespace mandate {
struct WorldMap;

// These are constraints on starting and expanding a settlement, not
// percentages of victory or estimates of surviving the end of the age.
enum class Factor {
    Ocean,Land,Islands,Broken,Seismic,Calm,Cold,Hot,Poor,Rich,Seasons,Even,
    Hills,Valleys,Remote,Neighbours,FarMines,NearMines,Mild,Balanced,Count
};
struct Difficulty {
    int score{};
    Factor first{},second{};
    constexpr int level()const{
        return score<26?0:score<42?1:score<59?2:score<75?3:4;
    }
    bool operator==(const Difficulty&) const = default;
};

// Capture world-dependent observations during generation, once for all three
// mineral settings. The camera, window and hover selection have no effect.
struct Survey {
    double lowlands{};
    std::array<double,3> neighbours{},localOre{};
    static Survey measure(const WorldMap& map);
    Difficulty assess(const WorldRules&,const Scenario&) const;
};
}

