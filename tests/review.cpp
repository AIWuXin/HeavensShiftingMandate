#include "presentation.hpp"
#include "audio.hpp"
#include <windows.h>
#include <objbase.h>
#include <io.h>
#include <fcntl.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <stdexcept>
#include <thread>

using namespace mandate;
namespace {
void expect(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void cycle(){
    auto match=Brocade::opening(0);
    expect(match.x==960 && match.y==508 && std::abs(match.scale*Brocade::globeRadius-282.)<.001,
           "intro eclipse must match the woven rim");
    auto first=Brocade::camera(0),prior=first;
    double previousSpeed=0;
    for(int i=1;i<Tide::length*60;i++){
        const auto now=Brocade::camera(i/60.);
        expect(now.x>=prior.x && now.x-prior.x<4.,"camera must glide continuously right");
        expect(std::abs(now.scale-prior.scale)<.003,"camera zoom step");
        // At the ridge a short burst of pan used to coincide with a tight
        // zoom and a change of vertical direction. Check projected speed.
        const double speed=(now.x-prior.x)*now.scale*60.;
        if(i>=46*60 && i<=61*60){
            expect(speed<115.,"pan spikes at the ridge");
            expect(std::abs(speed-previousSpeed)<.25,"uneven retreat camera");
        }
        previousSpeed=speed;
        prior=now;
    }
    expect(std::abs(prior.scale-first.scale)<.0001 && std::abs(prior.y-first.y)<.01,"loop framing");
    expect(Brocade::camera(29).scale>first.scale && Brocade::camera(60).scale>1.5,"push in");
    expect(Brocade::camera(45).x>4000 && Brocade::camera(57).x>5000,"battle then refugees");
    expect(Tide(35.99).blood==0 && Tide(36).night==0,"moon must first redden at the omen");
    expect(Tide(20).magic==0 && Tide(34).magic==1,"timing of magical cities");
    expect(Tide(42).night==1 && Tide(40).battle==0 && Tide(46).battle==1,"night and charge");
    expect(Tide(53).refuge==0 && Tide(56).refuge==1,"refuge after the stand");
    expect(Tide(63).battle==0 && Tide(63).loss==1 && Tide(72).t==0,"ebb and return");
    UI ui;ui.advance(duration+49.);
    expect(ui.screen==Screen::Menu && std::abs(ui.cycleTime-49.)<.001,"transition clock");
    auto snapshot=ui.cycleTime;
    expect(ui.activate()==Action::Unroll && ui.cycleTime==snapshot,"start without restarting score");
    ui.back();
    ui.click(UI::row(Screen::Menu,2));expect(ui.cycleTime==0,"replay resets score");
    auto mix=preview_audio();
    expect(mix.size()==44+44100*4*Tide::length,"stereo title loop");
    // Both channels of the original arrangement taper to silence at the seam.
    auto sample=[&](size_t index){
        int16_t value{};
        std::memcpy(&value,mix.data()+44+index*2,sizeof(value));
        return int(value);
    };
    for(unsigned ch=0;ch<2;ch++)
        expect(std::abs(sample(ch)-sample(44100*2*Tide::length-2+ch))<64,"loop discontinuity");
    auto meanPower=[&](int start,int end){
        double total=0;
        for(int i=start*88200;i<end*88200;i++){
            const double s=sample(i);
            total+=s*s;
        }
        return total/((end-start)*88200);
    };
    const auto earlier=meanPower(6,22),peak=meanPower(25,36);
    // The original master measures -16.96 dBFS RMS in the capital.
    const auto db=10*std::log10(peak/(32768.*32768.*.6*.6));
    expect(earlier>0 && std::abs(db+20.46)<.1,"capital must sit 3.5 dB below the master");
    expect(peak>earlier && meanPower(42,54)>peak,"rise and last stand dynamics");
}
void pacing(){
    for(const double hz:{60.,120.,165.}){
        FrameCadence cadence;
        double real=0.,shown=0.;
        for(int i=0;i<600;i++){
            const double dt=(i==100?2.:i==101?.24:1.)/hz;
            const double step=cadence.next(dt);
            real+=dt;shown+=step;
            expect(step>.6/hz && step<1.4/hz,"frame jitter should be absorbed");
        }
        expect(std::abs(real-shown)<1e-6,"smoothing loses time");
        UI ui;ui.advance(duration+51.);
        for(int i=0;i<10*hz;i++){
            const auto prev=ui.scrollTime;
            ui.advance(1./hz);
            // Simulate an audio clock offset crossing the old 35 ms threshold.
            ui.syncMusic(ui.cycleTime+(i%2?.045:-.045),1./hz);
            const auto advance=(ui.scrollTime-prev)*hz;
            expect(advance>.96 && advance<1.04,"audio correction jerked camera");
        }
    }
}
void logic(){
    UI ui;expect(ui.screen==Screen::Intro,"intro first");
    ui.advance(2.1);expect(ui.click({0,0})==Action::Skip,"click skip");
    auto original=ui.prefs;
    expect(ui.screen==Screen::Menu,"menu");
    for(int i=0;i<2;i++){
        const auto start=i?ui.click(UI::row(Screen::Menu,0)):ui.activate();
        expect(start==Action::Unroll && ui.screen==Screen::Transit,"start via click and Enter");
        expect(ui.activate()==Action::None && ui.prefs==original,"debounce start");
        ui.back();expect(ui.screen==Screen::Menu,"cancel at the click");
    }
    expect(ui.click({104,102})==Action::None,"outside");
    ui.navigate(-1);expect(ui.selected==3,"wrap");
    ui.back();expect(ui.screen==Screen::Confirm && ui.selected==1,"safe confirmation");
    ui.activate();expect(ui.screen==Screen::Menu,"cancel");
    ui.click(UI::row(Screen::Menu,1));expect(ui.screen==Screen::Settings,"settings");
    expect(ui.adjust(1)==Action::Resize && ui.prefs.fullscreen,"fullscreen");
    ui.navigate(1);for(int i=0;i<15;i++)ui.adjust(1);
    expect(ui.prefs.volume==10,"volume upper bound");
    for(int i=0;i<15;i++)ui.adjust(-1);
    expect(ui.prefs.volume==0,"mute");
    ui.activate();expect(ui.prefs.volume==1,"unmute");
    ui.navigate(1);ui.adjust(-1);expect(ui.prefs.music==5 && ui.prefs.volume==1,"independent music");
    ui.navigate(1);ui.activate();double before=ui.scrollTime;ui.advance(10.);
    expect(before==ui.scrollTime,"motion off");
    ui.activate();expect(ui.scrollTime==ui.cycleTime,"resume at the soundtrack position");
    ui.navigate(1);ui.activate();expect(UI(ui.prefs).screen==Screen::Menu,"intro preference");
    ui.back();expect(ui.selected==1,"back to last");
    expect(ui.click(UI::row(Screen::Menu,2))==Action::Replay,"replay");
    ui.advance(duration+.2);expect(ui.screen==Screen::Menu && ui.selected==0,"automatic handoff");
    expect(ui.activate()==Action::Unroll,"start after handoff");ui.back();
    ui.navigate(-1);ui.activate();ui.navigate(-1);expect(ui.activate()==Action::Close,"exit");
    for(auto layout:{Layout(1280,720),Layout(960,800),Layout(3440,1440)}){
        auto p=UI::row(Screen::Menu,2);
        expect(UI({false,6,true,false}).hit(layout.logical(p.x*layout.scale+layout.dx,
            p.y*layout.scale+layout.dy))==2,"window scale");
    }
}
void bytes(const void* data,size_t n){
    if(fwrite(data,1,n,stdout)!=n)throw std::runtime_error("frame output failed");
}
uint64_t sample(const std::vector<uint32_t>& data){
    uint64_t s=0;for(size_t i=0;i<data.size();i+=127)s=s*31+data[i];return s;
}
// Keep live frames before producing any forced-resolution reference. A
// synchronous capture during the descent would warm the cache for later shots.
struct ZoomShot {
    double time;
    bool settled;
    UI state;
    std::vector<uint32_t> pixels;
    void compare(Presentation& view,const Layout& layout)const{
        view.draw(state,true);
        const auto reference=view.read();
        expect(reference.size()==pixels.size(),"changed viewport during zoom");
        uint64_t delta=0,count=0,changed=0;
        // Exclude the HUD. Inspect the map at physical display resolution.
        for(int y=0;y<int(layout.h);y++)for(int x=0;x<int(layout.w);x++){
            const auto p=layout.logical(x+.5,y+.5);
            if(p.x<554 || p.y<208.-layout.extra() || p.y>703.+layout.extra())continue;
            const auto index=size_t(y)*int(layout.w)+x;
            int peak=0;
            for(int k:{0,8,16}){
                const int d=std::abs(int((pixels[index]>>k)&255)-int((reference[index]>>k)&255));
                peak=std::max(peak,d);delta+=d;
            }
            ++count;changed+=peak>1;
        }
        expect(count>0,"no visible map in zoom test");
        std::printf("t=%5.2f  %s  mean RGB difference %.5f/255  delta > 1: %llu/%llu pixels\n",
            time,settled?"settled":"moving ",double(delta)/double(3*count),changed,count);
        if(settled)expect(changed*1000<count,"stable live zoom differs from full detail");
    }
};
// Use real, visible labels and actual terrain hits for the survey recording.
// The demo specifies a type of landscape, never a region ID or world name.
int featureOnScreen(const UI& ui,const Layout& layout,Terrain type){
    if(!ui.trip.geography())return -1;
    for(const auto& pin:ui.pins(layout.extra(),layout.margin()))
        if(ui.trip.world->landforms.regions[pin.id].kind==type)return pin.id;
    return -1;
}
// Display fixtures live in the review executable only. Repartition the same
// five settlement locations on a private copy, without fabricating routes,
// historical events, borders or claims in the playable world.
void drawFixture(UI& ui,int variant){
    expect(variant>=0 && variant<=3 && ui.step()==3,"invalid fixture");
    auto& j=ui.trip;
    j.chooseCulture(0);ui.advance(.9);
    const auto point=j.target();
    const auto& actual=j.atlas();
    auto& profile=j.cultures.front();
    const auto seats=profile.districts;
    expect(seats.size()>=3 && j.culture()==profile.id,"fixture requires the default river civilisation");
    std::vector<Settlement> towns;
    for(int t=0;t<int(actual.towns.size());++t)
        if(actual.affiliation[t]==seats[0])towns.push_back(actual.towns[t]);
    expect(towns.size()==5,"five-town display fixture");
    std::stable_sort(towns.begin(),towns.end(),[](const auto& a,const auto& b){return a.population>b.population;});
    auto copy=std::make_shared<WorldMap>(*j.world);
    auto& census=copy->histories[j.rules.resources];
    profile.districts.clear();profile.provinces.clear();
    census.towns=towns;census.affiliation.assign(5,-1);
    census.countries.clear();census.provinces.clear();census.ways.clear();
    constexpr int partition[][3]={{2,2,1},{4,1,0},{5,0,0},{0,0,0}};
    int next=0;
    for(int n:partition[variant]){
        if(!n)break;
        const int group=int(census.countries.size());
        auto center=actual.countries[seats[group]];
        center.town=next;center.point=towns[next].point;center.people=0;
        center.towns=n;center.originCount=0;center.province=-1;
        for(int k=0;k<n;k++){
            center.people+=towns[next].population;
            census.affiliation[next++]=group;
        }
        profile.districts.push_back(group);
        census.countries.push_back(center);
    }
    j.world=copy;j.areas=census.countries;
    j.site->partner=j.site->province=-1;
    ui.select(6);ui.activate();ui.advance(1.5);
    expect(j.closeView && j.target()==point && j.geography()==(variant==3),"appropriate default layer");
    ui.openBook(Folio::Directory);
    if(variant==3){
        ui.setLayer(1);
        expect(!j.entries() && !j.observe(0),"no claimed state");
        ui.click(ui.mapAt(UI::reliefButton));
        expect(j.geography(),"unknown claims leave a terrain route");
    }else{
        expect(j.entries()==3-variant,"all groups in list");
        ui.selectCulture(0);
        expect(int(j.members.size())==partition[variant][0],"verified visible group");
    }
    // Use the same fitted view for all four comparisons, including places
    // with no identified ruler. Restore the actual membership before drawing.
    const auto visible=j.members;
    j.members={0,1,2,3,4};j.fitGroup();j.members=visible;ui.advance(1.);
    expect(j.target()==point && j.founding().has_value(),"fixture cannot annex a settlement");
}
void clickFeature(UI& ui,const Layout& layout,int id){
    for(const auto& pin:ui.pins(layout.extra(),layout.margin()))if(pin.id==id){
        expect(ui.click(pin.label,layout.extra(),layout.margin())==Action::Accept &&
            ui.trip.site && ui.trip.regionFocus==id,"focus visible geographic name");
        return;
    }
    throw std::runtime_error("missing name in recording");
}
void refineSite(UI& ui,Presentation& view,const Layout& layout,bool right,bool settled=false){
    const auto& j=ui.trip;
    const auto s=j.globe();
    const auto previous=j.site->point;
    Pos best{};double quality=-100.;
    for(int du=-342;du<=342;du+=19)for(int dv=-190;dv<=190;dv+=19){
        if(std::hypot(du,dv)<133 || (du>0)!=right)continue;
        Pos where{s.x+du,s.y+dv};
        if(ui.hit(where,layout.extra(),layout.margin())!=-1)continue;
        const auto p=j.directionAt(where);
        if(!p)continue;
        const auto location=inspect(*j.world,*p,j.rules.resources);
        if(!location || location->region!=(j.regionFocus>=0?j.regionFocus:j.site->region) || (settled && location->civilization<0))continue;
        const double score=.06*location->arable-std::abs(std::abs(du)-206)*.019-std::abs(dv-90)*.018-
            .18*location->burden+.45*(location->ore>0);
        if(score>quality){quality=score;best=where;}
    }
    expect(quality>-100 && view.pick(ui,best)==Action::Accept && j.site->point!=previous,"pick new free location");
}
}
int main(int argc,char**argv){
    try{
        if(argc<2)return 1;
        const std::string command=argv[1];
        if(command=="--cycle-test"){cycle();return 0;}
        if(command=="--pacing"){pacing();return 0;}
        if(command=="--logic"){logic();return 0;}
        _setmode(_fileno(stdout),_O_BINARY);
        if(command=="--audio"){
            auto input=wave(Cue::Film,6);bytes(input.data(),input.size());return 0;
        }
        if(command=="--journey-audio"){
            auto input=journey_audio(std::stod(argv[2]),unsigned(std::clamp(std::stoi(argv[3]),1,90)));
            bytes(input.data(),input.size());return 0;
        }
        if(command=="--cycle"){
            auto input=preview_audio();bytes(input.data(),input.size());return 0;
        }
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 1;
        const bool zoomCheck=command=="--check-zoom";
        const bool bookMovie=command=="--fieldbook";
        const bool atlasMovie=(command=="--atlas-tour" || command=="--wild-tour") && argc>=6;
        const int sizeArg=zoomCheck?2:(command=="--movie"||command=="--journey"||command=="--shanhe"||command=="--selection"||bookMovie||atlasMovie)?3:4;
        const auto w=argc>sizeArg+1?unsigned(std::stoi(argv[sizeArg])):1280u;
        const auto h=argc>sizeArg+1?unsigned(std::stoi(argv[sizeArg+1])):720u;
        meridian::d3d11::Config cfg{{w,h},6,nullptr,meridian::d3d11::Device::software};
        std::unique_ptr<Presentation> display;
        if(command!="--render"){
            cfg.device=meridian::d3d11::Device::hardware;
            try{display=std::make_unique<Presentation>(cfg);}
            catch(...){cfg.device=meridian::d3d11::Device::software;}
        }
        if(!display)display=std::make_unique<Presentation>(cfg);
        UI ui;
        auto frame=[&]{
            display->draw(ui,true);
            auto rgba=display->read();bytes(rgba.data(),rgba.size()*4);
        };
        if(atlasMovie){
            const bool wild=command=="--wild-tour";
            const int fps=std::clamp(std::stoi(argv[5]),1,120);
            const int seconds=std::clamp(std::stoi(argv[2]),1,60);
            const Layout layout(w,h);
            ui.advance(duration+53.);ui.activate();ui.advance(6.);
            ui.select(8);ui.activate();ui.advance(1.);
            expect(ui.activate()==Action::Land,"tour starts at the current scenario");
            display->land(ui);ui.advance(2.);
            auto& j=ui.trip;
            auto logPoint=[&](const char* what){
                const auto p=j.target();
                std::fprintf(stderr,"%s seed %u lon %.6f lat %.6f region %d culture %d water %d skill %d\n",
                    what,j.rules.seed,std::atan2(p.x,p.z)/rad,std::asin(p.y)/rad,j.site->region,j.culture(),
                    int(j.site->resources.water),int(j.craft()));
            };
            // Set only the opening view of the wilderness take. Pick a real
            // river in unclaimed country; all subsequent input is on screen.
            Pos river{};
            if(wild){
                ui.setLayer(0);
                double best=-1.e9;
                Direction target{};
                for(const auto& reach:j.world->streams){
                    const auto site=inspect(*j.world,reach.a,j.rules.resources);
                    if(!site || site->civilization>=0 || j.occupied(reach.a) || site->resources.water>Water::Stream)continue;
                    const auto& r=j.world->landforms.regions[site->region];
                    const double value=(r.kind==Terrain::Basin || r.kind==Terrain::Valley?130.:0.)+
                        std::min(40.,r.extent)+site->arable*.3+std::min(60.,double(reach.discharge))-
                        30.*std::abs(reach.a.y);
                    if(value>best){best=value;target=reach.a;}
                }
                expect(best>-1.e9,"unclaimed river for tour");
                j.focus(target,1.02);ui.advance(1.);
                const auto s=j.globe();river={s.x,s.y};
            }
            Direction departure{};
            for(int i=0;i<seconds*fps;++i){
                const auto now=[&](double t){return i==std::lround(t*fps);};
                const auto click=[&](double t,int id){
                    if(now(t-.25))ui.select(id);
                    if(!now(t))return;
                    const auto p=ui.mapAt(id,layout.extra());
                    if(ui.hit(p,layout.extra(),layout.margin())!=id ||
                       ui.click(p,layout.extra(),layout.margin())==Action::None){
                        std::fprintf(stderr,"tour at %.2fs, button %d\n",t,id);
                        throw std::runtime_error("tour requires a visible control");
                    }
                };
                if(wild){
                    if(now(1.)){
                        expect(ui.hit(river,layout.extra(),layout.margin())<0 &&
                               display->pick(ui,river)==Action::Accept && j.culture()<0,"plant the wilderness pin");
                        logPoint("outside");departure=j.target();
                    }
                    click(3.5,6);
                    if(now(5.))expect(j.target()==departure && j.geography(),"wilderness landing");
                    click(6.,UI::indexButton);click(7.5,UI::firstCulture);
                    if(now(9.))expect(j.target()==departure && j.regionFocus>=0,"inspect a landform");
                    click(9.5,UI::searchButton);
                    click(10.5,UI::firstCriterion);click(11.,UI::firstCriterion);
                    click(11.75,UI::firstCriterion+3);click(12.25,UI::firstCriterion+3);click(12.75,UI::firstCriterion+3);
                    click(13.75,UI::prospectButton);click(16.25,UI::firstResult);
                    if(now(17.5))expect(j.culture()<0 && j.site->resources.water<=Water::Stream &&
                        j.target()!=departure && !j.country(),"new independent riverside location");
                    click(18.,UI::bookButton);click(21.,UI::bookButton);
                }else{
                    click(1.,UI::indexButton);click(2.25,UI::firstCulture);click(3.5,UI::indexButton);
                    click(4.25,UI::evidenceButton);click(6.5,UI::evidenceButton);
                    if(now(6.75)){logPoint("civilisation");departure=j.target();}
                    click(7.25,6);
                    if(now(9.))expect(j.target()==departure && j.layer==MapLayer::Realms,"same river in local view");
                    click(10.,UI::indexButton);click(11.5,UI::firstCulture);
                    if(now(13.)){
                        expect(j.country() && j.members.size()==size_t(j.country()->towns) && j.members.size()>1,"multiple towns");
                        std::fprintf(stderr,"group %d, %zu linked settlements\n",j.area,j.members.size());
                    }
                    click(14.,UI::firstCulture+1);
                    if(now(16.25)){
                        expect(j.town==j.members[1] && j.target()==departure,"inspection never selects a country");
                        ui.back();
                    }
                    click(18.,UI::nearButton);
                    const bool same=ui.outskirt(0) && ui.outskirt(0)->point==departure;
                    click(19.75,UI::firstOption+int(same && ui.optionCount()>1));
                }
                click(22.25,6);
                if(now(23.)){
                    expect(ui.confirmed && j.founding() && !j.country() && j.homeland()==j.departure->civilization,
                        "only a new settlement can be confirmed");
                    logPoint("founding");
                }
                frame();ui.advance(1./fps);
            }
        }else if(bookMovie){
            const int fps=argc>5?std::clamp(std::stoi(argv[5]),1,240):60;
            const int seconds=std::clamp(std::stoi(argv[2]),1,90);
            const double at=argc>6?std::stod(argv[6]):53.;
            const Layout layout(w,h);
            ui.advance(duration+at);ui.activate();ui.advance(6.);
            ui.select(8);ui.activate();ui.advance(1.);
            expect(ui.activate()==Action::Land,"start fieldbook tour");
            display->land(ui);ui.advance(2.);
            for(int i=0;i<fps*seconds;i++){
                const auto now=[&](double t){return i==std::lround(t*fps);};
                const auto click=[&](double t,int id){
                    if(now(t-.32))ui.select(id);
                    if(!now(t))return;
                    const auto p=ui.mapAt(id,layout.extra());
                    expect(ui.hit(p,layout.extra(),layout.margin())==id &&
                           ui.click(p,layout.extra(),layout.margin())!=Action::None,"visible fieldbook control");
                };
                click(.8,UI::indexButton);click(1.9,UI::firstCulture+2);
                click(4.6,UI::firstCulture);
                click(6.2,UI::bookButton);
                click(9.4,UI::planValue);
                click(12.2,UI::firstPlan+2);
                if(now(12.4))expect(ui.trip.craft()==Craft::Farming,"carry farming knowledge");
                click(13.7,6);
                click(15.4,UI::indexButton);click(16.2,UI::firstCulture);
                click(17.6,1);
                click(18.7,UI::bookButton);
                click(21.5,UI::storeSite);
                click(22.9,UI::searchButton);
                click(24.1,UI::firstCriterion);
                click(25.0,UI::firstCriterion+1);
                click(25.9,UI::firstCriterion+2);
                click(26.8,UI::firstCriterion+4);
                click(27.4,UI::firstCriterion+4);
                click(28.0,UI::firstCriterion+4);
                click(29.2,UI::prospectButton);
                if(now(30.2))expect(ui.search.results.size()>=2 && !ui.trip.country(),"survey does not grant allegiance");
                click(32.2,UI::firstResult+1);
                click(33.7,UI::bookButton);
                click(37.1,UI::swapSite);
                click(39.4,UI::swapSite);
                click(41.2,UI::planValue);
                click(44.2,UI::firstPlan+1);
                click(45.8,UI::scoreInfo);
                if(now(47.))expect(ui.trip.comparing() && !ui.trip.country() && ui.trip.reference.has_value() &&
                    ui.scoreOpen && ui.trip.supply==Supply::Implements,"compare seat and independent farm with new supplies");
                frame();ui.advance(1./fps);
            }
        }else if(command=="--selection" || zoomCheck){
            const int fps=argc>5?std::clamp(std::stoi(argv[5]),1,240):60;
            const int seconds=zoomCheck?35:std::clamp(std::stoi(argv[2]),1,90);
            const double at=argc>6?std::stod(argv[6]):53.;
            ui.advance(duration+at);ui.activate();ui.advance(6.);
            ui.select(8);ui.activate();ui.advance(1.);
            const Layout layout(w,h);
            int basin=-1;
            std::vector<ZoomShot> shots;
            auto due=std::chrono::steady_clock::now();
            for(int i=0;i<fps*seconds;i++){
                const auto now=[&](double t){return i==std::lround(t*fps);};
                const auto activate=[&](int id){
                    return ui.click(ui.mapAt(id,layout.extra()),layout.extra(),layout.margin());
                };
                const auto click=[&](double t,int id){
                    if(now(t-.38))ui.select(id);
                    if(now(t))expect(activate(id)!=Action::None,"select visible atlas control");
                };
                if(now(1.5)){
                    expect(activate(1)==Action::Land,"fly from scenario to directory");display->land(ui);
                }
                click(4.4,UI::indexButton);click(5.4,UI::firstCulture);click(6.1,UI::indexButton);
                click(6.8,1);
                if(now(7.8))ui.trip.zoom(-3.);
                if(now(9.6)){
                    basin=featureOnScreen(ui,layout,Terrain::Basin);
                    if(basin<0 && !ui.pins().empty())basin=ui.pins().front().id;
                    expect(basin>=0,"landform visible on this topographic map");ui.select(UI::firstPin+basin);
                }
                if(now(10.2))clickFeature(ui,layout,basin);
                if(now(11.5))ui.centerPlace();
                click(12.8,6);
                if(now(14.9))ui.trip.zoom(12.);
                if(now(16.5))refineSite(ui,*display,layout,true);
                if(now(18.3))ui.trip.zoomAt(-7.,{1376.,515.});
                if(now(19.8))refineSite(ui,*display,layout,false,true);
                click(21.2,2);
                if(now(22.))expect(ui.trip.profile()!=nullptr,"move within a settled region before browsing states");
                click(21.9,UI::indexButton);click(22.6,UI::allTab);
                click(24.5,UI::firstCulture);
                click(26.1,UI::firstCulture);
                click(27.9,UI::nearButton);click(29.5,UI::firstOption);
                click(31.1,3);
                click(33.1,0);
                click(34.6,UI::indexButton);click(35.2,UI::allTab);
                click(36.6,UI::firstCulture+4);
                if(now(39.4))expect(ui.trip.directory() && ui.step()==3,"return to civilisation directory");
                if(zoomCheck){
                    display->draw(ui,false);
                    const bool still=now(12.25)||now(14.75)||now(16.25)||now(19.65)||now(34.90);
                    if(still || now(13.5) || now(15.15) || now(15.55))
                        shots.push_back({double(i)/fps,still,ui,display->read()});
                    due=std::max(due+std::chrono::microseconds(1000000/fps),std::chrono::steady_clock::now());
                    std::this_thread::sleep_until(due);
                }else frame();
                ui.advance(1./fps);
            }
            if(zoomCheck)expect(shots.size()==8,"incomplete live zoom sequence");
            for(const auto& shot:shots)shot.compare(*display,layout);
        }else if(command=="--shanhe"){
            const int fps=argc>5?std::clamp(std::stoi(argv[5]),1,240):60;
            const int seconds=std::clamp(std::stoi(argv[2]),1,90);
            const double at=argc>6?std::stod(argv[6]):53.;
            // Enter through the regular UI and start recording eight seconds
            // into the same mixed score as --journey.
            ui.advance(duration+at);ui.activate();ui.advance(6.);
            ui.select(8);ui.activate();ui.advance(1.);
            const Layout layout(w,h);
            auto click=[&](int index){
                return ui.click(UI::row(ui.screen,index,layout.extra()),layout.extra(),layout.margin());
            };
            for(int i=0;i<fps*seconds;i++){
                const auto now=[&](double t){return i==std::lround(t*fps);};
                if(now(1.6)){
                    expect(click(1)==Action::Land,"start descent");display->land(ui);
                }
                if(now(4.8))click(1);
                if(now(6.4))click(2);
                if(now(8.7))ui.trip.zoom(-3.);
                if(now(10.3))click(UI::historyButton);
                if(now(22.8))ui.trip.zoom(3.);
                if(now(24.4))click(3);
                if(now(24.8))click(UI::indexButton);
                if(now(25.4))click(UI::firstCulture+1);
                if(now(27.3))click(UI::firstCulture);
                if(now(28.5))click(6);
                if(now(30.4))click(UI::indexButton);
                if(now(31.15))click(UI::allTab);
                if(now(32.2))click(UI::firstCulture);
                if(now(33.7))click(UI::firstCulture);
                if((now(34.8) || now(35.5)) && ui.folio!=Folio::Map)ui.back();
                if(now(36.7) && ui.step()==4)click(0);
                if(now(38.5))expect(ui.step()==3 && !ui.trip.watching() && ui.trip.site,"return to opening location");
                frame();ui.advance(1./fps);
            }
        }else if(command=="--journey"){
            const int fps=argc>5?std::clamp(std::stoi(argv[5]),1,240):60;
            const int seconds=std::clamp(std::stoi(argv[2]),1,90);
            const double at=argc>6?std::stod(argv[6]):53.;
            ui.advance(duration+at-1.);
            for(int i=0;i<fps*seconds;i++){
                auto& j=ui.trip;
                if(i==fps)ui.activate();
                if(i==8*fps)j.dragging=true;
                if(i>=8*fps && i<10*fps){
                    const double k=(i-8*fps)/(2.*fps);
                    const double m=smooth(0.,1.,k+.5/fps)-smooth(0.,1.,k);
                    j.move(-198*m,73*m);j.zoom(1.4*m);
                }
                if(i==10*fps){j.dragging=false;ui.select(4);ui.adjust(-1);}
                if(i==11*fps+fps/2){ui.select(5);ui.adjust(1);}
                if(i==13*fps)ui.select(8);
                if(i==14*fps)ui.activate();
                if(i==19*fps){ui.activate();display->land(ui);}
                if(i==23*fps || i==25*fps)ui.back();
                if(i==26*fps){ui.select(7);ui.activate();}
                frame();ui.advance(1./fps);
            }
        }else if(command=="--movie"){
            const int fps=argc>5?std::clamp(std::stoi(argv[5]),1,240):60;
            const int seconds=argc>2?std::clamp(std::stoi(argv[2]),1,360):18;
            for(int i=0;i<fps*seconds;i++){frame();ui.advance(1./fps);}
        }else if(command=="--still"&&argc>=3){
            const std::string kind=argc>=4?argv[3]:"menu";
            const bool chart=kind=="rivers" || kind=="province" || kind=="relief" || kind=="realms" ||
                kind=="directory" || kind=="free" || kind=="freeprovince";
            if(kind=="sky" || kind=="ages" || chart || kind=="roll"){
                ui.advance(duration+(argc>6?std::stod(argv[6]):53.));
                ui.activate();ui.advance(std::max(0.,std::stod(argv[2])));
                if(kind=="roll"){ui.select(7);ui.activate();}
                for(int k=7;k<argc;k+=2){
                    const auto value=k+1<argc?std::stoi(argv[k+1]):0;
                    if(std::string(argv[k])=="zoom"){
                        ui.trip.zoom(value);ui.advance(1.);
                    }else if(argv[k][0]>='0' && argv[k][0]<='9'){
                        ui.select(std::stoi(argv[k]));
                        if(value)ui.adjust(value);
                    }
                }
                if(kind=="ages"||chart){ui.select(8);ui.activate();ui.advance(1.7);}
                if(chart){
                    ui.activate();display->land(ui);ui.advance(2.);
                    if(kind=="relief" || kind=="free" || kind=="freeprovince")ui.setLayer(0);
                    if(kind=="realms")ui.setLayer(1);
                    auto descend=[&]{
                        if(!ui.trip.closeView){ui.select(6);ui.activate();ui.advance(1.6);}
                    };
                    for(int k=7;k+1<argc;k+=2){
                        const std::string op=argv[k];const int val=std::stoi(argv[k+1]);
                        if((op=="all" || op=="directory" || op=="zones" || op=="zone") && ui.folio!=Folio::Directory){
                            if(op=="zones" || op=="zone")descend();
                            ui.openBook(Folio::Directory);
                        }
                        if(op=="fixture")drawFixture(ui,val);
                        if(op=="confirm"){descend();ui.select(6);ui.activate();}
                        if(op=="town"){ui.trip.inspectTown(val);ui.advance(1.);}
                        if(op=="scenery")ui.lookAround();
                        if(op=="trace"){ui.select(UI::evidenceButton);ui.activate();}
                        if(op=="all"){ui.select(UI::allTab);ui.activate();}
                        if(op=="page")ui.flip(val);
                        if(op=="culture"){ui.selectCulture(val);ui.advance(1.);}
                        if(op=="near")descend();
                        if(op=="seat"){descend();ui.selectCulture(val);ui.advance(1.);}
                        if(op=="zones" && !ui.trip.geography()){descend();ui.select(UI::allTab);ui.activate();}
                        if(op=="zone"){descend();ui.select(UI::allTab);ui.activate();ui.selectCulture(val);ui.advance(1.);}
                        if(op=="start"){descend();ui.toggleOptions();ui.chooseOption(UI::firstOption+val);ui.advance(1.);}
                        if(op=="choices"){descend();ui.toggleOptions();}
                        if(op=="book")ui.openBook(Folio::Record);
                        if(op=="prepare")ui.togglePlan();
                        if(op=="plan")ui.changePlan(val);
                        if(op=="rating")ui.bookAction(UI::scoreInfo);
                        if(op=="remember"){descend();ui.trip.remember();}
                        if(op=="search"){
                            descend();
                            if(ui.folio!=Folio::Search)ui.openBook(Folio::Search);
                            for(int t=0,pow=10000;t<Prospecting::filters;t++,pow/=10)ui.adjustCriterion(t,(val/pow)%10);
                            ui.bookAction(UI::prospectButton);ui.advance(.9);
                        }
                        if(op=="result"){expect(ui.bookAction(UI::firstResult+val)==Action::Accept,"survey result");ui.advance(.9);}
                        if(op=="hover")ui.select(val);
                        if(op=="names")ui.trip.showNames=val!=0;
                        if(op=="region"){
                            const auto pins=ui.pins();
                            if(val>=0 && val<int(pins.size())){
                                const auto id=pins[val].id-(ui.trip.geography()?0:int(ui.trip.areas.size()));
                                if(id>=0)ui.chooseRegion(id);
                                ui.advance(1.);
                            }
                        }
                        if(op=="feature"){
                            const Layout layout(w,h);
                            clickFeature(ui,layout,featureOnScreen(ui,layout,Terrain(val)));ui.advance(1.);
                        }
                        if(op=="basin"){
                            for(const auto& r:ui.trip.world->landforms.regions)if(r.kind==Terrain::Basin && r.name==val){
                                ui.chooseRegion(int(&r-ui.trip.world->landforms.regions.data()));ui.advance(1.);break;
                            }
                        }
                        if(op=="place")refineSite(ui,*display,Layout(w,h),val!=0);
                        if(op=="mark"){display->pick(ui,{double(val/10000),double(val%10000)});ui.advance(1.);}
                        if(op=="center"){ui.centerPlace();ui.advance(1.);}
                        if(op=="layer")ui.setLayer(val);
                        if(op=="align")ui.trip.region=Journey::lookAt(ui.trip.orbit.frame(ui.trip.tilt).center(),val/100.);
                        if(op=="year"){ui.setLayer(1);ui.showHistory();ui.trip.replay=std::clamp(val,0,ui.trip.year());}
                        if(op=="choose"){
                            for(const auto& area:ui.trip.areas){
                                if((val==0 && area.wild()) || (val==1 && area.civilization<0 && !area.wild())){
                                    ui.trip.mark(area.point);ui.centerPlace();ui.advance(1.);break;
                                }
                            }
                        }
                        if(op=="lens"){ui.trip.zoom(val);ui.advance(1.);}
                        if(op=="east")ui.trip.move(val,0);
                        if(op=="north")ui.trip.move(0,val);
                    }
                    if(kind=="province" || kind=="freeprovince")descend();
                    ui.advance(.85);
                }
            }else ui.advance(std::max(0.,std::stod(argv[2])));
            if(argc>=4&&std::string(argv[3])=="settings")ui.show(Screen::Settings,1);
            if(argc>=4&&std::string(argv[3])=="quit")ui.show(Screen::Confirm,1);
            frame();
        }else if(command=="--render"){
            auto snap=[&]{display->draw(ui,true);return sample(display->read());};
            const auto blank=snap();ui.advance(2);
            const auto logo=snap();ui.advance(3.3);
            const auto quote=snap();ui.advance(5.);
            const auto menu=snap();
            expect(blank!=logo && logo!=quote && menu!=quote && blank!=menu,"distinct scenes");
            ui.activate();expect(snap()==menu,"camera must match the click frame");ui.back();
            ui.advance(3.);expect(snap()!=menu,"the camera should track right");
            ui.advance(26.);
            const auto empire=snap();ui.advance(19.);
            const auto war=snap();ui.advance(7.);
            expect(empire!=menu && empire!=war && war!=snap(),"rise, war, refuge");
            expect(ui.click(UI::row(Screen::Menu,0))==Action::Unroll,"entry from refuge");
            ui.advance(ui.trip.rewind+1.);const auto gold=snap();
            ui.advance(3.);const auto planet=snap();
            expect(gold!=war && gold!=planet,"thread transitions into a sphere");
            const auto rating=display->assessment(ui.trip);
            expect(rating && rating->level()==2,"standard rating present");
            ui.select(5);ui.adjust(-1);
            const auto sparse=display->assessment(ui.trip);
            expect(sparse && sparse->score>rating->score,"immediate resource assessment");
            ui.adjust(1);
            expect(rating==display->assessment(ui.trip),"restored mineral level");
            // Start generating, then edit again before uploading the first map.
            ui.select(0);ui.adjust(1);
            display->draw(ui);
            expect(!display->assessment(ui.trip),"hide a stale rating during generation");
            ui.select(4);ui.adjust(-1);ui.select(5);ui.adjust(-1);
            expect(!display->assessment(ui.trip),"mineral change cannot revive a stale rating");
            display->draw(ui,true);
            const auto finalRules=ui.trip.rules;
            const auto expected=WorldMap(finalRules).survey.assess(finalRules,scenarios.front());
            expect(display->assessment(ui.trip)==expected,"assess only the latest settings");
            ui.trip.rules=WorldRules{};
            display->draw(ui,true);
            expect(display->assessment(ui.trip)==rating,"restored original world");
            ui.select(8);ui.activate();ui.advance(1.);
            const auto story=snap();
            expect(ui.step()==2 && planet!=story && rating==display->assessment(ui.trip),"new page, same map");
            ui.activate();display->land(ui);ui.advance(2.);
            const auto firstPage=snap();
            expect(ui.trip.directory() && ui.trip.featured==4 && ui.trip.listed()==4,"featured cultures");
            const auto region=display->assessment(ui.trip);
            expect(ui.step()==3 && story!=firstPage && region && ui.trip.site && !ui.trip.country(),"one location, no polity");
            const auto home=ui.trip.target();
            expect(region->score==ui.trip.estimate(*ui.trip.site).score(),"point and preparations assessed together");
            ui.setLayer(0);const auto relief=snap();ui.setLayer(1);
            const auto realms=snap();ui.setLayer(2);const auto routes=snap();
            expect(relief!=routes && realms!=routes && relief!=realms && display->assessment(ui.trip)==region,
                   "three distinct overlays, stable rating");
            expect(routes==firstPage && ui.trip.target()==home,"layers are reversible without regenerating");
            for(int k=0;k<3;k++){
                ui.setLayer(k);refineSite(ui,*display,Layout(w,h),k!=1);
                expect(ui.trip.directory() && !ui.trip.country() && ui.trip.target()!=home,"unrestricted movement on every layer");
                expect(ui.trip.mark(home),"restore original site");
            }
            ui.setLayer(1);ui.showHistory();
            const auto start=snap();ui.advance(5.5);
            expect(ui.trip.watching() && start!=snap() && ui.pins().empty(),"observe past settlement");
            ui.back();
            expect(!ui.trip.watching() && ui.step()==3 && ui.trip.target()==home &&
                   display->assessment(ui.trip)==region,"return from historical view");
            ui.setLayer(2);ui.activate();ui.advance(1.5);
            expect(ui.step()==4 && ui.trip.dive==1 && ui.trip.target()==home && routes!=snap(),"same point up close");
            ui.selectCulture(0);ui.advance(1.);
            expect(ui.trip.country() && ui.trip.target()==home,"inspection keeps site");
            const auto seals=ui.townTags();
            expect(seals.size()==ui.trip.members.size() && !seals.empty(),"numbered map and list agree");
            for(const auto& seal:seals){
                expect(!ui.coversMap(seal.label,Layout(w,h).extra()) && !ui.atCursor(seal.label) && ui.hit(seal.label)<0,"unobstructed numbered town");
                expect(display->pick(ui,seal.label)==Action::Accept && ui.trip.country() &&
                       ui.trip.target()==home && ui.selected==UI::firstCulture+int(&seal-seals.data())%Journey::pageSize,
                       "numbered map badge locates its row without annexation");
            }
            ui.back();const auto selected=ui.trip.target();
            const auto local=display->assessment(ui.trip);
            ui.back();ui.advance(1.1);
            expect(ui.step()==3 && display->assessment(ui.trip)==local && ui.trip.target()==selected,"return with the same cursor");
            ui.back();ui.advance(2.);
            expect(ui.step()==2 && display->assessment(ui.trip)==rating,"reset local modifiers at orbit");
            ui.back();ui.advance(1.);ui.back();ui.advance(3.);
            ui.click(UI::row(Screen::Menu,1));
            const auto options=snap();ui.back();expect(options!=snap(),"dialog");
            auto difference=[](const auto& a,const auto& b){
                uint64_t sum=0;
                for(size_t i=0;i<a.size();i++)
                    for(int k:{0,8,16})sum+=std::abs(int((a[i]>>k)&255)-int((b[i]>>k)&255));
                return double(sum)/a.size()/3;
            };
            // Compare neighbouring frames of the actual filtered GPU mesh.
            ui=UI{};ui.advance(duration-.001);display->draw(ui);
            const auto introEnd=display->read();
            ui.advance(.002);display->draw(ui);
            expect(difference(introEnd,display->read())<.6,"intro/menu jump");
            ui.advance(Tide::length-.002);display->draw(ui);
            const auto fringe=display->read();
            ui.advance(.002);display->draw(ui);
            expect(difference(fringe,display->read())<.6,"end/start of brocade jump");
            // Freeze only the scroll. Firelight must still move over the same textile.
            ui.prefs.motion=false;ui.time=10.;
            display->draw(ui);const auto bright=display->read();
            ui.advance(.93);display->draw(ui);
            expect(difference(bright,display->read())>1.,"torchlight should waver with motion off");
            display->resize(960,600);display->draw(ui);
            expect(display->read().size()==960*600,"resize");
        }else return 2;
        display.reset();CoUninitialize();
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}

