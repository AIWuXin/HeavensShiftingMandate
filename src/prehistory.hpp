#pragma once
#include "world.hpp"
#include <meridian/runtime.hpp>
#include <span>

namespace mandate {
// Indexed by potential habitats and potential corridors. Inaccessible
// habitat stays empty until a party really travels there.
struct SettlementHistory {
    struct Community {
        int population{},arrival=-1,polity=-1;
        double livelihood{},safety{},capacity{},ore{},trade{},traffic{};
        Census counts,community;
        bool operator==(const Community&)const=default;
    };
    struct Contact {
        int opened=-1,seasons{},migrants{};
        double access{},flow{},affinity{};
        std::vector<bool> ties;
        bool operator==(const Contact&)const=default;
    };
    std::vector<Community> locations;
    std::vector<Contact> contacts;
    int years{},growth{},migrants{};
    Census people,inhabited,civilizationCount,independent;
    bool operator==(const SettlementHistory&)const=default;
    // A window of 1 exposes each annual boundary to the caller's scheduler.
    static SettlementHistory evolve(const WorldMap&,std::span<const TradeWay>,int abundance,int years,
        meridian::Tick window=meridian::Runtime::max_window,meridian::WindowStats* stats=nullptr);
};
}
