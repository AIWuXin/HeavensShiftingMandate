#include "prehistory.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string_view>

using namespace mandate;
namespace {
constexpr std::array<WorldRules,3> samples{{
    {},{69164606,85,1,0,0,0,45},{97098635,35,2,2,1,2,0}
}};

// Compare the same build on different worker counts, or compare two SDKs
// on the same platform. Never read struct padding or vector storage addresses.
struct Digest {
    uint64_t value=14695981039346656037ull;
    void add(uint64_t n){value=(value^n)*1099511628211ull;}
    void point(Direction p){
        add(std::bit_cast<uint64_t>(p.x));add(std::bit_cast<uint64_t>(p.y));add(std::bit_cast<uint64_t>(p.z));
    }
    template<class T>void series(const std::vector<T>& v){
        add(v.size());
        for(auto x:v)add(uint64_t(x));
    }
};
uint64_t fingerprint(const WorldMap& m){
    Digest d;
    d.series(m.colors);d.series(m.depth);d.series(m.cover);d.series(m.metres);
    for(auto c:m.climate){d.add(c.heat);d.add(c.rain);}
    for(float f:m.folds)d.add(std::bit_cast<uint32_t>(f));
    d.series(m.landforms.membership);
    for(auto& r:m.streams){d.point(r.a);d.point(r.b);d.add(std::bit_cast<uint32_t>(r.discharge));}
    for(auto& a:m.histories){
        d.series(a.people);d.series(a.inhabited);d.series(a.civilizationCount);d.series(a.independent);
        d.add(a.growth);d.add(a.migrants);d.series(a.affiliation);d.series(a.approach);
        for(auto& t:a.towns){
            d.point(t.point);d.add(t.firstYear);d.series(t.history);d.series(t.community);d.series(t.hues);
        }
        for(auto& w:a.ways){
            d.add(unsigned(w.mode));d.add(w.a);d.add(w.b);d.add(w.opened);d.series(w.ties);
            for(auto p:w.line)d.point(p);
        }
        for(auto& c:a.countries){
            d.point(c.point);d.add(c.name);d.add(c.people);d.add(c.civilization);d.add(c.province);d.add(c.burden);
            for(int i=0;i<c.originCount;i++){d.point(c.origins[i].point);d.add(c.origins[i].burden);}
        }
        for(auto& s:a.markets){d.add(s.town);d.add(std::bit_cast<uint32_t>(s.effort));}
    }
    return d.value;
}
void checkParallel(){
    for(const auto& rules:samples){
        const auto serial=fingerprint(WorldMap(rules,1));
        for(auto lanes:{2u,3u,6u}){
            if(fingerprint(WorldMap(rules,lanes))!=serial)
                throw std::runtime_error("worker count changed the generated world");
        }
        std::printf("seed %08u matches across 1, 2, 3 and 6 lanes\n",rules.seed);
    }
}
void checkWindows(){
    using namespace meridian;
    const WorldMap world({});
    const auto& atlas=world.realms();
    // The published roads use town indices. The input of a fresh history
    // uses habitat indices, including sites which may still be empty.
    auto paths=atlas.ways;
    for(auto& route:paths){
        route.a=atlas.towns.at(route.a).habitat;
        if(route.b>=0)route.b=atlas.towns.at(route.b).habitat;
        route.opened=0;route.ties.clear();
    }
    for(int years:{0,1,25,60,120,200,256,257,513}){
        WindowStats single;
        const auto reference=SettlementHistory::evolve(world,paths,1,years,1,&single);
        if(single.singles!=Tick(years) || reference.people.size()!=size_t(years)+1)
            throw std::runtime_error("missing annual census");
        for(Tick limit:{Tick(37),Runtime::max_window}){
            WindowStats stats;
            const auto trial=SettlementHistory::evolve(world,paths,1,years,limit,&stats);
            if(trial!=reference)throw std::runtime_error("history changed at a batch boundary");
            if(stats.batch_ticks+stats.singles!=Tick(years) ||
               stats.bulk_calls!=(Tick(years)/limit+(Tick(years)%limit>1)))
                throw std::runtime_error("unexpected history window plan");
            std::printf("years %d limit %llu bulk calls %llu single steps %llu\n",years,limit,stats.bulk_calls,stats.singles);
        }
    }
}
void fingerprints(){
    WorldRules r;
    for(int i=-1;i<60;i++){
        if(i>=0){
            r.roll();r.ocean=i%4==0?35:85;r.tilt=i%2==0?0:45;r.form=i%3;
            r.geology=i/3%3;r.climate=i/9%3;
        }
        const WorldMap m(r);
        std::printf("%08u %016llx\n",r.seed,static_cast<unsigned long long>(fingerprint(m)));
    }
}
void benchmark(){
    using Clock=std::chrono::steady_clock;
    constexpr unsigned trials=9;
    std::array<std::array<double,trials>,samples.size()> timings{};
    // Interleave three land fractions. Exclude warm-up, teardown and checks.
    for(unsigned round=0;round<=trials;round++)for(size_t i=0;i<samples.size();i++){
        const auto start=Clock::now();
        const WorldMap m(samples[i]);
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        if(!round)continue;
        timings[i][round-1]=ms;
        std::printf("run %u seed %08u ms %.3f people %d\n",round,samples[i].seed,ms,m.realms().people.back());
    }
    for(size_t i=0;i<samples.size();i++){
        auto& times=timings[i];std::sort(times.begin(),times.end());
        std::printf("seed %08u ocean %d median %.3f ms\n",samples[i].seed,samples[i].ocean,times[trials/2]);
    }
}
}
int main(int argc,char** argv)try{
    const std::string_view arg=argc>1?argv[1]:"";
    if(arg=="--benchmark")benchmark();
    else if(arg=="--fingerprints")fingerprints();
    else if(arg=="--parallel")checkParallel();
    else if(arg=="--windows")checkWindows();
    else return 2;
    return 0;
}catch(const std::exception& ex){
    std::fprintf(stderr,"%s\n",ex.what());
    return 1;
}
