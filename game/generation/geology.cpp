#include "geology_noise.hpp"
#include "geology.hpp"
#include "riverlands.hpp"
#include <set>
#include <climits>

namespace spatial {
namespace {
using namespace geology_detail;
using records::valid;
struct Definition {
    const char *label;
    double density,specificHeat,conductivity;
};
// Illustrative SI values in kg/m3, J/(kg K), W/(m K). Changing the
// generator or material definitions requires a new world version.
constexpr Definition kinds[]={
    {"Air",0,0,0},{"Soil",1350,900,.8},{"Sand",1650,800,.4},{"Gravel",1850,810,1.3},
    {"Clay",1750,880,1.2},{"Shale",2500,820,1.8},{"Limestone",2600,860,2.2},
    {"Sandstone",2320,790,2.5},{"Granite",2710,790,3.1},{"Coal",1350,1200,.3},
    {"Copper ore",3300,700,3.2},{"Unknown",0,0,0}
};
static_assert(std::size(kinds)==unsigned(Rock::unknown)+1);
constexpr double chamberY=53.5;
// The channel floor descends in +Z. A short escarpment crosses it
// before the dry inland basin. Lateral relief rises into rough ridges.
double landscape(double x,double z,unsigned key) {
    double river=-110+59*noise(0,z,256,key+1)+22*noise(0,z,92,key+2);
    double lateral=std::abs(x-river);
    double bed=34-.013*std::clamp(z,-1600.,1800.)-16*ramp(150,162,z);
    double basin=sq((x+110)/255)+sq((z-605)/301);
    double lake=1-ramp(.24,1.28,basin);
    double outer=ramp(25,145,lateral);
    double mountains=ramp(115,520,lateral);
    double folded=noise(x+74*noise(x,z,248,key+4),z,310,key+5);
    double ridge=1-std::abs(folded);
    double hills=26+15*noise(x,z,151,key+6)+6*noise(x,z,46,key+7);
    double h=bed+9*ramp(4,28,lateral)+outer*hills+
        mountains*(27+159*sq(ridge)+52*noise(x,z,125,key+8));
    double weather=2.8*noise(x,z,14,key+9)+1.13*noise(x,z,5,key+10);
    h+=weather*(.2+outer+mountains*1.5);
    h=std::lerp(h,bed-19+weather*.55,lake);

    // A fault scarp near the origin exposes a cave mouth. Keep the
    // approach on a bench and leave the channel clear on the west.
    double bench=(1-ramp(19,85,std::abs(x)))*(1-ramp(17,88,std::abs(z)));
    h=std::lerp(h,64+weather*.5,bench);
    double fault=1-ramp(33,90,std::abs(x-8));
    h+=fault*(34+weather)*ramp(-5,6,z+1.8*weather)*(1-ramp(61,149,z));
    return h;
}
}

Geology::Geology(int w,int depth,unsigned seed,unsigned regions,bool organic,Layout layout)
    :width(w),bottom(depth),key(seed),regional(regions),natural(organic),plan(layout) {
    valid(plan==Layout::classic || (riverlands() && natural));
    valid(!natural || regional);
    valid(w>=1000 && w<=64000 && !(w%2) && depth>=128 && depth<=4096);
    valid(!regional || (w==4000 && depth==384 && seed==defaultSeed));
}
bool Geology::inside(int x,int z) const {
    int half=width/2;
    return x>=-half && x<half && z>=-half && z<half;
}
const char *Geology::name(Rock r) {
    return kinds[std::min(unsigned(r),unsigned(Rock::unknown))].label;
}
Inventory Geology::inventory(Rock r,double volume) {
    valid(solid(r) && volume>=0 && std::isfinite(volume));
    const auto &k=kinds[unsigned(r)];
    double mass=volume*k.density,capacity=mass*k.specificHeat;
    valid(std::isfinite(capacity*12));
    return {volume,mass,capacity,capacity*12};
}
double Geology::relief(double x,double z) const {
    valid(std::abs(x)<=1.e6 && std::abs(z)<=1.e6);
    double base=landscape(x,z,key);
    if(!regional || x< -2000 || x>=2000 || z< -2000 || z>=2000)return base;
    if(x< -500) {
        auto w=west(x,z);
        base=std::lerp(base,w.height,w.weight);
    }
    if(!riverlands())return base;
    Riverlands r{regional};
    return r.terrain(r.at(x,z),x,z,base);
}
Geology::Column Geology::column(int i,int j) const {
    Column c{};
    c.x=i;c.z=j;c.seed=key;c.width=width;c.regions=regional;c.organic=natural;c.layout=plan;
    if(!inside(i,j)) {c.top=-bottom;return c;}
    double x=i+.5,z=j+.5;
    double rough=noise(x,z,6,key+23),drift=noise(x,z,23,key+24);
    double layers=noise(x,z,149,key+25);
    c.elevation=landscape(x,z,key);
    Western w{};
    if(regional && i< -500) {
        w=west(x,z);
        c.elevation=std::lerp(c.elevation,w.height,w.weight);
    }
    c.top=int(std::floor(c.elevation+.5));
    c.soil=c.top-int(std::clamp(2.8+2*drift+rough-.025*std::max(0,c.top-95),0.,6.));
    c.weather=c.soil-3-int(2*rough);
    c.cover=c.top<29?(drift>0?Rock::clay:Rock::sand):
        (c.top<46 || c.top>120 || rough>.68)?Rock::gravel:Rock::soil;
    c.fold=int(std::floor(.087*x-.054*z+39*layers+5*drift+rough));
    c.intrusion=int(std::floor(-112+56*noise(x,z,277,key+26)+12*layers));

    // Each formation has a bounded footprint inside its 256 m tile.
    // The tile has no relationship to resident pages or render regions.
    int tx=int(std::floor((x+128)/256)),tz=int(std::floor((z+128)/256));
    unsigned field=hash(tx,tz,key+27);
    bool quarry=tx==0 && tz==0;
    double u=x-256*tx,v=z-256*tz;
    if(!quarry) {
        if(field&1) std::swap(u,v);
        if(field&2) u=-u;
        if(field&4) v=-v;
    }
    // Deform the distant networks independently without crossing
    // their envelopes. The demonstration cave retains its landmarks.
    if(!quarry) {
        u+=9*layers;
        v*=1+double((field>>10)%22)*.01;
    }
    double height=quarry?chamberY:double(int((field>>3)%111)-49);
    // Hydrothermal seams cut the upper rock host around a fault.
    double line=u-.21*(v-53)+1.25*drift+.65*rough;
    c.vein=((quarry || field%3) && std::abs(line)<2.7 && std::abs(v-51)<28)?
        int(height+5*drift+2*rough): -8192;
    auto gap=[&](double centre,double span) {
        if(span<=0) return;
        // Include samples whose cell centres lie in the open interval.
        int low=int(std::ceil(centre-span-.5));
        int high=int(std::ceil(centre+span-.5));
        if(low<high) c.gaps[c.n++]={low,high};
    };
    auto room=[&](double a,double b,double y,double rx,double rz,double ry) {
        double t=1-sq((u-a)/rx)-sq((v-b)/rz)+.11*rough;
        if(t>0) gap(y+drift,ry*std::sqrt(t));
    };
    if(v>-17 && v<103) {
        double bend=8*noise(0,v,27,key+28)*ramp(0,18,v);
        double axis=bend+23*ramp(25,46,v)+drift;
        double d=1-sq((u-axis)/(5.8+1.35*drift+.45*rough));
        if(d>0) gap(height+14-.40*std::max(0.,v)+.57*rough,
                     (5.7+.8*drift)*std::sqrt(d)*ramp(-17,-9,v)*(1-ramp(89,103,v)));
    }
    room(0,36,height,17,17,11);
    room(23,79,height-19,13,16,8);
    // The small pocket east of the main chamber is deliberately sealed.
    if(quarry || (field&8)) room(42,36,height,9,9,6);
    if((quarry || (field&16)) && sq(u+6)+sq(v-38)<10+rough*3) gap(height+31,34); // shaft
    // A lower, independent fracture several layers down.
    if(std::abs(v+57-9*layers)<2+rough && std::abs(u)<85)
        gap(-69+.12*u+drift,7+3*rough);
    if(w.weight>0) {
        c.fold+=int(std::round(w.fold*w.weight));
        if(w.weight>=.5) {
            c.soil=c.top-w.mantle;
            c.cover=w.cover;
            c.weather=c.soil-1;
            c.capBottom=w.capBottom;
            c.cap=w.cap;
            if(w.ore<0)c.vein=int(w.ore);
            // Keep inherited fractures below the new surface deposits.
            // Only the regional recipe can open them to the sky here.
            int ceiling=std::min(c.capBottom,c.top-8);
            unsigned keep=0;
            for(unsigned k=0;k<c.n;++k) {
                auto [lo,hi]=c.gaps[k];
                hi=std::min(hi,ceiling);
                if(lo<hi)c.gaps[keep++]={lo,hi};
            }
            c.n=keep;
        }
        if(w.hall.first<w.hall.second)c.gaps[c.n++]=w.hall;
        if(w.shaft.first<w.shaft.second)c.gaps[c.n++]=w.shaft;
    }
    if(riverlands()) {
        Riverlands r{regional};
        auto p=r.at(x,z);
        c.district=p.chart();
        double y=r.terrain(p,x,z,c.elevation);
        if(y!=c.elevation) {
            int top=int(std::floor(y+.5));
            c.soil+=top-c.top;
            c.weather+=top-c.top;
            c.top=top;c.elevation=y;
            c.cover=p.bank()<5?Rock::gravel:p.area==Riverlands::badlands?Rock::sandstone:
                    p.area==Riverlands::steppe?Rock::sand:p.area==Riverlands::karst?Rock::limestone:
                    p.area==Riverlands::marsh?Rock::clay:y>169?Rock::granite:Rock::soil;
            // Keep pre-existing underground pockets beneath the new bed.
            unsigned kept=0;
            for(unsigned n=0;n<c.n;++n) {
                auto [lo,hi]=c.gaps[n];
                hi=std::min(hi,c.top-6);
                if(lo<hi)c.gaps[kept++]={lo,hi};
            }
            c.n=kept;
        }
    }
    return c;
}

std::pair<int,int> Geology::Column::upperGap() const {
    std::pair<int,int> result{};
    for(unsigned i=0;i<n;++i) {
        auto [lo,hi]=gaps[i];
        if(lo<top && (result.first==result.second || hi>result.second)) result=gaps[i];
    }
    for(unsigned pass=0;pass<n;++pass) for(unsigned i=0;i<n;++i)
        if(gaps[i].first<result.first && gaps[i].second>=result.first && result.first<result.second)
            result.first=gaps[i].first;
    return result;
}
Rock Geology::baseline(const Column &c,int y) const {
    if(y>=c.top) return Rock::air;
    for(unsigned i=0;i<c.n;++i)
        if(y>=c.gaps[i].first && y<c.gaps[i].second) return Rock::air;
    if(y>=c.soil) return c.cover;
    if(y>=c.capBottom)return c.cap;
    if(y>=c.weather) return Rock::gravel;
    if(y<c.intrusion) return Rock::granite;
    if(std::abs(y-c.vein)<9) return Rock::copper;
    int band=(y-c.fold)%43;
    if(band<0) band+=43;
    return band<14?Rock::limestone:band<24?Rock::shale:
           band==24?Rock::coal:band<36?Rock::sandstone:Rock::shale;
}
Rock Geology::sample(const Column &c,int y) const {
    if(!inside(c.x,c.z) || y< -bottom || c.seed!=key || c.width!=width || c.regions!=regional || c.organic!=natural || c.layout!=plan) return Rock::unknown;
    auto r=baseline(c,y);
    if(!solid(r) || removals.empty()) return r;
    return removals.contains({c.x,y,c.z})?Rock::air:r;
}
Rock Geology::sample(int x,int y,int z) const {return sample(column(x,z),y);}
int Geology::surface(int x,int z) const {
    auto c=column(x,z);
    int y=c.top;
    while(y> -bottom && sample(c,y-1)==Rock::air) --y;
    return y;
}
void Geology::fill(int x,int y,int z,int w,int h,int d,std::span<Rock> out,
                   std::span<float> elevations) const {
    valid(w>0 && h>0 && d>0 && w<=256 && h<=256 && d<=256 &&
          x<=INT_MAX-w && y<=INT_MAX-h && z<=INT_MAX-d && out.size()==size_t(w*h*d));
    valid(elevations.empty() || elevations.size()==size_t(w*d));
    bool complete=inside(x,z) && inside(x+w-1,z+d-1) && y>=-bottom;
    if(!complete) {
        for(int k=0;k<d;++k) for(int i=0;i<w;++i) {
            auto c=column(x+i,z+k);
            if(!elevations.empty()) elevations[i+w*k]=float(c.elevation);
            for(int j=0;j<h;++j) out[i+w*(j+h*k)]=sample(c,y+j);
        }
        return;
    }
    // Conservative bounds on v1 relief (< 512 m) and the deepest
    // formation transition (>= -180 m). Excavation can still cut granite.
    if(!elevations.empty() && (y>=512 || y+h<=-192)) {
        for(int k=0;k<d;++k) for(int i=0;i<w;++i)
            elevations[i+w*k]=float(relief(x+i+.5,z+k+.5));
    }
    if(y>=512) {std::fill(out.begin(),out.end(),Rock::air);return;}
    if(y+h<=-192) std::fill(out.begin(),out.end(),Rock::granite);
    else {
        for(int k=0;k<d;++k) for(int i=0;i<w;++i) {
            auto c=column(x+i,z+k);
            if(!elevations.empty()) elevations[i+w*k]=float(c.elevation);
            for(int j=0;j<h;++j) out[i+w*(j+h*k)]=baseline(c,y+j);
        }
    }
    // Search the edit directory once per window. Never probe a map
    // for every sample merely because a distant column was excavated.
    for(auto it=removals.lower_bound({x,y,z});it!=removals.end();++it) {
        auto [a,b,c]=it->first;
        if(a>=x+w) break;
        if(b>=y && b<y+h && c>=z && c<z+d)
            out[a-x+w*(b-y+h*(c-z))]=Rock::air;
    }
}
Vec Geology::overlook() const {return {-74,139,-197};}
Vec Geology::entrance() const {return {.5,68,-12.5};}
Vec Geology::chamber() const {return {.5,chamberY,31.5};}
Vec Geology::ore() const {
    // Keep the landmark fixed when the seam is mined.
    for(int j=45;j<62;++j) {
        auto c=column(0,j);
        if(baseline(c,53)!=Rock::air) return {.5,chamberY,j+.5};
    }
    throw std::logic_error("missing fault wall");
}
Vec Geology::oreView() const {return ore()-Vec{0,0,4};}

std::vector<Fragment> Geology::fragments(int x,int y,int z,int w,int h,int d) const {
    // Reject incomplete requests before producing a partial scene.
    valid(inside(x,z) && w>0 && w<=32 && h>0 && h<=32 && d>0 && d<=32 &&
          inside(x+w-1,z+d-1) && y>=-bottom && y<=INT_MAX-h);
    if(y>=512) return {};
    if(y+h<=-192 && removals.empty())
        return {{{{double(x),double(y),double(z)},{double(x+w),double(y+h),double(z+d)}},size_t(Rock::granite)}};
    std::vector<Rock> raw(size_t(w*h*d));
    fill(x,y,z,w,h,d,raw);
    std::vector<Fragment> runs;
    for(int k=0;k<d;++k) for(int i=0;i<w;++i) {
        auto at=[&](int j){return raw[i+w*(j+h*k)];};
        for(int j=0;j<h;) {
            Rock r=at(j);
            int begin=j++;
            while(j<h && at(j)==r) ++j;
            if(solid(r)) runs.push_back({{{double(x+i),double(y+begin),double(z+k)},
                                         {x+i+1.,double(y+j),z+k+1.}},size_t(r)});
        }
    }
    return recoverSupport(std::move(runs));
}
SolidOwner Geology::parcel(int x,int y,int z) const {
    auto it=removals.find({x,y,z});
    return it==removals.end()?nullptr:it->second.piece;
}

namespace {
void accumulate(Inventory &all,Inventory parcel,double sign) {
    all.volume+=sign*parcel.volume;
    all.mass+=sign*parcel.mass;
    all.capacity+=sign*parcel.capacity;
    all.energy+=sign*parcel.energy;
}
Support cellSupport(int x,int y,int z) {
    Box box{{double(x),double(y),double(z)},{x+1.,y+1.,z+1.}};
    return Support{alignedBox(box).bounds(),{}};
}
}
// Whole unit cells are transferred intact. The receipt is also the
// negative exception in the procedural field, so two ledgers cannot drift.
void Geology::transfer(Address a,Rock r,DomainId id) {
    auto m=kinds[unsigned(r)];
    ThermalMaterial material{{{0,0,0},{1,1,1}},m.density,m.specificHeat,m.conductivity,12};
    auto piece=std::make_shared<const MaterialAssembly>(SolidGeometry::grid,id,Rigid{},
        std::vector<ThermalMaterial>{material},0);
    auto q=piece->solid().inventory();
    valid(removals.emplace(a,Parcel{r,std::move(piece)}).second);
    accumulate(stock,q,1);
}
bool Geology::dig(int x,int y,int z) {
    auto r=sample(x,y,z);
    if(!solid(r) || count()==editLimit) return false;
    auto next=history.stage(revision(),terrain,{{terrain,Channel::geometry,cellSupport(x,y,z),{}}});
    transfer({x,y,z},r,next.revision());
    static_assert(std::is_nothrow_move_assignable_v<Journal>);
    history=std::move(next);
    return true;
}
bool Geology::replace(int x,int y,int z) {
    auto it=removals.find({x,y,z});
    if(it==removals.end()) return false;
    auto next=history.stage(revision(),terrain,{{terrain,Channel::geometry,{},cellSupport(x,y,z)}});
    accumulate(stock,it->second.piece->solid().inventory(),-1);
    removals.erase(it);
    history=std::move(next);
    return true;
}
std::vector<std::array<int,3>> Geology::removedCells(Box bounds) const {
    std::vector<Address> result;
    for(const auto &[a,p]:removals) {
        if(a[0]+.5>=bounds.hi.x)break;
        if(bounds.contains({a[0]+.5,a[1]+.5,a[2]+.5}))result.push_back(a);
    }
    return result;
}
size_t Geology::count(Rock r) const {
    return std::count_if(removals.begin(),removals.end(),[r](auto &e){return e.second.rock==r;});
}
size_t Geology::storageBytes() const {
    size_t bytes=sizeof(*this);
    for(auto &[address,parcel]:removals) {
        const auto &m=*parcel.piece;
        const auto &part=m.solid();
        bytes+=sizeof(decltype(removals)::value_type)+sizeof(m)+m.definitions().size_bytes()+
            part.scene.items.capacity()*sizeof(Item)+part.fragments.capacity()*sizeof(Fragment)+
            part.body.storageBytes()-sizeof(ThermalBody)+
            part.body.snapshot()->get(m.highWater()).geometry->storageBytes();
    }
    for(auto &commit:history.records()) bytes+=sizeof(commit)+commit.changes.capacity()*sizeof(Change);
    return bytes;
}
save::Bytes Geology::checkpoint() const {
    records::Writer w;
    w.put(0x314f4547); // GEO1. V1 parcels are immutable, with SI properties fixed by version.
    w.put(riverlands()?4:natural?3:regional?2:version);w.put(key);w.put(width);w.put(bottom);
    if(regional)w.put(regional);
    w.wide(revision());w.put(unsigned(count()));
    for(auto &[a,p]:removals) {
        for(auto n:a) w.put(unsigned(n));
        w.put(unsigned(p.rock));w.wide(p.piece->highWater());
    }
    records::seal(w);
    return std::move(w.data);
}
Geology Geology::restore(records::View bytes) {
    auto reader=records::openChecked(bytes);
    valid(reader.get()==0x314f4547);
    auto recipe=reader.get();
    valid(recipe==version || recipe==2 || recipe==3 || recipe==4);
    auto seed=reader.get(),w=reader.get(),depth=reader.get();
    auto regions=recipe>=2?reader.get():0;
    valid(recipe==version || regions);
    Geology g(int(w),int(depth),seed,regions,recipe>=3,recipe==4?Layout::riverlands:Layout::classic);
    auto rev=reader.wide();
    auto n=reader.get();
    valid(n<=editLimit && rev>n && (rev-1-n)%2==0 && reader.rest.size()==size_t(n)*24);
    std::set<DomainId> used;
    for(unsigned i=0;i<n;++i) {
        int x=int(reader.get()),y=int(reader.get()),z=int(reader.get());
        auto r=reader.get();
        auto id=reader.wide();
        auto original=g.sample(x,y,z);
        valid(solid(original) && r==unsigned(original) && id>terrain && id<=rev && used.insert(id).second);
        g.transfer({x,y,z},original,id);
    }
    g.history=Journal(rev); // Readers must reacquire evidence after restoration.
    return g;
}
} // namespace spatial
