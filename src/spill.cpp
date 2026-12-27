#include "spill.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double density=1000.;
constexpr unsigned none=~0u;
void checkLiquid(Liquid b) {
    b.validate();
    valid(b.kg<=1e9 && (!b.kg || b.kg>=1e-100));
}
void combine(Liquid &a,Liquid b) {
    auto old=a;
    a.add(b);
    valid(!b.kg || !old.kg || (a.kg>old.kg && a.kg>b.kg));
}
void canonical(std::vector<unsigned> &v) {
    std::sort(v.begin(),v.end());
    v.erase(std::unique(v.begin(),v.end()),v.end());
}
}

double FallingWater::height(double y) const {
    double t=age*SpillField::dt;
    return y-.5*SpillField::gravity*t*t;
}

SpillField::SpillField(unsigned w,unsigned d,double pitch,double rim,
                       std::span<const double> floors,SpillTank t)
    :nx(w),nz(d),dx(pitch),top(rim),supply(t) {
    valid(w && d && w<=1000000/d && floors.size()==w*d && dx>=.01 && dx<=10 &&
          top<=t.releaseY && t.releaseY<=100 && t.area>0 && t.area<=1e6 &&
          t.opening>=0 && t.opening<=t.area && t.target<w*d);
    checkLiquid(t.water);
    valid(t.water.kg<=1e6*t.area);
    cells.reserve(floors.size());
    for(auto y:floors) {
        valid(y>=-100 && y<top && top-y>=1e-6);
        cells.push_back({y});
    }
    slot.resize(cells.size(),none);
}
double SpillField::level(unsigned i) const {
    auto &p=tile(i);
    return p.floor+p.water.kg/(density*dx*dx);
}
double SpillField::capacity(unsigned i) const {
    return (top-cells[i].floor)*(density*dx*dx);
}
bool SpillField::resting() const {
    return awake.empty() && packets.empty() && !(supply.open && supply.water.kg && supply.opening);
}
size_t SpillField::storageBytes() const {
    return sizeof(*this)+cells.capacity()*sizeof(SpillTile)+
           (awake.capacity()+slot.capacity()+next.capacity())*sizeof(unsigned)+
           staged.capacity()*sizeof(Stage)+(airborne.capacity()+packets.capacity())*sizeof(FallingWater);
}
unsigned SpillField::neighbor(unsigned i,unsigned dir) const {
    switch(dir) {
    case 0:return i%nx+1<nx?i+1:none;
    case 1:return i%nx?i-1:none;
    case 2:return i+nx<cells.size()?i+nx:none;
    default:return i>=nx?i-nx:none;
    }
}
unsigned SpillField::direction(unsigned a,unsigned b) const {
    valid(a<cells.size() && b<cells.size());
    for(unsigned k=0;k<4;++k) if(neighbor(a,k)==b) return k;
    throw std::invalid_argument("spill wall needs adjacent tiles");
}
bool SpillField::blocked(unsigned a,unsigned b) const {
    auto k=direction(a,b);
    return cells[a].walls&(1u<<k);
}
void SpillField::mark(unsigned i,std::vector<unsigned> &out) const {
    out.push_back(i);
    for(unsigned k=0;k<4;++k) {
        auto j=neighbor(i,k);
        if(j!=none) out.push_back(j);
    }
}
void SpillField::wake(unsigned i) {
    awake.reserve(awake.size()+5);
    mark(i,awake);
    canonical(awake);
}
void SpillField::aim(unsigned target) {
    valid(target<cells.size());
    supply.target=target;
}
void SpillField::wall(unsigned a,unsigned b,bool closed) {
    auto k=direction(a,b);
    if(bool(cells[a].walls&(1u<<k))==closed) return;
    wake(a); // includes b
    cells[a].walls^=1u<<k;
    cells[b].walls^=1u<<(k^1);
}
void SpillField::setFloor(unsigned i,double y) {
    valid(i<cells.size() && y>=-100 && top-y>=1e-6);
    if(y==cells[i].floor) return;
    for(auto p:packets) if(p.target==i) valid(y<p.height(supply.releaseY));
    auto held=cells[i].water,out=collected;
    double cap=(top-y)*(density*dx*dx);
    if(held.kg>cap) {
        auto keep=held.take(cap);
        combine(out,held);
        held=keep;
    }
    wake(i);
    cells[i].water=held;
    cells[i].floor=y;
    collected=out;
}
void SpillField::pour(unsigned i,Liquid &batch) {
    valid(i<cells.size());
    checkLiquid(batch);
    auto left=batch,held=cells[i].water;
    double amount=std::min(batch.kg,capacity(i)-held.kg);
    if(!amount) return;
    combine(held,left.take(amount));
    valid(left.kg<batch.kg);
    held.kg=std::min(held.kg,capacity(i));
    wake(i);
    batch=left;
    cells[i].water=held;
}

SpillStep SpillField::advance(bool sweep) {
    valid(clock!=std::numeric_limits<records::U64>::max());
    SpillStep report{};
    if(!sweep && resting()) {++clock;return report;}
    // The reverse index is scratch. Only entries written last step need clearing,
    // including when a failed attempt is retried.
    for(auto &p:staged) slot[p.index]=none;
    staged.clear();next.clear();airborne.clear();
    auto stage=[&](unsigned i) -> Stage & {
        if(slot[i]==none) {
            staged.push_back({i,cells[i].water,{}});
            slot[i]=unsigned(staged.size()-1);
        }
        return staged[slot[i]];
    };
    auto tank=supply;
    auto out=collected;
    auto fall=[&](FallingWater p) {
        ++p.age;
        if(p.height(tank.releaseY)>level(p.target)) {
            airborne.push_back(p);
            return;
        }
        ++report.landings;
        report.landedKg+=p.water.kg;
        combine(stage(p.target).incoming,p.water);
    };
    for(auto p:packets) fall(p);
    if(tank.open && tank.water.kg && tank.opening) {
        double head=tank.water.kg/(density*tank.area);
        // At exhaustion take the original mass. Inverting the area and
        // converting back from volume can otherwise leave a sub-ULP drop.
        double fallInRootHead=.5/tank.area*(tank.opening*std::sqrt(2*gravity)*dt);
        double kg=fallInRootHead>=std::sqrt(head)?tank.water.kg:
                  density*hydraulicVolume(head,1/tank.area,tank.opening,gravity,dt);
        auto parcel=tank.water.take(std::min(supply.water.kg,kg));
        valid(tank.water.kg<supply.water.kg);
        report.releasedKg=parcel.kg;
        fall({tank.target,0,parcel});
    }
    // All requests use the same pre-tick levels. Limit the total
    // withdrawal before crediting any neighbour. Arrivals wait one tick.
    auto spread=[&](unsigned i) {
        ++report.checked;
        auto b=cells[i].water;
        if(!b.kg) return;
        struct Path { unsigned j; double head; };
        Path paths[4];
        unsigned n=0;
        double sum=0;
        for(unsigned k=0;k<4;++k) {
            auto j=neighbor(i,k);
            if(j==none || (cells[i].walls&(1u<<k))) continue;
            double head=level(i)-level(j);
            if(head>tolerance) {
                paths[n++]={j,head};
                sum+=head;
            }
        }
        if(!n) return;
        auto transfer=b.take(std::min(b.kg,.20*sum*(density*dx*dx)));
        stage(i).remaining=b;
        for(unsigned j=0;j<n;++j) {
            auto path=paths[j];
            double kg=j+1==n?transfer.kg:transfer.kg*(path.head/sum);
            combine(stage(path.j).incoming,transfer.take(kg));
            sum-=path.head;
            ++report.transfers;
        }
    };
    if(sweep) for(unsigned i=0;i<cells.size();++i) spread(i);
    else for(auto i:awake) spread(i);

    // Overflow follows simultaneous debits and receipts. Publish only
    // when the new wet inventory, packets and next frontier all fit.
    for(auto &p:staged) {
        auto i=p.index;
        combine(p.remaining,p.incoming);
        if(p.remaining.kg>capacity(i)) {
            auto keep=p.remaining.take(capacity(i));
            combine(out,p.remaining);
            p.remaining=keep;
        }
        checkLiquid(p.remaining);
        mark(i,next);
    }
    canonical(next);
    report.changed=unsigned(staged.size());
    for(auto &p:staged) cells[p.index].water=p.remaining;
    collected=out;
    supply=tank;
    packets.swap(airborne);
    awake.swap(next);
    ++clock;
    return report;
}

save::Bytes SpillField::checkpoint() const {
    records::Writer w;
    auto write=[&](Liquid b){w.real(b.kg);w.real(b.joules);};
    w.put(0x314c5053); // SPL1
    w.put(nx);w.put(nz);w.real(dx);w.real(top);w.wide(clock);
    w.put(supply.target);w.real(supply.releaseY);w.real(supply.area);w.real(supply.opening);
    write(supply.water);w.put(supply.open);
    write(collected);
    for(auto &c:cells) {w.real(c.floor);write(c.water);w.put(c.walls);}
    w.put(unsigned(packets.size()));
    for(auto &p:packets) {w.put(p.target);w.put(p.age);write(p.water);}
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
SpillField SpillField::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    auto liquid=[&] {Liquid b{r.real(),r.real()};b.validate();return b;};
    valid(r.get()==0x314c5053);
    unsigned x=r.get(),z=r.get();
    double pitch=r.real(),rim=r.real();
    auto tick=r.wide();
    SpillTank t{r.get(),r.real(),r.real(),r.real(),liquid()};
    unsigned open=r.get();t.open=open;
    valid(x && z && x<=1000000/z && open<=1 && r.rest.size()>=28ull*x*z+20);
    Liquid extra=liquid();
    auto bed=r;
    std::vector<double> floors(x*z);
    for(auto &y:floors) {y=bed.real();bed.take(20);}
    SpillField field(x,z,pitch,rim,floors,t);
    field.clock=tick;field.collected=extra;
    for(unsigned i=0;i<x*z;++i) {
        r.real();
        auto &c=field.cells[i];
        c.water=liquid();c.walls=r.get();
        valid(c.walls<16 && c.water.kg<=field.capacity(i));
        if(c.water.kg) field.awake.push_back(i);
    }
    for(unsigned i=0;i<x*z;++i) for(unsigned k=0;k<4;++k)
        if(field.cells[i].walls&(1u<<k)) {
            unsigned j=field.neighbor(i,k);
            valid(j!=none && field.blocked(j,i));
        }
    unsigned n=r.get(),previous=400;
    valid(n<previous && r.rest.size()==n*24ull);
    while(n--) {
        FallingWater p{r.get(),r.get(),liquid()};
        valid(p.target<x*z && p.age && p.age<=tick && p.age<previous && p.water.kg &&
              p.height(t.releaseY)>floors[p.target]);
        previous=p.age;
        field.packets.push_back(p);
    }
    return field;
}
} // namespace spatial
