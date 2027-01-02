#include "presentation.hpp"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace mandate {
namespace {
using namespace meridian::planet;
using namespace meridian::d3d11;
using meridian::pixels::Instance;
using Cover=WorldMap::Cover;
using Sample=WorldMap::GroundSample;
constexpr int resolution=160,guard=4,side=resolution+2*guard,area=side*side;
constexpr unsigned slots=576;
constexpr unsigned perRow=2,perSheet=4,sheetWidth=perRow*2*side,sheetHeight=side*(perSheet/perRow);
static_assert(slots%perSheet==0);
constexpr unsigned pageX(unsigned slot){return slot%perRow*(2*side);}
constexpr unsigned pageY(unsigned slot){return slot%perSheet/perRow*side;}
constexpr int firstLevel=3;
constexpr unsigned maxJobs=32;
constexpr auto budget=TileBudget{slots,maxJobs,10,1./resolution,2.04,1.35,12.,true,.46,true};
constexpr auto inks=[](int start,float v){return uint8_t(start*16+std::clamp(int(v+.5f),0,15));};

struct Page {
    std::vector<uint8_t> masks;
    std::vector<Instance> stencils;
    void separate(const std::vector<uint8_t>& image,unsigned sideIndex){
        int offset[8];
        std::fill(std::begin(offset),std::end(offset),-1);
        for(int i=0;i<area;i++){
            const auto bank=image[i]>>4;
            auto& dst=offset[bank];
            if(dst<0){
                dst=int(masks.size());
                masks.resize(dst+area,meridian::pixels::clear);
                stencils.push_back({float(sideIndex*side),0,side,side,
                    {0,unsigned(dst/side),side,side},bank+sideIndex*8,1});
            }
            masks[dst+i]=image[i]&15;
        }
    }
    void upload(Renderer& gpu,SpriteLayer& sheet,unsigned slot){
        const auto x=pageX(slot),y=pageY(slot);
        for(auto& part:stencils){part.x+=x;part.y+=y;}
        gpu.atlas(side,unsigned(masks.size()/side),masks);
        if(!sheet.size().width)sheet=gpu.bake({sheetWidth,sheetHeight},stencils);
        else gpu.redraw(sheet,{x,y,2*side,side},stencils);
    }
};

// Compute a hillshade from the finer surface, not the colour of the orbit.
// A north-west key light is expressed in the basis of each cube face so it
// continues across face boundaries. Draw only contours resolvable at this LOD.
Page render(const WorldMap& world,Cell cell){
    const auto axes0=axes(cell.face);
    const double span=2./double(1u<<cell.level),step=span/resolution;
    const auto origin=[&](unsigned v){return span*v-1.+(.5-guard)*step;};
    const auto x0=origin(cell.x),y0=origin(cell.y);
    constexpr int row=side+2;
    std::vector<Sample> samples(row*row);
    std::vector<uint8_t> land(area),relief(area);
    for(int y=-1;y<=side;y++){
        const auto n=axes0.normal+axes0.y*(y0+y*step);
        for(int x=-1;x<=side;x++){
            const auto p=n+axes0.x*(x0+x*step);
            samples[(y+1)*row+x+1]=world.ground(p*(1./std::sqrt(dot(p,p))));
        }
    }
    const float spacing=float(step*1000000.);
    const auto strength=[](float v){return v/(1.f+std::abs(v));};
    const float etched=std::min(1.f,550.f/spacing);
    for(int y=0;y<side;y++)for(int x=0;x<side;x++){
        const int out=y*side+x;
        const auto* at=&samples[(y+1)*row+x+1];
        const auto& s=*at;
        const float h=s.elevation;
        if(h<=0){
            const float foam=s.coast*6.7f+s.texture*1.18f;
            relief[out]=land[out]=s.cover==Cover::Ice?inks(6,6.f+s.texture*2.f):inks(0,s.material+foam);
            continue;
        }
        const double u=x0+x*step,v=y0+y*step;
        const auto q=axes0.normal+axes0.x*u+axes0.y*v;
        const double length0=std::sqrt(dot(q,q));
        const auto p=q*(1./length0);
        const auto east=Vec{p.z,0,-p.x}*(1./std::max(.001,std::sqrt(1.-p.y*p.y)));
        const auto ray=east*.79-cross(p,east)*.61;
        const double k=dot(ray,axes0.normal);
        const auto dh=[&](int n){
            return (at[n].elevation>0?at[n].elevation:h)-(at[-n].elevation>0?at[-n].elevation:h);
        };
        const float dx=dh(1)*.5f,dy=dh(row)*.5f;
        const float rise=float(((dot(ray,axes0.x)-k*u)*dx+(dot(ray,axes0.y)-k*v)*dy)*length0);
        const float slope=std::sqrt(dx*dx+dy*dy);
        const float light=strength(22.f*rise/spacing)*6.45f;
        const float curve=strength((4*h-at[1].elevation-at[-1].elevation-at[-row].elevation-at[row].elevation)*
                                   11.f/spacing)*1.6f;
        const auto rough=std::clamp((h-550.f)/1400.f,0.f,1.f);
        const float brush=s.material*1.6f+s.texture*(.60f+.66f*rough);
        const float shade=light+curve+brush;
        const int band=h<200?1:h<400?2:h<750?3:h<1250?4:h<2000?5:h<3000?6:7;
        constexpr float levels[]{0,0,200,400,750,1250,2000,3000,5200};
        const float halfTone=std::min(1.f,(h-levels[band])/(levels[band+1]-levels[band]));
        const float interval=h<400?50.f:h<1250?125.f:250.f;
        const float z=h-interval*std::round(h/interval);
        float line=0;
        if(slope<interval*.42f && slope>.33f){
            const float w=std::abs(z)/slope;
            line=etched*std::clamp(1.09f-w,0.f,1.f)*(z<0?1.3f:-3.15f);
        }
        relief[out]=inks(band,7.f+2.1f*halfTone+shade+line);
        switch(s.cover){
        case Cover::Ice:land[out]=inks(6,9.f+shade);break;
        case Cover::Wood:land[out]=inks(1,7.6f+shade+s.material*2);break;
        case Cover::Dry:land[out]=inks(3,8.2f+shade);break;
        case Cover::Grass:land[out]=inks(2,8.1f+shade);break;
        case Cover::Cold:land[out]=inks(4,7.5f+shade);break;
        case Cover::Rock:land[out]=inks(5,7.1f+shade+line*.42f);break;
        default:land[out]=inks(7,7.5f+shade*.51f);break;
        }
    }
    Page page;
    page.masks.reserve(6*area);page.stencils.reserve(10);
    page.separate(land,0);page.separate(relief,1);
    return page;
}

// Meridian plans a symmetric view. As the left register slides in, its map
// centre moves right. Retain a 50 px gutter behind the translucent panel,
// and include the whole viewport when history hides the register.
Camera planningCamera(const Layout& l,Frame view,Framing screen,bool full=false,bool coarse=false,bool pullback=false){
    const double density=coarse?900./screen.scale:std::clamp(l.scale,.89,1.27);
    const auto shift=std::abs(screen.x-960.);
    const auto hidden=full?0.:std::max(0.,2.*shift-50.);
    // At peak pullback speed the visible span grows by nearly 5% per
    // frame at 60 Hz. Plan three frames beyond each receding edge.
    const auto extent=density*(pullback?1.16:1.);
    const auto w=unsigned(std::ceil((l.w/l.scale+2.*(shift-hidden))*extent));
    const auto h=unsigned(std::ceil((l.h/l.scale+2*std::abs(screen.y-540.)-(full?0.:120.))*extent));
    Lens lens;
    lens.upright_start=6.;
    Camera camera(1000000.,{w,h},lens,view);
    camera.set_zoom(std::log2(std::min(w,h)*camera.radius()/(lens.base_span*screen.scale*density)));
    return camera;
}

struct Job {
    std::shared_ptr<const WorldMap> map;
    TileRequest request;
};
struct Result {
    Job job;
    Page page;
    std::exception_ptr error;
};
// Keep small groups of pages in persistent textures. Pages with the same
// fade and sheet share one draw. The parent pass always precedes children.
struct Batch {
    double opacity{};
    std::vector<LayerVertex> vertices;
};
struct Pass {
    std::vector<Batch> batches;
    size_t used{};
    std::vector<LayerVertex>& begin(double a){
        for(size_t k=0;k<used;k++)if(batches[k].opacity==a)return batches[k].vertices;
        if(used==batches.size())batches.emplace_back();
        auto& b=batches[used++];
        b.vertices.clear();b.opacity=a;
        return b.vertices;
    }
    void submit(Renderer& gpu,const SpriteLayer& src){
        for(size_t k=0;k<used;k++){
            const auto& b=batches[k];
            gpu.composite(src,b.vertices,float(b.opacity));
        }
        used=0;
    }
};
struct Sheet {
    SpriteLayer image;
    Pass under,over;
};
struct Stock {
    Cell cell;
    double born{};
};
}

struct RegionalMap::Impl {
    std::shared_ptr<const WorldMap> map;
    Tiles tiles{budget};
    std::array<Stock,slots> resident{};
    std::unordered_map<uint64_t,unsigned> lookup;
    std::array<Sheet,slots/perSheet> sheets;
    std::mutex mutex;
    std::condition_variable work,done;
    std::deque<Job> todo;
    std::deque<Result> results;
    bool stopping{};
    std::vector<std::jthread> workers;
    void generate(){
        for(;;){
            Result product;
            {
                std::unique_lock lock(mutex);
                work.wait(lock,[&]{return stopping || !todo.empty();});
                if(stopping)return;
                product.job=std::move(todo.front());todo.pop_front();
            }
            const auto& job=product.job;
            try{product.page=render(*job.map,job.request.cell);}
            catch(...){product.error=std::current_exception();}
            {
                std::lock_guard lock(mutex);
                results.push_back(std::move(product));
            }
            done.notify_one();
        }
    }
    void reset(const std::shared_ptr<const WorldMap>& snapshot){
        if(workers.empty()){
            const auto count=std::clamp(std::thread::hardware_concurrency()/2,2u,6u);
            for(unsigned k=0;k<count;k++)workers.emplace_back([this]{generate();});
        }
        {
            std::lock_guard lock(mutex);
            todo.clear();results.clear();
        }
        map=snapshot;tiles=Tiles(budget);lookup.clear();
        // Old textures can be discarded on replacement. Never resolve an
        // old request by token alone, because a new planner restarts at 1.
    }
    ~Impl(){
        {std::lock_guard lock(mutex);stopping=true;}
        work.notify_all();
    }
    static void palettes(Renderer& gpu){
        const auto ground=WorldMap::palette(),relief=WorldMap::elevationPalette();
        std::array<meridian::pixels::Palette,16> all;
        std::copy(ground.begin(),ground.end(),all.begin());
        std::copy(relief.begin(),relief.end(),all.begin()+8);
        gpu.palettes(all);
    }
    void update(Renderer& gpu,const Camera& view,const Camera* forecast,double clock,bool wait){
        using namespace std::chrono;
        // Cover the folded map before spending the normal upload budget
        // on finer levels. This also covers a cold ultrawide descent.
        const bool warming=lookup.size()<125;
        const auto deadline=steady_clock::now()+microseconds(warming?3400:1850);
        unsigned sent=0;
        for(;;){
            const auto needed=tiles.plan(view,maxJobs,wait?nullptr:forecast);
            bool base=false;
            {
                std::lock_guard lock(mutex);
                std::erase_if(todo,[&](const Job& t){return !tiles.wanted(t.request);});
                for(const auto& task:needed){
                    if(task.cell.level<firstLevel){
                        // Coarse coverage is already on the device.
                        tiles.complete(task);base=true;
                    }else todo.push_back({map,task});
                }
                if(!needed.empty())std::stable_sort(todo.begin(),todo.end(),[](const Job& a,const Job& b){
                    return a.request.cell.level<b.request.cell.level;
                });
            }
            if(!needed.empty())work.notify_all();
            if(base)continue;
            if(wait && !tiles.stats().pending)break;
            bool changed=false;
            {
                std::lock_guard lock(mutex);
                std::erase_if(results,[&](const Result& r){return r.job.map!=map || !tiles.wanted(r.job.request);});
                std::stable_sort(results.begin(),results.end(),[](const auto& a,const auto& b){
                    return a.job.request.cell.level<b.job.request.cell.level;
                });
            }
            while(wait || (sent<(warming?10u:6u) && (sent<(warming?7u:1u) || steady_clock::now()<deadline))){
                Result r;
                {
                    std::unique_lock lock(mutex);
                    if(wait && !changed)done.wait(lock,[&]{return !results.empty();});
                    if(results.empty())break;
                    r=std::move(results.front());results.pop_front();
                }
                if(r.job.map!=map || !tiles.wanted(r.job.request))continue;
                if(r.error)std::rethrow_exception(r.error);
                if(!sent)palettes(gpu);
                const auto task=r.job.request;
                const auto completed=tiles.complete(task,[&](unsigned slot){
                    auto& entry=resident[slot];
                    r.page.upload(gpu,sheets[slot/perSheet].image,slot);
                    if(entry.cell.level>=firstLevel){
                        auto old=lookup.find(entry.cell.key());
                        if(old!=lookup.end() && old->second==slot)lookup.erase(old);
                    }
                    entry={task.cell,wait || task.cell.level==firstLevel?clock-1.:clock};
                    lookup[task.cell.key()]=slot;
                });
                changed=true;
                sent+=completed.has_value();
            }
            // The current plan already has complete coverage via parents.
            // Re-plan on the next frame to avoid blocking input on uploads.
            if(!wait || !changed)break;
        }
    }
    void draw(Renderer& gpu,const Layout& l,const Journey& j,double opacity,bool wait){
        const auto s=j.globe();
        auto view=j.frame();
        auto projected=s;
        const bool approaching=j.flight<1 && !j.ascending;
        if(approaching && j.descent()<.84){
            view=j.region.frame(0.);projected.scale=1540.*j.region.scale;
            projected.x=960.;projected.y=500.;
        }
        // During the flight both directories fade out. Cover the exposed
        // western side all the way to the bezel, including on the way back.
        const bool full=!j.sidebar || j.watching() || j.panel<.999 || j.flight<1. || (j.dive>0. && j.dive<1.);
        const bool pullback=!wait && !j.closeView && j.dive>0. && j.dive<1.;
        const auto camera=planningCamera(l,view,projected,full,false,pullback);
        std::optional<Camera> predicted;
        if(!wait && !approaching && (j.glide<1. || (j.dive>0 && j.dive<1.) ||
             std::abs(s.scale-1540.*(j.closeView?2.14:1.)*j.zoomTo)>10.)){
            auto pose=j.glide<1.?j.glideTarget:j.closeView?j.province:j.region;
            predicted=planningCamera(l,pose.frame(0.),{s.x,500.,1540.*(j.closeView?2.14:1.)*j.zoomTo},full);
        }else if(!wait && !approaching && j.closeView && j.province.scale==j.zoomTo){
            // Keep a low-cost ring of parent pages ready for a fast pullback.
            // Never signal another pullback while a wheel zoom is finishing.
            predicted=planningCamera(l,j.region.frame(0.),{s.x,500.,1540.*j.region.scale},true,true);
        }
        update(gpu,camera,predicted?&*predicted:nullptr,j.skyTime,wait);
        if(opacity<.001 || (approaching && j.descent()<.84))return;
        const auto f=j.frame();
        const double r=l.scale*s.scale,cx=l.dx+l.scale*s.x,cy=l.dy+l.scale*s.y;
        const int grid=int(std::ceil(std::log2(2.*r/37.)));
        const int layer=j.layer==MapLayer::Relief;
        const auto draw=[&](Cell cell,unsigned slot,double alpha,bool lower){
            const auto& source=resident[slot];
            if(alpha<.001 || source.cell.level<firstLevel)return;
            const auto a=axes(cell.face);
            const int n=1<<std::clamp(grid-cell.level,1,5);
            const double stride=2./(1u<<cell.level);
            const auto finer=1u<<(cell.level-source.cell.level);
            const auto dx=cell.x-(source.cell.x*finer),dy=cell.y-(source.cell.y*finer);
            auto& sheet=sheets[slot/perSheet];
            auto& mesh=(lower?sheet.under:sheet.over).begin(alpha);
            const double left=pageX(slot)+layer*side+guard,top=pageY(slot)+guard;
            std::array<LayerVertex,33> line{};
            LayerVertex diagonal{};
            for(int y=0;y<=n;y++){
                const double v=double(y)/n;
                const auto start=a.normal+a.y*((cell.y+v)*stride-1.);
                for(int x=0;x<=n;x++){
                    const double u=double(x)/n;
                    const auto q=start+a.x*((cell.x+u)*stride-1.);
                    const auto p=q*(1./std::sqrt(dot(q,q)));
                    const LayerVertex here{float(cx+r*dot(p,f.right())),float(cy-r*dot(p,f.up())),
                        float((left+resolution*(dx+u)/finer)/sheetWidth),
                        float((top+resolution*(dy+v)/finer)/sheetHeight),float(dot(p,f.center()))};
                    if(x && y)mesh.insert(mesh.end(),{diagonal,line[x],line[x-1],line[x-1],line[x],here});
                    diagonal=line[x];line[x]=here;
                }
            }
        };
        // Fade in pages that complete while the camera is moving. Resolve the
        // parent over the same footprint, including inherited quadrants.
        for(const auto& patch:tiles.visible()){
            const auto cell=patch.cell,source=patch.source();
            if(source.level<firstLevel)continue;
            const auto center=cell.sample();
            const double half=1.48/(1u<<cell.level);
            if(dot(center,f.center()) < -half || std::abs(cx-l.w/2+r*dot(center,f.right()))>l.w/2+half*r ||
               std::abs(cy-l.h/2-r*dot(center,f.up()))>l.h/2+half*r)continue;
            const auto& page=resident[patch.slot];
            const double weight=source.level==firstLevel?1.:(wait?1.:smooth(0.,.19,j.skyTime-page.born))*(1.-patch.parent_weight);
            if(weight<.999 && source.level>firstLevel){
                if(const auto parent=lookup.find(source.parent().key());parent!=lookup.end()){
                    const auto& old=resident[parent->second];
                    draw(cell,parent->second,opacity*(wait?1.:smooth(0.,.19,j.skyTime-old.born)),true);
                }
            }
            draw(cell,patch.slot,opacity*weight,false);
        }
        for(auto& sheet:sheets)sheet.under.submit(gpu,sheet.image);
        for(auto& sheet:sheets)sheet.over.submit(gpu,sheet.image);
    }
};

RegionalMap::RegionalMap():data_(std::make_unique<Impl>()){}
RegionalMap::~RegionalMap()=default;
TileStats RegionalMap::stats()const{return data_->tiles.stats();}
void RegionalMap::draw(Renderer& gpu,const Layout& l,const Journey& j,
                       const std::shared_ptr<const WorldMap>& map,double opacity,bool wait){
    if(data_->map!=map)data_->reset(map);
    data_->draw(gpu,l,j,opacity,wait);
}
}
