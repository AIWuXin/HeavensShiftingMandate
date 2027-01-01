// Generated from assets/scenarios.json by tools/bake.cjs
#pragma once
#include <array>
namespace mandate {
enum class ScenarioId { HundredRealms };
struct Scenario { ScenarioId id; int era,year,tide,baseDifficulty; };
inline constexpr std::array scenarios{
    Scenario{ScenarioId::HundredRealms,4,200,20,50}
};
}
