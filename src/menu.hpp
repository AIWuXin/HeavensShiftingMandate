#pragma once
#include <algorithm>
#include <cmath>
#include "journey.hpp"

namespace mandate {
constexpr double duration=9.4;
enum class Screen { Intro, Menu, Settings, Confirm, Transit, Heavens, Ages, Rivers, Provinces };
enum class Action { None, Tick, Accept, Replay, Skip, Save, Resize, Close, Unroll, Land };
struct Preferences {
    bool fullscreen=false;
    int volume=6;
    bool motion=true;
    bool intro=true;
    int music=6;
    int sceneryKey=9; // function key F1..F10
    bool operator==(const Preferences&) const = default;
};

// Presentation can return a little early or late even with v-sync. Carry
// that time into subsequent frames instead of moving the fabric in bursts.
// Fixed-step captures call UI::advance directly and need no filtering.
struct FrameCadence {
    double interval{},carry{};
    double next(double elapsed){
        if(elapsed<=0.)return 0.;
        if(elapsed>.10){
            *this={};
            return std::min(elapsed,.15);
        }
        if(!interval){
            if(elapsed>.002)interval=elapsed;
            return elapsed;
        }
        const double sample=std::clamp(elapsed,.50*interval,1.8*interval);
        interval+=.12*(sample-interval);
        carry+=elapsed-interval;
        const double pay=std::clamp(.16*carry,-.17*interval,.17*interval);
        carry-=pay;
        return interval+pay;
    }
};

// Coordinates, animation and hit-testing share the same letterbox transform.
struct Layout {
    double w,h,scale,dx,dy;
    Layout(double width,double height):w(width),h(height),
        scale(std::min(width/1920.,height/1080.)),
        dx((width-1920*scale)/2),dy((height-1080*scale)/2){}
    double extra()const{return dy/scale;}
    double margin()const{return dx/scale;}
    Pos logical(double x,double y) const {return {(x-dx)/scale,(y-dy)/scale};}
};
enum class Folio { Map,Directory,Record,Search,Towns };
struct Prospecting {
    static constexpr int choices[]{5,6,4,5,5};
    static constexpr int filters=int(std::size(choices));
    static constexpr double radius=10.;
    std::array<int,filters> criteria{};
    std::vector<FreeSite> results;
    Direction center{};
    int culture=-1,region=-1;
    int relax=-1;
    bool surveyed{};
    void clear(){results.clear();surveyed=false;relax=-1;}
    bool matches(const FreeSite&,int ignore=-1)const;
    void scan(const Journey&,unsigned lanes);
};
struct UI {
    Preferences prefs;
    Journey trip;
    bool inSky()const{return step()!=0;}
    int step()const{
        if(screen==Screen::Transit||screen==Screen::Heavens)return 1;
        if(screen==Screen::Ages)return 2;
        if(screen==Screen::Rivers)return trip.ascending?2:3;
        if(screen==Screen::Provinces)return trip.closeView?4:3;
        return 0;
    }
    bool onMap()const{return screen==Screen::Rivers || screen==Screen::Provinces;}
    bool canOrbit()const{
        return screen==Screen::Heavens || screen==Screen::Ages ||
            (screen==Screen::Rivers && trip.flight>=1. && !trip.ascending) ||
            (screen==Screen::Provinces && trip.dive>=1. && trip.closeView);
    }
    static constexpr int historyButton=7,homeButton=8,majorTab=11,allTab=12,
        prevPage=13,nextPage=14,namesButton=19,firstCulture=20,
        dismiss=28,firstOption=32,bookButton=36,searchButton=37,
        storeSite=38,swapSite=39,forgetSite=40,previousPlan=41,planValue=42,nextPlan=43,
        firstPlan=44,firstCriterion=51,firstResult=56,prospectButton=59,resetCriteria=60,
        scoreInfo=61,indexButton=62,evidenceButton=63,sceneryButton=64,nearButton=65,reliefButton=66,
        firstPin=80;
    static_assert(firstCriterion+Prospecting::filters<=firstResult);
    bool chooser=false,preparing=false,scoreOpen=false;
    Folio folio=Folio::Map,returnPage=Folio::Map;
    bool scenery=false,evidence=false,confirmed=false;
    int townPage{};
    bool dock()const{return folio!=Folio::Map && !scenery && !trip.watching() && !dropdown() && !scoreOpen;}
    int rows()const{return folio==Folio::Towns?int(trip.members.size()):trip.entries();}
    int pageNumber()const{return folio==Folio::Towns?townPage:trip.pageIndex();}
    int pages()const{return (rows()+Journey::pageSize-1)/Journey::pageSize;}
    int highlightedCulture()const;
    bool supports(int town)const;
    Action lookAround();
    Action markSite(Direction);
    Action browseTown(int state,int town=-1);
    Action skipDive();
    const Foothold* outskirt(int i)const;
    void resetPage(Folio page){closeMenus();folio=page;selected=6;}
    Prospecting search;
    bool dropdown()const{return chooser || preparing || confirmed;}
    void closeMenus(){chooser=false;preparing=false;scoreOpen=false;confirmed=false;}
    int planCount()const{return trip.closeView?int(Supply::Count):int(trip.crafts().size());}
    int planIndex()const;
    Action openBook(Folio);
    Action changePlan(int);
    Action togglePlan();
    Action adjustCriterion(int,int);
    Action bookAction(int);
    // Project annotations once per query. Hit testing, text layout and
    // rendering use the same offsets even when two sites nearly coincide.
    struct SurveyMark {int id;Pos anchor,label;};
    static constexpr int waterMark=-2;
    std::vector<SurveyMark> annotations(double extra=0.,double margin=0.)const;
    void frameResults();
    int optionCount()const;
    Action chooseOption(int id);
    Action toggleOptions();
    static constexpr double timelineLeft=410.,timelineWidth=1100.,timelineY=1028.;
    bool timeline(Pos p,double extra)const{
        return trip.watching() && p.x>=timelineLeft-9 && p.x<=timelineLeft+timelineWidth+9 &&
            std::abs(p.y-timelineY-extra)<=29.;
    }
    void seek(Pos p){trip.seek(trip.year()*(p.x-timelineLeft)/timelineWidth);}
    bool offersHistory()const{return screen==Screen::Rivers && canOrbit();}
    Action showHistory(){
        if(!offersHistory())return Action::None;
        closeMenus();evidence=false;scenery=false;
        trip.viewHistory();selected=trip.watching()?historyButton:6;
        return Action::Accept;
    }
    struct Pin {int id;Pos anchor,label;bool selected;};
    std::vector<Pin> pins(double extra=0.,double margin=0.)const;
    std::vector<Pin> townTags()const;
    std::vector<Pin> terrainPins(double extra,double margin)const;
    std::vector<int> mapItems()const;
    Pos mapAt(int id,double extra=0.)const;
    int mapHit(Pos,double,double)const;
    bool coversMap(Pos,double)const;
    Action chooseRegion(int);
    Action selectCulture(int);
    Action flip(int);
    Action mapActivate(double extra,double margin);
    Action changeArea(int id,bool center=false);
    Action cycleArea(int delta,double extra=0.,double margin=0.);
    bool canCycle()const{return !trip.watching() && (folio==Folio::Map || folio==Folio::Directory || folio==Folio::Towns) && rows()>0;}
    Action centerPlace();
    Action setLayer(int index);
    bool atCursor(Pos p)const;
    Screen screen=Screen::Intro;
    int selected=0;
    double time=0, scrollTime=0, cycleTime=0;
    bool keyboard=false;
    explicit UI(Preferences p={}):prefs(p){if(!p.intro)show(Screen::Menu);}
    static constexpr Pos row(Screen s,int i,double extra=0.){
        if(s==Screen::Heavens){
            if(i<7)return {315.,277.+81.*i};
            if(i==7)return {184.,890.};
            if(i==8)return {446.,890.};
            return {131.,1003.};
        }
        if(s==Screen::Ages){
            if(i==0)return {315.,342.};
            if(i==1)return {315.,890.};
            return {162.,1003.};
        }
        if(s==Screen::Rivers || s==Screen::Provinces){
            if(i==0)return {154.,1002.+extra};
            if(i<=3)return {960.+171.*(i-2),168.-extra};
            if(i==indexButton)return {274.,171.-extra};
            if(i==sceneryButton)return {1432.,61.-extra};
            if(i==evidenceButton)return {980.,977.+extra};
            if(i==nearButton)return {271.,250.};
            if(i==reliefButton)return {274.,575.};
            if(i==historyButton)return {1681.,168.-extra};
            if(i==homeButton)return {138.,915.+extra};
            if(i==bookButton)return {394.,915.+extra};
            if(i==scoreInfo)return {1698.,60.-extra};
            if(i==searchButton)return {1681.,168.-extra};
            if(i>=storeSite && i<=forgetSite)return {i==storeSite?131.:i==swapSite?307.:449.,814.};
            if(i>=firstCriterion && i<firstCriterion+Prospecting::filters)return {352.,287.+(i-firstCriterion)*52.};
            if(i==prospectButton)return {184.,557.};
            if(i==resetCriteria)return {422.,557.};
            if(i>=firstResult && i<firstResult+3)return {274.,634.+(i-firstResult)*78.};
            if(i==majorTab || i==allTab)return {i==majorTab?168.:403.,253.};
            if(i==prevPage || i==nextPage)return {i==prevPage?178.:370.,819.};
            if(i==namesButton)return {1336.,168.-extra};
            if(i>=previousPlan && i<=nextPlan)
                return {i==previousPlan?1456.:i==nextPlan?1762.:1608.,900.+extra};
            if(i>=firstCulture && i<firstPin)return {274.,326.+(i-firstCulture)*82.};
            return {1710.,992.+extra};
        }
        if(s==Screen::Settings)return {960.,i==5?786.:392.+72*i};
        if(s==Screen::Confirm)return {960.,586.+99*i};
        return {397.,499.+93*i};
    }
    void show(Screen s,int i=0){
        if(screen!=s){folio=Folio::Map;closeMenus();search.clear();evidence=scenery=false;townPage=0;trip.sidebar=false;}
        screen=s;selected=i;
    }
    void advance(double seconds){
        time+=seconds;
        if(screen==Screen::Intro){
            if(time<duration)return;
            seconds=time-duration;
            show(Screen::Menu);
        }
        cycleTime+=seconds;
        if(prefs.motion)scrollTime+=seconds;
        if(!inSky())return;
        const bool watching=trip.watching();
        trip.sidebar=dock();
        trip.advance(seconds,screen==Screen::Ages || onMap());
        if(watching && !trip.watching())selected=6;
        if(screen==Screen::Transit){
            if(trip.returning && trip.age==0.)show(Screen::Menu);
            else if(!trip.returning && trip.age>=trip.end())show(Screen::Heavens);
        }else if(screen==Screen::Provinces && !trip.closeView && trip.dive==0.){
            show(Screen::Rivers,6);
        }else if(screen==Screen::Rivers && trip.ascending && trip.flight==0.){
            trip.ascending=false;
            trip.zoomTo=trip.orbit.scale;
            trip.still=2.;
            show(Screen::Ages,1);
        }
    }
    void syncMusic(double played,double step){
        // XAudio2 reports sample counts in blocks. Ignore sub-block jitter
        // and trim the rate, never snapping backwards on an ordinary frame.
        const double error=played-cycleTime;
        if(step<=0 || std::abs(error)<.012)return;
        // A long modal resize can stop the message loop while audio continues.
        const double adjust=error>.5 ? error : step*std::clamp(error,-.035,.035);
        cycleTime=std::max(0.,cycleTime+adjust);
        if(prefs.motion)scrollTime=cycleTime;
    }
    int count() const {
        switch(screen){
        case Screen::Transit:
        case Screen::Intro:return 0;
        case Screen::Heavens:return 10;
        case Screen::Ages:return 3;
        case Screen::Rivers:
        case Screen::Provinces:return int(mapItems().size());
        case Screen::Menu:return 4;
        case Screen::Settings:return 6;
        case Screen::Confirm:return 2;
        }
        return 0;
    }
    int hit(Pos p,double extra=0.,double margin=0.) const{
        if(onMap())return mapHit(p,extra,margin);
        for(int i=0;i<count();i++){
            auto a=row(screen,i,extra);
            if(screen==Screen::Ages){
                const bool card=i==0;
                if(std::abs(p.x-a.x)<(card?242.:120.) && std::abs(p.y-a.y)<(card?85.:39.))return i;
                continue;
            }
            if(screen==Screen::Heavens){
                const bool field=screen==Screen::Heavens && i<7;
                if(std::abs(p.x-a.x)<(field?245.:120.) && std::abs(p.y-a.y)<(field?38.:39.))return i;
                continue;
            }
            bool field=screen==Screen::Settings&&i<5;
            if(std::abs(p.x-a.x)<(field?316:215) && std::abs(p.y-a.y)<(field?36:41))return i;
        }
        return -1;
    }
    Action select(int i){
        if(i<0 || (!onMap() && i>=count()) || i==selected)return Action::None;
        if(trip.editing)trip.commit();
        selected=i;return Action::Tick;
    }
    Action navigate(int delta){
        if(onMap()){
            if(!canOrbit() || trip.watching())return Action::None;
            const auto items=mapItems();
            const int n=int(items.size());
            if(!n)return Action::None;
            const int current=int(std::find(items.begin(),items.end(),selected)-items.begin());
            return select(items[(current+delta+n)%n]);
        }
        if(!count())return Action::None;
        int next=(selected+delta+count())%count();
        return select(next);
    }
    Action fullscreen(){
        prefs.fullscreen=!prefs.fullscreen;return Action::Resize;
    }
    Action adjust(int direction,double extra=0.,double margin=0.){
        if(onMap() && (scenery || confirmed))return Action::None;
        if(onMap() && dropdown())return navigate(direction);
        if(onMap() && trip.watching()){trip.seek(trip.replay+direction*historyKeyStep);return Action::Tick;}
        if(onMap()){
            if(selected>=previousPlan && selected<=nextPlan)return changePlan(direction);
            if(folio==Folio::Search && selected>=firstCriterion && selected<firstCriterion+Prospecting::filters)
                return adjustCriterion(selected-firstCriterion,direction);
            if(selected==prevPage || selected==nextPage)return flip(direction);
        }
        if(onMap())return cycleArea(direction,extra,margin);
        if(screen==Screen::Heavens){
            if(selected==7 || selected==8)return select(15-selected);
            if(selected>6)return Action::None;
            trip.commit();
            const auto before=trip.rules;
            trip.rules.adjust(selected,direction);
            return before==trip.rules?Action::None:Action::Tick;
        }
        if(screen!=Screen::Settings)return Action::None;
        switch(selected){
        case 0:return fullscreen();
        case 1:prefs.volume=std::clamp(prefs.volume+direction,0,10);break;
        case 2:prefs.music=std::clamp(prefs.music+direction,0,10);break;
        case 3:
            prefs.motion=!prefs.motion;
            if(prefs.motion)scrollTime=cycleTime;
            break;
        case 4:prefs.intro=!prefs.intro;break;
        default:return Action::None;
        }
        return Action::Save;
    }
    Action back(){
        if(onMap() && canOrbit() && !trip.watching()){
            if(scenery)return lookAround();
            if(confirmed){confirmed=false;selected=6;return Action::Tick;}
            if(scoreOpen){scoreOpen=false;return Action::Tick;}
            if(preparing)return togglePlan();
            if(chooser)return toggleOptions();
            if(folio==Folio::Towns){
                if(trip.town>=0){trip.fitGroup();selected=6;return Action::Tick;}
                trip.clearObservation();resetPage(returnPage);return Action::Tick;
            }
            if(folio!=Folio::Map){resetPage(Folio::Map);return Action::Tick;}
            if(evidence){evidence=false;return Action::Tick;}
        }
        switch(screen){
        case Screen::Transit:
        case Screen::Heavens:
            if(trip.editing){trip.editing=false;return Action::Tick;}
            if(trip.returning)return Action::None;
            trip.leave(scrollTime,prefs.motion);
            show(Screen::Transit);
            if(trip.age==0)show(Screen::Menu);
            break;
        case Screen::Ages:
            trip.dragging=false;
            show(Screen::Heavens,8);
            break;
        case Screen::Provinces:
            if(chooser)return toggleOptions();
            if(!trip.closeView)return Action::None;
            trip.retreat();
            if(trip.dive==0.)show(Screen::Rivers,6);
            break;
        case Screen::Rivers:
            if(trip.watching())return showHistory();
            if(trip.ascending)return Action::None;
            trip.glide=1.;
            trip.pending=false;
            trip.ascending=true;
            trip.dragging=false;
            break;
        case Screen::Intro:show(Screen::Menu);return Action::Skip;
        case Screen::Menu:show(Screen::Confirm,1);break;
        case Screen::Settings:show(Screen::Menu,1);break;
        case Screen::Confirm:show(Screen::Menu,3);break;
        }
        return Action::Accept;
    }
    Action activate(int direction=1,double extra=0.,double margin=0.){
        if(screen==Screen::Intro)return back();
        if(screen==Screen::Transit){
            if(trip.returning || trip.age<.24)return Action::None;
            trip.age=trip.end();show(Screen::Heavens);return Action::Accept;
        }
        if(screen==Screen::Heavens){
            if(selected==9)return back();
            if(trip.page>.48)return Action::None;
            if(selected==0){
                if(trip.editing)trip.commit();else trip.beginEdit();
                return Action::Tick;
            }
            if(selected<7)return adjust(direction);
            trip.commit();
            if(selected==7){trip.rules.roll();return Action::Accept;}
            trip.dragging=false;
            show(Screen::Ages,1);
            return Action::Accept;
        }
        if(screen==Screen::Ages){
            if(selected==2)return back();
            // Wait for the new controls to become visible. A double click on
            // the previous page must not skip the scenario confirmation.
            if(trip.page<.72)return Action::None;
            if(selected==0){
                trip.scenario=scenarios[0].id;
                selected=1;
                return Action::Accept;
            }
            trip.dragging=false;
            trip.aim(trip.frame().center());trip.flight=1e-8;trip.ascending=false;
            show(Screen::Rivers,6);return Action::Land;
        }
        if(screen==Screen::Provinces && trip.dive<1. && trip.closeView)return skipDive();
        if(onMap())return mapActivate(extra,margin);
        if(screen==Screen::Confirm)return selected==0?Action::Close:back();
        if(screen==Screen::Settings)return selected==5?back():adjust(direction);
        switch(selected){
        case 0:trip.begin(scrollTime);show(Screen::Transit);return Action::Unroll;
        case 1:show(Screen::Settings);return Action::Accept;
        case 2:time=scrollTime=cycleTime=0;show(Screen::Intro);return Action::Replay;
        case 3:return back();
        }
        return Action::None;
    }
    Action click(Pos p,double extra=0.,double margin=0.){
        if(screen==Screen::Intro)return back();
        int i=hit(p,extra,margin);
        if(i<0)return Action::None;
        select(i);
        if(onMap() && i>=firstCriterion && i<firstCriterion+Prospecting::filters)
            return adjustCriterion(i-firstCriterion,p.x<mapAt(i,extra).x-93.?-1:1);
        if(screen==Screen::Heavens && i<7){
            if(i==0 && p.x>=341 && p.x<=513)return activate();
            return adjust(p.x<412?-1:1);
        }
        return activate(p.x<1110?-1:1,extra,margin);
    }
};
}

