#pragma once
#include "difficulty.hpp"
#include "realms.hpp"
#include "landforms.hpp"
#include <meridian/pixels.hpp>
#include <array>
#include <vector>

namespace mandate {
// Equirectangular authoring grid. Positions cross the UI boundary as unit
// directions, never as pixels of this atlas or indices in its texture.
struct WorldMap {
    using Vec=meridian::planet::Vec;
    struct Site { Vec point; float strength; Mineral mineral=Mineral::Iron; };
    struct Habitat {
        Vec point;
        float strength,heat,moisture,runoff,farmland,shelter;
        int basin;
    };
    // The land cover is physical input to travel and cultivation. River
    // strokes, peaks and other pixels of the illustration never change it.
    enum class Cover : uint8_t { Shelf,Ocean,Wood,Grass,Dry,Cold,Rock,Ice,Shore };
    struct GroundSample {
        int pixel;              // source for climate, regional and travel data
        float elevation;        // metres, zero at sea
        float coast;            // interpolated coverage
        float material,texture; // vegetation, bare rock or seabed variation
        Cover cover;
    };
    enum class Feature : uint8_t { Wood, Crag, Summit, Wave, Heath };
    struct Detail {Vec point; Feature kind; float size; unsigned variant;};
    static constexpr int width=2048,height=width/2,size=width*height;
    static constexpr int banks=8;
    static constexpr unsigned version=2;
    static std::array<meridian::pixels::Palette,banks> palette();
    WorldRules rules;
    std::vector<uint8_t> colors;
    std::vector<uint8_t> depth;
    std::vector<Cover> cover;
    struct Climate { uint8_t heat{},rain{}; };
    std::vector<Climate> climate;
    std::vector<uint16_t> metres;
    // Values at the survey nodes constrain the continuous regional relief.
    // Neither the camera level nor a cache lookup may affect a site survey.
    std::vector<float> folds;
    void prepareRelief(meridian::Executor&);
    GroundSample ground(Vec)const;
    Landforms landforms;
    std::vector<uint8_t> hypsometry()const;
    static std::array<meridian::pixels::Palette,banks> elevationPalette();
    bool lowland(int p)const{
        return metres[p]<1050 && (cover[p]==Cover::Wood || cover[p]==Cover::Grass);
    }
    std::vector<Site> ores,volcanoes;
    std::vector<Habitat> habitats; // possible settlement sites, before migration
    std::vector<TradeWay> riverWays;
    std::vector<Detail> details;
    double oceanFraction{};
    Survey survey;
    std::vector<Reach> streams,tributaries;
    // Surface water is indexed separately from the painted orbital map.
    static constexpr int poolWidth=64,poolHeight=32;
    std::vector<std::vector<int>> catchments;
    void indexWater();
    void nearestWater(FreeSite&)const;
    std::vector<std::array<Vec,2>> coast;
    std::array<Realms,3> histories;
    const Realms& realms(int resources)const{return histories[resources];}
    const Realms& realms()const{return realms(rules.resources);}
    static int address(Vec point);
    static Vec sample(int x,int y);
    // Worker budget includes the caller and never enters the world rules.
    static unsigned generationLanes();
    explicit WorldMap(WorldRules inputs,unsigned lanes=generationLanes());
    Vec nearestValley(Vec point)const;
    static bool rich(const Site& site,int abundance){return site.strength>=.81f-.23f*abundance;}
};

// Weather belongs to its own shell and keeps moving over the coastline.
std::vector<uint8_t> cloudBelt(int width,int height);
}

