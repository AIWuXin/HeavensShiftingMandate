#include "presentation.hpp"
#include <array>

namespace mandate {
namespace {
constexpr std::array path{art::Path0,art::Path1,art::Path2,art::Path3};
constexpr std::array grade{art::Grade0,art::Grade1,art::Grade2,art::Grade3,art::Grade4};
constexpr std::array digits{art::Score0,art::Score1,art::Score2,art::Score3,art::Score4,
                            art::Score5,art::Score6,art::Score7,art::Score8,art::Score9};
constexpr std::array factors{art::Factor0,art::Factor1,art::Factor2,art::Factor3,art::Factor4,
    art::Factor5,art::Factor6,art::Factor7,art::Factor8,art::Factor9,art::Factor10,art::Factor11,
    art::Factor12,art::Factor13,art::Factor14,art::Factor15,art::Factor16,art::Factor17,art::Factor18,art::Factor19};
static_assert(factors.size()==size_t(Factor::Count));
}

std::optional<Difficulty> Presentation::assessment(const Journey& j)const{
    // The old surface remains visible while a new generation arrives. Do
    // not label that old survey with a new seed or other uncommitted terrain.
    if(!globe_.ready(j.rules))return {};
    auto rating=globe_.map().survey.assess(j.rules,scenarios[size_t(j.scenario)]);
    if(j.site && j.areaRules==j.rules && j.flight>0 && !j.ascending){
        rating.score=j.estimate(*j.site).score();
    }
    return rating;
}

void Presentation::headline(const UI& ui){
    const auto& trip=ui.trip;
    const int step=ui.step();
    const double a=smooth(3.01,3.96,trip.emerge());
    if(!step || a<.001)return;
    const double top=layout_.extra();
    image(path[step-1],938,62-top,953,a);
    if(trip.watching())return;
    image(art::Estimate,1570,47-top,159,a);
    const auto rating=assessment(trip);
    if(!rating){
        image(art::Evaluating,1718,47-top,134,a);
        return;
    }
    image(grade[rating->level()],1697,47-top,91,a);
    auto n=rating->score;
    for(int k=0;k<3 && n;k++,n/=10)image(digits[n%10],1791-17*k,46-top,23,a);
    image(art::OutOf,1844,48-top,94,a*.95);
    if(step>=3 && trip.site){
        breakdown(trip,rating->score,91-top,a);
        const auto bright=ui.selected==UI::scoreInfo || ui.scoreOpen;
        const double sign=ui.scoreOpen?-1.:1.;
        leaders_.clear();
        stroke(leaders_,{1470,46.-top-5*sign},{1480,46.-top+5*sign},3.5);
        stroke(leaders_,{1480,46.-top+5*sign},{1490,46.-top-5*sign},3.5);
        flush();renderer_.composite(threadInk_,leaders_,float(a*(bright?1.:.83)));
        if(bright)put(art::Rule,1699,116.-top,365,4,a*.91);
        return;
    }
    image(factors[size_t(rating->first)],1611,91-top,155,a*.93);
    image(art::Spark,1693,92-top,7,a*.85);
    image(factors[size_t(rating->second)],1775,91-top,155,a*.93);
}

void Presentation::settlementLights(const Journey& j){
    const double glow=smooth(.07,1.,j.page)*(1.-smooth(.12,.76,j.flight));
    if(glow<.001 || !globe_.ready(j.rules))return;
    const auto s=j.globe();
    const auto f=j.frame();
    const double scale=s.scale/400.;
    const auto& sites=globe_.map().realms(j.rules.resources).towns;
    for(size_t i=0;i<sites.size();i++){
        const auto& site=sites[i];
        const auto p=site.point;
        const double z=dot(p,f.center());
        if(z<=.07)continue;
        const double x=dot(p,f.right()),y=-dot(p,f.up());
        const double px=s.x+s.scale*x,py=s.y+s.scale*y;
        const double rank=smooth(.39,.54,site.strength);
        const double phase=noise(int(i)+422);
        const double night=smooth(-.59,.15,.73*x+.49*y);
        const double lamp=smooth(.37*phase,.6+.36*phase,glow)*smooth(.07,.38,z)*
            (.50+.50*night)*(.89+.11*std::sin(j.skyTime*2.1+phase*18.));
        const auto r=(2.9+rank*3.1)*scale;
        image(art::GoldGlow,px,py,r*13,lamp*.90);
        image(art::GoldGlow,px,py,r*5,lamp);
        image(art::Spark,px,py,r,lamp);
        // Only major settlements leave a visible cluster at orbital scale.
        if(rank>.43){
            const auto k=std::sin(i*4.9);
            image(art::Spark,px+r*1.19,py+r*.55*k,r*.58,lamp*.89);
            image(art::Spark,px-r*.91,py-r*k,r*.46,lamp*.74);
        }
    }
}

void Presentation::ages(const UI& ui,double a,bool warm){
    const auto& j=ui.trip;
    const bool active=ui.screen==Screen::Ages;
    const auto card=UI::row(Screen::Ages,0);
    const auto next=UI::row(Screen::Ages,1);
    image(art::Ages,315,111,358,a);
    image(art::StorySetup,315,190,281,a);
    image(art::Rule,315,227,520,a*.91);
    if(!warm){
        flush();
        brocade_.inset(renderer_,layout_,card,a);
    }
    image(art::StoryFrame,card.x,card.y,748.*2/3,a);
    if(active && ui.selected==0)put(art::GoldGlow,285,card.y,1070,391,.36*a);
    image(art::TaleTitle,235,313,311,a);
    image(art::TaleDate,263,376,347,a);
    image(art::TaleFirst,315,479,492,a);
    image(art::TaleLast,315,519,492,a);
    image(art::Rule,315,561,520,.54*a);
    constexpr std::array labels{art::StoryTide,art::StoryPeriod,art::StoryMana,
                                art::StorySettled,art::StoryRelics};
    constexpr std::array values{art::ValueTide,art::ValuePeriod,art::ValueMana,
                                art::ValueSettled,art::ValueRelics};
    for(unsigned i=0;i<labels.size();i++){
        const double y=592.+i*47.;
        image(labels[i],174,y,166,a);
        image(values[i],435,y,215,a);
    }
    image(art::Rule,315,816,520,.86*a);
    const bool hot=ui.selected==1 && active;
    if(hot)image(art::GoldGlow,next.x,next.y,471,a*.68);
    image(art::Inked,next.x,next.y,253,a*(hot?1.:.87));
    image(art::Down,next.x,next.y-1,194,a);
    if(hot)image(art::Marker,next.x,next.y+52,29,a);
    if(active && ui.selected==2)put(art::GoldGlow,146,1003,718,169,a*.58);
    image(art::Escape,79,1003,58,a*.85);
    image(art::ToSky,193,1003,145,a);
    const auto hint=a*(1-smooth(1.02,1.25,j.orbit.scale));
    if(!globe_.ready(j.rules))image(art::Weaving,1250,1002,211,hint);
    else {
        image(art::GoldGlow,1151,1002,78,hint);
        image(art::Spark,1151,1002,10,hint);
        image(art::SettlementLights,1257,1002,156,hint);
    }
    if(warm){
        // Prepare all rating glyphs at the final display size, including
        // subsequent estimates that change only a digit or a single factor.
        for(auto icon:digits)image(icon,0,0,23);
        for(auto icon:grade)image(icon,0,0,91);
        for(auto icon:factors)image(icon,0,0,155);
        image(art::Evaluating,0,0,134);
    }
}
}

