#include "basin_channel.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double rho=SettledBasin::density;
Liquid supply(Liquid old,Liquid batch) {
    old.add(batch);
    valid(old.kg<=1e12);
    return old;
}
void write(records::Writer &w,Liquid b) {w.real(b.kg);w.real(b.joules);}
Liquid read(records::Reader &r) {
    Liquid b{r.real(),r.real()};
    b.validate();
    return b;
}
}

BasinChannel::BasinChannel(OpenChannel channel,Box interior,Liquid initial)
    :reach(std::move(channel)),box(interior),basin({box},SpillField::gravity) {
    valid(box.lo.x==reach.dx*reach.cells.size() && box.hi.x-box.lo.x>=.125 &&
          box.lo.z<=-.5*reach.width && box.hi.z>=.5*reach.width &&
          box.lo.y>=-128 && box.hi.y<=128 && box.hi.y-box.lo.y<=128 &&
          box.hi.y>reach.cells.back().bed);
    supplied=inventory();
    pour(initial);
}
Liquid BasinChannel::inventory() const {
    auto stock=reach.inventory();
    stock.add(basin.inventory());
    return stock;
}
double BasinChannel::temperature() const {
    auto b=basin.inventory();
    return b.kg?b.joules/(b.kg*WaterPool::specificHeat):0.;
}
void BasinChannel::gate(double fraction) {
    valid(fraction>=0 && fraction<=1);
    if(fraction==aperture) return;
    aperture=fraction;
    rate=0;
}
void BasinChannel::pour(Liquid batch) {
    auto total=supply(supplied,batch);
    auto next=basin;
    next.pour(batch);
    spilled.add(batch);
    basin=std::move(next);
    supplied=total;
}
void BasinChannel::pour(unsigned section,Liquid batch,double velocity) {
    auto total=supply(supplied,batch);
    reach.pour(section,batch,velocity);
    supplied=total;
}
Liquid BasinChannel::drain(double kg) {
    Liquid batch;
    auto next=basin;
    next.drain(kg,batch);
    withdrawn.add(batch);
    basin=std::move(next);
    return batch;
}
bool BasinChannel::resting() const {
    if(!reach.resting() || rate) return false;
    if(!aperture) return true;
    double crest=std::max(box.lo.y,reach.cells.back().bed);
    return std::max(crest,reach.level(unsigned(reach.cells.size()-1)))==std::max(crest,basin.level());
}
BasinChannel::Step BasinChannel::advance() {
    if(resting()) {
        double d=reach.depth(unsigned(reach.cells.size()-1));
        return {reach.advance(),-.5*rho*reach.width*SpillField::gravity*d*d*OpenChannel::dt};
    }
    auto staged=basin;
    double length=(box.hi.x-box.lo.x)*(box.hi.z-box.lo.z)/reach.width;
    OpenChannel::Terminal port{staged,spilled,box.lo.y,length,aperture};
    // The reach validates every candidate before accepting the new cells.
    // Only no-fail publication of the other participants remains afterward.
    double impulse=reach.advanceWith(&port);
    basin=std::move(staged);
    spilled=port.overflow;
    rate=port.netKg/(rho*OpenChannel::dt);
    return {impulse,port.impulse};
}
save::Bytes BasinChannel::checkpoint() const {
    records::Writer w;
    w.put(0x31484342); // BCH1
    w.box(box);
    w.real(aperture);w.real(rate);
    for(auto b:{basin.inventory(),spilled,supplied,withdrawn}) write(w,b);
    auto data=reach.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    records::seal(w);
    return std::move(w.data);
}
BasinChannel BasinChannel::restore(records::View bytes,BasinChannel next) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x31484342 && r.box()==next.box);
    next.gate(r.real());
    next.rate=r.real();
    auto batch=read(r);
    next.basin=SettledBasin({next.box},SpillField::gravity);
    next.basin.pour(batch);
    valid(!batch.kg);
    next.spilled=read(r);
    next.supplied=read(r);
    next.withdrawn=read(r);
    next.reach=OpenChannel::restore(r.rest,std::move(next.reach));
    valid(next.supplied.kg<=1e12 && std::abs(next.rate)<=next.reach.width*128*512 &&
          (!next.rate || (next.reach.tick && next.aperture)));
    auto total=next.inventory();
    total.add(next.spilled);
    total.add(next.withdrawn);
    valid(std::abs(total.kg-next.supplied.kg)<=1e-10*(1+next.supplied.kg) &&
          std::abs(total.joules-next.supplied.joules)<=1e-10*(1+next.supplied.joules));
    return next;
}
} // namespace spatial
