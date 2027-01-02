#include "presentation.hpp"
#include <array>
#include <cmath>

namespace mandate {
using namespace meridian::planet;
using namespace meridian::d3d11;
namespace {
SpriteLayer brush(Renderer& gpu,std::uint32_t color,std::uint32_t outline){
    using namespace meridian::pixels;
    const Palette ramp{rgba(outline,22),rgba(outline,154),rgba(color,216),rgba(color)};
    std::array<uint8_t,64> band{};
    for(int y=0;y<8;y++)for(int x=0;x<8;x++)band[8*y+x]=uint8_t(std::min(y,7-y));
    gpu.palettes({&ramp,1});
    gpu.atlas(8,8,band);
    const Instance one{0,0,8,8,{0,0,8,8},0,1};
    return gpu.bake({8,8},{&one,1});
}
constexpr std::array fires{art::Hearth0,art::Hearth1,art::Hearth2,art::Hearth3};
constexpr std::array forts{art::Citadel0,art::Citadel1,art::Citadel2,art::Citadel3};
constexpr std::array pennants{art::MarketFlag0,art::MarketFlag1,art::MarketFlag2,art::MarketFlag3};
constexpr std::array villages{art::Village0,art::Village1,art::Village2};
}
void Presentation::preparePaths(){
    landInk_=brush(renderer_,0xffda8c,0x422617);
    seaInk_=brush(renderer_,0xacebff,0x0b3145);
    riverInk_=brush(renderer_,0x5eb9c6,0x0e4155);
    threadInk_=brush(renderer_,0xffdf9e,0x3b2517);
    coastInk_=brush(renderer_,0xffe5af,0x187785);
    beaches_.reserve(48000);
    for(auto* line:{&roads_,&sails_,&rivers_,&leaders_})line->reserve(6200);
}
// A narrow, shaded strip follows each leg of a path. Keep a hair of overlap
// at the joints to avoid bright pinholes along a turning mountain pass.
void Presentation::stroke(std::vector<LayerVertex>& out,Pos a,Pos b,double width,double opacity){
    const double s=layout_.scale,dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
    if(len<.04)return;
    const double x=dx/len,y=dy/len,r=.5*std::max(1.8,width*s);
    auto vertex=[&](Pos p,double side,double shift){
        return LayerVertex{float(layout_.dx+p.x*s-side*r*y+x*shift),
            float(layout_.dy+p.y*s+side*r*x+y*shift),.5f,side<0?0.f:1.f,float(opacity)};
    };
    const auto A=vertex(a,-1,-.54),B=vertex(a,1,-.54),C=vertex(b,-1,.54),D=vertex(b,1,.54);
    out.insert(out.end(),{A,B,C,C,B,D});
}
void Presentation::mapScene(const UI& ui,double amount){
    const auto& j=ui.trip;
    const auto f=j.frame();
    const auto s=j.globe();
    const double h=layout_.h/layout_.scale,w=layout_.w/layout_.scale;
    const auto& m=globe_.map();
    const auto& atlas=j.world?j.atlas():m.realms(j.rules.resources);
    const auto& areas=atlas.countries;
    const bool country=j.layer==MapLayer::Realms;
    const bool trade=j.layer==MapLayer::Trade;
    const bool land=j.layer==MapLayer::Relief;
    const auto time=j.skyTime;
    const bool past=j.watching();
    const int culture=past?-1:j.closeView?j.culture():ui.highlightedCulture();
    const double reveal=past?0.:smooth(.30,.88,j.dive);
    const bool tracing=!past && !j.closeView && ui.evidence && j.profile();
    const bool watchingState=j.closeView && j.country() && ui.folio==Folio::Towns;
    const auto sameCulture=[&](int town){
        return town>=0 && culture>=0 && atlas.affiliation[town]>=0 && areas[atlas.affiliation[town]].civilization==culture;
    };
    const int year=past?std::min(atlas.years,int(j.replay)):atlas.years;
    const auto appear=[&](const Settlement& town){
        return !past || town.firstYear==0?1.:smooth(town.firstYear,town.firstYear+4.,j.replay);
    };
    const double growth=std::clamp(std::sqrt(s.scale/1540.),.73,1.41);
    const auto visible=[&](Pos p,double pad=85.){return std::abs(p.x-960)<w*.5+pad && std::abs(p.y-540)<h*.5+pad;};
    auto project=[&](Direction p){return Pos{s.x+s.scale*dot(p,f.right()),s.y-s.scale*dot(p,f.up())};};
    auto facing=[&](Direction p){return smooth(.21,.56,dot(f.center(),p));};
    put(art::MapWash,960,540,w+2,h+2,amount*mix(land?.10:.28,land?.16:.41,reveal));
    put(art::MapFog,960,540,w+2,h+2,amount*.86);
    if(country && (!j.closeView || past)){
        for(size_t i=0;i<atlas.towns.size();i++){
            const int group=atlas.affiliation[i];
            if(group<0)continue;
            const auto& town=atlas.towns[i];
            const double pop=town.populationAt(j.replay);
            if(pop<=0)continue;
            const auto v=town.point;
            const auto p=project(v);
            if(!visible(p,360))continue;
            const bool hub=int(i)==areas[group].town;
            const auto r=(past?97.+355.*std::sqrt(std::min(1.,pop/55000.)):hub?497.:323.)*growth;
            const auto emphasis=!past && (j.country()?j.area==group:sameCulture(int(i)));
            const double a=amount*facing(v)*appear(town)*(past?.88:emphasis?.77:.39);
            const auto hue=!past && j.closeView?group%4:town.hues[year];
            if(hue<0){
                image(art::GoldGlow,p.x,p.y,r*.6,a*.66);
                continue;
            }
            // Blend changes over the first few years of a new affiliation.
            // A paused frame at a given date never reads a later census.
            const int prior=std::max(0,year-4);
            const auto old=town.hues[prior];
            double blend=1.;
            if(past && old!=hue && year<atlas.years){
                int since=year;
                while(since>prior && town.hues[since-1]==hue)--since;
                blend=.28+.72*smooth(since,since+4.,j.replay);
                if(old>=0)put(fires[old],p.x,p.y,r,r*.75,a*(1.-blend));
            }
            put(fires[hue],p.x,p.y,r,r*.75,a*blend);
        }
    }
    if(!ui.scenery && ((land && j.closeView) || (tracing && j.profile()->type==Livelihood::Mining) || (j.closeView && (ui.folio==Folio::Search || ui.folio==Folio::Record)))){
        for(auto& site:m.ores){
            if(!WorldMap::rich(site,j.rules.resources))continue;
            const auto p=project(site.point);
            if(!visible(p))continue;
            const bool survey=j.closeView && j.site && ui.folio==Folio::Record;
            const bool inRange=survey && dot(j.target(),site.point)>std::cos(Resources::oreRadius*rad);
            const double a=facing(site.point)*amount*(survey && !inRange?.42:1.);
            image(art::GoldGlow,p.x,p.y-3,65,a);
            if(inRange)image(art::OpalMark,p.x,p.y,62,a*.93);
            if(j.closeView)image(art::Vein[int(site.mineral)],p.x,p.y,38,a);
            else image(art::MineToken,p.x,p.y,24,a);
        }
    }
    flush();
    roads_.clear();sails_.clear();rivers_.clear();beaches_.clear();
    const auto close=smooth(1150.,3500.,s.scale);
    const auto coastWidth=(3.15+1.75*close)*growth;
    for(const auto& edge:m.coast){
        if(dot(edge[0],f.center())<.38)continue;
        const auto p=project(edge[0]);
        if(visible(p,20))stroke(beaches_,p,project(edge[1]),coastWidth);
    }
    if(!beaches_.empty())renderer_.composite(coastInk_,beaches_,float(amount*(.31+.31*close)));

    const auto branches=smooth(1850.,4000.,s.scale);
    if(branches>.001)for(const auto& river:m.tributaries){
        if(dot(river.a,f.center())<.34)continue;
        const auto p=project(river.a);
        if(!visible(p))continue;
        const double size=smooth(8.,50.,river.discharge);
        const auto wet=branches*smooth(6.,21.,river.discharge);
        if(wet>.004)stroke(rivers_,p,project(river.b),(1.45+1.96*size)*growth,wet*(.65+.35*size));
    }
    for(const auto& river:m.streams){
        if(dot(river.a,f.center())<.34)continue;
        const auto p=project(river.a);
        if(!visible(p))continue;
        const double width=std::clamp(2.85+river.discharge*.009,3.6,8.6);
        stroke(rivers_,p,project(river.b),width*growth);
    }
    if(!rivers_.empty())renderer_.composite(riverInk_,rivers_,float(amount*(land?.94:.54)));
    if(country && !past && j.closeView && j.filter>=0 && !ui.scenery){
        leaders_.clear();
        for(const auto& edge:atlas.provinces[j.filter].boundary){
            if(dot(f.center(),edge[0])<.38)continue;
            const auto p=project(edge[0]);
            if(visible(p,156.))stroke(leaders_,p,project(edge[1]),3.9);
        }
        if(!leaders_.empty())renderer_.composite(threadInk_,leaders_,float(.74*amount));
    }
    if(!land)for(const auto& way:atlas.ways){
        if(past && j.replay<way.opened)continue;
        const bool water=way.mode!=Passage::Road;
        const bool bond=way.binds(year);
        if(country && !past && !bond)continue;
        const bool related=sameCulture(way.a) || sameCulture(way.b);
        const bool preferred=tracing && related &&
            ((way.mode==Passage::River && j.profile()->type==Livelihood::Canals) ||
             (way.mode==Passage::Sea && j.profile()->type==Livelihood::Maritime) ||
             (way.mode==Passage::Road && j.profile()->type==Livelihood::Caravan));
        const double light=past && !bond?.29:tracing?(preferred?1.:.14):
            watchingState?(atlas.affiliation[way.a]==j.area || (way.b>=0 && atlas.affiliation[way.b]==j.area)?1.:.21):
            culture<0 || related?1.:.24;
        for(size_t k=1;k<way.line.size();k++){
            const auto a=way.line[k-1],b=way.line[k];
            if(dot(a,f.center())<.34)continue;
            const auto p=project(a);
            if(!visible(p))continue;
            const auto q=project(b);
            if(!water){
                stroke(roads_,p,q,5.5*growth,light);
                continue;
            }
            // Dashes are spaced in physical distance along each course.
            // Rotating or zooming never restarts the pattern.
            constexpr double period=.012;
            const auto start=way.distances[k-1],end=way.distances[k];
            const auto along=[&](double d){
                const auto t=(d-start)/(end-start);
                return Pos{mix(p.x,q.x,t),mix(p.y,q.y,t)};
            };
            for(double t=std::floor(start/period)*period;t<end;t+=period){
                const double l=std::max(start,t),r=std::min(end,t+period*.54);
                if(r>l)stroke(sails_,along(l),along(r),5.1*growth,light);
            }
        }
    }
    if(!roads_.empty())renderer_.composite(landInk_,roads_,float(amount*(trade?.96:past?.71:.54)));
    if(!sails_.empty())renderer_.composite(seaInk_,sails_,float(amount*(trade?.95:past?.68:.40)));
    for(auto v:atlas.ruins){
        const auto p=project(v);
        if(visible(p))image(art::Ancient,p.x,p.y-10,52*growth,amount*facing(v)*(land?1.:.72));
    }
    if(trade && !past)for(size_t i=0;i<atlas.ways.size();i++){
        const auto& path=atlas.ways[i];
        const bool water=path.mode!=Passage::Road;
        if(path.mode==Passage::Sea){
            for(const auto v:{path.line.front(),path.line.back()}){
                const auto p=project(v);
                if(!visible(p))continue;
                image(art::Quay,p.x,p.y-4,25*growth,amount*facing(v));
            }
        }
        const auto len=path.distance();
        if(len<.039)continue;
        const double rate=water?.0092:.0065;
        const double phase=fract(time*rate/(2.*len)+noise(int(i)+331));
        const double u=1.-std::abs(2.*phase-1.);
        const auto v=path.at(u);
        const auto p=project(v);
        if(!visible(p))continue;
        const double size=path.mode==Passage::Sea?37.:path.mode==Passage::River?26.:25.;
        const auto k=amount*facing(v)*smooth(0.,.09,std::min(u,1.-u));
        if(k<.002)continue;
        const auto before=path.at(std::max(0.,u-.02)),after=path.at(std::min(1.,u+.02));
        const bool flip=(dot(after-before,f.right())<0.)!=(phase>=.5);
        if(water){
            image(flip?art::Trader1:art::Trader0,p.x,p.y-size*growth*.34,size*growth,k);
        }else{
            image(art::GoldGlow,p.x,p.y,50*growth,k*.8);
            image(flip?art::ReturnCart:art::Cart,p.x,p.y-4,size*growth,k);
            image(art::Spark,p.x,p.y-7,5*growth,k);
        }
    }
    // Resolve labels and silhouettes against the same locations. Larger
    // cities hide overlapping hamlets until zoom pulls them apart.
    if(reveal<.999)for(int i=0;i<int(atlas.towns.size());i++){
        const auto& t=atlas.towns[i];const auto pop=t.populationAt(j.replay);
        if(pop<=0 || facing(t.point)<=.01)continue;
        const auto p=project(t.point);
        if(!visible(p))continue;
        const bool member=tracing?ui.supports(i):sameCulture(i);
        const double light=amount*appear(t)*facing(t.point)*(1.-reveal)*
            (past || culture<0 || member?1.:tracing?.19:.52);
        const double pulse=1.+.085*std::sin(time*2.1+i*1.43);
        const double r=(10.+20.*std::sqrt(std::min(1.,pop/44000.)))*growth;
        image(art::GoldGlow,p.x,p.y,4.6*r,light*.98);
        if(member && (tracing || ui.selected>=UI::firstPin || ui.selected>=UI::firstCulture &&
             ui.selected<UI::firstCulture+Journey::pageSize))image(art::SurveyHalo,p.x,p.y,r*1.86,light*.86);
        image(art::Spark,p.x,p.y,r*pulse,light);
    }
    std::vector<Pos> seen;
    seen.reserve(40);
    if(reveal>.001)for(int pass=0;pass<2;pass++)for(int i=0;i<int(atlas.towns.size());i++){
        const auto& site=atlas.towns[i];
        const auto v=site.point;
        const auto p=project(v);
        if(!visible(p,132))continue;
        const int group=atlas.affiliation[i];
        const auto* area=group>=0?&areas[group]:nullptr;
        const auto pop=site.populationAt(j.replay);
        if(pop<=0.)continue;
        const bool seat=past?pop>=24500.:area && area->town==i;
        if(seat!=(pass==0))continue;
        const auto k=amount*reveal*facing(v)*appear(site)*(watchingState && group!=j.area?.33:1.);
        if(k<.01)continue;
        const bool capital=past?pop>=44000.:seat && area->people>=39000 && area->towns>=2;
        if(!capital && !(watchingState && group==j.area) && std::any_of(seen.begin(),seen.end(),[&](auto other){
            return std::hypot(p.x-other.x,p.y-other.y)<37*growth;}))continue;
        seen.push_back(p);
        const double size=past?31.+std::sqrt(std::min(1.,pop/60500.))*64.:
                          capital?std::clamp(84.+area->towns*4.,89.,125.):seat?63.:41.;
        const double r=size*growth*(land?.78:1.);
        const double alpha=k*(land?.52:culture>=0 && !sameCulture(i)?.55:1.);
        if(country && area && (!past || pop>4300.)){
            const auto tangent=f.right()*(.015*growth)+f.up()*(.009*growth);
            for(const auto side:{1.,-1.}){
                const auto plot=unit(v+tangent*side);
                const auto idx=WorldMap::address(plot);
                if(m.metres[idx]<940 && m.lowland(idx)){
                    const auto q=project(plot);
                    image(art::Farmland,q.x,q.y,69*growth,k*.78);
                }
            }
        }
        if(!land)image(art::GoldGlow,p.x,p.y-2,(capital?2.7:3.5)*r,alpha*(country?.90:.91));
        if(!land && area && (j.closeView?j.area==group:sameCulture(i))){
            image(fires[j.closeView?group%4:area->tint],p.x,p.y-r*.17,r*2.3,k*.85);
            image(art::SurveyHalo,p.x,p.y-r*.15,r*1.27,k*.65);
        }
        image(capital?forts[past?0:group%4]:villages[seat?2:pop>11000?1:0],
              p.x,p.y-r*(capital?.31:.24),r,alpha);
        if(land)continue;
        if(!past && !capital && country && area)
            image(pennants[group%4],p.x+r*.145,p.y-r*.57,.48*r,k);
        const auto fire=k*(.83+.15*std::sin(time*2.7+i*1.7));
        image(art::GoldGlow,p.x,p.y-.055*r,.83*r,fire*.95);
        image(art::Spark,p.x,p.y-.055*r,.094*r,fire);
        if(capital)for(int n=0;n<4;n++){
            const auto t=fract(time*.135+n*.25+i*.35);
            const auto x=p.x-r*.25+r*.26*t+std::sin(t*4+i)*5;
            const auto y=p.y-r*(.34+.73*t);
            image(art::IceGlow,x,y,r*(.34+t*.51),k*(.43-.4*t));
        }
    }
    if(watchingState && !ui.scenery){
        int n=0;
        for(const auto& tag:ui.townTags()){
            ++n;
            const auto v=atlas.towns[tag.id].point;
            const auto p=tag.anchor;
            if(!visible(p) || facing(v)<.1)continue;
            const int row=n-1-ui.townPage*Journey::pageSize;
            const auto highlight=tag.selected || (row>=0 && row<Journey::pageSize && ui.selected==UI::firstCulture+row);
            const auto alpha=amount*reveal*facing(v);
            if(highlight)image(art::GoldGlow,p.x,p.y-16,175,alpha);
            image(art::StateSeal[j.seals[j.area]],tag.label.x-20,tag.label.y,45,alpha);
            put(highlight?art::RegionChosen:art::RegionLabel,tag.label.x+20,tag.label.y,57,40,alpha);
            mapNumber(n,tag.label.x+20,tag.label.y,alpha);
        }
    }
    if(!past && j.site && !ui.scenery){
        const auto v=j.target();const auto p=project(v);
        const auto alpha=amount*facing(v);
        if(visible(p) && alpha>.01){
            const auto pulse=std::sin(j.skyTime*2.3);
            image(art::GoldGlow,p.x,p.y,137+12*pulse,alpha);
            image(art::SurveyHalo,p.x,p.y,65.+5*pulse,alpha);
            image(art::SurveyPin,p.x,p.y,38.,alpha);
        }
    }
}
}
