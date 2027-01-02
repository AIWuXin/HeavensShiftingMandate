#pragma once
#include "presentation.hpp"
#include "audio.hpp"
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <chrono>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

namespace mandate {
constexpr wchar_t name[]=L"HeavensShiftingMandate";
constexpr wchar_t caption[]=L"天命靡常  ·  Heaven’s Shifting Mandate";
struct Config {
    std::filesystem::path file;
    explicit Config(const std::filesystem::path& path):file(path){}
    Config(){
        PWSTR root=nullptr;
        if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&root))){
            file=std::filesystem::path(root)/name/L"menu.ini";CoTaskMemFree(root);
        }
    }
    Preferences read()const{
        if(file.empty())return {};
        auto get=[this](const wchar_t* k,int d){return int(GetPrivateProfileIntW(L"Menu",k,d,file.c_str()));};
        return {get(L"Fullscreen",0)==1,std::clamp(get(L"Volume",6),0,10),
                get(L"Motion",1)==1,get(L"Intro",1)==1,std::clamp(get(L"Music",6),0,10),
                std::clamp(get(L"SceneryKey",9),1,10)};
    }
    void save(const Preferences& p)const{
        if(file.empty())return;
        std::error_code err;
        std::filesystem::create_directories(file.parent_path(),err);
        if(err)return;
        auto set=[this](const wchar_t* k,int v){
            WritePrivateProfileStringW(L"Menu",k,std::to_wstring(v).c_str(),file.c_str());
        };
        set(L"Fullscreen",p.fullscreen);set(L"Volume",p.volume);
        set(L"Motion",p.motion);set(L"Intro",p.intro);
        set(L"Music",p.music);set(L"SceneryKey",p.sceneryKey);
    }
};
struct Window {
    HWND handle{};
    Config config;
    UI state{config.read()};
    Audio sound;
    std::unique_ptr<Presentation> view;
    WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
    bool borderless=false;
    int pressed=-1;
    POINT pointer{-1,-1};
    Pos dragFrom{};
    bool shifted=false,scrubbing=false,movingPin=false;
    Layout layout()const{
        RECT r{};GetClientRect(handle,&r);return Layout(std::max(1L,r.right),std::max(1L,r.bottom));
    }
    void mode(){
        if(borderless==state.prefs.fullscreen)return;
        borderless=state.prefs.fullscreen;
        if(borderless){
            GetWindowPlacement(handle,&saved);
            MONITORINFO info{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(handle,MONITOR_DEFAULTTONEAREST),&info);
            auto r=info.rcMonitor;
            SetWindowLongPtrW(handle,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(handle,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,
                         SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
        }else{
            SetWindowLongPtrW(handle,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            SetWindowPlacement(handle,&saved);
            SetWindowPos(handle,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER);
        }
    }
    void action(Action a){
        if(a==Action::None)return;
        pressed=-1;
        if(a==Action::Unroll)return;
        if(a==Action::Land)state.trip.pending=!view->land(state,false);
        if(a==Action::Close){DestroyWindow(handle);return;}
        if(a==Action::Skip){sound.stop();return;}
        if(a==Action::Replay){sound.play(Cue::Film,state.prefs.volume);return;}
        if(a==Action::Resize)mode();
        if(a==Action::Resize||a==Action::Save)config.save(state.prefs);
        if(state.screen!=Screen::Intro)sound.play(a==Action::Tick?Cue::Tick:Cue::Accept,state.prefs.volume);
    }
    void key(WPARAM k,bool repeated){
        if(repeated && k!=VK_UP && k!=VK_DOWN && k!=VK_BACK && k!=VK_LEFT && k!=VK_RIGHT)return;
        state.keyboard=true;
        if(k==VK_F11){action(state.fullscreen());return;}
        if(state.screen==Screen::Intro){
            if(k==VK_RETURN||k==VK_SPACE||k==VK_ESCAPE)action(state.back());
            return;
        }
        if(state.screen==Screen::Heavens && state.selected==0){
            auto& j=state.trip;
            if(k>='0' && k<='9'){j.digit(int(k-'0'));return;}
            if(k>=VK_NUMPAD0 && k<=VK_NUMPAD9){j.digit(int(k-VK_NUMPAD0));return;}
            if(k==VK_BACK){
                if(!j.editing){j.beginEdit();j.draft=j.rules.seed;j.digits=8;}
                if(j.digits){j.draft/=10;--j.digits;}
                return;
            }
        }
        if(state.screen==Screen::Provinces && state.trip.dive<1. && (k==VK_RETURN || k==VK_SPACE)){
            action(state.skipDive());return;
        }
        if(state.onMap() && state.canOrbit()){
            if(state.confirmed){
                if(k==VK_ESCAPE || k==VK_RETURN || k==VK_SPACE)action(state.back());
                return;
            }
            if(k==WPARAM(VK_F1+state.prefs.sceneryKey-1)){action(state.lookAround());return;}
            if(state.scenery){
                if(k==VK_ESCAPE)action(state.lookAround());
                if(k==VK_ADD||k==VK_OEM_PLUS)state.trip.zoom(1);
                if(k==VK_SUBTRACT||k==VK_OEM_MINUS)state.trip.zoom(-1);
                if(k=='I'||k=='J'||k=='K'||k=='L')state.trip.move(k=='J'?-67:k=='L'?67:0,k=='I'?-67:k=='K'?67:0);
                return;
            }
            if(!state.trip.watching()){
                if(k==(state.trip.closeView?'R':'C')){action(state.openBook(Folio::Record));return;}
                if(k=='F'){action(state.openBook(Folio::Search));return;}
                if(k=='B'){action(state.togglePlan());return;}
                if(state.trip.closeView && (k=='P' || k=='X')){
                    if(k=='X' && !state.trip.reference)return;
                    if(state.folio!=Folio::Record)state.openBook(Folio::Record);
                    state.closeMenus();
                    state.selected=k=='P'?UI::storeSite:UI::swapSite;
                    action(state.bookAction(state.selected));return;
                }
            }
            if(k>='1' && k<='3'){action(state.setLayer(int(k-'1')));return;}
            if(k=='H'){action(state.showHistory());return;}
            if(k=='G' && !state.trip.watching()){
                state.closeMenus();state.select(UI::namesButton);action(state.activate());return;
            }
            if(k==VK_PRIOR || k==VK_NEXT){action(state.flip(k==VK_PRIOR?-1:1));return;}
            if(k==VK_SPACE && state.trip.watching()){state.trip.paused=!state.trip.paused;return;}
            if(k==VK_HOME){action(state.centerPlace());return;}
        }
        if(state.canOrbit()){
            if(k==VK_ADD||k==VK_OEM_PLUS){state.trip.zoom(1);return;}
            if(k==VK_SUBTRACT||k==VK_OEM_MINUS){state.trip.zoom(-1);return;}
            if(k=='I'||k=='J'||k=='K'||k=='L'){
                state.trip.move(k=='J'?-67:k=='L'?67:0,k=='I'?-67:k=='K'?67:0);return;
            }
        }
        const auto l=layout();
        switch(k){
        case VK_UP:case 'W':action(state.navigate(-1));break;
        case VK_DOWN:case 'S':case VK_TAB:action(state.navigate(1));break;
        case VK_LEFT:case 'A':action(state.adjust(-1,l.extra(),l.margin()));break;
        case VK_RIGHT:case 'D':action(state.adjust(1,l.extra(),l.margin()));break;
        case VK_RETURN:case VK_SPACE:action(state.activate(1,l.extra(),l.margin()));break;
        case VK_ESCAPE:action(state.back());break;
        }
    }
    LRESULT message(UINT m,WPARAM wp,LPARAM lp){
        switch(m){
        case WM_ERASEBKGND:return 1;
        case WM_GETMINMAXINFO:{
            auto* info=reinterpret_cast<MINMAXINFO*>(lp);
            info->ptMinTrackSize={740,450};return 0;
        }
        case WM_DPICHANGED:{
            auto r=reinterpret_cast<RECT*>(lp);
            if(!borderless)SetWindowPos(handle,nullptr,r->left,r->top,r->right-r->left,
                r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
        }
        case WM_KEYDOWN:key(wp,(lp&(1u<<30))!=0);return 0;
        case WM_SYSKEYDOWN:
            if(wp==VK_RETURN){if(!(lp&(1u<<30)))action(state.fullscreen());return 0;}
            break;
        case WM_MOUSEMOVE:{
            POINT next{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            if(pointer.x==next.x&&pointer.y==next.y)return 0;
            pointer=next;
            state.keyboard=false;
            const auto l=layout();
            const auto p=l.logical(pointer.x,pointer.y);
            if(scrubbing && GetCapture()==handle){state.seek(p);return 0;}
            if(state.trip.dragging && state.canOrbit() && GetCapture()==handle){
                if(state.onMap() && !shifted && std::hypot(p.x-dragFrom.x,p.y-dragFrom.y)<7.)return 0;
                if(state.onMap())pressed=-1;
                shifted=true;
                if(movingPin)view->pick(state,p);
                else state.trip.move(p.x-dragFrom.x,p.y-dragFrom.y);
                dragFrom=p;
            }else if(GetCapture()!=handle && !state.trip.editing){
                const int item=state.hit(p,l.extra(),l.margin());
                if(item==-1 && state.onMap())state.selected=6;
                else action(state.select(item));
            }
            return 0;
        }
        case WM_MOUSEWHEEL:{
            if(!state.canOrbit() || state.confirmed)break;
            POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(handle,&pt);
            const auto p=layout().logical(pt.x,pt.y);
            if(state.onMap() && !state.trip.watching() && ((p.x>=0. && p.x<543. && state.dock()) || state.dropdown())){
                action(state.flip(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1));return 0;
            }
            const auto steps=GET_WHEEL_DELTA_WPARAM(wp)/double(WHEEL_DELTA);
            if(state.onMap() && !state.coversMap(p,layout().extra()))state.trip.zoomAt(steps,p);
            else if(p.x>578 || state.onMap())state.trip.zoom(steps);
            return 0;
        }
        case WM_LBUTTONDOWN:{
            if(state.screen==Screen::Intro){action(state.back());return 0;}
            if(state.screen==Screen::Provinces && state.trip.closeView && state.trip.dive<1.){
                action(state.skipDive());return 0;
            }
            const auto l=layout();
            const auto p=l.logical(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            if(state.onMap() && state.scoreOpen && state.hit(p,l.extra(),l.margin())!=UI::scoreInfo){
                state.scoreOpen=false;pressed=-1;return 0;
            }
            if(state.timeline(p,l.extra())){
                pressed=-1;scrubbing=true;state.seek(p);SetCapture(handle);return 0;
            }
            pressed=state.hit(p,l.extra(),l.margin());
            shifted=false;
            if(state.canOrbit() && ((state.onMap() && !state.coversMap(p,l.extra()) && (pressed==-1 || pressed>=UI::firstPin)) ||
                    (!state.onMap() && pressed==-1 && p.x>578))){
                state.trip.commit();
                movingPin=state.atCursor(p);
                dragFrom=p;state.trip.dragging=true;SetCapture(handle);
            }else if(pressed!=-1)SetCapture(handle);
            return 0;
        }
        case WM_CAPTURECHANGED:pressed=-1;state.trip.dragging=false;scrubbing=movingPin=false;return 0;
        case WM_LBUTTONUP:{
            const auto l=layout();
            const auto p=l.logical(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            if(scrubbing && GetCapture()==handle){state.seek(p);ReleaseCapture();return 0;}
            if(movingPin && GetCapture()==handle){
                if(shifted || std::hypot(p.x-dragFrom.x,p.y-dragFrom.y)>=7.)view->pick(state,p);
                else if(state.trip.closeView && state.trip.occupied()){
                    const auto& a=state.trip.atlas();
                    for(int i=0;i<int(a.towns.size());i++)if(dot(a.towns[i].point,state.trip.target())>1.-1.e-12){
                        action(state.browseTown(a.affiliation[i],i));break;
                    }
                }
                ReleaseCapture();return 0;
            }
            const auto match=pressed>=0&&pressed==state.hit(p,l.extra(),l.margin());
            const bool ground=state.onMap() && state.trip.dragging && pressed==-1 && !shifted &&
                GetCapture()==handle && std::hypot(p.x-dragFrom.x,p.y-dragFrom.y)<7.;
            pressed=-1;
            if(GetCapture()==handle)ReleaseCapture();
            if(match)action(state.click(p,l.extra(),l.margin()));
            else if(ground)action(view->pick(state,p));
            return 0;
        }
        case WM_CLOSE:DestroyWindow(handle);return 0;
        case WM_DESTROY:PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(handle,m,wp,lp);
    }
    static LRESULT CALLBACK dispatch(HWND h,UINT m,WPARAM wp,LPARAM lp){
        auto* app=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(m==WM_NCCREATE){
            app=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            app->handle=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        return app?app->message(m,wp,lp):DefWindowProcW(h,m,wp,lp);
    }
    void create(HINSTANCE instance){
        WNDCLASSEXW c{sizeof(WNDCLASSEXW)};
        c.hInstance=instance;c.lpfnWndProc=&dispatch;c.lpszClassName=name;
        c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));c.hIconSm=c.hIcon;
        c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
        if(!RegisterClassExW(&c))throw std::runtime_error("Cannot register title window");
        RECT area{};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        auto w=std::min({1600L,(area.right-area.left)*86/100,(area.bottom-area.top)*8/10*16/9});
        RECT r{0,0,w,w*9/16};
        AdjustWindowRectExForDpi(&r,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForSystem());
        const int ww=r.right-r.left,hh=r.bottom-r.top;
        if(!CreateWindowExW(0,name,caption,WS_OVERLAPPEDWINDOW,
            (area.left+area.right-ww)/2,(area.top+area.bottom-hh)/2,ww,hh,
            nullptr,nullptr,instance,this))throw std::runtime_error("Cannot create title window");
        auto size=layout();
        meridian::d3d11::Config cfg{{unsigned(size.w),unsigned(size.h)},6,handle};
        try{view=std::make_unique<Presentation>(cfg);}
        catch(const std::exception&){
            cfg.device=meridian::d3d11::Device::software;
            view=std::make_unique<Presentation>(cfg);
        }
    }
    void paint(){
        if(state.trip.pending)state.trip.pending=!view->land(state,false);
        auto t=layout();view->resize(unsigned(t.w),unsigned(t.h));view->draw(state);view->present();
    }
    int run(){
        CyclePlayer score;
        ShowWindow(handle,SW_SHOW);mode();paint();
        if(state.screen==Screen::Intro)sound.play(Cue::Film,state.prefs.volume);
        using Clock=std::chrono::steady_clock;
        FrameCadence cadence;
        auto last=Clock::now();
        while(true){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)return 0;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(IsIconic(handle)){
                if(state.screen==Screen::Intro)action(state.back());
                score.update(state,true);
                WaitMessage();last=Clock::now();cadence={};continue;
            }
            const auto now=Clock::now();
            const double step=cadence.next(std::chrono::duration<double>(now-last).count());
            state.advance(step);
            score.update(state,false,step);
            // present(true) already waits for the display. A second timed
            // wait here skips refreshes, especially on high-refresh screens.
            last=now;paint();
        }
    }
};
}
