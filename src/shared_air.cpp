#include "shared_air.hpp"
#include "air_field.hpp"
#include "changes.hpp"
#include "air_panels.hpp"
#include <chrono>
#include <bit>
#include <limits>
#include <unordered_map>

namespace spatial {
namespace {
using Contents=SharedAir::Contents;
struct Timer {
    using Clock=std::chrono::steady_clock;
    bool on;
    Clock::time_point start;
    explicit Timer(bool enabled):on(enabled),start(on?Clock::now():Clock::time_point{}) {}
    void mark(SharedAir::Work &work,SharedAir::Work::Phase phase) {
        if(!on) return;
        auto end=Clock::now();
        work.us[phase]+=std::chrono::duration<double,std::micro>(end-start).count();
        start=end;
    }
};
constexpr Vec axis[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr size_t budget=262144;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid shared air input");
}
Vec low(const std::array<int,3> &key) {return {key[0]*.5,key[1]*.5,key[2]*.5};}
unsigned parent(Vec p) {
    return unsigned(p.x) | (unsigned(p.y)<<9) | (unsigned(p.z)<<18);
}
double volume(double h) {return h*h*h;}
// Monotonized central slope. Face-integrate over the slice crossing in
// this step. Also bound signed excess energy to the magnitude available.
double swept(double up,double here,double down,double fraction) {
    double a=here-up,b=down-here;
    double half=0;
    if((a>0 && b>0) || (a<0 && b<0))
        half=std::copysign(std::min({std::abs(a),std::abs(b),std::abs(.25*a+.25*b),std::abs(here)}),a);
    double amount=fraction*(here+(1-fraction)*half);
    return std::clamp(amount,std::min(0.,here),std::max(0.,here));
}
void add(Contents &target,Contents a) {
    target.smoke+=a.smoke;
    target.joules+=a.joules;
    require(std::isfinite(target.smoke) && std::isfinite(target.joules));
}
struct Summary {
    Vec lo{};
    Contents total{};
    double minG{},maxG{},minK{},maxK{};
    int count{};
    bool fine{};
    void include(Contents v) {
        double g=v.smoke*(fine?8:1),k=v.joules*(fine?8:1)/AirField::capacity;
        if(!count) {minG=maxG=g;minK=maxK=k;}
        minG=std::min(minG,g);maxG=std::max(maxG,g);
        minK=std::min(minK,k);maxK=std::max(maxK,k);
        add(total,v);
        ++count;
    }
    static bool sharp(double a,double b,double floor) {
        return std::abs(a-b)>std::max(floor,.1*std::max(std::abs(a),std::abs(b)));
    }
    bool contrast(double threshold) const {
        double g=minG,l=minK,h=maxK;
        if(fine && count<8) {
            g=0;
            l=std::min(l,0.);h=std::max(h,0.);
        }
        // Preserve opposing signs and the last pressure-activating child.
        double peak=std::max(std::abs(l),std::abs(h));
        return sharp(g,maxG,1e-7) || sharp(l,h,.005) || (l<0 && h>0) ||
               (peak>threshold && std::abs(total.joules)<=threshold*AirField::capacity);
    }
    bool edge(Contents v) const {
        return total.joules*v.joules<0 || sharp(total.smoke,v.smoke,1e-7) ||
               sharp(total.joules,v.joules,.005*AirField::capacity);
    }
};
Vec minimum(Vec a,Vec b) {return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
Vec maximum(Vec a,Vec b) {return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
bool aligned(Box b,Box domain,double h) {
    for(int d=0;d<3;++d) {
        double l=b.lo[d],r=b.hi[d];
        if(!(l>=domain.lo[d] && r<=domain.hi[d] && r>l &&
             std::floor(l/h)*h==l && std::floor(r/h)*h==r)) return false;
    }
    return true;
}
}
SharedAir::SharedAir(int w,int h,Box b,std::vector<Box> fine,Policy p):
    width(w),height(h),world(b),detail(std::move(fine)),policy(p) {
    require(w>=2 && h>=2 && w<=512 && h<=512 && (p.pitch==.5 || p.pitch==1 || p.pitch==2));
    require(p.movement==Resolution::fine || p.movement==Resolution::metre ||
            p.movement==Resolution::twoMetres || p.movement==Resolution::mixed ||
            p.movement==Resolution::core);
    require(p.solver==ThermalFlow::Solver::conjugate || p.solver==ThermalFlow::Solver::separable);
    require(p.regionTiles>0 && p.regionTiles<=budget);
    require(!p.compact || p.persistent);
    if(p.persistent && !p.adaptive)
        require(p.pitch==.5 && p.halo==std::floor(p.halo) && aligned(b,b,1));
    require(!p.adaptive || p.pitch==1);
    require(p.halo>=p.pitch && p.halo<=8 && std::floor(p.halo/p.pitch)*p.pitch==p.halo);
    require(p.threshold>=0 && p.threshold<=1 && p.tolerance>=0 && p.tolerance<=.1);
    require(aligned(b,{{},{double(w),double(h),double(w)}},p.pitch));
    for(auto box:detail) require(aligned(box,b,p.pitch));
}
double SharedAir::pitch(Vec point) const {
    require(world.contains(point));
    for(auto b:detail) if(b.contains(point)) return .5;
    if(policy.adaptive && refined.find(parent(point))!=refined.count) return .5;
    return policy.pitch;
}
SharedAir::Key SharedAir::address(Vec point) const {
    double h=pitch(point);
    return {int(point.x/h)*int(h*2),int(point.y/h)*int(h*2),int(point.z/h)*int(h*2)};
}
void SharedAir::Columns::replace(std::span<const Entry> entries) {
    // Finish all potentially failing allocations before changing sizes.
    auto n=entries.size();
    keys.reserve(n);
    smoke.reserve(n);
    joules.reserve(n);
    keys.resize(n);
    smoke.resize(n);
    joules.resize(n);
    for(size_t i=0;i<n;++i) {
        keys[i]=entries[i].first;
        smoke[i]=entries[i].second.smoke;
        joules[i]=entries[i].second.joules;
    }
}
SharedAir::Pending SharedAir::pendingAt(Vec point) const {
    for(auto &r:regions) if(r.pending && r.box.contains(point)) {
        auto pos=(point-r.box.lo)*2,span=(r.box.hi-r.box.lo)*2;
        int tile=int(pos.x)+int(span.x)*(int(pos.y)+int(span.y)*int(pos.z));
        return {r.window->find(tile),r.pending};
    }
    return {};
}
SharedAir::Contents SharedAir::observed(const Key &k,Contents base) const {
    auto [delta,n]=pendingAt(low(k));
    return delta?evaluate(base,delta->gas,n):base;
}
SharedAir::Contents SharedAir::at(Vec point) const {
    auto key=address(point);
    if(columns) {
        auto &keys=columns->keys;
        auto it=std::lower_bound(keys.begin(),keys.end(),key);
        return it==keys.end() || *it!=key?Contents{}:entry(it-keys.begin()).second;
    }
    auto it=std::lower_bound(values.begin(),values.end(),key,[](auto &e,Key k){return e.first<k;});
    if(it==values.end() || it->first!=key) return {};
    return deferred?observed(key,it->second):it->second;
}
SharedAir::Contents SharedAir::inventory() const {
    Contents total;
    // A matching directory avoids a spatial search per record in a full
    // audit. Always reduce in the original packed order, including fallback.
    if(!deferred) {
        for(size_t i=0;i<records();++i) add(total,entry(i).second);
    } else if(auto routes=publishedRoutes()) {
        for(size_t i=0;i<records();++i) {
            auto v=values[i].second;
            auto [group,tile]=routes->donors[i];
            if(group>=0 && regions[group].pending) {
                auto &r=regions[group];
                v=evaluate(v,r.window->find(tile)->gas,r.pending);
            }
            add(total,v);
        }
    } else for(size_t i=0;i<records();++i) add(total,observedEntry(i).second);
    return total;
}
SharedAir::Contents SharedAir::inventory(Box b) const {
    bool covered=aligned(b,world,policy.pitch);
    for(auto fine:detail) if(aligned(b,fine,.5)) covered=true;
    require(covered || (policy.adaptive && aligned(b,world,.5)));
    Contents total;
    for(size_t i=0;i<records();++i) {
        auto [key,v]=observedEntry(i);
        Vec lo=low(key);
        if(covered) {
            if(b.contains(lo)) add(total,v);
            continue;
        }
        double h=pitch(lo);
        Vec overlap=minimum(b.hi,lo+Vec{h,h,h})-maximum(b.lo,lo);
        if(overlap.x<=0 || overlap.y<=0 || overlap.z<=0) continue;
        double fraction=overlap.x*overlap.y*overlap.z/volume(h);
        add(total,{v.smoke*fraction,v.joules*fraction});
    }
    return total;
}
const void *SharedAir::operatorAt(Vec point) const {
    require(world.contains(point));
    for(auto &r:regions) if(r.box.contains(point)) return r.flow.operatorId();
    return nullptr;
}
std::optional<Box> SharedAir::pressureSupport(Vec point) const {
    require(world.contains(point));
    for(auto &r:regions) if(r.box.contains(point)) return r.box;
    return {};
}
bool SharedAir::sameRegion(Vec a,Vec b) const {
    require(world.contains(a) && world.contains(b));
    for(auto &r:regions) if(r.box.contains(a)) return r.box.contains(b);
    return false;
}
double SharedAir::flux(Vec c,int d) const {
    require(d>=0 && d<3);
    for(int k=0;k<3;++k) require(c[k]>=world.lo[k] && c[k]<=world.hi[k] &&
        c[k]==.5*std::floor(2*c[k])+(d==k?0:.25));
    for(auto &r:regions)
        if(r.box.contains(c-axis[d]*.25) || r.box.contains(c+axis[d]*.25))
            return r.flow.flux(c,d);
    return d==0?wind*.25:0;
}

// Flat scratch index. Keys are half-metre coordinates, independent of
// offsets and allocation lifetimes. Sort once before publication to keep
// accumulation order identical across rehashes, snapshots and restarts.
size_t SharedAir::scratchSlot(Key k) const {
    size_t i=(unsigned(k[0])*73856093u ^ unsigned(k[1])*19349663u ^
              unsigned(k[2])*83492791u) & (lookup.size()-1);
    while(lookup[i]>=0 && scratch[lookup[i]].first!=k) i=(i+1)&(lookup.size()-1);
    return i;
}
SharedAir::Contents &SharedAir::receive(Key key) {
    if(2*scratch.size()>=lookup.size()) {
        lookup.assign(std::max<size_t>(16,lookup.size()*2),-1);
        for(size_t i=0;i<scratch.size();++i) lookup[scratchSlot(scratch[i].first)]=int(i);
    }
    int &i=lookup[scratchSlot(key)];
    if(i<0) {
        if(scratch.size()>=budget) throw std::length_error("Shared air inventory budget");
        i=int(scratch.size());
        scratch.emplace_back(key,Contents{});
    }
    return scratch[i].second;
}

size_t SharedAir::ParentIndex::slot(unsigned tag) const {
    unsigned hash=tag*2654435761u;
    size_t i=(hash^(hash>>16))&(slots.size()-1);
    while(slots[i].tag && slots[i].tag!=tag) i=(i+1)&(slots.size()-1);
    return i;
}
unsigned SharedAir::ParentIndex::find(unsigned key) const {
    if(!count) return count;
    auto &s=slots[slot(key+1)];
    return s.tag?s.ordinal:count;
}
// Allow an append-only oxygen step to finish all allocation before
// publication. Existing addresses and ordinals survive a failed step.
void SharedAir::ParentIndex::reserve(size_t capacity) {
    if(2*capacity<=slots.size()) return;
    std::vector<Slot> old(std::max<size_t>(16,std::bit_ceil(2*capacity)));
    old.swap(slots);
    for(auto s:old) if(s.tag) slots[slot(s.tag)]=s;
}
void SharedAir::ParentIndex::appendReserved(unsigned key) noexcept {
    slots[slot(key+1)]={key+1,count++};
}
unsigned SharedAir::ParentIndex::insert(unsigned key) {
    if(2*count>=slots.size()) reserve(count+1);
    auto &s=slots[slot(key+1)];
    if(!s.tag) s={key+1,count++};
    return s.ordinal;
}

SharedAir::Profile SharedAir::profile() const {
    Profile out;
    double grams=0,variance=0;
    for(size_t i=0;i<records();++i) {
        auto [k,v]=observedEntry(i);
        double h=pitch(low(k));
        out.fineRecords+=h==.5;
        out.peakSmoke=std::max(out.peakSmoke,v.smoke/volume(h));
        out.positiveJ+=std::max(0.,v.joules);
        out.negativeJ+=std::min(0.,v.joules);
        if(v.smoke==0) continue;
        // Include the spread inside each uniformly filled cell.
        double delta=low(k).x+.5*h-out.centreX;
        grams+=v.smoke;
        variance+=v.smoke*(h*h/12+delta*delta*((grams-v.smoke)/grams));
        out.centreX+=delta*(v.smoke/grams);
    }
    if(grams>0) out.sigmaX=std::sqrt(variance/grams);
    return out;
}

void SharedAir::remap(std::vector<Entry> &out,Key k,Contents total,bool fine,Work &w) {
    if(fine) {
        ++w.splits;
        Contents part{total.smoke/8,total.joules/8};
        for(int i=0;i<8;++i)
            out.emplace_back(Key{k[0]+(i&1),k[1]+((i>>1)&1),k[2]+(i>>2)},part);
    } else {
        ++w.merges;
        if(total!=Contents{}) out.emplace_back(k,total);
    }
    if(out.size()>budget) throw std::length_error("Shared air refinement budget");
}

// In calm air a deferred region retains its exact receiver order and
// cannot send to another region. Exclude it from both channel traversals.
bool SharedAir::Routing::filter(std::span<const Region> regions) {
    bool changed=skipped.size()!=regions.size();
    skipped.resize(regions.size());
    for(size_t i=0;i<regions.size();++i) {
        bool skip=regions[i].pending!=0;
        changed|=skipped[i]!=skip;
        skipped[i]=skip;
    }
    return changed;
}

bool SharedAir::Routing::bind(std::span<const Box> boxes,size_t count,bool gather,
                              const std::function<int(Key)> &find,bool incremental,
                              const std::function<Vec(unsigned)> &added) {
    probes=retained=0;
    if(valid && !remapped && donors.size()==count && std::equal(boxes.begin(),boxes.end(),supports.begin(),supports.end()))
        return false;
    remapped=false;
    bool patch=incremental && valid && (count==donors.size() || (added && count>donors.size()));
    valid=false;
    std::vector<bool> keep;
    if(patch) {
        // Stable box identity survives changes of region ordinal. Unlink
        // vanished boxes before assigning the new or reshaped supports.
        keep.resize(boxes.size());
        std::vector<std::vector<Input>> next(boxes.size());
        for(size_t old=0;old<supports.size();++old) {
            auto match=std::find(boxes.begin(),boxes.end(),supports[old]);
            if(match==boxes.end()) {
                for(auto input:inputs[old]) donors[input.slot]={};
                continue;
            }
            size_t i=match-boxes.begin();
            keep[i]=true;
            ++retained;
            next[i]=std::move(inputs[old]);
            if(i!=old) for(auto input:next[i]) donors[input.slot].region=int(i);
        }
        inputs.swap(next);
        // Only oxygen appends. Its inputs are membership lists, never
        // pressure gathers. A new box will discover these slots below.
        unsigned first=unsigned(donors.size());
        donors.resize(count);
        for(unsigned slot=first;slot<count;++slot) {
            Vec p=added(slot);
            for(size_t i=0;i<boxes.size();++i) if(keep[i] && boxes[i].contains(p)) {
                auto span=(boxes[i].hi-boxes[i].lo)*2;
                auto pos=(p-boxes[i].lo)*2;
                int tile=int(pos.x)+int(span.x)*(int(pos.y)+int(span.y)*int(pos.z));
                donors[slot]={int(i),tile};
                inputs[i].push_back({slot,tile});
                break;
            }
        }
    } else {
        donors.assign(count,Location{});
        if(gather) inputs.resize(boxes.size());
    }
    supports.assign(boxes.begin(),boxes.end());
    // Walk only covered tiles, in the movement operator's X-fast order.
    // The supports are disjoint. Absent cells get no binding.
    size_t tiles=0;
    for(size_t i=0;i<boxes.size();++i) {
        if(patch && keep[i]) continue;
        if(gather) inputs[i].clear();
        Vec lo=boxes[i].lo*2,hi=boxes[i].hi*2;
        int tile=0;
        if(!count) continue;
        for(int z=int(lo.z);z<int(hi.z);++z)
            for(int y=int(lo.y);y<int(hi.y);++y)
                for(int x=int(lo.x);x<int(hi.x);++x,++tile) {
                    if(++tiles>budget) throw std::length_error("Shared air movement budget");
                    ++probes;
                    int slot=find({x,y,z});
                    if(slot<0) continue;
                    donors[slot]={int(i),tile};
                    if(gather) inputs[i].push_back({unsigned(slot),tile});
                }
    }
    valid=true;
    return true;
}

void SharedAir::Transfers::reset(std::span<const Region> regions,size_t tiles) {
    rows.assign(tiles,Row{});
    fractions.clear();
    base.clear();
    unsigned offset=0;
    for(auto &r:regions) {
        base.push_back(offset);
        offset+=unsigned(r.faces().size());
    }
}
// Only identical, live movement snapshots may alias a row. A common
// pressure graph alone does not imply equal flows. No addresses survive
// the step and no table is allocated for unique solutions.
bool SharedAir::Transfers::common(std::span<const Region> regions) {
    base.assign(regions.size(),unused);
    size_t count=0;
    for(size_t i=0;i<regions.size();++i) {
        if(regions[i].planned()) continue;
        auto faces=regions[i].faces();
        for(size_t j=0;j<i;++j) {
            if(regions[j].planned() || regions[j].faces().data()!=faces.data()) continue;
            if(base[j]==unused) {
                base[j]=unsigned(count);
                count+=faces.size();
            }
            base[i]=base[j];
            break;
        }
    }
    rows.assign(count,Row{});
    fractions.clear();
    return count!=0;
}
size_t SharedAir::Transfers::bytes() const {
    return base.capacity()*sizeof(unsigned)+rows.capacity()*sizeof(Row)+fractions.capacity()*sizeof(double);
}

// Derived data for one writer. Metre keys and neighbour links survive packed
// offset changes. Discard on failure or when advancing a shared snapshot.
struct SharedAir::Maintenance {
    Maintenance()=default;
    Maintenance(const Maintenance &)=delete;
    Maintenance &operator=(const Maintenance &)=delete;
    struct Group {
        Summary data;
        Vec origin() const {return data.lo;}
        bool detailed() const {return data.fine;}
        bool varied(double threshold) const {return data.contrast(threshold);}
        int index(unsigned child) const {return slot[child];}
        std::array<Group*,6> adjacent{};
        std::array<int,8> slot{};
        unsigned mask{},previous{},requests{};
        int axes=-1;
        bool dirty=true,external=true,contrast=false,remap=false,hot=false;
    };
    struct Owner {Group *group;unsigned child;};
    std::unordered_map<unsigned,Group> parents;
    std::vector<Owner> owners;
    Routing routes;
    // One row per projected gas donor in ascending slot order. The same
    // order is encountered when a wind sweep also visits implicit donors.
    using Receivers=std::array<int,6>;
    std::vector<Receivers> receivers;
    Transfers stream;
    void prepareReceivers() {
        receivers.resize(routes.active.size());
        size_t row=0;
        for(unsigned i:routes.active) {
            auto [g,child]=owners[i];
            for(unsigned f=0;f<6;++f) {
                unsigned bit=4u>>(f/2);
                auto dest=bool(child&bit)==bool(f%2)?g->adjacent[f]:g;
                receivers[row][f]=dest?dest->slot[child^bit]:-1;
            }
            ++row;
        }
    }
    std::vector<Contents> output;
    std::vector<Vec> hot; // first pressure trigger per occupied parent in XYZ order
    std::vector<Entry> replacement;
    std::vector<unsigned> pins,nextPins;
    ParentIndex next;
    struct Appointments {
        // Masks encode heat and soot work, never physical amounts. Keys
        // remain valid when ordered publication moves the packed offsets.
        using Queue=std::unordered_map<unsigned,unsigned>;
        Queue due;
        AirMixing law{};
        bool valid{};
        static unsigned channels(Contents v) {return bool(v.joules)+2*bool(v.smoke);}
        unsigned owner(Key k) const {
            unsigned mask=law.ownerMetres-1;
            return parent(low(k))&~(mask|(mask<<9)|(mask<<18));
        }
        void signal(Key k,unsigned mask,Box world,Work &work) {
            if(!mask) return;
            auto id=owner(k);
            due[id]|=mask;
            ++work.ownerSignals;
            // A changed edge can affect the other endpoint even when
            // this child cannot initiate an exchange on its own.
            int extent=2*int(law.ownerMetres);
            for(int d=0;d<3;++d) {
                int offset=k[d]%extent;
                if(offset && offset!=extent-1) continue;
                Key q=k;
                q[d]+=offset?1:-1;
                if(world.contains(low(q))) due[owner(q)]|=mask;
            }
        }
        struct Row {
            Contents delta{},middle{};
            unsigned mask{},live{};
            int cut=-1;
            bool active{},present{};
        };
        std::vector<Row> rows;
        std::vector<unsigned> slots;
    };
    std::unique_ptr<Appointments> appointments;
    bool unbound=true,refresh=true;
    static unsigned lane(Key k) {
        return ((k[0]&1)<<2)|((k[1]&1)<<1)|(k[2]&1);
    }
    static Vec neighbour(Vec lo,int face) {
        return lo+axis[face/2]*(face%2?1:-1);
    }
    Group &ensure(const SharedAir &air,Vec pos,Work &w) {
        auto [it,created]=parents.try_emplace(parent(pos));
        auto &g=it->second;
        if(created) {
            ++w.created;
            refresh=true;
            g.data.lo={std::floor(pos.x),std::floor(pos.y),std::floor(pos.z)};
            for(int f=0;f<6;++f) {
                Vec p=neighbour(g.data.lo,f);
                if(!air.world.contains(p)) continue;
                auto other=parents.find(parent(p));
                if(other==parents.end()) continue;
                g.adjacent[f]=&other->second;
                other->second.adjacent[f^1]=&g;
                other->second.external=true;
            }
        }
        if(!g.mask) {
            bool fine=air.pitch(pos)==.5;
            g.dirty|=fine!=g.data.fine;
            g.data.fine=fine;
            g.slot.fill(-1);
        }
        return g;
    }
    // Pure insertion preserves the relative order of every old gas key.
    // Move ordinal references backwards in place, retaining parent links.
    // With retained membership, a new key changes only its own binding.
    // All execution offsets still follow the ordered publication.
    void extend(const SharedAir &air,Work &w,bool retain) {
        auto &merged=air.scratch;
        size_t old=air.records();
        owners.resize(merged.size());
        routes.donors.resize(merged.size());
        std::vector<unsigned> moved(old);
        std::vector<size_t> prior;
        if(retain) {
            prior.reserve(routes.inputs.size());
            for(auto &list:routes.inputs) prior.push_back(list.size());
        }
        for(size_t i=merged.size();i-->0;) {
            auto k=merged[i].first;
            if(old && air.values[old-1].first==k) {
                --old;
                moved[old]=unsigned(i);
                routes.donors[i]=routes.donors[old];
                owners[i]=owners[old];
            } else {
                auto pos=low(k);
                auto &g=ensure(air,pos,w);
                unsigned child=lane(k);
                g.mask|=1u<<child;
                owners[i]={&g,child};
                routes.donors[i]={};
                for(size_t r=0;r<routes.supports.size();++r) {
                    auto &b=routes.supports[r];
                    if(!b.contains(pos)) continue;
                    if(retain) {
                        auto span=(b.hi-b.lo)*2;
                        auto p=(pos-b.lo)*2;
                        int tile=int(p.x)+int(span.x)*(int(p.y)+int(span.y)*int(p.z));
                        routes.donors[i]={int(r),tile};
                        routes.inputs[r].push_back({unsigned(i),tile});
                        ++w.insertedInputs;
                    } else b={}; // rediscover the support on the next bind
                    break;
                }
            }
            auto [g,child]=owners[i];
            g->slot[child]=int(i);
        }
        require(!old);
        for(size_t r=0;r<routes.inputs.size();++r) {
            auto &list=routes.inputs[r];
            size_t n=retain?prior[r]:list.size();
            for(size_t j=0;j<n;++j) list[j].slot=moved[list[j].slot];
            if(retain) w.retainedInputs+=n;
        }
        routes.remapped=true;
        unbound=false;
    }
    // Only changes in the key sequence need fresh offsets. Rehashing the
    // directory preserves node addresses. Unlink retiring nodes both ways.
    void bind(const SharedAir &air,Work &w) {
        ++w.rebinds;
        routes.valid=false;
        owners.clear();
        for(auto &[id,g]:parents) {g.previous=g.mask;g.mask=0;}
        for(size_t i=0;i<air.records();++i) {
            auto k=air.entry(i).first;
            auto pos=low(k);
            auto &g=ensure(air,pos,w);
            unsigned child=lane(k);
            g.mask|=1u<<child;
            g.slot[child]=int(owners.size());
            owners.push_back({&g,child});
        }
        for(auto it=parents.begin();it!=parents.end();) {
            auto &g=it->second;
            if(g.mask) {
                g.dirty|=g.mask!=g.previous;
                ++it;
            } else {
                for(int f=0;f<6;++f) if(auto other=g.adjacent[f]) {
                    other->adjacent[f^1]=nullptr;
                    other->external=true;
                }
                it=parents.erase(it);
                ++w.retired;
                refresh=true;
            }
        }
        unbound=false;
    }

    // Recompute extrema in the same XYZ order as the reference. Only a
    // changed total can invalidate a neighbour's face comparison.
    void summarize(const SharedAir &air,Work &w) {
        if(unbound) bind(air,w);
        if(!air.policy.adaptive) return;
        for(auto &[id,g]:parents) if(g.dirty) {
            ++w.summaries;
            Summary a;
            a.lo=g.data.lo;
            a.fine=g.data.fine;
            for(int i:g.slot) if(i>=0) a.include(air.values[i].second);
            if(a.total!=g.data.total) {
                g.external=true;
                for(auto other:g.adjacent) if(other) other->external=true;
            }
            g.data=a;
        }
    }

    // Packed offsets are fast when the inventory shape is stable.
    struct Route {Group *group;unsigned child;int slot;};
    Route route(Key,size_t i) {return {owners[i].group,owners[i].child,int(i)};}
    Group *across(Group &g,int face) {return g.adjacent[face];}
    int find(Key k) const {
        auto it=parents.find(parent(low(k)));
        return it==parents.end()?-1:it->second.slot[lane(k)];
    }
    static Contents total(Group &g) {return g.data.total;}
    template<class F> void each(F visit) {
        for(auto &[id,g]:parents) visit(id,g);
    }
    void begin(size_t n) {output.assign(n,Contents{});}
    Contents &destination(int i) {return output[i];}
    Contents prior(int i,const std::vector<Entry> &v) {return v[i].second;}
    Contents take(Route r) {
        auto v=output[r.slot];
        if(v==Contents{}) unbound=true;
        return v;
    }
    void finish(SharedAir &,bool,Work &) {}
    bool oversized(size_t n) const {return owners.capacity()>std::max<size_t>(32,4*n);}
};

const SharedAir::Routing *SharedAir::publishedRoutes() const {
    return cache && !cache->unbound && cache->routes.matches(regions,records())?&cache->routes:nullptr;
}

// Group numbers and occupied lane addresses are independent of publication
// order. Only a changed mask needs a new run. Every existing key carries
// its parent number through sorting, even when its packed position changes.
struct SharedAir::Compact {
    struct Cell {Contents input{},output{};};
    struct Group {
        unsigned key{},base{};
        std::array<unsigned,6> adjacent{};
        uint8_t mask{},pending{},requests{};
        int8_t axes=-1;
        bool fine=false,dirty=true,external=true,contrast=false,updated=false,remap=false,hot=false,editing=false;
        Vec origin() const {return {double(key&511),double((key>>9)&511),double(key>>18)};}
        int index(unsigned lane) const {
            unsigned bit=1u<<lane;
            if(!(mask&bit)) return -1;
            return int(base+(mask==255?lane:std::popcount(mask&(bit-1))));
        }
        bool varied(double) const {return updated;}
        bool detailed() const {return fine;}
    };
    struct Route {Group *group;unsigned child;int slot;};
    std::unordered_map<unsigned,unsigned> parents;
    std::vector<Group> groups{1}; // zero means no neighbour
    std::vector<Contents> totals; // adaptive only
    std::vector<Cell> cells;
    std::array<std::vector<unsigned>,9> freeRuns;
    std::vector<unsigned> freeGroups,edits,pins,nextPins;
    std::vector<Entry> replacement;
    std::vector<Vec> hot;
    ParentIndex next;
    bool refresh=true,unbound=true;
    size_t single{},partial{},dense{};

    Group *across(Group &g,int face) {
        unsigned id=g.adjacent[face];
        return id?&groups[id]:nullptr;
    }
    Route route(Key k,size_t) {
        auto &g=groups[k.owner];
        auto child=Maintenance::lane(k);
        return {&g,child,g.index(child)};
    }
    int find(Key k) const {
        auto it=parents.find(parent(low(k)));
        return it==parents.end()?-1:groups[it->second].index(Maintenance::lane(k));
    }
    Contents total(Group &g) const {return totals[&g-groups.data()];}
    template<class F> void each(F visit) {
        for(auto &g:groups) if(g.mask) visit(g.key,g);
    }
    void begin(size_t) {}
    Contents &destination(int i) {return cells[i].output;}
    Contents prior(int i,const std::vector<Entry> &) {return cells[i].input;}
    bool oversized(size_t n) const {return cells.size()>std::max<size_t>(64,6*n);}

    void edit(unsigned id) {
        auto &g=groups[id];
        if(!g.editing) edits.push_back(id);
        g.editing=true;
    }
    Contents take(Route r) {
        auto &cell=cells[r.slot];
        cell.input=cell.output;
        cell.output={};
        if(cell.input==Contents{}) {
            edit(unsigned(r.group-groups.data()));
            r.group->pending&=~(1u<<r.child);
        }
        return cell.input;
    }
    void attach(const SharedAir &air,Key &k,Work &w) {
        Vec pos=low(k);
        auto [it,created]=parents.try_emplace(parent(pos));
        if(created) {
            ++w.created;
            refresh=true;
            if(freeGroups.empty()) {
                // Leave room for the null handle without doubling the
                // arrays just to accommodate the last real parent.
                if(groups.size()==groups.capacity()) {
                    auto capacity=1+std::bit_ceil(groups.size());
                    groups.reserve(capacity);
                    if(air.policy.adaptive) totals.reserve(capacity);
                }
                it->second=unsigned(groups.size());
                groups.emplace_back();
                if(air.policy.adaptive) totals.resize(groups.size());
            } else {
                it->second=freeGroups.back();
                freeGroups.pop_back();
            }
            auto &g=groups[it->second];
            g.key=it->first;
            for(int f=0;f<6;++f) {
                auto p=Maintenance::neighbour(g.origin(),f);
                if(!air.world.contains(p)) continue;
                auto other=parents.find(parent(p));
                if(other==parents.end()) continue;
                g.adjacent[f]=other->second;
                auto &back=groups[other->second];
                back.adjacent[f^1]=it->second;
                back.external=true;
            }
        }
        k.owner=it->second;
        auto &g=groups[k.owner];
        g.fine=air.pitch(pos)==.5;
        edit(k.owner);
        g.pending|=1u<<Maintenance::lane(k);
    }
    size_t &population(int count) {
        return count==1?single:count==8?dense:partial;
    }
    void resize(std::vector<Entry> &records,Work &w) {
        for(auto id:edits) {
            auto &g=groups[id];
            ++w.localChanges;
            int old=std::popcount(g.mask),n=std::popcount(g.pending);
            if(old) {
                --population(old);
                freeRuns[old].push_back(g.base);
            }
            if(!n) {
                for(int f=0;f<6;++f) if(auto other=across(g,f)) {
                    other->adjacent[f^1]=0;
                    other->external=true;
                }
                parents.erase(g.key);
                g={};
                freeGroups.push_back(id);
                ++w.retired;
                refresh=true;
                continue;
            }
            ++population(n);
            if(freeRuns[n].empty()) {
                g.base=unsigned(cells.size());
                if(cells.size()+n>cells.capacity())
                    cells.reserve(std::max(cells.size()+n,cells.size()+cells.size()/4));
                cells.resize(cells.size()+n);
            } else {
                g.base=freeRuns[n].back();
                freeRuns[n].pop_back();
            }
            g.dirty=true;
            g.mask=g.pending;
        }
        // The old run can be reused immediately. Restore only edited
        // parents from the already validated, ordered inventory.
        for(auto &[k,v]:records) {
            auto &g=groups[k.owner];
            if(g.editing) cells[g.index(Maintenance::lane(k))]={v,{}};
        }
        for(auto id:edits) groups[id].editing=false;
        edits.clear();
    }
    void bind(SharedAir &air,Work &w) {
        if(!unbound) {
            for(unsigned i=1;i<groups.size();++i) if(groups[i].remap) {
                edit(i);
                groups[i].pending=0;
            }
        }
        for(auto &[k,v]:air.values) if(unbound || !k.owner) attach(air,k,w);
        resize(air.values,w);
        unbound=false;
    }
    void finish(SharedAir &air,bool ordered,Work &w) {
        if(!ordered) for(auto &[k,v]:air.scratch) if(!k.owner) attach(air,k,w);
        if(!edits.empty()) resize(air.scratch,w);
        w.single=single;w.partial=partial;w.dense=dense;
        w.slotCapacity=cells.capacity();
    }
    void summarize(SharedAir &air,Work &w) {
        if(unbound) bind(air,w);
        if(!air.policy.adaptive) return;
        for(unsigned i=1;i<groups.size();++i) {
            auto &g=groups[i];
            if(!g.mask || !g.dirty) continue;
            ++w.summaries;
            Summary a;
            a.fine=g.fine;
            int n=std::popcount(g.mask);
            for(int j=0;j<n;++j) a.include(cells[g.base+j].input);
            if(a.total!=totals[i]) {
                g.external=true;
                for(auto other:g.adjacent) if(other) groups[other].external=true;
            }
            totals[i]=a.total;
            g.updated=a.contrast(air.policy.threshold);
        }
    }
};

int SharedAir::localSlot(Vec point) const {
    auto k=address(point);
    return local?local->find(k):-1;
}

template<class Directory>
bool SharedAir::decide(Directory &c,double speed,const AirPanels *panels,std::span<const Deposit> deposits,
                       const std::vector<Box> &boxes,Work &w) {
    c.nextPins.clear();
    for(auto &s:deposits) {
        require(world.contains(s.point));
        if(s.amount!=Contents{}) c.nextPins.push_back(parent(s.point));
    }
    c.refresh|=panels!=geometry.get() || c.pins!=c.nextPins;
    c.pins.swap(c.nextPins);
    c.each([&](unsigned,auto &g) {
        auto lo=g.origin();
        bool projected=std::any_of(boxes.begin(),boxes.end(),[&](Box b){return b.contains(lo);});
        int axes=(projected || (policy.adaptive && policy.refineNeighbours))?3:(speed!=0?1:0);
        g.hot=false;
        if(!policy.adaptive) {g.axes=axes;return;}
        bool contrast=g.dirty?g.varied(policy.threshold):g.contrast;
        // An internal contrast already asks for all receiving faces.
        // Variations outside the parent cannot change that request.
        if(g.axes!=axes || contrast!=g.contrast || (!contrast && axes && g.external)) {
            ++w.decisions;
            unsigned requests=contrast?64:0;
            Summary a;
            a.total=c.total(g);
            for(int f=0;f<2*axes;++f) {
                auto other=c.across(g,f);
                if((other || world.contains(Maintenance::neighbour(lo,f))) &&
                   (contrast || a.edge(other?c.total(*other):Contents{})))
                    requests|=64|(1u<<f);
            }
            c.refresh|=g.requests!=requests;
            g.requests=requests;
            g.axes=axes;
            g.contrast=contrast;
        } else ++w.reused;
        g.dirty=g.external=false;
    });
    if(!policy.adaptive || !c.refresh) return false;
    ++w.layouts;
    c.refresh=false;
    auto &next=c.next;
    next.reset();
    for(auto id:c.pins) next.insert(id);
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        if(world.contains(t.low)) next.insert(parent(t.low));
        if(world.contains(t.high)) next.insert(parent(t.high));
    }
    c.each([&](unsigned id,auto &g) {
        if(!g.requests) return;
        next.insert(id);
        for(int f=0;f<6;++f) if(g.requests&(1u<<f)) next.insert(parent(Maintenance::neighbour(g.origin(),f)));
    });
    return true;
}

template<class Directory>
bool SharedAir::repartition(Directory &c,Work &w) {
    auto &replacement=c.replacement;
    replacement.clear();
    c.each([&](unsigned,auto &g) {
        auto lo=g.origin();
        g.remap=g.detailed()!=(pitch(lo)==.5);
        if(g.remap) remap(replacement,address(lo),c.total(g),!g.detailed(),w);
    });
    if(!w.splits && !w.merges) return false;
    for(size_t i=0;i<values.size();++i)
        if(!c.route(values[i].first,i).group->remap) replacement.push_back(values[i]);
    if(replacement.size()>budget) throw std::length_error("Shared air refinement budget");
    std::sort(replacement.begin(),replacement.end(),[](auto &a,auto &b){return a.first<b.first;});
    return true;
}

std::vector<Box> SharedAir::supports(const AirPanels *panels) const {
    std::vector<Box> boxes;
    // Use common metre blocks across the 0.5 m and 1 m inventory
    // experiments. Never split a coarse donor between two operators.
    double h=std::max(1.,policy.pitch),pad=policy.halo;
    auto include=[&](Vec p) {
        if(policy.extended) return;
        Vec l{std::floor(p.x/h)*h,std::floor(p.y/h)*h,std::floor(p.z/h)*h};
        Vec m{pad,pad,pad};
        Box b{maximum(world.lo,l-m),minimum(world.hi,l+m+Vec{h,h,h})};
        // Join to closure before solving. No cut can divide a connected
        // slab or let two pressure operators prescribe the same correction.
        for(size_t j=0;j<boxes.size();) {
            auto a=boxes[j];
            if(!overlaps(a,b)) {++j;continue;}
            b={minimum(a.lo,b.lo),maximum(a.hi,b.hi)};
            if(a==b) return;
            boxes.erase(boxes.begin()+j);
            j=0;
        }
        if(boxes.size()>=512) throw std::length_error("Shared air region budget");
        boxes.push_back(b);
    };
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        bool inside=world.contains(t.low);
        require(inside==world.contains(t.high));
        if(!inside) continue;
        // A coarse mixed inventory spanning a slab would leak around it.
        if(!policy.adaptive) require(pitch(t.low)==.5 && pitch(t.high)==.5);
        include(t.low);
        include(t.high);
    }
    if(policy.extended) return {world};
    if(cache || local) {
        for(auto p:(cache?cache->hot:local->hot)) include(p);
        return boxes;
    }
    for(size_t i=0;i<records();++i) {
        auto [key,v]=observedEntry(i);
        if(!v.joules) continue;
        Vec pos=low(key);
        if(std::abs(v.joules)>policy.threshold*AirField::capacity*volume(pitch(pos))) include(pos);
    }
    return boxes;
}

// Repartition the beginning-of-step inventory. Absent children participate
// in variation as zero excess, without materializing any ambient records.
void SharedAir::adapt(const SharedAir &old,double speed,const AirPanels *panels,
                      std::span<const Deposit> deposits,const std::vector<Box> &boxes,Work &work) {
    Timer timer(policy.timings);
    ParentIndex index;
    std::vector<Summary> groups;
    auto mark=[&](Vec p) {
        if(world.contains(p)) refined.insert(parent(p));
    };
    for(auto &s:deposits) {
        require(world.contains(s.point));
        if(s.amount!=Contents{}) mark(s.point);
    }
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        mark(t.low);
        mark(t.high);
    }
    for(auto &[key,v]:old.values) {
        Vec pos=low(key);
        auto i=index.insert(parent(pos));
        if(i==groups.size()) groups.emplace_back();
        auto &a=groups[i];
        if(!a.count) {
            a.lo={std::floor(pos.x),std::floor(pos.y),std::floor(pos.z)};
            a.fine=old.pitch(pos)==.5;
        }
        a.include(v);
    }
    work.summaries=work.decisions=groups.size();
    timer.mark(work,Work::summary);
    for(auto &a:groups) {
        unsigned id=parent(a.lo);
        bool projected=std::any_of(boxes.begin(),boxes.end(),[&](Box b){return b.contains(a.lo);});
        int axes=(projected || (policy.adaptive && policy.refineNeighbours))?3:(speed!=0?1:0);
        bool contrast=a.contrast(policy.threshold);
        if(contrast) refined.insert(id);
        for(int d=0;d<axes;++d) for(int sign:{-1,1}) {
            Vec p=a.lo+axis[d]*sign;
            if(!world.contains(p)) continue;
            auto other=index.find(parent(p));
            Contents v=other==index.count?Contents{}:groups[other].total;
            // Include receivers and the implicit reconstruction stencil.
            if(contrast || a.edge(v)) {
                refined.insert(id);
                mark(p);
            }
        }
    }
    timer.mark(work,Work::decision);
    for(auto &a:groups) {
        bool fine=pitch(a.lo)==.5;
        if(a.fine==fine) continue;
        remap(values,address(a.lo),a.total,fine,work);
    }
    if(!work.splits && !work.merges) {values=old.values;timer.mark(work,Work::remap);return;}
    for(auto &entry:old.values) {
        auto p=low(entry.first);
        if(old.pitch(p)==pitch(p)) values.push_back(entry);
    }
    if(values.size()>budget) throw std::length_error("Shared air refinement budget");
    std::sort(values.begin(),values.end(),[](auto &a,auto &b){return a.first<b.first;});
    timer.mark(work,Work::remap);
}

SharedAir::Work SharedAir::advance(double seconds,double speed,std::shared_ptr<const AirPanels> panels,
                                  std::span<const Deposit> deposits,AirMixing mixing) {
    return advanceWith(seconds,speed,std::move(panels),deposits,nullptr,mixing);
}

const FlowParcelGrid::Faces &SharedAir::tile(const Region &r,Vec point) {
    auto offset=(point-r.box.lo)*2,span=(r.box.hi-r.box.lo)*2;
    int index=int(offset.x)+int(span.x)*(int(offset.y)+int(span.y)*int(offset.z));
    return r.flow.movement()[index];
}

SharedAir::Work SharedAir::advanceWith(double seconds,double speed,std::shared_ptr<const AirPanels> panels,
                                     std::span<const Deposit> deposits,Exchange *exchange,AirMixing mixing) {
    require(mixing.valid(seconds));
    if(mixing.schedule!=AirMixing::Schedule::indexed)
        require(mixing.indexed && policy.persistent && !policy.adaptive && !policy.compact);
    require(seconds>0 && std::isfinite(seconds) && std::abs(speed)<=1);
    require(!exchange || (deposits.empty() && policy.persistent && policy.pitch==.5 && !policy.adaptive));
    Work work;
    Timer timer(policy.timings);
    auto boxes=supports(panels.get());
    // Defer isolated shrinkage only. Resolve the actual movement support
    // before selecting the transport stencil. Never bridge a split.
    std::vector<unsigned> ages;
    if(policy.hold && geometry==panels) {
        ages.resize(boxes.size());
        for(size_t i=0;i<boxes.size();++i) {
            auto &b=boxes[i];
            for(auto &r:regions) {
                if(r.box==b || r.age>=policy.hold || !aligned(b,r.box,.5)) continue;
                if(std::any_of(boxes.begin(),boxes.end(),[&](auto &other) {
                    return &other!=&b && overlaps(r.box,other);
                })) continue;
                b=r.box;
                ages[i]=r.age+1;
                ++work.held;
                break;
            }
        }
    }
    timer.mark(work,Work::support);
    if(!policy.adaptive && !policy.persistent)
        return transport<false>(seconds,speed,std::move(panels),deposits,boxes,ages,work,mixing);
    auto advanceDirect=[&]<class Directory>(std::shared_ptr<Directory> &state) {
        // A second writer starts cold. Do not mutate a reader's derived data.
        if(!state || state.use_count()!=1) state=std::make_shared<Directory>();
        auto &c=*state;
        bool layout=false,remapped=false;
        try {
            c.summarize(*this,work);
            timer.mark(work,Work::summary);
            if(exchange && exchange->localized) {
                // Fixed, unlimited transport needs no adaptive neighbour votes.
                if(!exchange->selective) c.each([](unsigned,auto &g){g.hot=false;});
            } else layout=decide(c,speed,panels.get(),deposits,boxes,work);
            timer.mark(work,Work::decision);
            if(layout) {
                std::swap(refined,c.next);
                remapped=repartition(c,work);
                if(remapped) {
                    values.swap(c.replacement);
                    c.bind(*this,work);
                }
            }
            timer.mark(work,Work::remap);
            auto result=transport<true>(seconds,speed,std::move(panels),deposits,boxes,ages,work,mixing,&c,exchange);
            // Release high-water workspace after large retirements.
            if(!records() || c.oversized(records()))
                state.reset();
            return result;
        } catch(...) {
            if(remapped) values.swap(c.replacement);
            if(layout) std::swap(refined,c.next);
            state.reset();
            throw;
        }
    };
    if(policy.compact) return advanceDirect(local);
    if(policy.persistent) return advanceDirect(cache);
    // Only lend unpublished scratch buffers to the proposal. The previous
    // inventory, pressure snapshots and addressing survive failed proposals.
    SharedAir proposal(width,height,world,detail,policy);
    proposal.wind=wind;
    proposal.geometry=geometry;
    proposal.regions=regions;
    proposal.adapt(*this,speed,panels.get(),deposits,boxes,work);
    proposal.lookup.swap(lookup);
    proposal.scratch.swap(scratch);
    work=proposal.transport<false>(seconds,speed,std::move(panels),deposits,boxes,ages,work,mixing);
    *this=std::move(proposal);
    return work;
}

namespace {
constexpr double maxDriftK=.01;
}

// Same support, local panels and wind have already been established.
// Check the last accepted forcing, never a succession of small changes.
bool SharedAir::holdMovement(const Region &prior,const Exchange &step,
                             std::span<const Routing::Input> inputs,Work &w) const {
    auto &m=*prior.movement;
    auto unchanged=[&] {
        size_t index=0;
        for(auto &s:step.sources) if(prior.box.contains(s.point)) {
            if(index==m.sources.size()) return false;
            auto &a=m.sources[index++];
            if(a.point!=s.point || a.watts!=s.watts || std::abs(a.intensity-s.intensity)>.025) return false;
        }
        return index==m.sources.size();
    };
    if(!unchanged()) {
        ++w.movementSources;
        return false;
    }
    // Refresh early if the next transport interval would straddle expiry.
    if(step.end-m.start>step.maxAge) {
        ++w.movementExpired;
        return false;
    }
    if(step.driftK) {
        size_t present=0;
        double peak=0;
        // These are the represented gas inputs only. A missing reference
        // sample triggers a conservative refresh, including retirement.
        for(auto [slot,tile]:inputs) {
            auto before=m.degrees[tile];
            present+=before!=0;
            auto now=values[slot].second.joules/(AirField::capacity*.125);
            peak=std::max(peak,std::abs(now-before));
        }
        w.movementChecks+=inputs.size();
        w.movementMaxK=std::max(w.movementMaxK,peak);
        if(peak>step.driftK || present!=m.nonzero) {
            ++w.movementDrift;
            return false;
        }
    }
    return true;
}

// Reserve retained phases in relative time. Index zero means the very
// next tick. Assign largest new supports first, with spatial tie breaks.
// Disjoint boxes have distinct lower corners. No timing or reader input.
void SharedAir::distribute(std::span<Region> staged,unsigned period) {
    std::array<size_t,32> load{};
    std::vector<Region*> pending;
    for(auto &r:staged) if(r.window) {
        if(r.duration) load[r.duration-r.elapsed]+=r.faces().size();
        else pending.push_back(&r);
    }
    std::sort(pending.begin(),pending.end(),[](auto a,auto b){
        auto x=a->faces().size(),y=b->faces().size();
        if(x!=y) return x>y;
        for(int d=0;d<3;++d) if(a->box.lo[d]!=b->box.lo[d]) return a->box.lo[d]<b->box.lo[d];
        return false;
    });
    for(auto r:pending) {
        unsigned best=0;
        for(unsigned i=1;i<period;++i) if(load[i]<=load[best]) best=i;
        r->duration=best+1;
        load[best]+=r->faces().size();
    }
}

const SharedAir::Window::Delta *SharedAir::Window::find(int tile) const {
    if(rows.empty()) return &increments[tile];
    auto i=std::lower_bound(rows.begin(),rows.end(),tile,[](auto &r,int k){return r.tile<k;});
    return i!=rows.end() && i->tile==tile?&i->change:nullptr;
}

bool SharedAir::Window::matches(std::span<const double> next) const {
    auto close=[](double a,double b){return std::abs(a-b)<=maxDriftK;};
    if(rows.empty()) return std::equal(next.begin(),next.end(),degrees.begin(),close);
    size_t i=0;
    for(auto &r:rows) {
        while(i<size_t(r.tile)) if(!close(next[i++],0)) return false;
        if(!close(next[i++],r.degrees)) return false;
    }
    while(i<next.size()) if(!close(next[i++],0)) return false;
    return true;
}

// A first-order interval only moves the starting donors. Receivers
// become donors at renewal. Discover each channel independently.
bool SharedAir::sparsePlan(Window &window,const Region &region,std::span<const Routing::Input> gas,
                           std::span<const Routing::Input> oxygen,const Exchange &exchange,double seconds) const {
    struct Node {int tile; Window::Delta base{},change{};};
    ParentIndex positions;
    std::vector<Node> nodes;
    nodes.reserve(gas.size()+oxygen.size());
    positions.reserve(nodes.capacity());
    auto ensure=[&](int tile) {
        auto i=positions.insert(unsigned(tile));
        if(i==nodes.size()) nodes.push_back({tile});
        return i;
    };
    // Bind before indexing. Appending a receiver can relocate the vector.
    for(auto [slot,tile]:gas) {
        auto i=ensure(tile);
        nodes[i].base.gas=entry(slot).second;
    }
    for(auto input:oxygen) {
        auto i=ensure(input.tile);
        nodes[i].base.oxygen=exchange.deficitAt(region.centre(input.tile));
    }
    auto faces=region.faces();
    auto span=(region.box.hi-region.box.lo)*2;
    int stride[]={1,int(span.x),int(span.x)*int(span.y)};
    Window::Delta out{};
    double topJ=0;
    size_t donors=nodes.size();
    // Gas donors precede any oxygen-only donors. Receivers cannot relay.
    for(size_t i=0;i<donors;++i) {
        auto tile=nodes[i].tile;
        auto [v,missing]=nodes[i].base;
        if(v.joules<0 || v.smoke<0) return false;
        auto &face=faces[tile];
        double spent=0;
        for(int f=0;f<6;++f) {
            int d=f/2,sign=f%2?1:-1;
            double speed=f%2?face.high[d]:-face.low[d];
            if(speed<=0) continue;
            double share=speed*seconds/.5;
            spent+=share;
            if(spent*exchange.period>.25) return false;
            auto dest=region.centre(tile)+axis[d]*(sign*.5);
            bool inside=region.box.contains(dest);
            if(!inside && world.contains(dest)) return false;
            auto destIndex=inside?ensure(tile+sign*stride[d]):0;
            auto &to=inside?nodes[destIndex].change:out;
            auto &node=nodes[i];
            Contents moved{v.smoke*share,v.joules*share};
            add(node.change.gas,{-moved.smoke,-moved.joules});
            add(to.gas,moved);
            if(!inside && dest.y>=world.hi.y) topJ+=moved.joules;
            node.change.oxygen-=missing*share;
            to.oxygen+=missing*share;
        }
    }
    constexpr double capacity=.125*AirField::capacity;
    std::vector<Window::Row> rows;
    std::vector<Window::Trigger> triggers;
    rows.reserve(nodes.size());
    std::sort(nodes.begin(),nodes.end(),[](auto &a,auto &b){return a.tile<b.tile;});
    for(auto &node:nodes) {
        int tile=node.tile;
        auto [v,missing]=node.base;
        auto delta=node.change;
        auto last=evaluate(v,delta.gas,exchange.period);
        double deficit=evaluate(missing,delta.oxygen,exchange.period);
        double start=window.degrees[tile],end=last.joules/capacity;
        if(!(last.smoke>=0 && end>=0 && end<=1 && std::abs(end-start)<=maxDriftK &&
             deficit>=0 && deficit<AirField::oxygen*.125)) return false;
        if((v!=Contents{} && last==Contents{}) || (missing && !deficit)) return false;
        if(last==Contents{} && !deficit) continue;
        rows.push_back({tile,v==Contents{} && last!=Contents{},!missing && deficit>0,start,delta});
        double threshold=policy.threshold*capacity;
        if(std::max(v.joules,last.joules)<=threshold) continue;
        unsigned ages=0;
        for(unsigned j=0;j<exchange.period;++j) {
            v.joules+=delta.gas.joules;
            if(v.joules>threshold) ages|=1u<<j;
        }
        auto p=region.centre(tile);
        if(ages) triggers.push_back({{std::floor(p.x),std::floor(p.y),std::floor(p.z)},ages});
    }
    if(rows.empty()) return false;
    window.rows=std::move(rows);
    window.triggers=std::move(triggers);
    window.exported=out;
    window.topJ=topJ;
    window.certified=true;
    std::vector<double>{}.swap(window.degrees);
    return true;
}

// First-order transport over a bounded interval. Evaluate all faces at
// the starting state and publish equal slices. Require a dense, isolated
// support so no address or outside dependency is deferred by this plan.
bool SharedAir::plan(Window &window,const Region &region,std::span<const Routing::Input> inputs,
                     const Exchange &exchange,double seconds) const {
    auto faces=region.faces();
    if(inputs.size()!=faces.size()) return false;
    auto span=(region.box.hi-region.box.lo)*2;
    int stride[]={1,int(span.x),int(span.x)*int(span.y)};
    std::vector<Window::Delta> change(inputs.size());
    Window::Delta out{};
    double topJ=0;
    for(auto [slot,tile]:inputs) {
        auto [k,v]=entry(slot);
        Vec p=low(k)+Vec{.25,.25,.25};
        double deficit=exchange.deficitAt(p);
        if(!(v.joules>0 && v.smoke>0 && deficit>0)) return false;
        auto &face=faces[tile];
        double spent=0;
        for(int f=0;f<6;++f) {
            int d=f/2,sign=f%2?1:-1;
            double speed=f%2?face.high[d]:-face.low[d];
            if(speed<=0) continue;
            double share=speed*seconds/.5;
            spent+=share;
            if(spent*exchange.period>.25) return false;
            Vec dest=p+axis[d]*(sign*.5);
            bool inside=region.box.contains(dest);
            if(!inside && world.contains(dest)) return false;
            auto &target=inside?change[tile+sign*stride[d]]:out;
            auto &source=change[tile];
            Contents moved{v.smoke*share,v.joules*share};
            add(source.gas,{-moved.smoke,-moved.joules});
            add(target.gas,moved);
            if(!inside && dest.y>=world.hi.y) topJ+=moved.joules;
            source.oxygen-=deficit*share;
            target.oxygen+=deficit*share;
        }
    }
    for(auto [slot,tile]:inputs) {
        auto &delta=change[tile];
        if(std::abs(delta.gas.joules)*exchange.period>maxDriftK*.125*AirField::capacity) return false;
        double end=exchange.deficitAt(low(entry(slot).first))+delta.oxygen*exchange.period;
        if(!(end>0 && end<AirField::oxygen*.125)) return false;
    }
    if(exchange.defer) {
        // A fixed increment is monotone even with rounded additions. Check
        // both endpoints before deferring. A near-limit plan can stay eager.
        window.certified=true;
        auto extent=region.box.hi-region.box.lo;
        int nx=int(extent.x),ny=int(extent.y);
        std::vector<unsigned> masks(inputs.size()/8);
        double capacity=.125*AirField::capacity;
        for(auto [slot,tile]:inputs) {
            auto [k,v]=entry(slot);
            auto &delta=change[tile];
            auto last=evaluate(v,delta.gas,exchange.period);
            double end=last.joules/capacity;
            double missing=evaluate(exchange.deficitAt(low(k)),delta.oxygen,exchange.period);
            if(!(last.smoke>0 && last.joules>0 && end<=1 &&
                 std::abs(end-window.degrees[tile])<=maxDriftK &&
                 missing>0 && missing<AirField::oxygen*.125)) {
                window.certified=false;
                window.triggers.clear();
                break;
            }
            // Only a tile straddling the pressure threshold needs its
            // intermediate ages checked. Preserve strict > on the exact tick.
            double threshold=policy.threshold*capacity;
            bool firstHot=v.joules>threshold,lastHot=last.joules>threshold;
            if(!firstHot && !lastHot) continue;
            unsigned ages=~0u;
            if(firstHot!=lastHot) {
                ages=0;
                for(unsigned j=0;j<exchange.period;++j) {
                    v.joules+=delta.gas.joules;
                    if(v.joules>threshold) ages|=1u<<j;
                }
            }
            auto pos=low(k)-region.box.lo;
            masks[int(pos.x)+nx*(int(pos.y)+ny*int(pos.z))]|=ages;
        }
        if(window.certified) for(int i=0;i<int(masks.size());++i) if(masks[i]) {
            Vec pos{double(i%nx),double(i/nx%ny),double(i/nx/ny)};
            window.triggers.push_back({region.box.lo+pos,masks[i]});
        }
    }
    window.increments=std::move(change);
    window.exported=out;
    window.topJ=topJ;
    return true;
}

bool AirMixing::valid(double dt) const {
    // Finest edge = .5 m. Six fully open neighbours lose at most
    // 6 D dt / .5² of one cell. Leave margin for rounding.
    using S=AirMixing::Schedule;
    if(schedule!=S::indexed && schedule!=S::sweep && schedule!=S::events && schedule!=S::subcycle && schedule!=S::hybrid) return false;
    if((ownerMetres!=1 && ownerMetres!=2) || fastEndX>512 || fastEndX%ownerMetres) return false;
    return heat>=0 && soot>=0 && std::max(heat,soot)*dt<=.04 &&
        std::isfinite(minK) && minK>=0 && std::isfinite(minGramsPerM3) && minGramsPerM3>=0;
}

static double mixGradient(double x,double band) {
    return std::copysign(std::max(0.,std::abs(x)-band),x);
}

// A fixed half-metre layout already has a spatial directory. Its staged
// output is the snapshot, except for quiet records outside a sparse sweep.
// Keep the reference's slot and face order, including implicit arrivals.
template<class Put,class Direct>
void SharedAir::mixIndexed(double dt,AirMixing law,const AirPanels *panels,Maintenance &c,
                           const Routing *partial,Put put,Direct direct,Work &work) {
    work.indexedMix=true;
    struct Row {
        Contents delta{};
        int cut=-1;
        bool present{},active{};
    };
    // Advection arrivals follow packed records. Freeze their count, since
    // the first write to an implicit neighbour can also append to scratch.
    const size_t old=records(),arrived=scratch.size();
    auto read=[&](size_t i) {
        if(i>=old) return scratch[i-old].second;
        return partial && partial->donors[i].region<0?entry(i).second:c.output[i];
    };
    auto locate=[&](Key k) {
        int slot=c.find(k);
        if(slot>=0 || !arrived) return slot;
        int j=lookup[scratchSlot(k)];
        return j>=0 && size_t(j)<arrived?int(old)+j:-1;
    };
    double heatBand=law.minK*AirField::capacity;
    std::vector<Row> rows(old+arrived);
    work.mixBytes=rows.capacity()*sizeof(Row);
    for(size_t i=0;i<rows.size();++i) {
        auto v=read(i);
        if(!(law.heat && v.joules) && !(law.soot && v.smoke)) continue;
        rows[i].present=true;
        rows[i].active=(law.heat && std::abs(v.joules*8)>heatBand*.5) ||
                       (law.soot && v.smoke*8>law.minGramsPerM3);
        ++work.mixCells;
        work.mixActive+=rows[i].active;
    }
    if(!work.mixActive) return;
    std::vector<std::array<double,6>> cuts;
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        if(!world.contains(t.low)) continue;
        for(int s:{0,1}) {
            int index=locate(address(s?t.low:t.high));
            if(index<0 || !rows[index].active) continue;
            int &cut=rows[index].cut;
            if(cut<0) {
                cut=int(cuts.size());
                cuts.emplace_back().fill(.25);
            }
            cuts[cut][2*t.axis+s]=t.open;
        }
    }
    work.mixBytes+=cuts.capacity()*sizeof(cuts[0]);
    bool prepared=work.preparedDonors==old;
    for(size_t i=0;i<rows.size();++i) {
        auto &a=rows[i];
        if(!a.active) continue;
        auto v=read(i);
        auto [group,child]=i<old?c.owners[i]:Maintenance::Owner{};
        for(int f=0;f<6;++f) {
            double area=a.cut<0?.25:cuts[a.cut][f];
            if(!area) continue;
            int peer;
            if(i>=old) peer=-1;
            else if(prepared) peer=c.receivers[i][f];
            else {
                unsigned bit=4u>>(f/2);
                auto dest=bool(child&bit)==bool(f%2)?group->adjacent[f]:group;
                peer=dest?dest->slot[child^bit]:-1;
            }
            Key k;
            if(peer<0) {
                k=i<old?entry(i).first:scratch[i-old].first;
                k[f/2]+=(f&1)?1:-1;
                if(!world.contains(low(k))) continue;
                if(arrived) peer=locate(k);
            }
            if(peer>=0 && !(f&1) && rows[peer].active) continue;
            bool present=peer>=0 && rows[peer].present;
            auto b=present?read(peer):Contents{};
            double scale=dt*area*2;
            Contents q{scale*law.soot*mixGradient(v.smoke*8-b.smoke*8,law.minGramsPerM3),
                       scale*law.heat*mixGradient(v.joules*8-b.joules*8,heatBand)};
            if(q==Contents{}) continue;
            if(peer<0) put(k,q);
            else add(rows[peer].delta,q);
            ++work.mixTiles;
            work.mixArrivals+=!present;
            add(work.mixed,{std::abs(q.smoke),std::abs(q.joules)});
            add(a.delta,{-q.smoke,-q.joules});
        }
    }
    for(size_t i=0;i<old;++i)
        if(rows[i].delta!=Contents{}) direct(int(i),rows[i].delta);
    for(size_t j=0;j<arrived;++j) add(scratch[j].second,rows[old+j].delta);
}

// Mix on the same staged gas and shared pressure field as mixIndexed.
// The queue is a disposable proof of which owner/channel pairs might
// change. Rebuild from committed values after a fork, restart or failure.
template<class Direct>
void SharedAir::mixOwned(double dt,AirMixing law,const AirPanels *panels,Maintenance &c,
                         const Routing *partial,Direct direct,Work &work) {
    using Book=Maintenance::Appointments;
    using S=AirMixing::Schedule;
    work.indexedMix=true;
    Timer schedule(policy.timings);
    if(!c.appointments) c.appointments=std::make_unique<Book>();
    auto &book=*c.appointments;
    auto &rows=book.rows;
    auto &slots=book.slots;
    auto &due=book.due;
    bool split=law.schedule==S::subcycle;
    bool events=law.schedule==S::events || law.schedule==S::hybrid;
    unsigned enabled=bool(law.heat)+2*bool(law.soot);
    const size_t old=records(),initial=old+scratch.size();
    auto keyAt=[&](size_t i) {return i<old?entry(i).first:scratch[i-old].first;};
    auto read=[&](size_t i) {
        if(i>=old) return scratch[i-old].second;
        return partial && partial->donors[i].region<0?entry(i).second:c.output[i];
    };
    auto locate=[&](Key k) {
        int slot=c.find(k);
        if(slot>=0 || scratch.empty()) return slot;
        int j=lookup[scratchSlot(k)];
        return j<0?-1:int(old)+j;
    };
    // Structural insertions can reorder every packed slot. Reacquire
    // current ordinals from stable metre links, never from an old row.
    for(unsigned i:slots) rows[i]={};
    slots.clear();
    rows.resize(initial);
    bool cold=!book.valid || book.law!=law || panels!=geometry.get();
    book.law=law;
    book.valid=true;
    if(cold || !events) {
        due.clear();
        for(auto &[id,g]:c.parents) due[book.owner(address(g.origin()))]=enabled;
    } else {
        auto changed=[&](unsigned i) {
            auto a=entry(i).second,b=c.output[i];
            unsigned mask=(a.joules!=b.joules)+2*(a.smoke!=b.smoke);
            if(mask) book.signal(keyAt(i),mask,world,work);
        };
        if(partial) for(auto i:partial->active) changed(i);
        else for(unsigned i=0;i<old;++i) changed(i);
    }
    for(size_t i=old;i<initial;++i) book.signal(keyAt(i),Book::channels(read(i)),world,work);
    for(auto [id,bits]:due) {
        unsigned mask=bits&enabled;
        if(!mask) continue;
        ++work.mixOwners;
        work.heatOwners+=mask&1;
        work.sootOwners+=bool(mask&2);
        for(unsigned x=0;x<law.ownerMetres;++x)
            for(unsigned y=0;y<law.ownerMetres;++y)
                for(unsigned z=0;z<law.ownerMetres;++z) {
                    auto it=c.parents.find(id+x+(y<<9)+(z<<18));
                    if(it==c.parents.end()) continue;
                    for(int slot:it->second.slot) if(slot>=0) {
                        rows[slot].mask=mask;
                        slots.push_back(unsigned(slot));
                    }
                }
    }
    // Hash order never chooses a floating-point reduction order.
    std::sort(slots.begin(),slots.end());
    for(unsigned i=unsigned(old);i<initial;++i) {
        rows[i].mask=enabled;
        slots.push_back(i);
    }
    due.clear();
    if(schedule.on) work.scheduleUs=std::chrono::duration<double,std::micro>(
        Timer::Clock::now()-schedule.start).count();

    double heatBand=law.minK*AirField::capacity;
    std::vector<std::array<double,6>> cuts;
    auto fast=[&](Key k) {return split && k[0]<int(2*law.fastEndX);};
    for(int pass=0;pass<1+int(split);++pass) {
        const auto count=slots.size();
        // All slow values remain at the common starting time. The second
        // half sees only fast heat receipts from the first. Slow interfaces
        // accrue both halves before a single coordinated publication.
        for(unsigned i:slots) {
            auto v=read(i);
            auto &r=rows[i];
            if(pass && fast(keyAt(i))) add(v,r.delta);
            r.middle=v;
            r.present=(law.heat && v.joules) || (law.soot && v.smoke);
            r.active=(law.heat && std::abs(v.joules*8)>heatBand*.5) ||
                     (!pass && law.soot && v.smoke*8>law.minGramsPerM3);
            ++work.ownerChecks;
            work.secondChecks+=pass;
            work.mixCells+=r.present;
            work.mixActive+=r.active;
        }
        if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
            if(!world.contains(t.low)) continue;
            for(int side:{0,1}) {
                int i=locate(address(side?t.low:t.high));
                if(i<0 || !rows[i].active) continue;
                auto &cut=rows[i].cut;
                if(cut<0) {
                    cut=int(cuts.size());
                    cuts.emplace_back().fill(.25);
                }
                cuts[cut][2*t.axis+side]=t.open;
            }
        }
        // Rows and scratch can grow while visiting implicit destinations.
        // Never keep references across insertion or rehashing.
        for(size_t j=0;j<count;++j) {
            unsigned i=slots[j];
            if(!rows[i].active) continue;
            auto k=keyAt(i);
            auto a=rows[i].middle;
            for(int f=0;f<6;++f) {
                double area=rows[i].cut<0?.25:cuts[rows[i].cut][f];
                if(!area) continue;
                auto target=k;
                target[f/2]+=f%2?1:-1;
                if(!world.contains(low(target))) continue;
                bool half=fast(k) || fast(target);
                if(pass && !half) continue;
                int peer=-1;
                if(i<old) {
                    auto [group,child]=c.owners[i];
                    unsigned bit=4u>>(f/2);
                    auto dest=bool(child&bit)==bool(f%2)?group->adjacent[f]:group;
                    if(dest) peer=dest->slot[child^bit];
                }
                if(i>=old || (peer<0 && !scratch.empty())) peer=locate(target);
                // A sleeping endpoint sharing a changed face would have
                // been notified along with the writer. Skip other faces.
                if(peer>=0 && (!rows[peer].mask || (!(f&1) && rows[peer].active))) continue;
                auto b=peer<0?Contents{}:rows[peer].middle;
                unsigned mask=rows[i].mask;
                double scale=dt*area*2;
                Contents q{};
                if(mask&1) {
                    ++work.heatChecks;
                    q.joules=scale*(half?.5:1.)*law.heat*mixGradient(a.joules*8-b.joules*8,heatBand);
                }
                if(!pass && (mask&2)) {
                    ++work.sootChecks;
                    q.smoke=scale*law.soot*mixGradient(a.smoke*8-b.smoke*8,law.minGramsPerM3);
                }
                if(q==Contents{}) continue;
                if(peer<0) {
                    receive(target);
                    peer=int(rows.size());
                    rows.emplace_back().mask=enabled;
                    slots.push_back(unsigned(peer));
                }
                // Balanced through-flow still has a live dependency.
                rows[i].live|=Book::channels(q);
                rows[peer].live|=Book::channels(q);
                ++work.mixTiles;
                work.mixArrivals+=!rows[peer].present;
                work.ownerCrossings+=book.owner(k)!=book.owner(target);
                add(work.mixed,{std::abs(q.smoke),std::abs(q.joules)});
                add(rows[i].delta,{-q.smoke,-q.joules});
                add(rows[peer].delta,q);
            }
        }
    }
    for(unsigned i:slots) {
        auto q=rows[i].delta;
        if(events) book.signal(keyAt(i),rows[i].live,world,work);
        if(q==Contents{}) continue;
        if(i<old) direct(int(i),q);
        else add(scratch[i-old].second,q);
    }
    work.mixBytes=rows.capacity()*sizeof(rows[0])+slots.capacity()*sizeof(unsigned)+cuts.capacity()*sizeof(cuts[0]);
}

// Explicit finite-volume exchange after advection, before films and sources.
// Freeze only the participating inventories. New arrivals are written to the
// transaction but cannot propagate a second time during this sweep.
template<class Directory,class Put>
void SharedAir::mix(double dt,AirMixing law,const AirPanels *panels,Directory *c,Put put,Work &work) {
    struct Cell {
        Key key;
        double h;
        Contents density,delta{};
        int cut=-1;
        bool active=false;
    };
    std::vector<Cell> cells;
    double heatBand=law.minK*AirField::capacity;
    auto include=[&](Key k,Contents v) {
        if(!(law.heat && v.joules) && !(law.soot && v.smoke)) return;
        double h=pitch(low(k)),inv=1/volume(h);
        if(cells.empty()) cells.reserve((c?records():0)+scratch.size());
        Contents density{v.smoke*inv,v.joules*inv};
        // Two passive endpoints cannot exceed either deadband, even
        // for opposite signed temperatures. Keep both readable as peers.
        bool active=(law.heat && std::abs(density.joules)>heatBand*.5) ||
                    (law.soot && density.smoke>law.minGramsPerM3);
        work.mixActive+=active;
        cells.push_back({k,h,density,{},-1,active});
    };
    if(c) for(size_t i=0;i<records();++i) {
        auto k=entry(i).first;
        include(k,c->destination(c->route(k,i).slot));
    }
    for(auto &[k,v]:scratch) include(k,v);
    work.mixCells=cells.size();
    work.mixBytes=cells.capacity()*sizeof(Cell);
    if(!work.mixActive) return;
    // Sparse lookup independent of world extent and pressure coverage.
    std::vector<int> table(std::bit_ceil(2*cells.size()),-1);
    auto slot=[&](Key k)->int & {
        unsigned hash=unsigned(k[0])*73856093u ^ unsigned(k[1])*19349663u ^ unsigned(k[2])*83492791u;
        size_t j=hash&(table.size()-1);
        while(table[j]>=0 && cells[table[j]].key!=k) j=(j+1)&(table.size()-1);
        return table[j];
    };
    for(size_t i=0;i<cells.size();++i) slot(cells[i].key)=int(i);

    // Panel-adjacent cells are always fine. Store exceptions on both sides
    // so a lone active donor sees the same physical aperture either way.
    std::vector<std::array<double,6>> cuts;
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        if(!world.contains(t.low)) continue;
        for(int s:{0,1}) {
            int index=slot(address(s?t.low:t.high));
            if(index<0) continue;
            auto &a=cells[index];
            require(a.h==.5);
            if(a.cut<0) {
                a.cut=int(cuts.size());
                cuts.emplace_back().fill(.25);
            }
            cuts[a.cut][2*t.axis+s]=t.open;
        }
    }
    work.mixBytes=cells.capacity()*sizeof(Cell)+table.capacity()*sizeof(int)+cuts.capacity()*sizeof(cuts[0]);
    for(auto &a:cells) {
        if(!a.active) continue;
        Vec lo=low(a.key);
        for(int face=0;face<6;++face) {
            double area=a.cut<0?.25:cuts[a.cut][face];
            if(!area) continue;
            int d=face/2;
            Vec origin=lo+axis[d]*((face&1)?a.h+.25:-.25);
            for(double i=.25;i<a.h;i+=.5) for(double j=.25;j<a.h;j+=.5) {
                Vec p=origin+axis[(d+1)%3]*i+axis[(d+2)%3]*j;
                if(!world.contains(p)) continue;
                auto k=address(p);
                int peer=slot(k);
                if(peer>=0 && !(face&1) && cells[peer].active) continue;
                Contents b=peer<0?Contents{}:cells[peer].density;
                double h=peer<0?pitch(p):cells[peer].h;
                double scale=dt*area*2/(a.h+h);
                Contents q{scale*law.soot*mixGradient(a.density.smoke-b.smoke,law.minGramsPerM3),
                           scale*law.heat*mixGradient(a.density.joules-b.joules,heatBand)};
                if(q==Contents{}) continue;
                ++work.mixTiles;
                add(work.mixed,{std::abs(q.smoke),std::abs(q.joules)});
                add(a.delta,{-q.smoke,-q.joules});
                if(peer>=0) add(cells[peer].delta,q);
                else {
                    ++work.mixArrivals;
                    put(k,q);
                }
            }
        }
    }
    for(auto &a:cells) if(a.delta!=Contents{}) put(a.key,a.delta);
}

template<bool persistent,class Directory>
SharedAir::Work SharedAir::transport(double seconds,double speed,std::shared_ptr<const AirPanels> panels,
                                    std::span<const Deposit> deposits,const std::vector<Box> &boxes,
                                    std::span<const unsigned> ages,Work work,AirMixing mixing,Directory *directory,Exchange *exchange) {
    Timer timer(policy.timings);
    auto *c=persistent?directory:nullptr;
    // Resolve affected supports before settling any pending inventory.
    // Reuse exact local geometry even when another part of the scene changed.
    const bool local=exchange && exchange->localShelter;
    auto priorRegion=[&](Box box) {
        return std::find_if(regions.begin(),regions.end(),[&](auto &r){return r.box==box;});
    };
    struct Match {
        decltype(regions.begin()) prior;
        std::shared_ptr<const AirPanels> walls;
    };
    std::vector<Match> byRegion;
    if(local && panels) {
        byRegion.reserve(boxes.size());
        for(auto box:boxes) {
            auto prior=priorRegion(box);
            auto old=prior==regions.end()?nullptr:prior->panels;
            auto walls=prior!=regions.end() && panels==geometry?old:pressurePanels(*panels,box,old);
            byRegion.push_back({prior,std::move(walls)});
        }
    }
    auto panelAt=[&](size_t i)->const std::shared_ptr<const AirPanels> & {
        return byRegion.empty()?panels:byRegion[i].walls;
    };
    Routing *routes=nullptr;
    const Maintenance::Receivers *receivers=nullptr;
    Transfers *stream=nullptr;
    if constexpr(persistent && std::is_same_v<Directory,Maintenance>) {
        if(exchange && exchange->localized) {
            routes=&c->routes;
            work.routeBuilds=routes->bind(boxes,records(),true,[&](Key k){return c->find(k);},exchange->incremental);
            work.routeTiles=routes->probes;
            work.retainedBoxes=routes->retained;
            if(policy.timings && work.routeBuilds)
                work.bindingUs=std::chrono::duration<double,std::micro>(Timer::Clock::now()-timer.start).count();
        }
    }
    // Settle only the last committed age, before the new pressure solve,
    // sources or contact reads. This is an exact representation change.
    // A failed proposal can retry with pending=0 and the same window age.
    if constexpr(persistent && std::is_same_v<Directory,Maintenance>) {
        if(deferred) {
            Timer settle(policy.timings);
            for(auto &r:regions) if(r.pending) {
                auto match=std::find(boxes.begin(),boxes.end(),r.box);
                if(match!=boxes.end() && exchange && exchange->defer && exchange->period>1 &&
                   r.elapsed<r.duration && !speed && !panelAt(match-boxes.begin()) &&
                   !exchange->driven(r.box)) continue;
                auto apply=[&](unsigned slot,int tile) {
                    auto &[key,v]=values[slot];
                    auto &delta=r.window->increments[tile];
                    v=evaluate(v,delta.gas,r.pending);
                    if(exchange) exchange->settleOxygen(low(key),delta.oxygen,r.pending);
                };
                if(!r.window->rows.empty()) {
                    for(auto &row:r.window->rows) {
                        Vec p=r.centre(row.tile);
                        if(row.change.gas!=Contents{}) {
                            int slot=c->find(address(p));
                            require(slot>=0);
                            auto &v=values[slot].second;
                            v=evaluate(v,row.change.gas,r.pending);
                        }
                        if(row.change.oxygen) exchange->settleOxygen(p,row.change.oxygen,r.pending);
                    }
                } else if(match!=boxes.end() && routes) {
                    for(auto [slot,tile]:routes->inputs[match-boxes.begin()]) apply(slot,tile);
                } else {
                    // The old support may have joined, split or disappeared.
                    auto lo=r.box.lo*2,hi=r.box.hi*2;
                    int tile=0;
                    for(int z=int(lo.z);z<int(hi.z);++z)
                        for(int y=int(lo.y);y<int(hi.y);++y)
                            for(int x=int(lo.x);x<int(hi.x);++x)
                                apply(c->find({x,y,z}),tile++);
                }
                r.pending=0;
                work.settledTiles+=r.window->size();
            }
            if(settle.on) work.settleUs=std::chrono::duration<double,std::micro>(
                Timer::Clock::now()-settle.start).count();
        }
    }
    std::vector<Region> staged;
    staged.reserve(boxes.size());
    ThermalFlow::Batch batch;
    bool compare=exchange && exchange->equivalent && boxes.size()>1 && (local || !panels) &&
                 !policy.fresh && policy.movement==Resolution::fine;
    for(auto b:boxes) {
        unsigned age=ages.empty()?0:ages[staged.size()];
        auto previous=byRegion.empty()?priorRegion(b):byRegion[staged.size()].prior;
        auto &walls=panelAt(staged.size());
        const auto *priorWalls=local?(previous==regions.end()?nullptr:previous->panels.get()):geometry.get();
        bool changed=walls.get()!=priorWalls;
        work.panelRegions+=bool(walls);
        work.panelChanges+=changed;
        auto mode=policy.fresh?ThermalFlow::Mode::fresh:ThermalFlow::Mode::basis;
        ThermalFlow flow=previous!=regions.end()?previous->flow:
            ThermalFlow(width,height,b,mode,ThermalFlow::Boundary::open,policy.fresh?0:policy.tolerance,policy.regionTiles,policy.solver);
        flow.exterior=world;
        flow.resolution=policy.movement;
        auto span=(b.hi-b.lo)*2;
        int nx=int(span.x),ny=int(span.y),n=nx*ny*int(span.z);
        work.cells+=n;
        if(work.cells>budget) throw std::length_error("Shared air movement budget");
        bool carry=previous!=regions.end() && previous->pending;
        bool independent=exchange && exchange->maxAge && routes;
        bool reuse=false;
        if(independent && !carry) {
            Timer check(policy.timings);
            if(previous==regions.end() || changed) ++work.movementTopology;
            else if(speed!=wind) ++work.movementWind;
            else if(previous->movement)
                reuse=holdMovement(*previous,*exchange,routes->inputs[staged.size()],work);
            if(check.on) work.validityUs+=std::chrono::duration<double,std::micro>(
                Timer::Clock::now()-check.start).count();
        }
        // Keep the existing weak-region planner first in line. Only
        // bypass its input gather when the region cannot be enrolled.
        bool candidate=routes && exchange->period>1 && !speed && !wind &&
            !walls && !priorWalls && !exchange->driven(b);
        bool skipGather=reuse && !candidate;
        Timer gather(policy.timings);
        bool certified=carry && exchange->predict;
        bool thermal=certified;
        std::vector<double> degrees;
        if(!certified && !skipGather) degrees.resize(n+1);
        if(skipGather) thermal=previous->thermal;
        else if(certified) {
            work.guardSkips+=n;
        } else if(routes) {
            auto &inputs=routes->inputs[staged.size()];
            work.gathered+=inputs.size();
            for(auto [slot,tile]:inputs) {
                double joules=columns?columns->joules[slot]:values[slot].second.joules;
                if(carry) joules=evaluate(joules,previous->window->find(tile)->gas.joules,previous->pending);
                thermal|=joules!=0;
                degrees[tile]=joules/(AirField::capacity*.125);
            }
        } else for(size_t i=0;i<records();++i) {
            ++work.gathered;
            auto [key,v]=entry(i);
            Vec lo=low(key);
            if(!v.joules || !b.contains(lo)) continue;
            double h=c?(c->route(key,i).group->detailed()?.5:1):pitch(lo);
            thermal=true;
            double t=v.joules/(AirField::capacity*volume(h));
            auto pos=(lo-b.lo)*2;
            int first=int(pos.x)+nx*(int(pos.y)+ny*int(pos.z));
            int count=int(h*2);
            for(int z=0;z<count;++z) for(int y=0;y<count;++y) for(int x=0;x<count;++x)
                degrees[first+x+nx*(y+ny*z)]=t;
        }
        // External inputs always participate. Certified temperature bounds
        // apply only to an uninterrupted interval.
        // Only a matching support can inherit an accepted pressure window.
        bool eligible=candidate && thermal &&
            (certified || std::all_of(degrees.begin(),degrees.end(),[](double t){return std::abs(t)<=1;}));
        bool valid=eligible && previous!=regions.end() && previous->window &&
            (certified || previous->window->matches(degrees));
        bool hold=valid && previous->elapsed<previous->duration;
        require(!carry || hold);
        if(valid && !hold) ++work.expired;
        if(gather.on) work.gatherUs+=std::chrono::duration<double,std::micro>(
            Timer::Clock::now()-gather.start).count();
        ThermalFlow::Work w;
        reuse=reuse && !eligible;
        bool track=independent && !eligible && thermal;
        if(!hold && !reuse && (policy.fresh || previous==regions.end() || thermal || previous->thermal ||
           speed!=wind || changed)) {
            if(policy.timings) w.profile=&work.pressure;
            flow.project(degrees,speed,walls,w,compare && !walls?&batch:nullptr,eligible || track);
            ++work.projections;
            work.sharedProjections+=w.shared;
            work.sharedBuilds+=w.sharedBuild;
            work.skippedSolves+=w.skippedSolves;
            work.skippedRows+=w.skippedRows;
            work.uncached+=w.uncached;
        }
        work.unknowns+=flow.unknowns();
        work.operators+=w.builds;
        work.solves+=w.solves;
        work.hits+=w.reusedPattern;
        work.basisAdds+=w.addedPattern;
        work.basisResets+=w.resetBasis;
        work.rows+=w.rows;
        work.directSolves+=w.direct;
        work.fallbacks+=w.fallbacks;
        work.iterations+=w.iterations;
        work.maxResidual=std::max(work.maxResidual,w.maxResidual);
        work.imbalance=std::max(work.imbalance,w.maxImbalance);
        staged.push_back({b,std::move(flow),thermal,age});
        if(local) staged.back().panels=walls;
        if(reuse) {
            auto &m=staged.back().movement;
            m=previous->movement;
            ++work.movementHolds;
            work.movementOldestMs=std::max(work.movementOldestMs,size_t((exchange->end-m->start)/60));
        } else if(track) {
            auto m=std::make_shared<Movement>();
            m->start=exchange->start;
            for(auto &s:exchange->sources) if(b.contains(s.point)) m->sources.push_back(s);
            m->degrees=std::move(degrees);
            if(exchange->driftK) m->nonzero=std::count_if(m->degrees.begin(),m->degrees.end(),
                                                         [](double t){return t!=0;});
            staged.back().movement=std::move(m);
            ++work.movementRefreshes;
        }
        if(eligible) {
            auto &r=staged.back();
            if(hold) {
                r.window=previous->window;
                r.elapsed=previous->elapsed+1;
                r.duration=previous->duration;
                ++work.holds;
            } else {
                auto window=std::make_shared<Window>();
                window->degrees=std::move(degrees);
                if(exchange->integrated) {
                    Timer prepare(policy.timings);
                    size_t i=staged.size()-1;
                    auto &inputs=routes->inputs[i];
                    // Gathers assign independent tiles. Interval reductions
                    // must recover the original X-fast addition order.
                    if(exchange->retainInputs) {
                        auto order=[](auto a,auto b){return a.tile<b.tile;};
                        if(!std::is_sorted(inputs.begin(),inputs.end(),order))
                            std::sort(inputs.begin(),inputs.end(),order);
                    }
                    // A sparse row has extra address and guard metadata.
                    // Keep the existing dense path at high coverage.
                    bool packed=exchange->sparsePlans && inputs.size()*4<=size_t(n);
                    bool ok=packed?sparsePlan(*window,r,inputs,exchange->oxygenInputs(boxes,i),*exchange,seconds)
                                  :plan(*window,r,inputs,*exchange,seconds);
                    if(!ok) ++work.refusals;
                    if(prepare.on) work.planUs+=std::chrono::duration<double,std::micro>(
                        Timer::Clock::now()-prepare.start).count();
                }
                work.renewTiles+=n;
                work.largestRenewal=std::max(work.largestRenewal,size_t(n));
                r.window=std::move(window);
                r.elapsed=1;
                // An ordinary expiry retains its phase. Only a new
                // appointment can receive a shorter first duration.
                if(valid || !exchange->distributed) r.duration=exchange->period;
                ++work.renewals;
            }
            work.oldest=std::max<size_t>(work.oldest,r.elapsed);
            work.planBytes+=sizeof(Window)+r.window->degrees.capacity()*sizeof(double)
                            +r.window->increments.capacity()*sizeof(Window::Delta)
                            +r.window->rows.capacity()*sizeof(Window::Row)
                            +r.window->triggers.capacity()*sizeof(Window::Trigger);
            bool packed=!r.window->rows.empty();
            if(packed) {
                ++work.sparseWindows;
                work.sparseRows+=r.window->size();
                work.sparseTiles+=n;
            }
            // Publish first arrivals through the normal transaction before
            // suspending either channel. Age one is already in those bases.
            if(exchange->defer && r.window->certified && (!packed || (hold && !exchange->sparseEager))) {
                r.pending=carry?previous->pending+1:1;
                work.deferredTiles+=r.window->size();
            }
            if(r.planned()) {
                ++work.planned;
                work.planTiles+=r.window->size();
                add(work.exported,r.window->exported.gas);
                work.topJ+=r.window->topJ;
            }
        }
    }
    // Every old window either survived on the same support, expired
    // normally, or lost validity (including a retired/split support).
    if(exchange) {
        for(auto &r:regions) work.invalidated+=bool(r.window);
        work.invalidated-=work.holds+work.expired;
        if(exchange->distributed && work.renewals>work.expired)
            distribute(staged,exchange->period);
    }
    if constexpr(persistent && std::is_same_v<Directory,Maintenance>) {
        if(routes) {
            Timer receiver(policy.timings);
            bool changed=exchange->defer && routes->filter(staged);
            if((work.routeBuilds || changed) && exchange->selective) {
                routes->active.clear();
                for(unsigned i=0;i<records();++i)
                    if(routes->donors[i].region>=0 && !routes->suspended(routes->donors[i].region))
                        routes->active.push_back(i);
                if(exchange->indexed) c->prepareReceivers();
            }
            if(exchange->indexed) {
                receivers=c->receivers.data();
                work.preparedBytes=c->receivers.capacity()*sizeof(Maintenance::Receivers);
                work.preparedDonors=c->receivers.size();
                if(exchange->share) stream=&c->stream;
            }
            if(receiver.on) work.receiverUs+=std::chrono::duration<double,std::micro>(
                Timer::Clock::now()-receiver.start).count();
        }
    }
    work.regions=staged.size();
    timer.mark(work,Work::projection);
    if(stream) {
        if(exchange->commonFractions) {
            if(!stream->common(staged)) stream=nullptr;
        } else stream->reset(staged,work.cells);
        exchange->stream=stream;
    }
    scratch.clear();
    if(lookup.size()>std::max<size_t>(32,8*records())) std::vector<int>{}.swap(lookup);
    std::fill(lookup.begin(),lookup.end(),-1);
    // In calm air artificial projection boundaries have zero normal
    // velocity. Every previous pressure trigger is in the selected set.
    bool selective=routes && exchange->selective;
    bool sparse=selective && !speed && routes->active.size()<records();
    size_t count=sparse?routes->active.size():records();
    auto indexAt=[&](size_t j)->size_t {return sparse?routes->active[j]:j;};
    if constexpr(std::is_same_v<Directory,Maintenance>) {
        if(sparse) {
            c->output.resize(records());
            for(unsigned i:routes->active) c->output[i]={};
        } else if(c) c->begin(records());
    } else c->begin(records());
    work.gasStaged=count;
    // A new key, retirement or an external write to an unprojected
    // receiver needs a complete ordered candidate. Preserve old tails.
    auto expand=[&] {
        if(!sparse) return;
        for(size_t i=0;i<records();++i) if(routes->donors[i].region<0 ||
            routes->suspended(routes->donors[i].region))
            c->destination(int(i))=entry(i).second;
        sparse=false;
        work.gasStaged=records();
    };
    auto direct=[&](int slot,Contents v) {
        if(slot<0) return false;
        ++work.direct;
        if(sparse && routes->donors[slot].region<0) expand();
        add(c->destination(slot),v);
        return true;
    };
    auto put=[&](Key k,Contents v) {
        if(v==Contents{}) return;
        if(c && direct(c->find(k),v)) return;
        add(receive(k),v);
    };
    // Keep donor selection fixed even if an incoming transfer expands staging.
    const bool indexed=sparse;
    size_t row=0;
    for(size_t j=0;j<count;++j) {
        size_t index=indexed?routes->active[j]:j;
        auto [key,v]=entry(index);
        Vec lo=low(key);
        auto owner=c?c->route(key,index):typename Directory::Route{};
        auto *group=owner.group;
        if(selective) group->hot=false;
        double h=c?(group->detailed()?.5:1):pitch(lo),spent=0;
        // Across a fine face the low bit on that axis toggles. A coarse
        // receiver has only slot zero. Missing addresses use normal routing.
        auto neighbour=[&](int face,unsigned &child) {
            unsigned bit=4u>>(face/2);
            bool cross=h==1 || bool(owner.child&bit)==bool(face%2);
            auto next=cross?c->across(*group,face):group;
            child=h==1?0:owner.child^bit;
            return next;
        };
        auto send=[&](Vec dest,double fraction) {
            if(fraction<=0) return;
            spent+=fraction;
            if(!(spent<=1)) throw AdvectionLimit{};
            Contents moved{fraction*v.smoke,fraction*v.joules};
            ++work.transfers;
            if(!world.contains(dest)) {
                add(work.exported,moved);
                if(dest.y>=world.hi.y) work.topJ+=moved.joules;
                return;
            }
            double receiver=pitch(dest);
            if(receiver<h) add(work.toFine,moved);
            if(receiver>h) add(work.toCoarse,moved);
            put(address(dest),moved);
        };
        auto active=staged.end();
        if(routes) {
            int region=routes->donors[index].region;
            if(region>=0) active=staged.begin()+region;
            else if(!speed) {
                direct(owner.slot,v);
                continue;
            }
        } else active=std::find_if(staged.begin(),staged.end(),[&](auto &r){return r.box.contains(lo);});
        ++work.gasDonors;
        if(exchange && exchange->integrated && active!=staged.end() && active->planned()) {
            add(v,active->window->find(routes->donors[index].tile)->gas);
            require(v.joules>=0 && v.smoke>=0 && v!=Contents{});
            direct(owner.slot,v);
            ++row;
            continue;
        }
        if(active==staged.end()) {
            // Analytical X wind through the whole face. Only split a
            // coarse donor when its downstream neighbour is detailed.
            Vec dest=lo+Vec{speed<0?-.25:h+.25,.25,.25};
            double share=std::abs(speed)*seconds/h;
            if(policy.limited && share>0 && share<1) {
                if(c) {
                    unsigned before,after;
                    auto up=neighbour(speed>0?0:1,before);
                    auto down=neighbour(speed>0?1:0,after);
                    auto regularGroup=[&](auto g) {
                        return g && g->axes!=3 && g->detailed()==group->detailed();
                    };
                    if(regularGroup(up) && regularGroup(down) && down->index(after)>=0) {
                        int i=up->index(before),j=down->index(after);
                        auto u=i<0?Contents{}:c->prior(i,values);
                        auto d=c->prior(j,values);
                        Contents moved{swept(u.smoke,v.smoke,d.smoke,share),
                                       swept(u.joules,v.joules,d.joules,share)};
                        direct(j,moved);
                        direct(owner.slot,{v.smoke-moved.smoke,v.joules-moved.joules});
                        ++work.transfers;
                        continue;
                    }
                }
                Vec centre=lo+Vec{.25,.25,.25};
                Vec offset{speed>0?h:-h,0,0};
                auto regular=[&](Vec p) {
                    return world.contains(p) && pitch(p)==h &&
                        std::none_of(staged.begin(),staged.end(),[&](auto &r){return r.box.contains(p);});
                };
                if(regular(centre-offset) && regular(centre+offset)) {
                    auto up=at(centre-offset),down=at(centre+offset);
                    Contents moved{swept(up.smoke,v.smoke,down.smoke,share),
                                   swept(up.joules,v.joules,down.joules,share)};
                    put(address(dest),moved);
                    put(key,{v.smoke-moved.smoke,v.joules-moved.joules});
                    ++work.transfers;
                    continue;
                }
            }
            if(h>.5 && world.contains(dest) && pitch(dest)<h) {
                for(double y=0;y<h;y+=.5) for(double z=0;z<h;z+=.5)
                    send(dest+Vec{0,y,z},share*.25/(h*h));
            } else send(dest,share);
        } else {
            // Evaluate the boundary of the inventory cell. Internal
            // movement tiles cancel. Counterflows stay separate.
            auto span=(active->box.hi-active->box.lo)*2;
            auto pos=(lo-active->box.lo)*2;
            int nx=int(span.x),n=int(h*2);
            std::array<int,3> stride{1,nx,nx*int(span.y)};
            int first=int(pos.x)+stride[1]*int(pos.y)+stride[2]*int(pos.z);
            auto faces=active->flow.movement();
            if(c && n==1) {
                int tileIndex=routes?routes->donors[index].tile:first;
                auto &tile=faces[tileIndex];
                // Keep the six faces in the original order for every path.
                auto sweep=[&]<bool prepared,bool share>() {
                    Transfers::Row outgoing;
                    if constexpr(share) outgoing={unsigned(stream->fractions.size()),0};
                    for(int f=0;f<6;++f) {
                        int d=f/2;
                        double rate=f%2?tile.high[d]:-tile.low[d];
                        if(rate<=0) continue;
                        double fraction=rate*.25*seconds/(prepared?.125:volume(h));
                        if constexpr(share) {
                            // The two powers-of-two scalings commute for
                            // normal products. Oxygen handles tiny ones
                            // independently to preserve subnormal rounding.
                            if(fraction<std::numeric_limits<double>::min()*8)
                                outgoing.mask=Transfers::absent;
                            if(outgoing.mask!=Transfers::absent) {
                                outgoing.mask|=1u<<f;
                                stream->fractions.push_back(fraction);
                            }
                        }
                        if(fraction<=0) continue;
                        int slot;
                        bool coarse=false;
                        if constexpr(prepared) slot=receivers[row][f];
                        else {
                            unsigned child;
                            auto other=neighbour(f,child);
                            coarse=other && !other->detailed();
                            slot=other?other->index(coarse?0:child):-1;
                        }
                        if(slot<0) {
                            send(lo+Vec{.25,.25,.25}+axis[d]*(f%2?.5:-.5),fraction);
                            continue;
                        }
                        spent+=fraction;
                        if(!(spent<=1)) throw AdvectionLimit{};
                        Contents moved{fraction*v.smoke,fraction*v.joules};
                        ++work.transfers;
                        if(coarse) add(work.toCoarse,moved);
                        direct(slot,moved);
                    }
                    if constexpr(share) {
                        stream->rows[stream->base[routes->donors[index].region]+tileIndex]=outgoing;
                        ++work.fractionRows;
                    }
                    if constexpr(prepared) ++row;
                };
                if(stream && stream->base[routes->donors[index].region]!=Transfers::unused) {
                    auto replay=[&](int f,double fraction) {
                        int slot=receivers[row][f];
                        if(slot<0) {
                            send(lo+Vec{.25,.25,.25}+axis[f/2]*(f%2?.5:-.5),fraction);
                            return;
                        }
                        spent+=fraction;
                        if(!(spent<=1)) throw AdvectionLimit{};
                        ++work.transfers;
                        direct(slot,{fraction*v.smoke,fraction*v.joules});
                    };
                    if(exchange->commonFractions && stream->replay(routes->donors[index].region,tileIndex,replay)) {
                        ++work.fractionReplays;
                        ++row;
                    } else sweep.template operator()<true,true>();
                }
                else if(receivers) sweep.template operator()<true,false>();
                else sweep.template operator()<false,false>();
                direct(owner.slot,{(1-spent)*v.smoke,(1-spent)*v.joules});
                continue;
            }
            for(int d=0;d<3;++d) for(int sign:{-1,1}) {
                int u=(d+1)%3,w=(d+2)%3;
                int start=first+(sign>0?(n-1)*stride[d]:0);
                Vec base=lo+axis[d]*(sign>0?h+.25:-.25);
                for(int a=0;a<n;++a) for(int b=0;b<n;++b) {
                    auto &tile=faces[start+a*stride[u]+b*stride[w]];
                    double rate=sign>0?tile.high[d]:-tile.low[d];
                    if(rate>0) send(base+axis[u]*(.5*a+.25)+axis[w]*(.5*b+.25),
                                    rate*.25*seconds/volume(h));
                }
            }
        }
        Contents retained{(1-spent)*v.smoke,(1-spent)*v.joules};
        if(c) direct(owner.slot,retained);
        else put(key,retained);
    }
    require(row==work.preparedDonors);
    if(exchange && exchange->sparsePlans) for(auto &r:staged) if(r.elapsed==1 && r.window) {
        for(auto &seed:r.window->rows) {
            if(seed.seedGas) put(address(r.centre(seed.tile)),seed.change.gas);
            work.newGas+=seed.seedGas;
            work.newOxygen+=seed.seedOxygen;
        }
    }
    if(c) work.advectedKeys=scratch.size();
    Maintenance::Appointments *appointments=nullptr;
    if constexpr(persistent && std::is_same_v<Directory,Maintenance>)
        if(!mixing.enabled() || mixing.schedule==AirMixing::Schedule::indexed) c->appointments.reset();
    if(mixing.enabled()) {
        Timer mixingTimer(policy.timings);
        if constexpr(persistent && std::is_same_v<Directory,Maintenance>) {
            // Cheap, already available movement coverage estimate. A
            // dense interval drops the cache. Re-entry starts cold.
            bool dense=mixing.schedule==AirMixing::Schedule::hybrid && (!sparse || count>records()/8);
            if(dense) c->appointments.reset();
            if(mixing.schedule!=AirMixing::Schedule::indexed && !dense) {
                mixOwned(seconds,mixing,panels.get(),*c,sparse?routes:nullptr,direct,work);
                appointments=c->appointments.get();
            } else if(mixing.indexed && !policy.adaptive)
                mixIndexed(seconds,mixing,panels.get(),*c,sparse?routes:nullptr,put,direct,work);
        }
        if(!work.indexedMix) {
            expand();
            mix(seconds,mixing,panels.get(),c,put,work);
        }
        if(c) work.mixedKeys=scratch.size()-work.advectedKeys;
        if(mixingTimer.on) work.mixUs=std::chrono::duration<double,std::micro>(Timer::Clock::now()-mixingTimer.start).count();
    }
    if(stream) {
        work.weights=stream->fractions.size();
        work.preparedBytes+=stream->bytes();
    }
    if(exchange) {
        if(policy.timings)
            work.gasUs=std::chrono::duration<double,std::micro>(Timer::Clock::now()-timer.start).count();
        // Old addresses have direct slots. New arrivals are still staged
        // in scratch. A missing tile is ambient and stays unallocated.
        auto readJ=[&](Vec p) {
            auto k=address(p);
            int slot=c->find(k);
            if(slot>=0) {
                if(local) {
                    // Film receivers must belong to an eager panel support.
                    int region=routes->donors[slot].region;
                    require(region>=0 && staged[region].panels && !staged[region].window);
                }
                if(sparse && routes->donors[slot].region<0) return entry(slot).second.joules;
                return c->destination(slot).joules;
            }
            int i=scratch.empty()?-1:lookup[scratchSlot(k)];
            return i<0?0.:scratch[i].second.joules;
        };
        // The synchronous stage borrows the reader. Keep the capture off the heap.
        deposits=exchange->stage(staged,boxes,std::cref(readJ));
    }
    size_t film=exchange?exchange->filmDeposits:0;
    for(auto &s:deposits) {
        require(s.amount.smoke>=0);
        size_t before=scratch.size();
        put(address(s.point),s.amount);
        if(appointments) appointments->signal(address(s.point),
            Maintenance::Appointments::channels(s.amount),world,work);
        if(c) (film?work.filmKeys:work.sourceKeys)+=scratch.size()-before;
        if(film) --film;
    }
    if(appointments) work.nextOwners=appointments->due.size();
    timer.mark(work,Work::transfer);
    // Validate every affected slot before writing any committed quantity.
    // On stable layouts neither the ordered key vector nor quiet values move.
    bool patch=selective && scratch.empty();
    count=sparse?routes->active.size():records();
    if(patch) {
        c->hot.clear();
        constexpr double capacity=AirField::capacity*.125;
        for(size_t j=0;j<count;++j) {
            auto i=indexAt(j);
            auto v=c->destination(int(i));
            if(v==Contents{}) {patch=false;break;}
            double t=v.joules/capacity;
            require(t>=-200 && t<=2000);
            if(std::abs(v.joules)>policy.threshold*capacity) {
                auto &g=*c->route(entry(i).first,i).group;
                if(!g.hot) {
                    c->hot.push_back(g.origin());
                    g.hot=true;
                }
            }
        }
    }
    // The scratch prefix contains only new keys. The old surviving
    // suffix is already in canonical XYZ order, even on retirement.
    const size_t inserted=scratch.size();
    bool ordered=patch;
    if(patch && work.deferredTiles) {
        size_t extra=0;
        for(auto &r:staged) if(r.pending) extra+=r.window->triggers.size();
        c->hot.reserve(c->hot.size()+extra);
    }
    if(patch) {
        work.gasPublished=count;
        for(size_t j=0;j<count;++j) {
            auto i=indexAt(j);
            auto v=c->destination(int(i));
            if(columns) {
                columns->joules[i]=v.joules;
                columns->smoke[i]=v.smoke;
            } else values[i].second=v;
        }
    } else if(c) {
        expand();
        if(selective) c->each([](unsigned,auto &g){g.hot=false;});
        // Unseen keys alone went through receive(). Existing slots are
        // already in canonical order, including after partial retirement.
        ordered=scratch.empty();
        c->hot.clear();
        if constexpr(std::is_same_v<Directory,Maintenance>) c->unbound=!ordered;
        for(size_t i=0;i<records();++i) {
            auto [k,old]=entry(i);
            auto route=c->route(k,i);
            auto v=c->take(route);
            auto &g=*route.group;
            if(v!=old) g.dirty=true;
            if(ordered && v.joules) {
                double capacity=AirField::capacity*(g.detailed()?.125:1);
                double t=v.joules/capacity;
                require(t>=-200 && t<=2000);
                if(!g.hot && std::abs(v.joules)>policy.threshold*capacity) {
                    c->hot.push_back(g.origin());
                    g.hot=true;
                }
            }
            if(v==Contents{}) continue;
            if(scratch.size()>=budget) throw std::length_error("Shared air inventory budget");
            scratch.emplace_back(k,v);
        }
    }
    if(ordered) ++work.ordered;
    else {
        std::erase_if(scratch,[](auto &e){return e.second==Contents{};});
        auto xyz=[](auto &a,auto &b){return a.first<b.first;};
        if(exchange && exchange->incremental && inserted<=scratch.size()) {
            std::sort(scratch.begin(),scratch.begin()+inserted,xyz);
            std::inplace_merge(scratch.begin(),scratch.begin()+inserted,scratch.end(),xyz);
            work.mergedGas=scratch.size();
            if constexpr(std::is_same_v<Directory,Maintenance>) {
                if(inserted && scratch.size()==records()+inserted) c->extend(*this,work,exchange->retainInputs);
            }
        } else std::sort(scratch.begin(),scratch.end(),xyz);
        for(auto &[k,v]:scratch) if(v.joules) {
            double capacity=AirField::capacity*volume(pitch(low(k)));
            double t=v.joules/capacity;
            require(t>=-200 && t<=2000);
            if(c && std::abs(v.joules)>policy.threshold*capacity) c->hot.push_back(low(k));
        }
    }
    if(work.deferredTiles) {
        // In a structural fallback the full candidate contains the unchanged
        // bases. Replace their pressure triggers with the scheduled ones.
        if(!patch) std::erase_if(c->hot,[&](Vec p) {
            return std::any_of(staged.begin(),staged.end(),[&](auto &r){return r.pending && r.box.contains(p);});
        });
        for(auto &r:staged) if(r.pending) {
            work.triggerVisits+=r.window->triggers.size();
            for(auto &t:r.window->triggers) if(t.ages&(1u<<(r.elapsed-1))) c->hot.push_back(t.point);
        }
    }
    if(c) c->finish(*this,ordered,work);
    if(!patch) {
        work.gasPublished=scratch.size();
        if(columns) columns->replace(scratch);
        else values.swap(scratch);
    }
    deferred=work.deferredTiles!=0;
    regions.swap(staged);
    scratch.clear();
    if(scratch.capacity()>std::max<size_t>(32,4*records())) std::vector<Entry>{}.swap(scratch);
    geometry=std::move(panels);
    wind=speed;
    timer.mark(work,Work::publication);
    return work;
}
} // namespace spatial
