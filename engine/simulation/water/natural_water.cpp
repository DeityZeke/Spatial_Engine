#include "natural_water.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double rho=SettledBasin::density;
constexpr double gravity=SpillField::gravity;
constexpr double tolerance=SpillField::tolerance;
constexpr double unsupported=.75; // m clearance below the donating bed

void batch(records::Writer &w,Liquid b) {
    w.real(b.kg);
    w.real(b.joules);
}
Liquid batch(records::Reader &r) {
    Liquid b{r.real(),r.real()};
    b.validate();
    return b;
}
}

NaturalWater::NaturalWater(unsigned width,unsigned height,const Domains &terrain):nx(width),nz(height) {
    valid(nx && nz && nx<=4096/nz);
    std::vector<double> floors;
    floors.reserve(nx*nz);
    for(unsigned z=0;z<nz;++z) for(unsigned x=0;x<nx;++x) {
        auto probe=terrain.obstacles().first({x+.5,128,z+.5},{0,-1,0},256);
        valid(probe.complete && probe.closestKnown);
        floors.push_back(128-probe.closestKnown->metres);
    }
    build(floors);
}

// Resolve flow even along a flat reach. Joining a breached pool to the
// entire downstream terrace would otherwise teleport water on excavation.
NaturalWater::NaturalWater(unsigned w,unsigned h,std::span<const double> beds):nx(w),nz(h) {
    valid(nx && nz && nx<=4096/nz && beds.size()==nx*nz);
    build(beds,true);
}
void NaturalWater::build(std::span<const double> floor,bool resolved) {
    // W1 constant-area special case per connected flat. No corner flow.
    // Within each flat we assume fast mixing. Adjacent terraces still have
    // to exchange real liquid before either is at the same hydraulic head.
    constexpr unsigned none=~0u;
    region.assign(floor.size(),none);
    std::vector<unsigned> cells;
    for(unsigned i=0;i<floor.size();++i) {
        if(region[i]!=none) continue;
        unsigned id=unsigned(pools.size());
        cells.assign(1,i);
        region[i]=id;
        auto join=[&](unsigned n) {
            if(region[n]==none && floor[n]==floor[i]) {
                region[n]=id;
                cells.push_back(n);
            }
        };
        for(size_t k=0;!resolved && k<cells.size();++k) {
            unsigned j=cells[k];
            if(j%nx) join(j-1);
            if(j%nx+1<nx) join(j+1);
            if(j>=nx) join(j-nx);
            if(j+nx<floor.size()) join(j+nx);
        }
        pools.push_back({floor[i],unsigned(cells.size())});
    }
    for(unsigned i=0;i<floor.size();++i) {
        if(i%nx+1<nx && region[i]!=region[i+1]) edges.push_back({i,i+1});
        if(i+nx<floor.size() && region[i]!=region[i+nx]) edges.push_back({i,i+nx});
    }
}

void NaturalWater::rebase(const Domains &terrain) {
    NaturalWater next(nx,nz,terrain);
    next.added=added;
    next.removed=removed;
    next.packets=packets;
    next.tick=tick;
    // Project each old inventory by footprint onto its new owners. On
    // a split, take the final share as remainder. An intact flat is
    // copied exactly, including on unrelated geometry edits.
    std::vector<std::pair<unsigned,unsigned>> shares;
    for(unsigned i=0;i<region.size();++i)
        if(pools[region[i]].water.kg) shares.emplace_back(region[i],next.region[i]);
    std::sort(shares.begin(),shares.end());
    auto old=pools;
    for(auto i=shares.begin();i!=shares.end();) {
        auto end=std::upper_bound(i,shares.end(),*i);
        auto &pool=old[i->first];
        unsigned n=unsigned(end-i);
        double kg=n==pool.cells ? pool.water.kg : pool.water.kg*(double(n)/pool.cells);
        next.pools[i->second].water.add(pool.water.take(kg));
        pool.cells-=n;
        i=end;
    }
    next.land();
    *this=std::move(next);
}

void NaturalWater::pour(unsigned i,Liquid amount) {
    auto &pool=pools[region.at(i)];
    Liquid total=added;
    total.add(amount);
    valid(total.kg<=1e12);
    pool.water.add(amount);
    added=total;
    land();
    settled=false;
}
Liquid NaturalWater::drain(unsigned i,double kg) {
    auto &pool=pools[region.at(i)];
    auto rest=pool.water;
    auto batch=rest.take(kg);
    removed.add(batch);
    pool.water=rest;
    settled=false;
    return batch;
}

double NaturalWater::transitM3() const {
    double v=0;
    for(auto &f:packets) v+=f.m3;
    return v;
}
Liquid NaturalWater::inventory() const {
    Liquid total;
    for(auto &p:pools) total.add(p.water);
    for(auto &f:packets) total.add({f.m3*rho,f.joules});
    return total;
}
unsigned NaturalWater::wet() const {
    unsigned n=0;
    for(auto &p:pools) if(p.water.kg) n+=p.cells;
    return n;
}
size_t NaturalWater::storageBytes() const {
    return sizeof(*this)+region.capacity()*sizeof(unsigned)+pools.capacity()*sizeof(Terrace)+
        edges.capacity()*sizeof(Edge)+rates.capacity()*sizeof(WaterFlow)+packets.capacity()*sizeof(Flight);
}

void NaturalWater::land() {
    // Contact is with the current landing, including any prior arrivals
    // and newly raised material. Horizontal movement within the one-cell
    // jump is a presentation convention. The receipt belongs to 'to'.
    // Multiple tributaries can arrive at different heights in one tick.
    // A later packet can submerge an earlier one that just missed.
    while(std::erase_if(packets,[&](const Flight &f) {
        auto &p=pools[region[f.to]];
        if(f.height()>p.height()) return false;
        p.water.add({f.m3*rho,f.joules});
        return true;
    })) {}
}

void NaturalWater::advance() {
    valid(tick<UINT64_MAX);
    if(settled) {++tick;return;}
    // Simultaneous transfers at old head. A donor's shared withdrawal
    // cannot exceed its largest single-edge equilibration volume or
    // drain it below its lowest active sill.
    struct Work {double requested{},cap{},factor{};Liquid stock{},in{};};
    std::vector<Work> stage(pools.size());
    std::vector<WaterFlow> flow;
    flow.reserve(rates.size());
    for(auto [a,b]:edges) {
        if(level(a)<level(b)) std::swap(a,b);
        const auto &src=pools[region[a]],&dst=pools[region[b]];
        double donor=src.height(),receiver=dst.height();
        double head=donor-receiver;
        double above=donor-std::max(src.bed,dst.bed);
        if(head<=tolerance || above<=tolerance) continue;
        double inverse=1./src.cells+1./dst.cells;
        double volume=hydraulicVolume(head,inverse,.43*above,gravity,dt);
        auto &w=stage[region[a]];
        w.requested+=volume;
        w.cap=std::max(w.cap,std::min(above*src.cells,head/inverse));
        flow.push_back({a,b,volume/dt});
    }
    for(unsigned i=0;i<pools.size();++i) {
        auto &w=stage[i];
        w.stock=pools[i].water;
        if(w.requested) w.factor=std::min(1.,std::min(w.cap,pools[i].volume())/w.requested);
    }
    auto flying=packets;
    for(auto &f:flying) ++f.age;
    for(auto &f:flow) {
        auto &w=stage[region[f.from]];
        auto liquid=w.stock.take(std::min(w.stock.kg,rho*f.m3s*w.factor*dt));
        f.m3s=liquid.kg/(rho*dt);
        if(!liquid.kg) continue;
        double drop=floor(f.from)-level(f.to);
        if(drop>unsupported) {
            flying.push_back({f.from,f.to,0,floor(f.from),drop,liquid.kg/rho,liquid.joules});
        } else stage[region[f.to]].in.add(liquid);
    }
    for(auto &w:stage) w.stock.add(w.in);
    for(unsigned i=0;i<pools.size();++i) pools[i].water=stage[i].stock;
    rates.swap(flow);
    packets.swap(flying);
    land();
    settled=rates.empty() && flying.empty() && packets.empty();
    ++tick;
}

save::Bytes NaturalWater::checkpoint() const {
    return encode(0x3154414e); // NAT1
}
save::Bytes NaturalWater::encode(unsigned tag) const {
    records::Writer w;
    w.put(tag);
    w.put(nx);
    w.put(nz);
    w.wide(tick);
    batch(w,added);
    batch(w,removed);
    for(unsigned i=0;i<region.size();++i) w.real(floor(i));
    for(auto &p:pools) batch(w,p.water);
    w.put(unsigned(packets.size()));
    for(auto f:packets) {
        w.put(f.from);w.put(f.to);w.put(f.age);
        w.real(f.release);w.real(f.drop);w.real(f.m3);w.real(f.joules);
    }
    w.put(unsigned(rates.size()));
    for(auto f:rates) {w.put(f.from);w.put(f.to);w.real(f.m3s);}
    records::seal(w);
    return std::move(w.data);
}

NaturalWater NaturalWater::restore(records::View bytes,const Domains &terrain) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x3154414e);
    unsigned width=r.get(),height=r.get();
    return readState(r,NaturalWater(width,height,terrain));
}
NaturalWater NaturalWater::readState(records::Reader &r,NaturalWater next) {
    auto width=next.nx,height=next.nz;
    // Rest is derived. A reconstructed dry bed can now contain both
    // active head differences and undelivered packets.
    next.settled=false;
    next.tick=r.wide();
    next.added=batch(r);
    next.removed=batch(r);
    valid(next.added.kg<=1e12 && next.tick<UINT64_MAX);
    for(unsigned i=0;i<next.region.size();++i) valid(next.floor(i)==r.real());
    for(auto &p:next.pools) p.water=batch(r);
    auto edge=[&](unsigned a,unsigned b) {
        if(a>b) std::swap(a,b);
        valid(b<width*height && (b-a==width || (b-a==1 && a/width==b/width)));
        return a*(width*height)+b;
    };
    unsigned count=r.get();
    valid(count<=r.rest.size()/44);
    unsigned previous=0;
    for(unsigned i=0;i<count;++i) {
        Flight f{r.get(),r.get(),r.get(),r.real(),r.real(),r.real(),r.real()};
        auto index=edge(f.from,f.to);
        // Ordered launches, at most one packet per edge in a given
        // step. Subsequent edits can change the original bed heights.
        valid(!i || f.age<next.packets.back().age ||
              (f.age==next.packets.back().age && index>previous));
        previous=index;
        valid(f.release>=-128 && f.release<=128 && f.drop>unsupported && f.release-f.drop>=-128 &&
              f.age<next.tick && f.m3>0 && f.height()>next.level(f.to));
        Liquid{f.m3*rho,f.joules}.validate();
        next.packets.push_back(f);
    }
    count=r.get();
    valid(count<=next.edges.size() && (!count || next.tick));
    for(unsigned i=0;i<count;++i) {
        WaterFlow f{r.get(),r.get(),r.real()};
        auto index=edge(f.from,f.to);
        valid((!i || index>previous) && next.region[f.from]!=next.region[f.to] &&
              f.m3s>=0 && f.m3s*dt<=next.addedM3()*(1+1e-10));
        previous=index;
        next.rates.push_back(f);
    }
    auto out=next.inventory();
    out.add(next.removed);
    valid(r.rest.empty() && std::abs(out.kg-next.added.kg)<=1e-10*(1+next.added.kg) &&
          std::abs(out.joules-next.added.joules)<=1e-10*(1+next.added.joules));
    return next;
}
} // namespace spatial
