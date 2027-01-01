#include "terrain.hpp"
#include "strata_site.hpp"
#include "ground_follow.hpp"
#include "cold_jobs.hpp"
#include <bit>
#include <chrono>
#include <limits>
#include <numbers>
#include <set>
#include <type_traits>

namespace clearing {
namespace {
int base(double x) {return int(std::floor(x/Terrain::tile))*Terrain::tile;}
unsigned slot(int x,int z) {
    return (unsigned(x)&127)/8+16*((unsigned(z)&127)/8);
}
unsigned ring(int y) {
    return unsigned((y%Terrain::height+Terrain::height)%Terrain::height);
}
unsigned address(int x,int y,int z) {
    auto h=ring(y);
    return h/Terrain::slab*Terrain::slabWords+((unsigned(x)&7)+8*(unsigned(z)&7))*(Terrain::slab/8)+h%Terrain::slab/8;
}
// Only large cold admissions launch jobs. Each lane owns distinct rows
// or page slots and reads the same stable geology. Join before publication.
template<class F> void prepareRows(unsigned count,const F &run) {
    coldJobs(true,[&](unsigned first,unsigned lanes){
        for(unsigned i=first;i<count;i+=lanes)run(i);
    });
}
}
Terrain::Terrain(bool withStrata,bool withBasin,formations::BasinSite::Recipe recipe):pages(slots) {
    cuts.reserve(Geology::editLimit);
    if(withStrata)layers.emplace(formations::causeway(ground));
    if(withStrata && withBasin)district.emplace(ground,recipe);
}
void Terrain::populate(bool regional,bool connected,unsigned seed,bool organic,Uplands::Recipe recipe,Geology::Layout layout) {
    if(uplands)return;
    records::valid(layout==Geology::Layout::classic ||
                   (connected && organic && recipe==Uplands::Recipe::wild));
    // Called only for a pristine survey. Old worlds keep the geometry
    // and cell receipts of their original format.
    records::valid(district && district->wedges() && cuts.empty() && !ground.count());
    if(connected) {
        // The region seed also keys Reed Hollow in the organic recipe.
        // The tarn and Dry Fork controls retain their own keys.
        records::valid(regional && seed && !water && !air && !chamberLiquid);
        records::valid(organic || recipe==Uplands::Recipe::authored);
        // Generation can reject a recipe or run out of memory. Keep the
        // original provider and prepared pages until construction succeeds.
        Geology next(side,384,Geology::defaultSeed,seed,organic,layout);
        uplands.emplace(next,regional,connected,recipe);
        static_assert(std::is_nothrow_move_assignable_v<Geology>);
        ground=std::move(next);
        // The same coordinates can now refer to a different recipe.
        for(auto &page:pages)page.ready=false;
    } else uplands.emplace(ground,regional,connected,recipe);
}
bool Terrain::visitGallery(Walker &w) {
    if(!uplands || uplands->profile()!=Uplands::Recipe::wild)return false;
    if(!gallery) {
        try {
            gallery.emplace(ground);
            gallery->wind(6.);
        } catch(const std::invalid_argument &) {return false;}
    }
    visitWest(w,7);
    Vec target=gallery->pulsePoint();
    Vec p=target+Vec{0,3,-12};
    for(int i=0;i<12;++i) {
        if(free(p)) {
            auto d=target-p;
            w={p,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
            break;
        }
        p=p+(target-p)*.25;
    }
    return true;
}
void Terrain::visitWest(Walker &w,unsigned pose) {
    if(!ground.regionSeed())return;
    auto [eye,aim,name]=ground.westView(pose%Geology::westViews);
    auto d=aim-eye;
    w={eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
    survey.reset();beforeSlice.reset();
    section=follow=exact=false;
    landmark=diagnostic=0;
    torch=pose%Geology::westViews>=6?2:0;
}
void Terrain::visitScenic(Walker &w,Geology::View view,double clearance) {
    uplands->admit(ground);
    survey.reset();beforeSlice.reset();
    section=follow=exact=false;
    landmark=diagnostic=0;torch=0;
    auto eye=view.eye;
    eye.y=std::max(eye.y,supportHeight(eye.x,eye.z)+clearance);
    auto d=view.aim-eye;
    w={eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
}
void Terrain::visitEast(Walker &w,unsigned pose) {
    if(!uplands)return;
    using V=Vec;
    struct View {V eye,aim;};
    static constexpr View views[]{
        {{910,368,1536},{1030,118,1070}},
        {{1081,163,1244},{1088,95,1154}},
        {{1083,105,1157},{1088,95,1144}},
        {{1025,99,1132},{1087,95,1143}},
        {{1119,106,1224},{1095,95,1200}},
        {{1240,135,1660},{800,119,1138}},
        {{886,300,1350},{600,275,970}},
        {{677,301,830},{837,103,1000}},
        {{906,126,796},{880,97,900}},
        {{1278,210,1370},{1580,225,1270}},
        {{1356,155,824},{1548,208,870}},
        {{1265,302,1415},{1580,207,1272}},
        {{1108,191,868},{1136,120,716}},
        {{1170,98,1466},{1146,89,1436}},
        {{1694,169,1700},{1535,113,1635}}
    };
    static_assert(std::size(views)==Uplands::regionalPoses);
    uplands->admit(ground);
    pose%=uplands->tourLength();
    landmark=54+pose;
    survey.reset();beforeSlice.reset();
    section=follow=exact=false;
    diagnostic=0;torch=0;
    auto [eye,aim]=views[pose];
    if(pose==13 && uplands->hollow) {
        auto p=Uplands::Basin::point(uplands->hollow->source);
        eye={1184,169,1496};aim={1184.+(p.x-1184)*.2,86,1468.+(p.z-1468)*.18};
    }
    eye.y=std::max(eye.y,uplands->top(eye.x,eye.z)+2.4);
    auto d=aim-eye;
    w={eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
}
void Terrain::visitFork(Walker &w,unsigned pose) {
    if(!uplands || !uplands->fork())return;
    uplands->admit(ground);
    auto &reach=*uplands->fork();
    using F=Uplands::Fork;
    auto bed=[&](unsigned row) {
        return Vec{reach.centerX(row),reach.bottom(row),F::z0+F::pitch*(.5+row)};
    };
    auto gate=bed(F::gate)-Vec{0,0,2};
    struct View {Vec eye,aim;};
    const View sites[]{
        {gate+Vec{65,68,-9},gate},
        {bed(0)+Vec{6,11,-11},bed(5)},
        {gate+Vec{12,10,-17},gate},
        {bed(F::rows-1)+Vec{-4,8,14},bed(F::rows-6)}
    };
    static_assert(std::size(sites)==Uplands::forkPoses);
    pose%=uplands->forkTourLength();
    auto [eye,aim]=pose<Uplands::forkPoses?sites[pose]:uplands->deltaView<View>(pose-Uplands::forkPoses);
    eye.y=std::max(eye.y,uplands->top(eye.x,eye.z)+2.4);
    auto d=aim-eye;
    w={eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
    landmark=forkMark+pose;
    survey.reset();beforeSlice.reset();
    section=follow=exact=false;
    diagnostic=0;torch=0;
}
std::vector<uint32_t> Terrain::atlas(const Geology &g) {
    records::valid(g.extent()==side && g.seed()==Geology::defaultSeed && g.count()==0);
    std::vector<uint32_t> result(mapWords);
    prepareRows(mapSize,[&](int z) {
        for(int x=0;x<mapSize;++x) {
            auto c=g.column(std::min(x*mapPitch-side/2,side/2-1),std::min(z*mapPitch-side/2,side/2-1));
            auto [a,b]=c.upperGap();
            unsigned k=2*(x+z*mapSize);
            result[k]=std::bit_cast<uint32_t>(float(c.elevation));
            result[k+1]=unsigned(g.sample(c,c.top-1)) | ((unsigned(a)&4095u)<<4) | ((unsigned(b)&4095u)<<16)|(c.district<<28);
        }
    });
    return result;
}
void Terrain::packPage(Page &p,const Geology &ground,int x,int z,int low,bool admit,bool reuse) {
    p.changed=p.dirty;
    if(admit) p.changed|=1u<<bands;
    auto needed=[&](int y) {
        return admit || (!reuse && p.low!=low) || y<p.low || y>=p.low+height ||
               (p.dirty&(1u<<(ring(y)/slab)));
    };
    std::array<Rock,tile*tile*height> material;
    for(int y=low;y<low+height;) {
        if(!needed(y)) {y+=slab;continue;}
        int first=y;
        do {
            p.changed|=1u<<(ring(y)/slab);
            y+=slab;
        } while(y<low+height && needed(y));
        int h=y-first;
        std::array<float,tile*tile> elevations;
        ground.fill(x,first,z,tile,h,tile,std::span(material).first(tile*tile*h),
                    admit?std::span<float>(elevations):std::span<float>{});
        if(admit) for(unsigned a=0;a<elevations.size();a++) {
            int i=x+int(a%tile),j=z+int(a/tile);
            if(ground.riverlands() && (i< -2000 || i>=2000 || j< -2000 || j>=2000))
                elevations[a]=float(station(ground,i,j));
            p.words[bands*slabWords+a]=std::bit_cast<uint32_t>(elevations[a]);
        }
        for(int k=0;k<tile;k++) for(int i=0;i<tile;i++) for(int j=0;j<h;j+=8) {
            uint32_t bits=0;
            for(int b=0;b<8;++b) bits|=unsigned(material[i+tile*(j+b+h*k)])<<(4*b);
            p.words[address(i,first+j,k)]=bits;
        }
    }
    p.x=x;p.z=z;p.low=low;p.ready=true;p.dirty=0;
}
std::vector<unsigned> Terrain::prepare(Vec eye) {
    return prepareWindow(eye,nullptr);
}
std::vector<unsigned> Terrain::prepareMoving(Vec eye,Stream &stream) {
    auto &stats=stream.arrivals;
    auto &wanted=stream.wanted;
    auto &ready=stream.ready;
    auto &job=stream.job;
    unsigned pending=stats.pending;
    stats={};
    const Stream::Recipe recipe{ground.extent(),ground.depth(),ground.seed(),ground.regionSeed(),
                                ground.organic(),ground.layout()};
    auto discard=[&] {
        stats.discarded+=unsigned(ready.size())-stats.used;
        std::vector<Page>().swap(ready);
        wanted.reset();
    };
    // Never join an unfinished strip on a miss, a reversal or a reload.
    if(job.valid() && job.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        try {ready=job.get();}
        catch(const std::bad_alloc &) {stats.discarded+=pending;wanted.reset();}
        pending=0;
    }
    if(!ready.empty() && wanted->recipe!=recipe)discard();
    auto changed=prepareWindow(eye,&stream);
    if(stats.used)discard();

    auto last=stream.last;
    stream.last=eye;
    stats.pending=pending;
    if(!last || job.valid())return changed;
    auto delta=eye-*last;
    // Jumps have no predictive value. At ordinary speeds start as soon as
    // the view moves, before its centre crosses the next page boundary.
    if(std::max(std::abs(delta.x),std::abs(delta.z))>tile)return changed;
    // A diagonal view often crosses the two edges on different frames.
    // Forecast both only when the next step into each strip is simultaneous.
    // The exact lower boundary still belongs to the current half-open tile.
    auto crossing=[](double p,double v){
        if(v>1.e-6)return std::ceil((base(p)+tile-p)/v);
        if(v< -1.e-6)return std::floor((p-base(p))/-v)+1.;
        return std::numeric_limits<double>::infinity();
    };
    double tx=crossing(eye.x,delta.x),tz=crossing(eye.z,delta.z);
    if(!std::isfinite(std::min(tx,tz)))return changed;
    Stream::Strip next{recipe,base(eye.x)-span/2,base(eye.z)-span/2,low,
                       tx>tz?0:(delta.x>0?tile:-tile),tz>tx?0:(delta.z>0?tile:-tile),bool(uplands)};
    if(wanted==next)return changed;
    if(wanted)discard();
    // Target only the newly exposed edge(s). Absolute coordinates, not
    // ring addresses, identify predictions on the far side of a wrap.
    std::array<std::pair<int,int>,Stream::limit> sites;
    unsigned n=0;
    for(int z=next.z+next.dz;z<next.z+next.dz+span;z+=tile)
        for(int x=next.x+next.dx;x<next.x+next.dx+span;x+=tile) {
            if(x>=next.x && x<next.x+span && z>=next.z && z<next.z+span)continue;
            if(uplands && Uplands::contains({double(x),0,double(z)},-tile))continue;
            sites[n++]={x,z};
        }
    if(!n)return changed;
    try {
        job=std::async(std::launch::async,[next,sites,n]{
            const auto &r=next.recipe;
            const Geology source(r.extent,r.depth,r.seed,r.region,r.organic,r.layout);
            std::vector<Page> strip(n);
            for(unsigned i=0;i<n;++i)
                packPage(strip[i],source,sites[i].first,sites[i].second,next.low,true,true);
            return strip;
        });
        wanted=next;
        stats.queued=stats.pending=n;
    } catch(const std::system_error &) {} // Optional work. Caller can fill on demand.
      catch(const std::bad_alloc &) {}
    return changed;
}
std::vector<unsigned> Terrain::prepareWindow(Vec eye,Stream *stream) {
    if(uplands && Uplands::contains(eye,80))uplands->admit(ground);
    if(!archive.empty() && std::max(std::abs(eye.x+96),std::abs(eye.z-672))<220)admitBasin();
    std::vector<unsigned> changed;
    // Overlap leaves at least 64 m usable above and below the camera.
    // A deadband avoids re-publishing when reversing at the same seam.
    if(!reuseVertical) low=int(std::floor((eye.y+32)/64))*64-height/2;
    else if(std::abs(eye.y-(low+height/2))>=slab)
        low=int(std::floor((eye.y+slab*.5)/slab))*slab-height/2;
    // Schedule in world order before writing the ring. Across one window
    // slot(x,z) is one-to-one, including across either signed axis.
    struct Incoming {int x,z;bool admit;const Page *prediction;};
    std::array<Incoming,slots> incoming;
    unsigned cold=0;
    int x0=base(eye.x)-span/2,z0=base(eye.z)-span/2;
    std::array<const Page *,slots> forecast{};
    if(stream && !stream->ready.empty() &&
       (stream->wanted->x!=x0 || stream->wanted->z!=z0)) {
        for(auto &p:stream->ready)if(p.low==low)forecast[slot(p.x,p.z)]=&p;
        // Predictions never contain player edits. Only pages touching
        // current cuts need the live provider, including after a rewind.
        for(auto [x,y,z]:cuts)
            if(x>=x0 && x<x0+span && z>=z0 && z<z0+span && y>=low && y<low+height)
                forecast[slot(x,z)]=nullptr;
    }
    for(int z=z0;z<z0+span;z+=tile) for(int x=x0;x<x0+span;x+=tile) {
        // The aligned regional lattice owns the entire vertical column.
        // Leave unrelated cached GEO1 slots untouched until needed again.
        if(uplands && Uplands::contains({double(x),0,double(z)},-tile))continue;
        unsigned id=slot(x,z);
        auto &p=pages[id];
        bool admit=!p.ready || p.x!=x || p.z!=z;
        if(!admit && !p.dirty && p.low==low) continue;
        const auto *prediction=admit?forecast[id]:nullptr;
        if(prediction && (prediction->x!=x || prediction->z!=z))prediction=nullptr;
        if(stream && admit) {
            if(prediction)++stream->arrivals.used;
            else ++stream->arrivals.missed;
        }
        incoming[id]={x,z,admit,prediction};
        changed.push_back(id);
        cold+=admit;
    }
    auto preparePage=[&](unsigned job) {
        auto id=changed[job];
        auto [x,z,admit,prediction]=incoming[id];
        auto &p=pages[id];
        if(prediction)p=*prediction;
        else packPage(p,ground,x,z,low,admit,reuseVertical);
    };
    try {
        if(cold>=slots/2)prepareRows(unsigned(changed.size()),preparePage);
        else for(unsigned job=0;job<changed.size();++job)preparePage(job);
    } catch(...) {
        // No caller has the publication list yet. Redo the complete
        // affected set if a job could not start or finish.
        for(auto id:changed)pages[id].ready=false;
        throw;
    }
    return changed;
}
std::optional<float> Terrain::preparedElevation(int x,int z) const {
    auto &p=pages[slot(x,z)];
    if(!p.ready || p.x!=base(x) || p.z!=base(z) || x< -side/2 || z< -side/2 || x>=side/2 || z>=side/2)return {};
    return std::bit_cast<float>(p.words[bands*slabWords+(x-p.x)+tile*(z-p.z)]);
}
Rock Terrain::resident(Cell c) const {
    auto [x,y,z]=c;
    if(eastern({x+.5,y+.5,z+.5}))return Rock::unknown;
    // A metre cache cannot certify a partial prism.
    if(layers && y>=-12 && layers->column(x+.5,z+.5))return Rock::unknown;
    if(hasBasin() && formations::BasinSite::side({x+.5,y+.5,z+.5})>=0)return Rock::unknown;
    return preparedCell(c);
}
Rock Terrain::preparedCell(Cell c) const {
    auto [x,y,z]=c;
    auto &p=pages[slot(x,z)];
    if(!p.ready || p.x!=base(x) || p.z!=base(z) || y<p.low || y>=p.low+height) return Rock::unknown;
    if(p.dirty&(1u<<(ring(y)/slab))) return Rock::unknown;
    return Rock((p.words[address(x,y,z)]>>(4*(ring(y)&7)))&15);
}
Rock Terrain::materialAt(Vec p) const {
    if(!(p.x>=-side/2 && p.x<side/2 && p.z>=-side/2 && p.z<side/2 &&
         p.y>=-ground.depth() && p.y<=560))
        return Rock::unknown;
    if(eastern(p))return uplands->material(p);
    if(hasBasin() && formations::BasinSite::side(p)>=0)return district?district->sample(p):Rock::unknown;
    if(layers) {
        auto rock=layers->sample(p);
        if(rock!=Rock::unknown)return rock;
    }
    auto [x,y,z]=parcelAddress(p);
    return ground.sample(x,y,z);
}
bool Terrain::free(Vec p) const {
    return std::abs(p.x)<side/2-.25 && std::abs(p.z)<side/2-.25 &&
           p.y>=-ground.depth() && p.y<=560 &&
           materialAt(p)==Rock::air;
}
void Terrain::retireDistantBasin(Vec eye) {
    if(!district || fullBasin || dirtyProfile || dirtyChips || dirtyBasin[0] || dirtyBasin[1] ||
       std::max(std::abs(eye.x+96),std::abs(eye.z-672))<320)return;
    archive=district->checkpoint();
    survey.reset();
    archivedWall=district->open();
    district.reset();
    std::vector<uint32_t>().swap(basinWords);
}
void Terrain::admitBasin() {
    if(archive.empty())return;
    auto next=formations::BasinSite::restore(ground,archive,false,true);
    records::valid(next.open()==archivedWall);
    if(chamberLiquid)records::valid(chamberLiquid->requalify(next));
    district.emplace(std::move(next));
    save::Bytes().swap(archive);
    fullBasin=true;
}
const char *Terrain::visitChamber(Walker &w) {
    using C=formations::Chamber;
    admitBasin();
    if(!district || !district->wedges())return "Start a fresh survey for the chamber";
    if(district->space(C::room).capacity()!=8.) {
        if(!C::prepare(*district))return "Chamber site occupied    Keep existing cuts";
        dirtyChips=true;
    }
    landmark=53;
    follow=exact=false;
    section=true;
    beforeSlice=Walker{{-104.45,-8.25,630.625},-std::numbers::pi/2.,0};
    torch=1;
    chiselLevel=0;
    centeredChisel=false;
    wedgeChisel=true;
    centreChamber(w,false);
    survey.emplace().update(*district,stage());
    return "";
}
void Terrain::ordinaryTool() {
    constexpr auto sizes=formations::TerrainScales::ordinary;
    double next=chiselSize()==sizes[0]?sizes[1]:chiselSize()==sizes[1]?sizes[2]:sizes[0];
    chiselLevel=unsigned(std::ilogb(formations::TerrainScales::half/next));
}
const char *Terrain::charge(double kg,unsigned side) {
    if(!district || !survey)return "PgDn    Visit chamber";
    if(!kg) {
        if(!chamberLiquid)return "Already dry";
        for(unsigned i=0;i<2;++i)chamberLiquid->pump(i,-formations::ChamberWater::supplyKg);
        chamberLiquid.reset();
        return "Returned charge to tank    Dry test";
    }
    if(!chamberLiquid) {
        if(kg<0)return "Room empty";
        auto trial=formations::ChamberWater::create(*district);
        if(!trial)return "Check chamber enclosure and shaft";
        chamberLiquid=std::move(trial);
    }
    if(!chamberLiquid->current(*district))return "Water suspended    Geometry changed";
    if(!chamberLiquid->pump(side,kg))return kg>0?"Full or tank empty":"Room empty";
    return "";
}
const char *Terrain::lowerOutlet() {
    return survey && carve(formations::ChamberWater::lower,false)?"Lower outlet cut":"No lower cut available";
}
void Terrain::centreChamber(Walker &w,bool side) {
    sideSlice=side;
    w={side?Vec{-106.25,-8.3125,630.75}:Vec{-105.5,-8.6875,630.625},0,0};
}
void Terrain::visit(Walker &w,unsigned mark) {
    survey.reset();
    if(mark==9 || mark>=20)admitBasin();
    landmark=mark;
    if(inspectRim(w) || atLakes(w) || atReach(w) || atWind(w)) exact=false;
    if(mark==7 || mark==0 || mark==10)selectReach=selectLakes=false;
    follow=false;section=false;beforeSlice.reset();
    switch(mark) {
    case 41:case 42:case 43:case 44:case 45:case 46:case 47:case 48:
    case 49:case 50:case 51:case 52: {
        // Matched eye and target across the east mesa and tower recipes.
        static constexpr struct {Vec from,to;} poses[]{
            {{-74.35,17.2,653},{-66.8,14.3,646}},
            {{-62.65,19.1,642},{-70.1,14.9,649}},
            {{-69,18.25,648},{-70.9404296875,15.756,648}},
            {{-75,39,636},{-69,12,648}},
            {{-82.5,-3.2,642},{-82.5,-4.35,645}},
            {{-79.25,-2,644},{-81.5,-3.65,645.85}},
            {{-79,10,650.5},{-83,3,649.65}},
            {{-76,7,633},{-84,-.7,647}},
            {{-105.77,-4.32,626.7},{-105.77,-4.32,630}},
            {{-104.55,-4.06,627.1},{-105.77,-4.32,629.2}},
            {{-101,1.6,621},{-106,-5,631}},
            {{-105.75390625,-4.31640625,629.08},{-105.75390625,-4.31640625,630}}};
        auto [from,to]=poses[mark-41];
        auto d=to-from;
        w={from,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
        exact=false;diagnostic=0;
        break;
    }
    case 30:case 31:case 32:case 33:case 34:case 35:case 36:case 37:case 38:case 39:case 40: {
        static const Walker views[]{
            {{-96,-6.9,632},0,.22},{{-153,54,612},.77,-.61},
            {{-96,-7.8,666},0,-.96},{{-96,-7.8,677},0,-.96},
            {{-120,3,672},1.57079632679,.06},{{-103,2.35,672},1.57079632679,-.025},
            {{-96,-7.65,672},0,.06},{{-96,-7,683.5},0,1.34},
            {{-96,-6.9,714},3.14,.18},{{-106,65,843},3.11,-.39},
            {{-96,-8.02734375,708.5},0,-std::atan2(4.,.5)}};
        w=views[mark-30];
        if(!free(w.eye)) {
            w.eye.y=supportHeight(w.eye.x,w.eye.z)+2.4;
        }
        exact=false;diagnostic=0;
        break;
    }
    case 20:case 21:case 22:case 23:case 24:case 25:case 26:case 27: {
        static constexpr Walker poses[]{
            {{-96,-6.8,553.5},0,.18},{{-116,12,545},.64,-.42},
            {{-96,-6.8,559.5},0,-.82},{{-96,-6.6,560},1.32,.47},
            {{-96,-6.6,568},0,.15},{{-96,-6.4,583.5},.26,.88},
            {{-96,19,646},3.14,-.26},{{-96,63,774},3.14,-.32}};
        w=poses[mark-20];
        if(!free(w.eye)) {
            w.eye.y=supportHeight(w.eye.x,w.eye.z)+2.4;
        }
        exact=section=false;
        diagnostic=0;
        break;
    }
    case 2:w={ground.entrance(),0,-.29};break;
    case 3:case 4:
        // Outdoor tours leave the inspection lamp off. Give the two
        // underground shortcuts a readable first frame, keeping L manual.
        torch=mark==3?2:1;
        w=mark==3?Walker{ground.chamber(),.56,-.16}:Walker{ground.oreView(),0,0};
        break;
    case 5:w={ground.chamber(),0,0};section=true;break;
    case 6:w={{-210,415,-1060},-.09,-.41};break;
    case 7:w={{-205.5,62,-17},0,-std::atan2(9.,2.5)};exact=true;diagnostic=0;break;
    case 8:w={{-74.5,ground.surface(-75,-197)+2.4,-196.5},-.143,-.154};break;
    case 9:w={{-109.5,ground.surface(-110,610)+2.4,610.5},-.45,-.30};break;
    case 0:w={{-198.9,54.35,-18.9},-1.015,-.39};exact=true;diagnostic=0;break;
    case 10:w={{-201.5,57,-16.5},0,-std::atan2(6.,2.)};exact=true;diagnostic=0;break;
    case 17:case 18:case 19: {
        namespace site=terrain_air_site;
        if(!air)wind(site::wind);
        Vec position=mark==17?site::outside:mark==18?site::eye:Vec{-255.5,43.5,1269.05};
        auto dir=site::aim-position;
        // From underneath, look through the underside of the opening.
        if(mark==19)dir.y-=.5;
        w={position,std::atan2(dir.x,dir.z),std::atan2(dir.y,std::hypot(dir.x,dir.z))};
        exact=true;
        diagnostic=0;
        break;
    }
    case 14:case 15:case 16: {
        Vec centre=mark==14?Vec{-882.2,46.8,20.5}:mark==15?Vec{-881.5,46,25.5}:Vec{-880.5,47,18.1};
        Vec offset=mark==14?Vec{1.9,15.5,.24}:mark==15?Vec{-2.7,7.5,4.6}:Vec{.03,5.9,2.3};
        if(mark==16 && ground.surface(-881,21)<=47) {
            centre.y=46.7;
            offset={.09,.91,3.73};
        }
        w={centre+offset,std::atan2(-offset.x,-offset.z),-std::atan2(offset.y,std::hypot(offset.x,offset.z))};
        selectReach=true;selectLakes=false;exact=true;diagnostic=0;
        break;
    }
    case 11:case 12:case 13: {
        // The narrow crest, its alternate cut, and the receiving bed.
        double x=mark==12?292.5:291.5,z=mark==11?266.5:267.5;
        w={{x+4.4,59.6,z+3.3},std::atan2(-4.,-3.),-std::atan2(mark==13?9.6:8.6,5.5)};
        selectReach=false;selectLakes=true;exact=true;diagnostic=0;
        break;
    }
    default:w={ground.overlook(),-.143,-.154};break;
    }
}
bool Terrain::inspectRim(const Walker &w) const {
    return exact && !section && length(w.eye-Vec{-208,52,-16})<19;
}
bool Terrain::waterView(const Walker &w) const {
    return water && (water->site()==reach::site ? atReach(w) : water->site()==lakes ? atLakes(w) :
                     !section && length(w.eye-Vec{-205,52,-15})<30);
}
bool Terrain::atLakes(const Walker &w) const {
    return !section && length(w.eye-Vec{291,50,267})<30;
}
bool Terrain::atReach(const Walker &w) const {
    return !section && length(w.eye-Vec{-881,47,21})<30;
}
bool Terrain::atWind(const Walker &w) const {
    return air && !section && length(w.eye-terrain_air_site::aim)<22;
}
void Terrain::wind(Vec target) {
    if(!air)air.emplace(ground,terrain_air_site::bounds);
    air->setWind(target);
}
bool Terrain::transfer(std::span<const Cell> cells,bool returning) {
    if(uplands)for(auto [x,y,z]:cells)if(eastern({x+.5,y+.5,z+.5}))return false;
    if(returning && lantern)for(auto c:cells) {
        if(parcelAddress(*lantern)==c)return false;
    }
    auto edit=[&](Geology &g,std::optional<TerrainWater> &liquid) {
        if(liquid) {
            if(cells.size()==1)return liquid->edit(g,g.revision(),cells.front(),returning);
            return liquid->editBatch(g,g.revision(),cells,returning);
        }
        if(cells.size()!=1)return false;
        auto [x,y,z]=cells.front();
        return returning?g.replace(x,y,z):g.dig(x,y,z);
    };
    if(!air && !gallery)return edit(ground,water);
    // The air snapshot shares immutable projection data across unrelated
    // edits. Accept the changed bed and projection together, or neither.
    auto land=ground;
    auto wet=water;
    auto draft=air;
    auto cave=gallery;
    if(!edit(land,wet) || (draft && !draft->sync(land)) || (cave && !cave->sync(land)))return false;
    gallery=std::move(cave);
    ground=std::move(land);
    water=std::move(wet);
    air=std::move(draft);
    return true;
}
const char *Terrain::earthworks(const Walker &w,reach::Plan plan) {
    if(!atReach(w) || !water || water->site()!=reach::site)return "Z Visit ridge    F Fill upper pool first";
    auto [x,y,z]=reach::dam;
    int bed=ground.surface(x,z);
    bool returning=plan==reach::Plan::barrier && bed==y;
    if(plan!=reach::Plan::channel && ground.surface(-881,17)>48)return "Space   Open the reach first";
    if(plan==reach::Plan::barrier && !returning && bed!=y+2)return "Space   Finish the main cut first";
    auto work=reach::work(ground,plan,returning);
    if(work.empty())return "Cut already open";
    auto staged=cuts;
    staged.reserve(Geology::editLimit);
    for(auto c:work) {
        if(returning) {
            if(std::floor(w.eye.x)==c[0] && std::floor(w.eye.y)==c[1] && std::floor(w.eye.z)==c[2])
                return "Move outside the dam";
            if(!std::erase(staged,c))return "Original parcel unavailable";
        } else staged.push_back(c);
    }
    if(!transfer(work,returning))return "Work rejected   Check water, light and stock";
    cuts.swap(staged);
    for(auto c:work)invalidate(c);
    waterDirty=true;
    return returning?"Raised dam with original stone":plan==reach::Plan::bypass?
           "Opened a parallel cut":"Opened channel   Rock moved to stock";
}
const char *Terrain::pump(double kg,bool south) {
    if(!kg) {
        if(water && (water->recover(water->command()) || water->balance().supply>=water->capacityKg()-1.e-7)) {
            water.reset();
            waterDirty=true;
            return "All water recovered to supply";
        }
        return "Supply is full";
    }
    auto selected=selectReach?reach::site:selectLakes?lakes:river;
    if(water && water->site()!=selected)
        return "Other site active   T Recover before switching";
    if(south && !selected.receiver)return "J Twin pools or Z Ridge first";
    auto port=south?TerrainWater::Port::receiver:TerrainWater::Port::source;
    if(!water) {
        if(kg<0)return "Basin empty";
        TerrainWater trial(ground,selected);
        if(!trial.transfer(0,kg,port))return "No room at inlet";
        water=std::move(trial);
    } else if(!water->transfer(water->command(),kg,port))
        return kg>0?"Full or supply empty   T Recover all":"No water at inlet";
    waterDirty=true;
    return kg>0?"Filled from reserve":"Returned to reserve";
}
void Terrain::advance(bool single) {
    if(limestone && !limestonePaused)limestone->advance();
    if(paused && !single)return;
    if(!timber.logs().empty())timber.tick(*this);
    if(timber.foliage.persistent())timber.foliage.tick(*this);
    if(uplands)uplands->advance();
    // A retired district cannot receive edits. Its certified relationships
    // remain usable independently of the camera and GPU residency.
    if(chamberLiquid && (!district || chamberLiquid->current(*district)))chamberLiquid->advance();
    if(air)air->advance();
    if(gallery)gallery->advance();
    if(!water)return;
    waterDirty|=water->active();
    water->advance();
}
void Terrain::toggleSection(Walker &w) {
    follow=false;
    section=!section;
    if(!section && beforeSlice && eastern(beforeSlice->eye))uplands->admit(ground);
    if(section) {
        if(eastern(w.eye)) {
            beforeSlice=w;
            if(tarns(w.eye))w.eye=uplands->water().saddle();
            else if(atFork(w.eye) && uplands->connected() && w.eye.x>936)
                w.eye={968.,96.,988.};
            else if(atFork(w.eye)) {
                using F=Uplands::Fork;
                auto &reach=*uplands->fork();
                constexpr unsigned row=F::gate-1;
                w.eye={reach.centerX(row),reach.bottom(row)+.6,F::z0+F::pitch*(.5+row)};
            }
            else w.eye.y=uplands->top(w.eye.x,w.eye.z);
            w.yaw=w.pitch=0;
            return;
        }
        if(chamberView(w.eye)) {
            beforeSlice=w;
            centreChamber(w,false);
            return;
        }
        sideSlice=nearOutcrop(w.eye) && district->overlapping();
        if(nearOutcrop(w.eye) && !district->scars().empty()) {
            beforeSlice=w;
            auto b=district->scars().back();
            w.eye=(b.lo+b.hi)*.5;
            chiselLevel=unsigned(std::ilogb(.5/(b.hi.x-b.lo.x)));
        }
        w.pitch=w.yaw=0;
    } else if(beforeSlice && free(beforeSlice->eye)) {
        w=*beforeSlice;
        if(chamberLiquid && chamberView(w.eye) && w.eye==Vec{-104.45,-8.25,630.625}) {
            w.eye.y=-7.84;
            w.pitch=-.24;
        }
        beforeSlice.reset();
    } else if(!free(w.eye)) {
        w.eye.y=supportHeight(w.eye.x,w.eye.z)+2.4;
    }
}
std::optional<Strata::Column> Terrain::profile(Vec p) const {
    if(eastern(p) && uplands->live()) {
        double h=uplands->top(p.x,p.z);
        auto m=uplands->material({p.x,h-.01,p.z});
        return Strata::Column{h,h,h,m,m};
    }
    int side=formations::BasinSite::side(p);
    if(side>=0 && district)return district->regions[side].column(p.x,p.z);
    return layers?layers->column(p.x,p.z):std::nullopt;
}
bool Terrain::followFormation(Vec previous,Vec &p,int steps) const {
    auto a=profile(previous), b=profile(p);
    if(!a && !b)return followGround(ground,previous,p,steps,[&](Vec q){
        return ground.riverlands()?skin(q.x,q.z).shift():0.;
    });
    // Stay in the connected void. An underpass and a path across its
    // crown can have the same horizontal coordinates.
    struct Space {double floor,ceiling;};
    auto band=[&](auto col,Vec point,bool under) {
        if(!col)return Space{supportHeight(point.x,point.z),560.};
        if(district && previous.y>=0) {
            auto h=district->passage.clearance(point,district->open());
            auto sill=district->passage.floorAt(point);
            if(h>0 && previous.y<std::max(6.,sill+h) && col->height()>0)return Space{sill,sill+h};
        }
        if(under)return Space{col->ground,col->soffit};
        if(district && !district->scars().empty() && nearOutcrop(point)) {
            // Find the connected air interval at the previous eye
            // height, or follow the top if the path is outside a cut.
            auto floor=col->height();
            Vec test{point.x,previous.y,point.z};
            double low=district->vacant(test)?std::min(previous.y,floor):floor;
            double high=low;
            bool changed;
            do {
                changed=false;
                Box scan{{point.x,low-.000001,point.z},{point.x,high,point.z}};
                auto extend=[&](const auto &boxes,bool ramp) {
                    for(auto b:boxes) {
                        if(ramp)b.lo.y=CutRamp::floor(b,point.z);
                        if(!b.contains({point.x,b.lo.y,point.z}) || b.hi.y<low || b.lo.y>high)continue;
                        if(b.lo.y<low){low=b.lo.y;changed=true;}
                        if(b.hi.y>high){high=b.hi.y;changed=true;}
                    }
                };
                district->voids().visit(scan,[&](const auto &boxes){extend(boxes,false);});
                district->voids().visitRamps(scan,[&](const auto &boxes){extend(boxes,true);});
            } while(changed);
            return Space{low,high>=floor?560.:high};
        }
        return Space{col->height(),560.};
    };
    bool below=a && a->roof() && previous.y<a->soffit;
    auto here=band(a,previous,below);
    auto next=band(b,p,b && b->roof() && (below || ((!a || !a->roof()) && previous.y<b->crest)));
    double low=std::max(here.floor,next.floor),high=std::min(here.ceiling,next.ceiling);
    if(high-low<.8 || next.floor>here.floor+3.)return false;
    double error=std::clamp(next.floor+2.4,low+.4,high-.4)-previous.y;
    double limit=std::clamp(.023*std::abs(error),.095,1.)/steps;
    p.y=previous.y+std::clamp(error*(1.-std::pow(.77,1./steps)),-limit,limit);
    if(previous.y<low+.25 || previous.y>high-.25) {p.x=previous.x;p.z=previous.z;}
    return true;
}
void Terrain::move(Walker &w,double ahead,double sideward,double up,double speed) const {
    if(section) w.yaw=w.pitch=0;
    Vec delta{std::sin(w.yaw)*ahead+std::cos(w.yaw)*sideward,up,
              std::cos(w.yaw)*ahead-std::sin(w.yaw)*sideward};
    if(section && sideSlice && nearOutcrop(w.eye))delta={-ahead,up,sideward};
    if(!follow && !section) delta=delta+(w.forward()-Vec{std::sin(w.yaw),0,std::cos(w.yaw)})*ahead;
    if(length(delta)>1.) delta=delta*(1/length(delta));
    int steps=std::max(1,int(std::ceil(speed/.23)));
    for(int i=0;i<steps;++i) {
        auto p=w.eye+delta*(speed/steps);
        bool local=eastern(p) || eastern(w.eye) || (layers && nearFormation(p) && w.eye.y>=-12) ||
                   (district && std::abs(p.x+96)<66 && std::abs(p.z-672)<66 && w.eye.y>=-18);
        if(follow && !((local || ground.riverlands())?followFormation(w.eye,p,steps):followGround(ground,w.eye,p,steps)))break;
        if(section) {
            p.x=std::clamp(p.x,-1999.,1999.);p.z=std::clamp(p.z,-1999.,1999.);
            p.y=std::clamp(p.y,1.-ground.depth(),395.);
            w.eye=p;
        } else if(free(p)) {
            // A legal endpoint can be on the opposite side of a thin roof.
            auto d=p-w.eye;
            if(!follow && uplands && uplands->first(w.eye,d,length(d)>0?1.:0.))break;
            if(!follow && ground.riverlands() && length(d)>1.e-9 && !eastern(p) &&
               skinRay(w.eye,d,1.,Picking::reuse))break;
            if(local && length(d)>1.e-9 && shapedRay(w.eye,d,length(d)))break;
            w.eye=p;
        }
    }
}
std::optional<Terrain::Target> Terrain::shapedRay(Vec eye,Vec d,double reach) const {
    if(!layers)return {};
    std::optional<Target> best;
    if(auto q=layers->first(eye,d,reach))best=Target{{},q->face.rock,q->metres,q};
    if(!district || std::abs(eye.x+96)>64+reach || std::abs(eye.z-672)>64+reach)return best;
    auto &site=*district;
    auto step=d*(1.e-7/length(d));
    auto accept=[&](Vec p){
        if(site.passage.inside(p,site.open()))return false;
        if(site.scars().empty() || !nearOutcrop(p))return true;
        return !site.vacant(Geology::solid(site.regions[0].sample(p+step))?p+step:p-step);
    };
    for(int i=0;i<2;++i) {
        auto q=site.regions[i].first(eye,d,reach,accept);
        if(q && (!best || q->metres<best->metres))best=Target{{},q->face.rock,q->metres,q,i};
    }
    auto rock=[&](Vec p){return Geology::solid(site.sample(p));};
    if(auto t=formations::Outcrop::first(site.voids(),eye,d,reach,rock);
        t && (!best || *t<best->metres)) {
        auto p=eye+d*((*t+1.e-7)/length(d));
        best=Target{{},site.sample(p),*t,{},0};
    }
    auto t=site.passage.first(eye,d,reach,site.open(),rock);
    if(t && (!best || *t<best->metres)) {
        Vec p=eye+d*((*t+.000001)/length(d));
        return Target{{},site.sample(p),*t,{},formations::BasinSite::side(p),true};
    }
    return best;
}
int Terrain::localRegion(const Walker &w,const std::optional<Target> &hit) const {
    if(!district || (hit && hit->region==2))return -1;
    return hit && !section?hit->region:formations::BasinSite::side(w.eye);
}
void Terrain::basinChanged(unsigned i,unsigned knot) {
    if(dirtyBasin[i])fullBasin=true;
    dirtyBasin[i]=knot;
    if(dirtyBasin[0] && dirtyBasin[1]) {
        auto &a=district->regions[0].layout();
        auto nx=a.x.size();
        // Avoid overlapping Vulkan copy destinations on the shared row.
        if(*dirtyBasin[0]/nx+2==a.z.size() && *dirtyBasin[1]/nx==1 &&
           std::abs(int(*dirtyBasin[0]%nx)-int(*dirtyBasin[1]%nx))<3)fullBasin=true;
    }
}
// Pick the first occupied unit cell along the crosshair ray. Half-open ties
// enter all crossing axes together. Unknown coverage ends the query.
std::optional<Terrain::Target> Terrain::target(const Walker &w,Picking mode) const {
    Cell cell{};
    Vec d=w.forward();
    auto easternHit=[&]() -> std::optional<Target> {
        auto q=section?std::optional<double>{0.}:uplands->first(w.eye,d,14.);
        if(q) {
            auto p=w.eye+d*(*q);
            // At the exclusive high edge, classify the face from inside
            // the sheet, without changing the distance returned to the caller.
            using Map=Uplands::Map;
            auto inside=[](double x,double lo){return std::clamp(x,lo,std::nextafter(lo+Map::edge,lo));};
            p.x=inside(p.x,Map::x0);
            p.z=inside(p.z,Map::z0);
            auto m=materialAt(p-Vec{0,.00001,0});
            if(Geology::solid(m))return Target{{},m,*q,{},2};
        }
        return {};
    };
    bool checkedEast=eastern(w.eye);
    if(checkedEast) {
        if(!uplands->live())return {};
        auto hit=easternHit();
        if(hit || section || eastern(w.eye+d*14.))return hit;
    }
    auto shaped=section?std::nullopt:shapedRay(w.eye,d,14.);
    if(ground.riverlands()) {
        if(section && !checkedEast) {
            if(auto r=materialAt(w.eye);Geology::solid(r))return Target{parcelAddress(w.eye),r,0.};
            return {};
        }
        if(auto hit=skinRay(w.eye,d,14.,mode);hit && (!shaped || hit->metres<shaped->metres))
            shaped=hit;
    }
    std::array<double,3> next{};
    for(int a=0;a<3;++a) {
        cell[a]=int(std::floor(w.eye[a]));
        next[a]=std::abs(d[a])<1.e-12?1.e9:(cell[a]+(d[a]>0)-w.eye[a])/d[a];
    }
    double t=0;
    while(t<=14.) {
        if(shaped && shaped->metres<=t+1.e-10)return shaped;
        Vec centre{cell[0]+.5,cell[1]+.5,cell[2]+.5};
        if(eastern(centre)) {
            if(!checkedEast) {
                if(!uplands->live())return {};
                if(auto hit=easternHit())return hit;
                checkedEast=true;
            }
        } else {
            int side=hasBasin()?formations::BasinSite::side(centre):-1;
            if(side>=0 && !district)return {};
            bool chart=side>=0 || (layers && cell[1]>=-12 && layers->column(centre.x,centre.z));
            if(chart && section) {
                auto rock=materialAt(w.eye);
                if(Geology::solid(rock))return Target{cell,rock,0.};
                return {};
            }
            if(chart && t>0 && !profile(w.eye+d*(t-.000001))) {
                auto rock=materialAt(w.eye+d*(t+.000001));
                if(Geology::solid(rock))return Target{cell,rock,t,Strata::Pick{t,{{},rock,0,Strata::edge,{}},0},side};
            }
            // Only the unit-cell provider may reuse the exact CPU material word.
            // Missing, aliased and dirty pages all fall through without admission.
            Rock r=Rock::air;
            if(!chart && !ground.riverlands()) {
                r=mode==Picking::reuse?preparedCell(cell):Rock::unknown;
                if(r==Rock::unknown)r=ground.sample(cell[0],cell[1],cell[2]);
            }
            if(r==Rock::unknown) break;
            if(Geology::solid(r)) return Target{cell,r,t};
            if(section) break;
        }
        t=std::min({next[0],next[1],next[2]});
        for(int a=0;a<3;++a) if(next[a]==t) {
            cell[a]+=d[a]>0?1:-1;
            next[a]+=1/std::abs(d[a]);
        }
    }
    return shaped;
}
void Terrain::invalidate(Cell c) {
    auto &p=pages[slot(c[0],c[2])];
    if(p.ready && p.x==base(c[0]) && p.z==base(c[2]) && c[1]>=p.low && c[1]<p.low+height)
        p.dirty|=1u<<(ring(c[1])/slab);
}
bool Terrain::atWall(Vec p) const {
    return district && !section && !district->legacy() && p.y>=0 && p.y<6 && district->passage.spans(p);
}
std::optional<Strata::Pocket> Terrain::hollowMeasure() const {
    if(!district)return {};
    auto &chart=district->regions[1];
    if(pocketRevision!=chart.revision()) {
        pocket=chart.pocket(-96,709);
        pocketRevision=chart.revision();
    }
    return pocket;
}
const char *Terrain::adjust(Adjust a) {
    if(!district || district->legacy() || district->open())return "Restore the wall before changing the cut";
    auto next=draft;
    switch(a) {
    case Adjust::narrower: --next.width;break;
    case Adjust::wider: ++next.width;break;
    case Adjust::lower: --next.height;break;
    case Adjust::higher: ++next.height;break;
    case Adjust::sill: next.lip=(next.lip+1)%5;break;
    case Adjust::crown: next.round=!next.round;break;
    }
    if(!next.valid())return "Tool limit reached";
    draft=next;
    dirtyProfile=true;
    return "";
}
std::optional<formations::BasinCut> Terrain::aimedCut(const Walker &w,const std::optional<Target> &hit) const {
    if(!district || district->open() || section || !hit || !hit->passage)return {};
    auto &p=district->passage;
    auto v=w.eye+w.forward()*hit->metres-p.origin;
    if(std::abs(std::abs(v.x)-p.web)>1.e-5 || v.x*w.forward().x>=0)return {};
    if(district->legacy()) {
        if(!p.inside(w.eye+w.forward()*(hit->metres+.000001),true))return {};
        return formations::BasinCut{};
    }
    auto next=draft;
    next.shift=std::clamp(int(std::round(v.z*8)),-next.reach(),next.reach());
    return next;
}
std::optional<Box> Terrain::aimedCell(const Walker &w,const std::optional<Target> &hit) const {
    if(section || !district || !district->outcrop() || !hit || hit->region!=0)return {};
    auto p=w.eye+w.forward()*(hit->metres+1.e-7);
    if(!formations::Outcrop::bounds.contains(p))return {};
    if(centeredChisel && district->overlapping())return formations::Outcrop::centered(p,chiselSize());
    return formations::Outcrop::cell(p,chiselSize());
}
bool Terrain::carve(Box box,bool wedge) {
    using Tool=formations::Outcrop;
    if(!district || district->scars().size()>=Tool::playLimit)return false;
    if(chamberLiquid) {
        if(!chamberLiquid->edit(*district,box,wedge,false))return false;
    } else if(!district->carve(district->generation(),box,Tool::boxLimit,wedge))return false;
    dirtyChips=true;
    if(survey)survey->update(*district,stage(),box);
    return true;
}
const char *Terrain::excavate(const Walker &w) {
    if(tarns(w.eye))return uplands->outlet(false,w.eye,lantern)?
        "Pass lowered 500 mm    Soil recovered":"No further supported cut";
    if(eastern(w.eye)) {
        auto hit=target(w);
        if(!hit || section)return "Aim at ground within 14 m";
        if(hit->region!=2)return "Cross the boundary before digging";
        return uplands->grade(w.eye+w.forward()*hit->metres,false);
    }
    if(chamberView(w.eye))
        return carve(formations::Chamber::tool,wedgeChisel)?"":"No new cut    Y Change tool    R Undo";
    if(section) return "Return to a 3D view to dig";
    auto hit=target(w);
    if(!hit) return "Aim at rock within 14 m";
    if(hit->region==2)return "Cross the boundary before grading";
    if(hit->passage) {
        auto plan=aimedCut(w,hit);
        if(!plan)return "Aim at the thin wall between the galleries";
        auto &site=*district;
        if(!site.excavate(site.generation(),*plan))return "Opening rejected";
        if(chamberLiquid)records::valid(chamberLiquid->requalify(site));
        dirtyProfile|=plan->shift!=0;
        return "Passage open    R Return wall from outside the cut";
    }
    if(hit->region>=0) {
        if(auto box=aimedCell(w,hit)) {
            using Tool=formations::Outcrop;
            if(district->scars().size()>=std::min(Tool::playLimit,district->strokeLimit()))
                return "Chisel history full    R Restore last cut";
            if(!Tool::valid(*box,district->overlapping()))return "Tool crosses the rim    [ Smaller chisel";
            if(!carve(*box,wedgeChisel)) {
                if(chamberLiquid && volume(intersection(*box,formations::ChamberWater::guard)))
                    return "Water experiment protected    PgDn K to recover";
                if(!district->overlapping())return "Earlier survey    Overlapping cut";
                return district->preview(*box,wedgeChisel)?"Too many separate voids    R Restore":"No new rock inside the tool";
            }
            if(wedgeChisel)return "Wedge carved    C Side section    R Restore";
            return "Carved rock    X Deeper    R Restore";
        }
        if(!hit->shaped || usingChisel(w,hit))return "Aim inside the outcrop";
        auto &s=district->regions[hit->region];
        auto &q=hit->shaped.value();
        if(district->protectedKnot(hit->region,q.knot) || !s.dig(s.revision(),q.knot,q.face.part))
            return "Protected rim, crossing or roof    Move along the path";
        basinChanged(hit->region,q.knot);
        if(chamberLiquid && !hit->region)records::valid(chamberLiquid->requalify(*district));
        return "Cut    Recovered rock by layer";
    }
    if(hit->shaped) {
        auto &pick=*hit->shaped;
        if(!layers->dig(layers->revision(),pick.knot,pick.face.part))
            return "Cut blocked   Preserve the rim, roof or base";
        chartChanged(pick.knot);
        return "Shaped cut    Recovered material in local stock";
    }
    if(!transfer({&hit->cell,1},false))return "Cut rejected   Check bed or stock";
    waterDirty=true;
    cuts.push_back(hit->cell);
    invalidate(hit->cell);
    return "Moved one cubic metre to stock";
}
bool Terrain::localStock(const Walker &w,const std::optional<Target> &hit) const {
    if(!layers || localRegion(w,hit)>=0)return false;
    if(hit && !section)return hit->shaped.has_value();
    return w.eye.y>=layers->layout().bottom && layers->column(w.eye.x,w.eye.z).has_value();
}
const char *Terrain::replace(const Walker &w) {
    if(tarns(w.eye))return uplands->outlet(true,section && beforeSlice?beforeSlice->eye:w.eye,lantern)?
        "Restored one layer":"Return blocked    Check cuts, water or clearance";
    if(eastern(w.eye)) {
        auto p=uplands->last();
        if(!p)return "No grade to restore";
        auto blocked=[&](Vec q){return std::abs(q.x-p->x)<=4 && std::abs(q.z-p->z)<=4 &&
                                       q.y<uplands->top(q.x,q.z)+.25;};
        if(blocked(section && beforeSlice?beforeSlice->eye:w.eye) || (lantern && blocked(*lantern)))
            return "Move away from the cut";
        return uplands->grade(*p,true);
    }
    auto hit=target(w);
    if(hit && hit->region==2)return "Cross the boundary before restoring a grade";
    if(usingChisel(w,hit)) {
        if(district->scars().empty())return "No chisel cuts to restore";
        auto last=district->scars().back();
        if(chamberView(w.eye) && !formations::ChamberWater::pinned(last))
            return "Use Del for the full cut history";
        auto blocked=[&](Vec p){return district->restores(p);};
        if((!section && blocked(w.eye)) || (section && beforeSlice && blocked(beforeSlice->eye)) ||
           (lantern && blocked(*lantern)))return "Clear the cut and light first";
        if(chamberLiquid) {
            if(!chamberLiquid->edit(*district,last,false,true))
                return "Return blocked    Drain water or recover with PgDn K";
        } else if(!district->mend(district->generation()))return "Return failed";
        if(survey)survey->update(*district,stage(),last);
        dirtyChips=true;
        return "Last chisel cut restored";
    }
    if(district && district->open() && w.eye.y>=0 && district->passage.spans(w.eye) && w.eye.y<6) {
        if(!district->toggle(w.eye,lantern))return "Blocked    Clear the opening and light";
        if(chamberLiquid)records::valid(chamberLiquid->requalify(*district));
        dirtyProfile|=district->opening().shift!=0;
        return "Returned original layers    Passage blocked";
    }
    if(int i=localRegion(w,hit);i>=0) {
        auto &s=district->regions[i];
        if(s.cuts().empty())return "No cuts to return on this side";
        auto trial=s;
        if(!trial.replace(trial.revision()))return "Return failed";
        auto blocked=[&](Vec p){return !district->vacant(p) && Geology::solid(trial.sample(p)) &&
              !district->passage.inside(p,district->open());};
        if((!section && blocked(w.eye)) || (lantern && blocked(*lantern)))
            return "Return blocked    Move away or remove light";
        basinChanged(i,s.cuts().back().knot);
        s=std::move(trial);
        if(chamberLiquid && !i)records::valid(chamberLiquid->requalify(*district));
        return "Returned original layers";
    }
    if(localStock(w,hit)) {
        if(layers->cuts().empty())return "No shaped cuts to return";
        auto trial=*layers;
        if(!trial.replace(trial.revision()))return "Return failed";
        auto blocked=[&](Vec p){return Geology::solid(trial.sample(p));};
        if((!section && blocked(w.eye)) || (lantern && blocked(*lantern)))
            return "Return blocked   Move away or remove light";
        chartChanged(layers->cuts().back().knot);
        *layers=std::move(trial);
        return "Returned shaped stone";
    }
    if(cuts.empty()) return "Stock is empty";
    auto c=cuts.back();
    if(!section && parcelAddress(w.eye)==c)
        return "Move outside the cut before replacing";
    if(!transfer({&c,1},true))return "Return blocked   Check water and light placement";
    waterDirty=true;
    cuts.pop_back();
    invalidate(c);
    return "Returned last piece to its original position";
}
static constexpr unsigned withLimestone=0x43565253; // SRVC
static constexpr unsigned withLeaves=1u<<14; // SRVB sparse foliage, independent of cuts.
static constexpr unsigned withSkin=1u<<13; // Poses already use sloped Riverlands parcels.
static constexpr unsigned withHarvest=1u<<12; // Optional SRVB section for edited Riverlands only.
save::Bytes Terrain::checkpoint(const Walker &w) const {
    auto survey=landscapeRecord(w);
    if(!limestone)return survey;
    auto local=limestone->checkpoint();
    records::Writer out;
    out.put(withLimestone);
    out.put(unsigned(limestonePaused));
    out.put(unsigned(local.size()));
    out.data.insert(out.data.end(),local.begin(),local.end());
    out.data.insert(out.data.end(),survey.begin(),survey.end());
    records::seal(out,save::Budget::largeField);
    return std::move(out.data);
}
save::Bytes Terrain::landscapeRecord(const Walker &w) const {
    auto prior=districtRecord(w);
    if(!uplands)return prior;
    records::Writer out;
    // SRV9 couples the western recipe with the connected eastern reach.
    out.put(uplands->divided()?0x42565253:ground.organic()?0x41565253:uplands->connected()?0x39565253:uplands->fork()?0x38565253:0x37565253);
    if(uplands->divided())out.put(unsigned(uplands->profile()));
    bool bookmark=section && beforeSlice && eastern(beforeSlice->eye);
    out.put(unsigned(paused)|(landmark>=54 && eastern(w.eye)?(landmark-53)<<1:0)|
            (bookmark?256u:0u)|(gallery?(512u|(unsigned(torch)<<10)):0u)|
            (timber.foliage.persistent()?withLeaves:0u)|(timber.revision()?withHarvest:0u)|(ground.riverlands()?withSkin:0u));
    if(bookmark) {
        out.vec(beforeSlice->eye);
        out.real(beforeSlice->yaw);out.real(beforeSlice->pitch);
    }
    if(gallery){
        auto gas=gallery->checkpoint(ground);
        out.put(unsigned(gas.size()));
        out.data.insert(out.data.end(),gas.begin(),gas.end());
    }
    if(timber.revision())timber.write(out,ground.regionSeed());
    if(timber.foliage.persistent())timber.foliage.write(out);
    auto region=uplands->checkpoint();
    out.put(unsigned(region.size()));
    out.data.insert(out.data.end(),region.begin(),region.end());
    out.data.insert(out.data.end(),prior.begin(),prior.end());
    records::seal(out,save::Budget::largeField);
    return std::move(out.data);
}
save::Bytes Terrain::districtRecord(const Walker &w) const {
    auto survey=surveyRecord(w);
    if(!layers)return survey;
    records::Writer out;
    out.put(0x34565253); // SRV4 binds the existing survey and the authored GEO2 revision.
    auto rock=layers->checkpoint();
    out.put(unsigned(rock.size()));
    out.data.insert(out.data.end(),rock.begin(),rock.end());
    out.data.insert(out.data.end(),survey.begin(),survey.end());
    records::seal(out);
    if(!hasBasin())return std::move(out.data);
    records::Writer bundle;
    bundle.put(0x35565253); // SRV5 adds the paired district to SRV4.
    auto bytes=district?district->checkpoint():archive;
    bundle.put(unsigned(bytes.size()));
    bundle.data.insert(bundle.data.end(),bytes.begin(),bytes.end());
    bundle.data.insert(bundle.data.end(),out.data.begin(),out.data.end());
    records::seal(bundle);
    if(!chamberLiquid)return std::move(bundle.data);
    records::valid(!district || chamberLiquid->current(*district));
    // SRV6 wraps an unchanged SRV5. The outer checksum binds both
    // participants and the clock even when the chart is archived.
    records::Writer wet;
    wet.put(0x36565253);
    bool chamber=chamberView(w.eye);
    wet.put(unsigned(paused) | (chamber?2u|unsigned(sideSlice)<<2|unsigned(wedgeChisel)<<3|unsigned(section)<<4:0));
    if(chamber && section) {
        records::valid(beforeSlice.has_value());
        wet.vec(beforeSlice->eye);
        wet.real(beforeSlice->yaw);wet.real(beforeSlice->pitch);
    }
    wet.put(records::checksum(bytes));
    auto state=chamberLiquid->checkpoint();
    wet.put(unsigned(state.size()));
    wet.data.insert(wet.data.end(),state.begin(),state.end());
    wet.data.insert(wet.data.end(),bundle.data.begin(),bundle.data.end());
    records::seal(wet);
    return std::move(wet.data);
}
save::Bytes Terrain::surveyRecord(const Walker &w) const {
    records::Writer out;
    out.put(0x31565253); // SRV1
    out.vec(w.eye);out.real(w.yaw);out.real(w.pitch);
    out.put(section);out.put(unsigned(cuts.size()));
    for(auto c:cuts) for(int axis:c) out.put(std::bit_cast<uint32_t>(axis));
    auto bytes=ground.checkpoint();
    out.data.insert(out.data.end(),bytes.begin(),bytes.end());
    records::seal(out);
    bool extended=air || lantern;
    if(!water && !extended)return std::move(out.data);
    records::Writer joint;
    joint.put(extended?0x33565253:0x32565253); // SRV3 adds sized participants to SRV2
    joint.put(unsigned(paused)+2*unsigned(ledger));
    joint.put(unsigned(out.data.size()));
    joint.data.insert(joint.data.end(),out.data.begin(),out.data.end());
    if(extended) {
        joint.put(lantern.has_value());
        if(lantern)joint.vec(*lantern);
        auto atmosphere=air?air->checkpoint(ground):save::Bytes{};
        joint.put(unsigned(atmosphere.size()));
        joint.data.insert(joint.data.end(),atmosphere.begin(),atmosphere.end());
    }
    auto wet=water?water->checkpoint(ground):save::Bytes{};
    joint.data.insert(joint.data.end(),wet.begin(),wet.end());
    records::seal(joint);
    return std::move(joint.data);
}
Terrain Terrain::restore(records::View bytes,Walker &camera) {
    auto r=records::openChecked(bytes,save::Budget::largeField);
    auto tag=r.get();
    std::optional<examples::RockSite> pools;
    bool pausedPools=false;
    if(tag==withLimestone) {
        unsigned pause=r.get();
        records::valid(pause<=1);
        pausedPools=pause!=0;
        pools=examples::RockSite::restore(r.take(r.get()));
        r=records::openChecked(r.rest,save::Budget::largeField);
        tag=r.get();
        records::valid(tag!=withLimestone);
    }
    records::View east,galleryData,harvestData,leafData;
    unsigned eastControl=0,galleryLamp=0;
    bool skinPose=false;
    std::optional<Walker> easternReturn;
    const bool divided=tag==0x42565253; // SRVB
    unsigned profile=divided?r.get():0;
    records::valid(!divided || (profile>0 && profile<=unsigned(Uplands::Recipe::wild)));
    const bool organic=divided || tag==0x41565253; // SRVA
    const bool connected=organic || tag==0x39565253;
    const bool regional=connected || tag==0x38565253;
    if(tag==0x37565253 || regional) {
        eastControl=r.get();
        skinPose=(eastControl&withSkin)!=0;
        eastControl&=~withSkin;
        if(eastControl&256) {
            easternReturn=Walker{r.vec(),r.real(),r.real()};
            eastControl&=~256u;
        }
        if(eastControl&512u) {
            records::valid(profile==unsigned(Uplands::Recipe::wild));
            galleryData=r.take(r.get());
            records::valid(!galleryData.empty());
            galleryLamp=(eastControl>>10)&3u;
            records::valid(galleryLamp<=2);
            eastControl&=~(512u|3072u);
        }
        if(eastControl&withHarvest) {
            records::valid(profile==unsigned(Uplands::Recipe::wild));
            harvestData=r.take(r.get());
            records::valid(!harvestData.empty());
            eastControl&=~withHarvest;
        }
        if(eastControl&withLeaves) {
            records::valid(profile==unsigned(Uplands::Recipe::wild) && skinPose);
            leafData=r.take(r.get());
            records::valid(!leafData.empty());
            eastControl&=~withLeaves;
        }
        east=r.take(r.get());
        r=records::openChecked(r.rest);
        tag=r.get();
        unsigned limit=regional?Uplands::regionalPoses+Uplands::forkPoses+(connected?Uplands::deltaPoses:0):Uplands::poses;
        records::valid(!east.empty() && (eastControl>>1)<=limit &&
                       (tag==0x35565253 || tag==0x36565253));
    }
    records::View chamber;
    unsigned stopped=0,controls=0,owner=0;
    std::optional<Walker> returnTo;
    if(tag==0x36565253) {
        controls=r.get();
        stopped=controls&1;
        records::valid(controls<32 && ((controls&2) || controls<2));
        if(controls&16)returnTo=Walker{r.vec(),r.real(),r.real()};
        owner=r.get();
        chamber=r.take(r.get());
        r=records::openChecked(r.rest);
        tag=r.get();
        records::valid(!chamber.empty() && tag==0x35565253);
    }
    records::View formation,basin;
    if(tag==0x35565253) {
        basin=r.take(r.get());
        r=records::openChecked(r.rest);
        tag=r.get();
        records::valid(!basin.empty() && tag==0x34565253);
    }
    if(tag==0x34565253) {
        formation=r.take(r.get());
        records::valid(!formation.empty());
        r=records::openChecked(r.rest);
        tag=r.get();
    }
    records::View liquid,atmosphere;
    std::optional<Vec> lamp;
    unsigned flags=0;
    if(tag==0x32565253 || tag==0x33565253) {
        flags=r.get();
        records::valid(flags<=3);
        auto dry=r.take(r.get());
        if(tag==0x33565253) {
            auto lit=r.get();
            records::valid(lit<=1);
            if(lit)lamp=r.vec();
            atmosphere=r.take(r.get());
            records::valid(lit || !atmosphere.empty());
        }
        liquid=r.rest;
        records::valid(tag==0x33565253 || !liquid.empty());
        r=records::openChecked(dry);
        tag=r.get();
    }
    records::valid(tag==0x31565253);
    Walker w{r.vec(),r.real(),r.real()};
    unsigned section=r.get(),n=r.get();
    records::valid(section<=1 && n<=Geology::editLimit && std::abs(w.pitch)<=1.48 && std::abs(w.yaw)<1e8);
    Terrain result(false);
    result.limestone=std::move(pools);
    result.limestonePaused=pausedPools;
    result.section=section!=0;
    std::set<Cell> unique;
    for(unsigned i=0;i<n;++i) {
        Cell c;
        for(auto &v:c) v=std::bit_cast<int>(r.get());
        records::valid(unique.insert(c).second);
        result.cuts.push_back(c);
    }
    auto &g=result.ground;
    g=Geology::restore(r.rest);
    records::valid(bool(g.regionSeed())==connected && organic==g.organic());
    records::valid(!g.riverlands() || profile==unsigned(Uplands::Recipe::wild));
    records::valid(g.seed()==Geology::defaultSeed && g.extent()==side && g.depth()==384 && g.count()==n);
    if(!formation.empty()) {
        result.layers=Strata::restore(formations::causeway(g),formation);
        for(auto [x,y,z]:result.cuts)
            records::valid(y< -12 || !result.layers->column(x+.5,z+.5));
    }
    if(!basin.empty()) {
        result.district=formations::BasinSite::restore(g,basin,false,true);
        if(!east.empty()) {
            records::valid(result.district->wedges());
            for(auto [x,y,z]:result.cuts)records::valid(!Uplands::contains({x+.5,y+.5,z+.5}));
            if(!galleryData.empty()) {
                result.gallery=Gallery::restore(galleryData,g);
                result.torch=galleryLamp;
            }
            result.uplands=Uplands::restore(g,east,regional,connected,Uplands::Recipe(profile));
            if(eastControl>>1) {
                records::valid(result.eastern(w.eye));
                result.landmark=53+(eastControl>>1);
            }
        }
        if(!result.district->scars().empty()) {
            auto b=result.district->scars().back();
            result.chiselLevel=unsigned(std::ilogb(.5/(b.hi.x-b.lo.x)));
            result.centeredChisel=!formations::Outcrop::valid(b);
            result.wedgeChisel=result.district->wedgeAt(result.district->scars().size()-1);
        }
        result.draft=result.district->opening();
        result.draft.shift=0;
        for(auto [x,y,z]:result.cuts)
            records::valid(formations::BasinSite::side({x+.5,y+.5,z+.5})<0);
    }
    records::valid(!skinPose || g.riverlands());
    // A WQ9 low flight or lamp could have been in legitimate air between
    // the former flat parcel and today's upward slope. Only migrate that
    // overlap and still reject any obstruction after moving.
    auto migrate=[&](Vec &p) {
        if(skinPose || !g.riverlands() || !(std::abs(p.x)<side/2 && std::abs(p.z)<side/2 &&
           p.y>=-384 && p.y<=560) || result.eastern(p) || result.profile(p) || result.free(p))return;
        if(g.sample(int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z)))==Rock::air)
            p.y+=result.skin(p.x,p.z).shift();
    };
    if(!section)migrate(w.eye);
    if(lamp)migrate(*lamp);
    records::valid(std::abs(w.eye.x)<side/2 && std::abs(w.eye.z)<side/2 && w.eye.y>=-384 &&
                   w.eye.y<=560 && (section || result.free(w.eye)));
    for(auto [x,y,z]:result.cuts)
        records::valid(g.parcel(x,y,z)!=nullptr);
    if(!liquid.empty()) {
        result.water=TerrainWater::restore(liquid,g);
        records::valid(result.water->site()==river || result.water->site()==lakes || result.water->site()==reach::site);
    }
    if(!atmosphere.empty()) {
        result.air=TerrainAir::restore(atmosphere,g);
        records::valid(result.air->bounds()==terrain_air_site::bounds);
    }
    if(lamp)records::valid(result.free(*lamp));
    result.lantern=lamp;
    result.paused=flags&1;
    if(!chamber.empty()) {
        records::valid(records::checksum(basin)==owner);
        if(!liquid.empty() || !atmosphere.empty() || lamp)records::valid(stopped==unsigned(result.paused));
        result.paused=stopped;
        result.chamberLiquid.emplace(formations::ChamberWater::restore(*result.district,chamber));
        if(controls&2) {
            records::valid(result.nearOutcrop(w.eye) && section==returnTo.has_value());
            if(returnTo)records::valid(result.free(returnTo->eye) && std::abs(returnTo->pitch)<=1.48 &&
                                       std::abs(returnTo->yaw)<1.e8);
            result.beforeSlice=returnTo;
            result.landmark=53;
            result.sideSlice=controls&4;
            result.wedgeChisel=controls&8;
            result.torch=1;
            result.survey.emplace().update(*result.district,result.stage());
        }
    }
    if(result.uplands) {
        if(!harvestData.empty()) {
            records::valid(g.riverlands());
            result.timber=Harvest::read(harvestData,g.regionSeed(),*result.stand());
        }
        if(!leafData.empty()) {
            records::valid(g.riverlands());
            auto &f=result.timber.foliage;
            f=LeafFall::read(leafData,g.regionSeed(),*result.stand(),result.timber);
            for(auto &[key,log]:result.timber.detached)log.leaves-=f.missing(key,log.pieces);
            for(auto &c:f.debris)if(c.resting)f.fit(result,c);
        }
        if(easternReturn) {
            auto &home=*easternReturn;
            records::valid(section && !result.beforeSlice && result.eastern(home.eye) && result.free(home.eye)
                           && std::abs(home.pitch)<=1.48 && std::abs(home.yaw)<1.e8);
            result.beforeSlice=home;
        }
        if(!chamber.empty() || !liquid.empty() || !atmosphere.empty() || lamp)
            records::valid(result.paused==bool(eastControl&1));
        result.paused=eastControl&1;
    }
    result.ledger=flags&2;
    result.selectLakes=result.water?result.water->site()==lakes:result.atLakes(w);
    result.selectReach=result.water?result.water->site()==reach::site:result.atReach(w);
    // Open a resumed dry-basin inspection with its physical route visible.
    result.exact=result.atLakes(w) || result.atReach(w) || result.atWind(w) || (!result.section && length(w.eye-Vec{-208,52,-16})<19);
    camera=w;
    return result;
}
}
