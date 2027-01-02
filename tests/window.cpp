#include "window.hpp"
#include <cstdio>

using namespace mandate;
namespace {
void expect(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}

void check_window(){
    // The test owns this hidden window, uses no preferences file and stays muted.
    Window app{.config=Config(L"")};
    app.state.prefs.volume=0;
    app.create(GetModuleHandleW(nullptr));
    const auto h=app.handle;
    auto& ui=app.state;
    auto key=[&](WPARAM k){SendMessageW(h,WM_KEYDOWN,k,1);SendMessageW(h,WM_KEYUP,k,0);};
    auto pos=[&](int i){
        const auto l=app.layout();
        const auto p=ui.onMap()?ui.mapAt(i,l.extra()):UI::row(ui.screen,i,l.extra());
        return MAKELPARAM(std::lround(l.dx+p.x*l.scale),std::lround(l.dy+p.y*l.scale));
    };
    auto click=[&](int i){
        const LPARAM p=pos(i);
        SendMessageW(h,WM_MOUSEMOVE,0,p);
        SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,p);
        SendMessageW(h,WM_LBUTTONUP,0,p);
    };
    expect(!IsWindowVisible(h),"test window should stay hidden");
    ui.advance(2);app.paint();
    key(VK_ESCAPE);expect(ui.screen==Screen::Menu,"skip with Esc");
    ui.prefs.music=0;
    CyclePlayer player;
    player.update(ui,false);player.update(ui,true);player.update(ui,false);
    for(auto size:{SIZE{1280,720},SIZE{900,820},SIZE{1580,700}}){
        SetWindowPos(h,nullptr,0,0,size.cx,size.cy,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER);
        ui.advance(.05);app.paint();
        SendMessageW(h,WM_MOUSEMOVE,0,pos(0));
        const auto before=ui;
        app.view->draw(ui);
        const auto visual=app.view->read();
        click(0);key(VK_RETURN);key(VK_SPACE);
        expect(ui.screen==Screen::Transit && ui.prefs==before.prefs && ui.time==before.time &&
               ui.scrollTime==before.scrollTime && ui.cycleTime==before.cycleTime &&
               app.pressed==-1 && GetCapture()!=h && app.sound.bytes.empty(),"start from the live frame");
        ui.keyboard=before.keyboard;
        app.view->draw(ui);
        expect(app.view->read()==visual,"no cut when clicking start");
        ui.advance(5.6);
        expect(ui.screen==Screen::Heavens,"orbital view");
        app.paint();player.update(ui,false);
        key('4');key('2');key('3');key(VK_BACK);key(VK_RETURN);
        expect(ui.trip.rules.seed==42&&!ui.trip.editing,"numeric seed entry");
        click(1);expect(ui.trip.rules.ocean==60,"ratio spinner");
        key(VK_RIGHT);expect(ui.trip.rules.ocean==65,"ratio keyboard");
        const auto l=app.layout();
        POINT point{LONG(l.dx+1250*l.scale),LONG(l.dy+520*l.scale)};
        auto p=MAKELPARAM(point.x,point.y);
        const auto lon=ui.trip.orbit.lon;
        SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,p);
        expect(GetCapture()==h && ui.trip.dragging,"orbit capture");
        const auto next=MAKELPARAM(point.x+50,point.y+30);
        SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,next);
        SendMessageW(h,WM_LBUTTONUP,0,next);
        expect(GetCapture()!=h && !ui.trip.dragging && lon!=ui.trip.orbit.lon,"drag and release");
        ClientToScreen(h,&point);
        SendMessageW(h,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),MAKELPARAM(point.x,point.y));
        ui.advance(.25);expect(ui.trip.orbit.scale>1.05,"wheel about planet");
        click(7);expect(ui.trip.rules.seed!=42,"regenerate");
        const auto rules=ui.trip.rules;
        click(8);expect(ui.screen==Screen::Ages && ui.step()==2,"choose a scenario");
        key(VK_RETURN);expect(ui.screen==Screen::Ages,"ignore accidental double activation");
        ui.advance(1.);app.paint();click(0);
        expect(ui.screen==Screen::Ages && ui.trip.scenario==ScenarioId::HundredRealms,"select first scenario");
        click(1);expect(ui.screen==Screen::Rivers && ui.step()==3,"descend");
        if(ui.trip.pending){app.view->land(ui);app.paint();}
        ui.advance(2.);app.paint();expect(ui.trip.flight==1,"arrival");
        expect(ui.trip.site && !ui.trip.country() && ui.trip.layer==MapLayer::Trade,"one open cursor on arrival");
        expect(ui.trip.directory() && ui.trip.listed()>0,"directory opens in actual window");
        click(UI::indexButton);ui.advance(.8);click(UI::firstCulture);ui.advance(.8);
        expect(ui.trip.rank()==0 && !ui.trip.country(),"culture choice does not select a ruler");
        const auto configured=app.view->assessment(ui.trip);
        const auto chosenStart=ui.trip.target();
        click(1);ui.advance(.8);app.paint();
        expect(ui.trip.directory() && ui.trip.site->point==chosenStart &&
            app.view->assessment(ui.trip)==configured,"terrain is a layer on the same map");
        auto mapPoint=[&](Pos at){
            return MAKELPARAM(std::lround(l.dx+at.x*l.scale),std::lround(l.dy+at.y*l.scale));
        };
        const auto press=[&](LPARAM at){
            SendMessageW(h,WM_MOUSEMOVE,0,at);
            SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,at);
            SendMessageW(h,WM_LBUTTONUP,0,at);
        };
        const auto features=ui.pins(l.extra(),l.margin());
        expect(!features.empty(),"geographic labels on terrain");
        const auto mark=features.back();
        press(mapPoint(mark.label));ui.advance(.8);app.paint();
        expect(ui.trip.regionFocus==mark.id && ui.trip.target()==chosenStart,"click a name and zoom");
        key('G');expect(ui.pins().empty(),"toggle map lettering");
        auto precise=[&](bool drag=false){
            const auto f=ui.trip.frame();const auto s=ui.trip.globe();
            for(int x=710;x<1250;x+=23)for(int y=375;y<=730;y+=27){
                const auto input=mapPoint({double(x),double(y)});
                const auto pixel=l.logical(GET_X_LPARAM(input),GET_Y_LPARAM(input));
                const double u=(pixel.x-s.x)/s.scale,v=(s.y-pixel.y)/s.scale;
                const auto dir=f.center()*std::sqrt(1.-u*u-v*v)+f.right()*u+f.up()*v;
                const auto metres=int(std::lround(ui.trip.world->ground(dir).elevation));
                if(!metres || dot(dir,ui.trip.site->point)>.9999 || ui.coversMap(pixel,l.extra()))continue;
                const auto base=ui.trip.frame().center();
                if(drag){
                    const auto pin=mapPoint({s.x+s.scale*dot(ui.trip.target(),f.right()),s.y-s.scale*dot(ui.trip.target(),f.up())});
                    SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,pin);
                    expect(app.movingPin && GetCapture()==h,"gold cursor captures drag");
                    SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,input);
                    SendMessageW(h,WM_LBUTTONUP,0,input);
                    expect(!app.movingPin && GetCapture()!=h,"cursor drag released");
                }else press(input);
                app.paint();
                expect(dot(ui.trip.frame().center(),base)>.999999999,"free pick never moves map");
                expect(meridian::planet::length(ui.trip.site->point-dir)<1.e-9 && ui.trip.site->metres==metres,
                    "pick actual texel under cursor without snapping");
                return dir;
            }
            throw std::runtime_error("no visible land for precision check");
        };
        key(VK_HOME);ui.advance(.85);
        key(VK_F9);expect(ui.scenery && ui.mapItems().empty(),"unobstructed view");
        press(mapPoint({800,497}));
        for(int x:{2,int(l.w)-3})for(int y:{2,int(l.h)-3})press(MAKELPARAM(x,y));
        expect(ui.trip.target()==chosenStart,"scenic clicks in the interior and all corners preserve the pin");
        key(VK_ESCAPE);expect(!ui.scenery && ui.step()==3,"restore tools");
        const auto handPicked=precise(true);
        click(6);ui.advance(1.6);app.paint();
        expect(ui.trip.closeView && dot(ui.trip.frame().center(),handPicked)>.999999,"dive to precise site");
        expect(precise()!=handPicked,"refine the local point");
        key(VK_ESCAPE);ui.advance(1.);app.paint();
        expect(ui.trip.directory() && ui.trip.target()==handPicked,"return restores departure");
        key('G');click(UI::indexButton);ui.advance(.85);click(UI::firstCulture);ui.advance(.9);click(3);app.paint();
        expect(ui.trip.directory() && ui.trip.rank()==0 && ui.trip.region.scale>=.7 &&
            ui.trip.layer==MapLayer::Trade,"map cursor and list remain available");
        const auto initial=app.view->assessment(ui.trip);
        key('H');app.paint();
        expect(ui.trip.watching() && ui.trip.layer==MapLayer::Realms,"open history from trade");
        key(VK_ESCAPE);expect(!ui.trip.watching() && ui.trip.layer==MapLayer::Trade,"restore trade");
        click(1);app.paint();expect(ui.trip.layer==MapLayer::Relief,"click terrain");
        click(UI::historyButton);ui.advance(13.);
        expect(!ui.trip.watching() && ui.trip.layer==MapLayer::Relief,"auto return restores terrain");
        click(2);app.paint();expect(ui.trip.layer==MapLayer::Realms,"click affiliations");
        click(UI::historyButton);expect(ui.trip.watching() && ui.trip.replay==0.,"start retrospective");
        ui.advance(.85);app.paint();key(VK_SPACE);
        const double past=ui.trip.replay;ui.advance(1.);
        expect(past>0. && ui.trip.paused && past==ui.trip.replay,"pause history");
        auto scrub=[&](double t){
            return MAKELPARAM(std::lround(l.dx+(UI::timelineLeft+UI::timelineWidth*t)*l.scale),
                              std::lround(l.dy+(UI::timelineY+l.extra())*l.scale));
        };
        SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,scrub(.1));
        SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,scrub(.5));
        SendMessageW(h,WM_LBUTTONUP,0,scrub(.5));
        expect(ui.trip.replay==100. && ui.trip.paused && GetCapture()!=h,"scrub to year 100");
        key(VK_RIGHT);expect(ui.trip.replay==105.,"move one census");
        key(VK_SPACE);ui.advance(.5);expect(!ui.trip.paused && ui.trip.replay>105.,"continue playback");
        key(VK_ESCAPE);expect(!ui.trip.watching() && ui.step()==3,"escape restores map");
        key('H');ui.advance(13.);
        expect(!ui.trip.watching() && ui.step()==3 && initial==app.view->assessment(ui.trip),"auto return keeps selection");
        key('3');app.paint();
        expect(ui.trip.layer==MapLayer::Trade && initial==app.view->assessment(ui.trip),"keyboard overlay keeps grade");
        auto choosePin=[&](const UI::Pin& pin){
            const auto where=mapPoint(pin.label);
            SendMessageW(h,WM_MOUSEMOVE,0,where);
            SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,where);
            expect(GetCapture()==h && ui.trip.dragging,"capture on label");
            SendMessageW(h,WM_LBUTTONUP,0,where);
            expect(GetCapture()!=h && !ui.trip.dragging,"release on label");
            expect(ui.trip.culture()==ui.trip.areas[pin.id].civilization,"select projected civilisation name");
        };
        auto pins=ui.pins(l.extra(),l.margin());
        const auto banner=std::find_if(pins.rbegin(),pins.rend(),[&](const auto& pin){return pin.id<int(ui.trip.areas.size());});
        expect(banner!=pins.rend(),"at least the focused label");
        choosePin(*banner);
        ui.advance(.82);
        const auto chosenLocation=ui.trip.target();
        const auto from=ui.trip.frame().center();
        pins=ui.pins(l.extra(),l.margin());
        expect(!pins.empty(),"visible civic label after focus");
        const auto origin=mapPoint(pins.front().label);
        auto at=pins.front().label;at.x+=98;at.y+=40;
        SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,origin);
        SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,mapPoint(at));
        SendMessageW(h,WM_LBUTTONUP,0,mapPoint(at));
        expect(ui.trip.target()==chosenLocation && !ui.trip.dragging && dot(from,ui.trip.frame().center())<.99999,"drag without selection");
        key(VK_HOME);ui.advance(.8);
        expect(dot(ui.trip.frame().center(),ui.trip.target())>.999999,"centre selected point");
        key(VK_LEFT);ui.advance(.8);
        expect(ui.trip.rank()>=0 && !ui.trip.country(),"cycle civilisation without selecting a state");
        click(UI::firstCulture);ui.advance(.8);app.paint();
        const auto pose=ui.trip.target();
        key('C');expect(ui.folio==Folio::Record,"culture record hotkey");
        const auto legacy=ui.trip.craft();
        key('B');expect(ui.preparing,"craft list hotkey");
        key(VK_DOWN);key(VK_RETURN);
        expect(!ui.preparing && ui.trip.craft()!=legacy && ui.trip.target()==pose,"select craft without changing geography");
        click(UI::previousPlan);expect(ui.trip.craft()==legacy,"restore craft by arrow");
        click(UI::scoreInfo);expect(ui.scoreOpen,"inspect score");
        key(VK_ESCAPE);expect(!ui.scoreOpen && ui.folio==Folio::Record,"score closes before book");
        key('B');key('G');expect(!ui.dropdown() && !ui.trip.showNames,"map shortcuts close the list");key('G');
        key('B');key(VK_HOME);ui.advance(.8);expect(!ui.dropdown() && ui.selected==UI::homeButton,"home exits list");
        key('C');expect(ui.folio==Folio::Map,"close culture record");
        click(6);expect(ui.step()==4 && !ui.canOrbit(),"dive to province selection");
        key(VK_RETURN);expect(ui.canOrbit(),"skip descent");ui.advance(1.5);app.paint();
        expect(ui.canOrbit() && ui.trip.closeView && ui.trip.target()==pose,"continuous descent");
        click(UI::indexButton);ui.advance(.85);click(UI::allTab);expect(ui.trip.byProvince && ui.trip.entries()>0,"browse interior provinces");
        click(UI::firstCulture);ui.advance(.9);
        expect(ui.trip.filter>=0 && ui.trip.target()==pose && !ui.trip.byProvince,"province filter shows seats");
        click(UI::firstCulture);ui.advance(.9);
        expect(ui.trip.country() && ui.trip.target()==pose,"observe a group without relocating");
        click(UI::firstCulture);ui.advance(.9);
        expect(ui.trip.town>=0 && ui.trip.target()==pose,"look up a town");
        key(VK_ESCAPE);ui.advance(.8);
        expect(ui.trip.town<0 && ui.trip.country(),"return to the entire group");
        if(ui.optionCount()){
            const auto site=ui.outskirt(0)->point;
            click(UI::nearButton);expect(ui.chooser,"local position selector opens");
            key(VK_ESCAPE);expect(!ui.chooser && ui.step()==4,"close list without leaving local map");
            click(UI::nearButton);click(UI::firstOption);ui.advance(.8);
            expect(ui.trip.target()==site && !ui.trip.country() && !ui.trip.occupied(site),"choose unoccupied land");
        }else{key(VK_ESCAPE);key(VK_ESCAPE);}
        key('1');key('2');expect(ui.trip.layer==MapLayer::Realms,"local layers");
        const auto wide=ui.trip.region.scale,localScale=ui.trip.province.scale;
        SendMessageW(h,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),MAKELPARAM(point.x,point.y));
        ui.advance(.32);expect(ui.trip.province.scale>localScale && ui.trip.region.scale==wide,"separate local lens");
        const auto picked=ui.trip.target();
        const int state=ui.trip.area;
        const auto rating=app.view->assessment(ui.trip);
        click(6);ui.advance(.8);app.paint();
        expect(ui.confirmed && ui.trip.target()==picked,"summary of the new settlement");
        key(VK_ESCAPE);expect(!ui.confirmed && ui.step()==4,"return to the map from confirmation");
        key('R');expect(ui.folio==Folio::Record,"inspect location");
        key('P');expect(ui.trip.reference && !ui.trip.comparing(),"store a location by hotkey");
        key('F');expect(ui.folio==Folio::Search,"open survey on same map");
        click(UI::firstCriterion);expect(ui.search.criteria[0]==1,"adjust water requirement");
        key(VK_LEFT);expect(ui.search.criteria[0]==0,"undo criterion");
        click(UI::prospectButton);ui.advance(.85);app.paint();
        expect(!ui.search.results.empty() && ui.trip.target()==picked,"scan keeps the pin");
        const auto first=ui.search.results.front().point;
        const auto marks=ui.annotations(l.extra(),l.margin());
        const auto symbol=std::find_if(marks.begin(),marks.end(),[](auto m){return m.id==UI::firstResult;});
        expect(symbol!=marks.end(),"first candidate is visible");
        press(mapPoint(symbol->label));ui.advance(.8);
        expect(ui.trip.target()==first && ui.trip.comparing() && !ui.trip.country(),"click a survey marker");
        key('R');expect(ui.folio==Folio::Record,"two-site comparison");
        click(UI::planValue);click(UI::firstPlan+3);app.paint();
        expect(ui.trip.supply==Supply::Mining && !ui.dropdown(),"select supplies by mouse");
        key('B');key(VK_HOME);ui.advance(.8);expect(!ui.dropdown(),"centre while supplies open");
        key('X');ui.advance(.8);expect(ui.trip.target()==picked && ui.trip.area==state &&
            ui.trip.reference->site.point==first,"swap restores location only");
        key('B');click(UI::firstPlan);click(UI::forgetSite);
        expect(!ui.trip.reference && app.view->assessment(ui.trip)==rating,"restored site and loadout retain score");
        key(VK_ESCAPE);expect(ui.folio==Folio::Map && ui.step()==4,"close inspection first");
        key(VK_ESCAPE);ui.advance(.95);app.paint();
        expect(ui.step()==3 && ui.trip.target()==pose && !ui.trip.country() && ui.trip.layer==MapLayer::Trade,"same exact point on return");
        click(6);ui.advance(.4);key(VK_ESCAPE);ui.advance(.5);
        expect(ui.screen==Screen::Rivers && ui.trip.dive==0.,"reverse an unfinished descent");
        click(0);ui.advance(1.1);
        expect(ui.screen==Screen::Ages && ui.trip.rules==rules,"return to selected scenario");
        click(2);ui.advance(1.);
        expect(ui.screen==Screen::Heavens && ui.trip.rules==rules,"return to same world");
        click(9);ui.advance(3.);
        expect(ui.screen==Screen::Menu && ui.scrollTime>before.scrollTime,"return to menu");
        key(VK_RETURN);expect(ui.screen==Screen::Transit,"keyboard start");
        ui.advance(.4);key(VK_SPACE);expect(ui.screen==Screen::Heavens,"skip push");
        key(VK_UP);key(VK_UP);key(VK_RETURN);ui.advance(1.);
        expect(ui.screen==Screen::Ages && ui.step()==2,"keyboard scenario page");
        key(VK_UP);key(VK_SPACE);
        expect(ui.selected==1 && ui.screen==Screen::Ages,"select without auto-advancing");
        key(VK_RETURN);ui.advance(2.);
        expect(ui.screen==Screen::Rivers && ui.step()==3,"keyboard continent preview");
        key(VK_ESCAPE);ui.advance(1.1);
        expect(ui.screen==Screen::Ages && ui.step()==2,"keyboard return to scenario");
        key(VK_ESCAPE);ui.advance(.7);
        expect(ui.screen==Screen::Heavens && ui.step()==1 && ui.trip.rules==rules,"keyboard restore world");
        key(VK_ESCAPE);ui.advance(3.);
        click(1);expect(ui.screen==Screen::Settings,"open settings");
        key(VK_ESCAPE);
        click(2);expect(ui.screen==Screen::Intro,"replay");
        player.update(ui,false);
        SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,0);
        SendMessageW(h,WM_LBUTTONUP,0,0);
        expect(ui.screen==Screen::Menu && ui.selected==0,"mouse skip");
    }
    click(3);expect(ui.screen==Screen::Confirm && ui.selected==1,"confirm exit");
    key(VK_RETURN);expect(ui.screen==Screen::Menu && IsWindow(h),"cancel");
    click(3);click(0);expect(!IsWindow(h),"close");
}

// Optional hidden, muted benchmark. The real voices run from sample zero
// for the full test, including the end of the charge at t = 56.5 s.
// Intervals here describe application submissions, not display scanout.
void pace(int width,int height,double start,double seconds,bool entry=false){
    using Clock=std::chrono::steady_clock;
    using Ms=std::chrono::duration<double,std::milli>;
    Window app{.config=Config(L"")};
    auto& ui=app.state;
    ui.prefs.volume=ui.prefs.music=0;
    app.create(GetModuleHandleW(nullptr));
    SetWindowLongPtrW(app.handle,GWL_STYLE,WS_POPUP);
    SetWindowPos(app.handle,nullptr,0,0,width,height,SWP_NOACTIVATE|SWP_NOZORDER|SWP_FRAMECHANGED);
    const auto l=app.layout();
    std::printf("%s | %.0fx%.0f | %.2f - %.2f s\n",app.view->adapter().c_str(),l.w,l.h,start,start+seconds);
    CyclePlayer player;
    ui.advance(duration);
    // Only offset the scroll on the shortened test. Keep XAudio's clock
    // and UI::cycleTime together so the pacing correction runs normally.
    const double offset=entry?start:0.;
    if(entry){ui.scrollTime=offset;start=.5;}
    std::vector<double> intervals,work,swaps,steps;
    for(auto p:{&intervals,&work,&swaps,&steps})p->reserve(size_t(seconds*360));
    std::vector<double> times;
    std::vector<Framing> cameras;
    times.reserve(size_t(seconds*360));cameras.reserve(size_t(seconds*360));
    app.paint();
    player.update(ui,false);
    FrameCadence cadence;
    auto last=Clock::now();
    auto report=[](const char* metric,std::vector<double>& v){
        std::sort(v.begin(),v.end());
        double sum=0;size_t over=0;
        for(auto t:v){sum+=t;over+=t>16.75;}
        const auto n=v.size();
        if(!n)return;
        std::printf("%-10s mean=%.3f p50=%.3f p95=%.3f p99=%.3f max=%.3f ms\n",
            metric,sum/n,v[n/2],v[n*95/100],v[n*99/100],v.back());
        if(v.front()<0)std::printf("negative step %.3f\n",v.front());
        if(metric==std::string("interval"))std::printf("CPU loop: %.1f/s | >16.75 ms: %zu/%zu\n",1000*n/sum,over,n);
    };
    int event=0;
    while(ui.time-duration<start+seconds){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        auto now=Clock::now();
        const double elapsed=Ms(now-last).count();
        const auto old=ui.scrollTime;
        const double step=cadence.next(elapsed*.001);
        ui.advance(step);player.update(ui,false,step);
        if(entry){
            ui.scrollTime=offset+ui.cycleTime;
            const double at=ui.time-duration-start;
            if(at>=.5 && ui.screen==Screen::Menu)ui.activate();
            if(at>=6.5 && at<7.55){ui.trip.dragging=true;ui.trip.move(step*235.,step*65.);}
            if(at>=7.55 && ui.trip.dragging){ui.trip.dragging=false;ui.select(7);ui.activate();}
            if(at>=8.5 && ui.screen==Screen::Heavens){ui.select(8);ui.activate();}
            if(at>=10.5 && event==0 && ui.screen==Screen::Ages){
                app.action(ui.activate());++event;
            }
            if(ui.trip.pending)ui.trip.pending=!app.view->land(ui,false);
            if(at>=13.1 && event==1 && ui.canOrbit()){ui.setLayer(0);++event;}
            if(at>=14.2 && event==2){ui.setLayer(1);++event;}
            if(at>=15.2 && event==3){ui.setLayer(2);ui.cycleArea(1,l.extra(),l.margin());++event;}
            if(at>=16.3 && event==4){ui.activate();++event;}
            if(at>=18.2 && event==5 && ui.canOrbit()){ui.cycleArea(1,l.extra(),l.margin());++event;}
            if(at>=19.2 && event==6){ui.setLayer(0);ui.trip.zoomAt(10.,{1411.,592.});++event;}
            if(at>=20.1 && at<21.8 && event==7)ui.trip.move(step*446.,step*146.);
            if(at>=21.8 && event==7){ui.trip.zoomAt(-7.,{1077.,410.});++event;}
            if(at>=22.7 && event==8){ui.back();++event;}
        }
        const auto size=app.layout();
        app.view->resize(unsigned(size.w),unsigned(size.h));
        app.view->draw(ui);
        auto drawn=Clock::now();
        app.view->present();
        auto presented=Clock::now();
        if(ui.time-duration>=start){
            intervals.push_back(elapsed);steps.push_back((ui.scrollTime-old)*1e3);
            work.push_back(Ms(drawn-now).count());swaps.push_back(Ms(presented-drawn).count());
            times.push_back(ui.scrollTime);
            cameras.push_back(!ui.inSky()?Brocade::camera(ui.scrollTime):
                ui.trip.emerge()<=0?ui.trip.cloth(ui.scrollTime):ui.trip.globe());
        }
        last=now;
    }
    // Keep terminal I/O and any pipe backpressure out of the timed loop.
    std::printf("time,dt,draw,present,advance,center_x,center_y,zoom\n");
    for(size_t i=0;i<times.size();i++){
        const auto& camera=cameras[i];
        std::printf("%.5f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.6f\n",times[i],intervals[i],
            work[i],swaps[i],steps[i],camera.x,camera.y,camera.scale);
    }
    report("interval",intervals);report("draw",work);report("present",swaps);report("animation",steps);
    DestroyWindow(app.handle);
}
}
int main(int argc,char** argv){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int code=0;
    try{
        if(argc>=2 && (std::string(argv[1])=="--pace" || std::string(argv[1])=="--entry-pace"))
            pace(argc>2?std::stoi(argv[2]):1600,argc>3?std::stoi(argv[3]):900,
                 argc>4?std::clamp(std::stod(argv[4]),0.,72.):46.,
                 argc>5?std::clamp(std::stod(argv[5]),1.,72.):15.,std::string(argv[1])=="--entry-pace");
        else check_window();
    }
    catch(const std::exception& err){std::fprintf(stderr,"%s\n",err.what());code=1;}
    CoUninitialize();
    return code;
}
