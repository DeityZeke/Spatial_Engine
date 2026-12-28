#include "channel.hpp"
#include "basin.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double rho=SettledBasin::density,g=SpillField::gravity;
double pressure(double h) {return .5*g*h*h;} // depth-integrated per unit density
struct Flux {
    double q,left,right; // m²/s, m³/s² applied at either side
};

// Hydrostatic reconstruction at a step plus a local Lax-Friedrichs flux.
// Subtract each cell's own still pressure on both faces. Those terms
// cancel over the cell, leaving exactly zero force at a level surface.
Flux interfaceFlux(double ha,double hb,double u,double v,double bedStep,double open) {
    double a=std::max(0.,ha-std::max(0.,bedStep));
    double b=std::max(0.,hb+std::min(0.,bedStep));
    // A dry crest has no transmitting section. Water below it still
    // strikes the exposed riser, as at a closed gate.
    if(!a && !b) open=0;
    double speed=std::max(std::abs(u)+std::sqrt(g*a),std::abs(v)+std::sqrt(g*b));
    double q=.5*(a*u+b*v+speed*(a-b));
    double force=.5*(a*u*u+b*v*v+pressure(a)+pressure(b)+speed*(a*u-b*v));
    // Reflect against blocked width using a ghost with opposite velocity.
    double left=ha*u*(u+std::abs(u)+std::sqrt(g*ha));
    double right=hb*v*(v-std::abs(v)-std::sqrt(g*hb));
    return {open*q,open*(force-pressure(a))+(1-open)*left,
                   open*(force-pressure(b))+(1-open)*right};
}
void write(records::Writer &w,Liquid b) {w.real(b.kg);w.real(b.joules);}
Liquid read(records::Reader &r) {
    Liquid b{r.real(),r.real()};
    b.validate();
    return b;
}
}

OpenChannel::OpenChannel(unsigned n,double breadth,const Domains &terrain,Rigid pose,double spacing)
    :frame(pose),width(breadth),dx(spacing) {
    frame.validate();
    valid(frame.y==Vec{0,1,0} && n>=2 && n<=4096 && width>=.125 && width<=128 && dx>=.125 && dx<=16);
    cells.reserve(n);
    for(unsigned i=0;i<n;++i) {
        auto hit=terrain.obstacles().first(frame.point({(i+.5)*dx,128,0}),{0,-1,0},256);
        valid(hit.complete && hit.closestKnown);
        cells.push_back({128-hit.closestKnown->metres});
    }
    still=true;
}

double OpenChannel::depth(unsigned i) const {return cells.at(i).stock.kg/(rho*width*dx);}
double OpenChannel::temperature(unsigned i) const {
    auto b=cells.at(i).stock;
    return b.kg?b.joules/(b.kg*WaterPool::specificHeat):0.;
}
void OpenChannel::gate(unsigned i,double fraction) {
    valid(i>0 && i<cells.size() && fraction>=0 && fraction<=1);
    if(i==barrier && fraction==aperture) return;
    barrier=i;
    aperture=fraction;
    cells[i-1].rate=0;
    still=false;
}
double OpenChannel::gateForce() const {
    if(aperture==1) return 0;
    return rho*width*(1-aperture)*(pressure(depth(barrier-1))-pressure(depth(barrier)));
}
void OpenChannel::validate(const Section &c) const {
    c.stock.validate();
    valid(c.stock.kg<=rho*width*dx*128 && std::abs(c.momentum)<=c.stock.kg*128);
}
void OpenChannel::pour(unsigned i,Liquid amount,double speed) {
    valid(std::abs(speed)<=128);
    auto next=cells.at(i);
    next.stock.add(amount);
    next.momentum+=amount.kg*speed;
    validate(next);
    auto a=added;
    a.add(amount);
    valid(a.kg<=1e12);
    cells[i]=next;
    added=a;
    still=false;
}
Liquid OpenChannel::drain(unsigned i,double kg) {
    auto next=cells.at(i);
    double u=next.speed();
    auto taken=next.stock.take(kg);
    next.momentum=next.stock.kg*u;
    removed.add(taken);
    cells[i]=next;
    still=false;
    return taken;
}
Liquid OpenChannel::inventory() const {
    Liquid total;
    for(auto &s:cells) total.add(s.stock);
    return total;
}
double OpenChannel::m3() const {return inventory().kg/rho;}
double OpenChannel::momentum() const {
    double sum=0;
    for(auto &s:cells) sum+=s.momentum;
    return sum;
}
double OpenChannel::energy() const {
    double sum=0;
    for(unsigned i=0;i<cells.size();++i) {
        auto &s=cells[i];
        sum+=s.stock.kg*g*(s.bed+.5*depth(i))+.5*s.momentum*s.speed();
    }
    return sum;
}
bool OpenChannel::equilibrium() const {
    for(unsigned i=0;i<cells.size();++i) {
        if(cells[i].momentum || cells[i].rate) return false;
        if(!i || (i==barrier && !aperture)) continue;
        if(interfaceFlux(depth(i-1),depth(i),0,0,floor(i)-floor(i-1),1).q) return false;
    }
    return true;
}

double OpenChannel::advance() {return advanceWith(nullptr);}
double OpenChannel::advanceWith(Terminal *tail) {
    valid(tick<UINT64_MAX);
    if(still && !tail) {++tick;return 0;}
    const unsigned n=unsigned(cells.size());
    struct Stage {Liquid out,in;double impulse;};
    std::vector<Stage> delta(n);
    auto next=cells;
    auto imports=added,exports=removed;
    for(auto &c:next) c.rate=0;
    double impulse=0;
    // Bound the sum of the two possible outward fractions below one.
    // Each substep moves only old inventory and advects its sensible heat.
    for(double remaining=dt;remaining>0;) {
        double maxWave=0;
        auto h=[&](unsigned i){return next[i].stock.kg/(rho*width*dx);};
        for(unsigned i=0;i<n;++i) {
            delta[i]={next[i].stock,{},0};
            maxWave=std::max(maxWave,std::abs(next[i].speed())+std::sqrt(g*h(i)));
        }
        double pondDepth=tail?tail->pool.level()-tail->bed:0;
        double span=dx;
        if(tail && tail->open) {
            maxWave=std::max(maxWave,std::sqrt(g*pondDepth));
            span=std::min(span,tail->storageLength);
        }
        double step=maxWave?std::min(remaining,.45*span/maxWave):remaining;
        double scale=step*rho*width;
        for(unsigned j=0;j<=n;++j) {
            unsigned l=j?j-1:0,r=j==n?n-1:j;
            if(tail && j==n) {
                // Same old-state reconstruction as an interior face,
                // with the receiving pool at rest after each exchange.
                auto f=interfaceFlux(h(l),pondDepth,next[l].speed(),0,
                                     tail->bed-next[l].bed,tail->open);
                delta[l].impulse-=scale*f.left;
                tail->impulse-=scale*(f.left+pressure(h(l)));
                double kg=scale*f.q;
                auto pool=tail->pool.inventory();
                auto &bank=delta[l];
                // Do not debit a transfer smaller than roundoff at one
                // participant. A quiet interface can approach this limit.
                if(std::abs(kg)<=8*std::numeric_limits<double>::epsilon()*
                        std::max(next[l].stock.kg,pool.kg)) continue;
                if(kg>0) {
                    auto batch=bank.out.take(kg);
                    exports.add(batch);
                    tail->pool.pour(batch);
                    tail->overflow.add(batch);
                } else {
                    Liquid batch;
                    tail->pool.drain(-kg,batch);
                    bank.in.add(batch);
                    imports.add(batch);
                    valid(imports.kg<=1e12);
                }
                tail->netKg+=kg;
                continue;
            }
            double open=(!j || j==n)?0:j==barrier?aperture:1.;
            auto f=interfaceFlux(h(l),h(r),next[l].speed(),next[r].speed(),next[r].bed-next[l].bed,open);
            if(j) delta[l].impulse-=scale*f.left;
            if(j<n) delta[r].impulse+=scale*f.right;
            if(f.q) {
                auto &from=delta[f.q>0?l:r],&to=delta[f.q>0?r:l];
                auto b=from.out.take(scale*std::abs(f.q));
                to.in.add(b);
                next[l].rate+=step*width*f.q/dt;
            }
        }
        for(unsigned i=0;i<n;++i) {
            auto &d=delta[i];
            d.out.add(d.in);
            next[i].stock=d.out;
            next[i].momentum+=d.impulse;
            impulse+=d.impulse;
            validate(next[i]);
        }
        remaining-=step;
    }
    cells.swap(next);
    added=imports;
    removed=exports;
    ++tick;
    still=equilibrium();
    return impulse;
}

save::Bytes OpenChannel::checkpoint() const {
    records::Writer w;
    w.put(0x314e4843); // CHN1
    w.put(unsigned(cells.size()));w.real(width);w.real(dx);
    w.vec(frame.origin);w.vec(frame.x);w.vec(frame.y);w.vec(frame.z);
    w.wide(tick);w.put(barrier);w.real(aperture);
    write(w,added);write(w,removed);
    for(auto &s:cells) {
        w.real(s.bed);write(w,s.stock);w.real(s.momentum);w.real(s.rate);
    }
    records::seal(w);
    return std::move(w.data);
}
OpenChannel OpenChannel::restore(records::View bytes,OpenChannel next) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x314e4843 && r.get()==next.cells.size() && r.real()==next.width && r.real()==next.dx);
    valid(r.vec()==next.frame.origin && r.vec()==next.frame.x && r.vec()==next.frame.y && r.vec()==next.frame.z);
    next.tick=r.wide();
    next.barrier=r.get();
    next.aperture=r.real();
    valid(next.barrier<next.cells.size() && next.aperture>=0 &&
          next.aperture<=1 && (next.barrier || next.aperture==1));
    next.added=read(r);
    next.removed=read(r);
    valid(next.added.kg<=1e12);
    for(unsigned i=0;i<next.cells.size();++i) {
        auto &s=next.cells[i];
        valid(r.real()==s.bed);
        s.stock=read(r);s.momentum=r.real();s.rate=r.real();
        next.validate(s);
        valid(std::abs(s.rate)<=next.width*128*512 &&
              (!s.rate || (next.tick && i+1<next.cells.size() && (i+1!=next.barrier || next.aperture))));
    }
    auto total=next.inventory();
    total.add(next.removed);
    valid(r.rest.empty() && std::abs(total.kg-next.added.kg)<=1e-10*(1+next.added.kg) &&
          std::abs(total.joules-next.added.joules)<=1e-10*(1+next.added.joules));
    next.still=next.equilibrium();
    return next;
}
} // namespace spatial
