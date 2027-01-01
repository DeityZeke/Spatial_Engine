#include "river_mill.hpp"
#include "forest.hpp"
#include "river_workshop.hpp"
#include <algorithm>
#include <iomanip>
#include <numbers>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace clearing::shared {
namespace {
using Definition=RiverMill::Definition;
namespace fs=std::filesystem;
void require(bool condition,const char *what) {
    if(!condition) throw std::invalid_argument(what);
}
void config(const Definition &d) {
    require(d.id && d.id<=999999,"mill ID must be 1 to 999999");
    auto p=d.origin;
    require(std::abs(p.x)<=1980 && std::abs(p.z)<=1980 && std::abs(p.y)<512 &&
            p.x==std::round(p.x) && p.z==std::round(p.z),"use whole-metre Riverlands x,z coordinates");
    require(d.yaw==0 || d.yaw==std::numbers::pi/2 || d.yaw==std::numbers::pi ||
            d.yaw==3*std::numbers::pi/2,"use 0, 90, 180 or 270 degrees");
    require(d.width==.20 && d.height==1.4,"fixed gate width .20 m and tank height 1.4 m required");
    require(d.radius>=.4 && d.radius<=.92,"rotor radius must be 0.4 to 0.92 m");
    require(d.inertia>=1 && d.inertia<=12,"rotor inertia must be 1 to 12 kg m2");
    require(d.area>=1 && d.area<=2.25,"tank area must be 1 to 2.25 m2");
    require(d.upstreamKg>d.downstreamKg && d.downstreamKg>=0 &&
            d.upstreamKg<=1000*d.area*d.height,"check positive initial head and tank capacity in kg");
    require(d.loadNm>=1 && d.loadNm<=60 && d.brakeNm>=1 && d.brakeNm<=200,
            "load must be 1 to 60 Nm and brake 1 to 200 Nm");
    require(d.slots>=60 && d.slots<=360,"race delay must be 60 to 360 intervals at 240 Hz");
}
double support(Terrain &t,const Definition &d) {
    const auto &g=t.world();
    require(g.regionSeed()==3701 && g.riverlands(),"requires original Riverlands seed 3701");
    auto b=RiverMill::bounds(d);
    for(auto c:t.removed())
        require(c[0]<b.lo.x || c[0]>=b.hi.x || c[2]<b.lo.z || c[2]>=b.hi.z,
                "excavation below mill apron");
    double top=-512,base=512;
    for(int z=int(b.lo.z);z<int(b.hi.z);++z)for(int x=int(b.lo.x);x<int(b.hi.x);++x) {
        double y=g.surface(x,z);
        require(y>48 && Geology::solid(g.sample(x,int(y)-1,z)),"dry bearing surface required");
        for(double level:{y,g.relief(x+.5,z+.5)}) {
            base=std::min(base,level);
            top=std::max(top,level);
        }
    }
    double y=std::ceil(8*top)/8+.125;
    require(y-base<=1.5,"terrain relief exceeds 1.5 m foundation");
    const auto &p=d.origin;
    auto trees=t.stand();
    require(bool(trees),"missing stand for placement check");
    for(auto &tree:trees->trees) if(tree.species<forest::reed) {
        double x=tree.p.x-p.x,z=tree.p.z-p.z;
        require(x*x+z*z>100,"tree within 10 m of mill centre");
    }
    // The ordinary visit must also arrive outside terrain.
    auto placed=d;
    placed.origin.y=y;
    auto eye=RiverMill::inspection(placed);
    require(g.surface(int(std::floor(eye.x)),int(std::floor(eye.z)))<eye.y-.25 &&
            g.relief(eye.x,eye.z)<eye.y-.25,"inspection position is underground");
    return y;
}
} // namespace

Box RiverMill::bounds(const Definition &d) {
    double x=d.yaw==0||d.yaw==std::numbers::pi?4:2;
    return {d.origin-Vec{x,1.5,6-x},d.origin+Vec{x,3,6-x}};
}
void RiverMill::validate(std::span<const Definition> defs) {
    require(defs.size()<=capacity,"mill plan is full");
    for(size_t i=0;i<defs.size();++i) {
        auto &d=defs[i];
        config(d);
        auto separated=[&](Vec b,double metres) {
            return std::hypot(d.origin.x-b.x,d.origin.z-b.z)>metres;
        };
        require(separated(RiverWorkshop::origin,160),"keep mills over 160 m from the workshop");
        for(auto &other:defs.first(i)) {
            require(d.id!=other.id,"duplicate mill ID");
            // Separate the 9 m reach volumes and leave approach clearance.
            // Views can overlap. The workshop still uses a distinct projection.
            require(separated(other.origin,20),"keep mill centres over 20 m apart");
        }
    }
}
void RiverMill::validate(Terrain &t,std::span<const Definition> defs) {
    validate(defs);
    for(auto &d:defs)
        require(support(t,d)==d.origin.y,"mill foundation height differs from terrain");
}

MillPlan::D MillPlan::place(Terrain &t,D d) {
    RiverMill::validate({&d,1});
    d.origin.y=support(t,d);
    return d;
}
void MillPlan::insert(Terrain &t,D d) {
    auto next=sites;
    next.push_back(d);
    RiverMill::validate(t,next);
    sites.swap(next);
}
void MillPlan::duplicateNear(Terrain &t,size_t index,unsigned id) {
    require(sites.size()<RiverMill::capacity,"mill plan is full");
    auto d=sites.at(index);
    d.id=id;
    config(d);
    for(auto &existing:sites)require(existing.id!=id,"duplicate mill ID");
    // A bounded local search for a supported pad on a four-metre lattice.
    // Only candidate rejections are recoverable. Resource failures propagate.
    auto centre=d.origin;
    for(int radius=16;radius<=48;radius+=4)
        for(int i=-radius;i<=radius;i+=4)
            for(auto offset:{Vec{double(i),0,-double(radius)},Vec{double(i),0,double(radius)},
                             Vec{double(radius),0,double(i)},Vec{-double(radius),0,double(i)}}) {
                d.origin=centre+offset;
                try {
                    insert(t,place(t,d));
                    return;
                } catch(const std::invalid_argument &) {}
            }
    throw std::invalid_argument("No free pad in local search. Try another site or --clone.");
}
void MillPlan::set(Terrain &t,size_t index,D d) {
    require(index<sites.size() && sites[index].id==d.id,"select a matching mill ID");
    auto next=sites;
    next[index]=d;
    RiverMill::validate(t,next);
    sites.swap(next);
}
void MillPlan::erase(size_t index) {
    require(index<sites.size(),"select a mill to remove");
    sites.erase(sites.begin()+index);
}
void MillPlan::save(const fs::path &file,Terrain &t) const {
    RiverMill::validate(t,sites);
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"MILL1 "<<sites.size()<<'\n'<<std::setprecision(17);
    for(auto &d:sites) {
        auto p=d.origin;
        out<<d.id<<' '<<p.x<<' '<<p.y<<' '<<p.z<<' '<<d.yaw<<' '<<d.radius<<' '<<d.inertia<<' '
           <<d.width<<' '<<d.area<<' '<<d.height<<' '<<d.upstreamKg<<' '<<d.downstreamKg<<' '
           <<d.loadNm<<' '<<d.brakeNm<<' '<<d.slots<<'\n';
    }
    auto text=out.str();
    save::publish(file,{reinterpret_cast<const std::uint8_t *>(text.data()),text.size()});
}
MillPlan MillPlan::load(const fs::path &file) {
    auto bytes=save::read(file);
    require(bytes.size()<=4096,"oversized mill plan");
    std::istringstream in(std::string(bytes.begin(),bytes.end()));
    in.imbue(std::locale::classic());
    std::string label;
    unsigned count{};
    require(in>>label>>count && label=="MILL1" && count<=RiverMill::capacity,"invalid MILL1 header");
    MillPlan plan;
    plan.sites.resize(count);
    for(auto &d:plan.sites) {
        auto &p=d.origin;
        require(bool(in>>d.id>>p.x>>p.y>>p.z>>d.yaw>>d.radius>>d.inertia>>d.width>>d.area>>d.height
                       >>d.upstreamKg>>d.downstreamKg>>d.loadNm>>d.brakeNm>>d.slots),"invalid MILL1 site");
    }
    in>>std::ws;
    require(in.eof(),"trailing mill records");
    RiverMill::validate(plan.sites);
    return plan;
}

std::filesystem::path RiverMill::path() {
    fs::path relative="game/content/riverlands.mills";
    if(fs::exists(relative)) return relative;
    fs::path exe;
#ifdef _WIN32
    wchar_t buffer[32768];
    DWORD n=GetModuleFileNameW(nullptr,buffer,std::size(buffer));
    if(n && n<std::size(buffer)) exe=fs::path(buffer).parent_path();
#elif defined(__linux__)
    std::error_code ec;
    exe=fs::read_symlink("/proc/self/exe",ec).parent_path();
#endif
    if(!exe.empty()) {
        if(fs::exists(exe/relative)) return exe/relative;
        if(fs::exists(exe/relative.filename())) return exe/relative.filename();
    }
    return fs::path(__FILE__).parent_path().parent_path()/"content"/relative.filename();
}
std::vector<RiverMill::Definition> RiverMill::authored() {return MillPlan::load(path()).sites;}
} // namespace clearing::shared
