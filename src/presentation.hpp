#pragma once
#include "menu.hpp"
#include "art.hpp"
#include "world.hpp"
#include <future>
#include <meridian/d3d11.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace mandate {
struct Image {
    unsigned w{},h{};
    std::vector<uint32_t> data;
    static Image embedded(unsigned id);
    Image crop(meridian::pixels::Rect rect) const;
    std::vector<uint32_t> shrink(unsigned width,unsigned height) const;
};

// The orbit and its atmospheric effects stay resident. The regional survey
// uses a bounded, independently streamed set of higher resolution pages.
class RegionalMap {
    struct Impl;
    std::unique_ptr<Impl> data_;
public:
    RegionalMap();
    ~RegionalMap();
    meridian::planet::TileStats stats()const;
    void draw(meridian::d3d11::Renderer&,const Layout&,const Journey&,
              const std::shared_ptr<const WorldMap>&,double opacity,bool wait);
};

class Globe {
    using Layer=meridian::d3d11::SpriteLayer;
    using Vertex=meridian::d3d11::LayerVertex;
    using Renderer=meridian::d3d11::Renderer;
    struct Prepared {
        std::shared_ptr<const WorldMap> map;
        std::vector<uint8_t> atlas,relief;
    };
    static Prepared prepare(WorldRules rules);
    std::future<Prepared> building_;
    Prepared pending_;
    Layer nextGround_,nextRelief_;
    unsigned strip_{};
    void upload(Renderer&);
    std::shared_ptr<const WorldMap> map_;
    Layer ground_,relief_,weather_,shadow_,lighting_,debris_;
    RegionalMap local_;
    std::vector<Vertex> mesh_,shading_;
    void surface(Renderer&,const Layout&,const Journey&,double opacity,bool wait);
    void clouds(Renderer&,const Layout&,const Journey&,double opacity);
    void ring(Renderer&,const Layout&,const Journey&,bool near,double opacity);
public:
    explicit Globe(Renderer&);
    void update(Renderer&,const WorldRules&,bool wait);
    bool ready(const WorldRules& r) const {return map_ && map_->rules.sameTerrain(r);}
    const WorldMap& map()const{return *map_;}
    friend class Presentation;
};

class Brocade {
    using Layer=meridian::d3d11::SpriteLayer;
    using Vertex=meridian::d3d11::LayerVertex;
    Layer stones_,silk_,cord_,shade_,threads_;
    std::vector<Vertex> clothMesh_,lighting_,vignette_;
    double maskWidth_{},maskHeight_{};
public:
    explicit Brocade(meridian::d3d11::Renderer&);
    static constexpr double globeRadius=loom::globeRadius;
    static Framing opening(double reveal);
    static Framing camera(double seconds){return loom::camera(seconds);}
    void inset(meridian::d3d11::Renderer&,const Layout&,Pos,double opacity);
    void embroidery(meridian::d3d11::Renderer&,const Layout&,const Journey&,double opacity);
    void draw(meridian::d3d11::Renderer&,const Layout&,const UI&,double reveal);
};

class Presentation {
    using Rect=meridian::pixels::Rect;
    meridian::d3d11::Renderer renderer_;
    Globe globe_;
    Brocade brocade_;
    Layout layout_;
    struct Print { Image source; unsigned width{},height{}; };
    std::unordered_map<unsigned,Print> lettering_;
    std::vector<meridian::pixels::Instance> batch_;
    void put(Rect rect,double x,double y,double width,double height,double opacity=1);
    void image(Rect rect,double x,double y,double width,double opacity=1);
    void button(Rect normal,Rect focus,Pos p,double highlight,double opacity=1);
    void world(const UI&,double appear);
    void flush();
    void sky(const UI&,bool wait);
    void fragments(const Journey&,bool near,double opacity);
    void cartography(const Journey&,double amount);
    meridian::d3d11::SpriteLayer landInk_,seaInk_,riverInk_,threadInk_,coastInk_;
    std::vector<meridian::d3d11::LayerVertex> roads_,sails_,rivers_,leaders_,beaches_;
    void preparePaths();
    void stroke(std::vector<meridian::d3d11::LayerVertex>&,Pos,Pos,double,double opacity=1.);
    void mapScene(const UI&,double);
    void mapControls(const UI&,double);
    void directoryPanel(const UI&,double);
    void townPanel(const UI&,double);
    void foundingPanel(const UI&,double);
    void optionPanel(const UI&,double);
    void portrait(const UI&,double);
    void recordPanel(const UI&,double);
    void comparisonPanel(const UI&,double);
    void searchPanel(const UI&,double);
    void fieldMarkers(const UI&,double);
    void preparationPanel(const UI&,double);
    void scorePanel(const UI&,double);
    void folioFrame(double x,double y,double w,double h,double a);
    void fieldKey(Rect key,Rect title,Pos p,bool hot,double a);
    void changeNumber(int value,double x,double y,double a);
    void meter(int value,int maximum,double x,double y,double width,double a,bool danger=false);
    void mineralLine(const FreeSite&,double x,double y,double step,double a,bool full);
    void localPanel(const UI&,double);
    void pointPanel(const UI&,double);
    void stateName(const Country&,double x,double y,double alpha,bool provincial=false);
    void mapModes(const UI&,double);
    void terrainNames(const UI&,double);
    void naturalName(const Region&,double,double,double,bool ink=false);
    void word(Rect r,double x,double y,double a){image(r,x,y,r.width*.69,a);}
    void warmSelection();
    void warmMap();
    void regionRoot(int,double,double,double,bool small=false);
    void chronicleBar(const UI&,double,double,double);
    void mapNumber(int,double,double,double);
    void breakdown(const Journey&,int,double,double);
    void settlementLights(const Journey&);
    void controls(const UI&);
    void headline(const UI&);
    void ages(const UI&,double opacity,bool warm=false);
    void warmLettering();
    void film(const UI&);
    void menu(const UI&,double alpha);
    void dialog(const UI&);
public:
    explicit Presentation(meridian::d3d11::Config config);
    void resize(unsigned w,unsigned h);
    void draw(const UI& ui,bool wait=false);
    bool land(UI& ui,bool wait=true);
    Action pick(UI&,Pos)const;
    std::optional<Difficulty> assessment(const Journey&)const;
    void present(){renderer_.present(true);}
    std::string adapter()const{return renderer_.adapter();}
    std::vector<uint32_t> read(){return renderer_.readback();}
};
}

