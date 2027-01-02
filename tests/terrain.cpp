#include "presentation.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <thread>

namespace {
using namespace mandate;
using namespace meridian::d3d11;
using namespace std::chrono;
using Frame=std::vector<uint32_t>;
constexpr auto key=meridian::pixels::rgba(0xff00ff);
void check(bool x,const char* message){if(!x)throw std::runtime_error(message);}
void sameView(const Frame& a,const Frame& b,const char* message){
    // A regenerated page may occupy another place in the texture atlas.
    // Bilinear sampling after normalizing the UV can round a channel by 1.
    check(a.size()==b.size(),message);
    unsigned different=0;int largest=0;
    for(size_t i=0;i<a.size();i++)if(a[i]!=b[i]){
        different++;
        for(int k=0;k<32;k+=8)largest=std::max(largest,std::abs(int((a[i]>>k)&255)-int((b[i]>>k)&255)));
    }
    std::printf("  after replacement %u/%zu pixels differ, largest channel delta %d\n",different,a.size(),largest);
    check(largest<=1 && different<a.size()/200,message);
}
struct Run {
    Renderer& gpu;
    Layout l;
    Journey j;
    RegionalMap local;
    std::shared_ptr<const WorldMap> world=std::make_shared<WorldMap>(WorldRules{});
    Run(Renderer& renderer,Layout layout):gpu(renderer),l(layout){
        j.bind(world);
        j.flight=j.panel=j.page=1.;j.age=j.end();j.layer=MapLayer::Relief;
    }
    void draw(bool wait){
        gpu.begin(key);
        local.draw(gpu,l,j,world,1.,wait);
    }
    Frame frame(bool wait){
        draw(wait);return gpu.readback();
    }
    // Test the terrain pass alone. Magenta exposes a hole or a return to
    // the coarser orbital illustration. Limit the test to the visible map.
    double missing(const Frame& pixels)const{
        unsigned total=0,holes=0;
        const auto s=j.globe();
        const bool exposed=!j.sidebar || j.panel<.999 || (j.dive>=.23 && j.dive<=.77) || j.watching();
        int xmin=int(l.w),xmax=0,ymin=int(l.h),ymax=0;
        for(int y=0;y<int(l.h);y++)for(int x=0;x<int(l.w);x++){
            const auto point=l.logical(x+.5,y+.5);
            if(!exposed && (point.x<553 || point.y<206.-l.extra() || point.y>778.+l.extra()))continue;
            const auto u=(point.x-s.x)/s.scale,v=(point.y-s.y)/s.scale;
            if(u*u+v*v>.72)continue;
            total++;
            if(pixels[y*int(l.w)+x]==key){
                holes++;
                xmin=std::min(xmin,x);xmax=std::max(xmax,x);ymin=std::min(ymin,y);ymax=std::max(ymax,y);
            }
        }
        check(total>4000,"map visible in viewport");
        if(holes && exposed)std::printf("  dive %.3f, radius %.0f, %u uncovered pixels in [%d..%d,%d..%d]\n",
            j.dive,s.scale,holes,xmin,xmax,ymin,ymax);
        return double(holes)/total;
    }
    void lens(double lon,double lat,double zoom){
        j.glide=1.;j.closeView=true;j.dive=1.;j.zoomTo=zoom;
        j.province={lon*rad,lat*rad,zoom};
    }
    void settle(){
        const auto stop=steady_clock::now()+seconds(12);
        int idle=0,frames=0;
        while(idle<3){
            j.skyTime+=1./60;
            draw(false);frames++;
            const auto s=local.stats();
            // A parent pinned by the memory budget is already final.
            idle=!s.pending && s.fallbacks==s.budget_limited?idle+1:0;
            check(steady_clock::now()<stop,"live terrain did not settle");
            std::this_thread::sleep_for(milliseconds(2));
        }
        j.skyTime+=.30;
        const auto live=frame(false),ready=frame(true);
        const auto stats=local.stats();
        std::printf("  %d updates, %u resident, %u visible, %u limited, holes %.7f\n",
            frames,stats.resident,stats.draws,stats.budget_limited,missing(ready));
        check(live==ready,"interactive and offline terrain differ after streaming");
        check(missing(live)<.00005,"hole at stable zoom");
    }
    void verify(){
        const auto view=frame(true);
        std::printf("overview missing %.6f\n",missing(view));
        check(missing(view)<.002,"coverage at regional scale");
        j.approachCountry();j.advance(.68,true);
        check(missing(frame(true))<.00005,"exposed map behind fading directory");
        j.advance(.82,true);j.zoom(12.);j.advance(1.5,true);
        j.layer=MapLayer::Relief;
        const auto at=j.province;
        const auto first=frame(true);
        const auto start=local.stats();
        j.layer=MapLayer::Realms;
        check(frame(true)!=first,"cover and relief differ");
        j.layer=MapLayer::Trade;
        const auto natural=frame(true);
        j.layer=MapLayer::Realms;
        check(frame(true)==natural && local.stats().loaded==start.loaded,"three layers, one cache");
        j.layer=MapLayer::Relief;
        check(frame(true)==first,"relief layer exactly reversible");
        for(const auto pose:{Orbit{179.999,0.,2.45},Orbit{45.,35.26439,1.8},Orbit{-45.,-35.26439,1.1},
                             Orbit{0.,87.,2.45},Orbit{90.,-87.,2.45}}){
            lens(pose.lon,pose.lat,pose.scale);
            const auto image=frame(true);
            const auto stats=local.stats();
            const auto gaps=missing(image);
            std::printf("  %.2f, %.2f  %.2fx, resident %u, visible %u, limited %u, missing %.7f\n",
                pose.lon,pose.lat,pose.scale,stats.resident,stats.draws,stats.budget_limited,gaps);
            check(gaps<.00005,"missing tiles at edge or corner");
        }
        j.province=at;j.zoomTo=at.scale;
        settle();
        sameView(first,frame(true),"no drift after rotation and cache eviction");
        const auto saved=world;
        auto next=WorldRules{};next.roll();
        world=std::make_shared<WorldMap>(next);j.rules=next;
        draw(false);
        world=saved;j.rules=saved->rules;
        settle();
        sameView(first,frame(true),"late workers cannot replace another generation");
        j.retreat();j.advance(.435,true);
        check(missing(frame(true))<.00005,"full reverse flight coverage");
        j.advance(.49,true);j.viewHistory();j.advance(.7,true);
        check(missing(frame(true))<.00005,"full history coverage");
        std::printf("passed %dx%d\n",int(l.w),int(l.h));
    }
    void motion(){
        using Clock=steady_clock;
        auto due=Clock::now();
        std::vector<double> samples;
        int missingFrames=0;
        double worst=0.;
        // Move continuously during the descent and reverse the zoom. The
        // draw timings exclude readback, driver synchronisation and pacing.
        constexpr int frames=300;
        for(int i=0;i<frames;i++){
            if(i==24)j.approachCountry();
            if(i==113)j.zoom(10.);
            if(i>134 && i<207)j.move(5.,std::sin(i*.075)*2.);
            if(i==180)j.zoom(-7.);
            if(i==206)j.zoom(6.);
            if(i==240)j.retreat();
            j.advance(1./60,true);
            const auto now=Clock::now();
            draw(false);
            const auto submit=Clock::now();
            samples.push_back(duration_cast<std::chrono::duration<double,std::milli>>(submit-now).count());
            const bool audit=(i%6==0 || i==frames-1);
            const double gaps=audit?missing(gpu.readback()):0.;
            if(i>=24 && gaps>.00005){missingFrames++;worst=std::max(worst,gaps);}
            if(i%24==0 || i==frames-1){
                const auto s=local.stats();
                std::printf("%3d %.2fR %u resident %u pending %u fallback %u limited %u drawn %.4f missing\n",
                    i,j.globe().scale,s.resident,s.pending,s.fallbacks,s.budget_limited,s.draws,gaps);
            }
            due=std::max(due+microseconds(16667),submit);
            std::this_thread::sleep_until(due);
        }
        check(j.dive==0. && !j.closeView,"complete reverse motion");
        std::sort(samples.begin(),samples.end());
        std::printf("CPU submit median %.2f p95 %.2f p99 %.2f worst %.2f ms. Gaps after descent starts %d samples, largest %.6f\n",
            samples[frames/2],samples[frames*95/100],samples[frames*99/100],samples.back(),missingFrames,worst);
        settle();
    }
};
}
int main(int argc,char** argv){
    try{
        const bool pace=argc>1 && std::string(argv[1])=="--motion";
        const unsigned w=argc>3?std::stoul(argv[2]):pace?1920:1280;
        const unsigned h=argc>3?std::stoul(argv[3]):pace?1080:720;
        Config config{{w,h},6,nullptr,Device::hardware};
        std::unique_ptr<Renderer> gpu;
        try{gpu=std::make_unique<Renderer>(config);}
        catch(...){config.device=Device::software;gpu=std::make_unique<Renderer>(config);}
        std::printf("Adapter %s\n",gpu->adapter().c_str());
        Run test(*gpu,Layout(w,h));
        if(pace)test.motion();else test.verify();
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
