#include "water_line.hpp"
#include <numbers>

namespace spatial {
namespace {
using records::valid;
constexpr double gravity=9.81;
constexpr unsigned maxRuns=4096;
double temperature(Liquid b) {return b.joules/(WaterPool::specificHeat*b.kg);}
}
double Bore::area() const {return std::numbers::pi*.25*diameter*diameter;}
WaterLine::WaterLine(Bore b,PipeTank a,PipeTank z,std::vector<Liquid> prime)
    :WaterLine(b,a,z) {
    valid(!prime.empty());
    runs_=std::move(prime);
    validate();
}
Liquid WaterLine::inventory() const {
    Liquid total{};
    for(auto b:runs_) total.add(b);
    return total;
}
void WaterLine::validate() const {
    auto &p=bore_;
    valid(p.length>=.01 && p.length<=10000 && p.diameter>=.005 && p.diameter<=10 &&
          p.effectiveArea>0 && p.effectiveArea<=p.area());
    for(auto t:ends_) {
        t.water.validate();
        valid((!t.area || (t.area>=1e-4 && t.area<=1e6)) &&
              t.capacityKg>0 && t.capacityKg<=1e9 && t.water.kg<=t.capacityKg);
    }
    valid(time_>=0 && time_+1./60>time_ && std::abs(bias_)<=1000 &&
          valve_>=0 && valve_<=1 && (!broken() || valve_==0));
    valid(runs_.size()<=maxRuns);
    for(auto b:runs_) valid(b.kg>0);
    if(!broken()) valid(std::abs(inventory().kg-p.capacityKg())<=p.capacityKg()*1e-10);
}
void WaterLine::control(double fraction,double pressureHeadM) {
    valid(fraction>=0 && fraction<=1 && (!broken() || !fraction) && std::abs(pressureHeadM)<=1000);
    valve_=fraction;
    bias_=pressureHeadM;
}
double WaterLine::rate() const {
    double h=head();
    bool reverse=h<0;
    auto &out=ends_[!reverse];
    if(!valve_ || std::abs(h)<=1e-12 || !ends_[reverse].water.kg ||
       out.water.kg>=out.capacityKg) return 0;
    return std::copysign(1000*valve_*bore_.effectiveArea*std::sqrt(2*gravity*std::abs(h)),h);
}
Liquid WaterLine::displace(Liquid incoming,bool reverse) {
    // If at least one entire pipe volume moves, retain the last boreful
    // directly. Avoid subtracting a small inventory from a large volume
    // and then trying to recover the remainder by cancellation.
    if(incoming.kg>=bore_.capacityKg()) {
        auto delivered=inventory();
        auto keep=incoming.take(bore_.capacityKg());
        delivered.add(incoming);
        runs_.assign(1,keep);
        return delivered;
    }
    // Work with the exit at the back.
    if(reverse) std::reverse(runs_.begin(),runs_.end());
    double remaining=incoming.kg;
    if(std::abs(temperature(runs_.front())-temperature(incoming))<=1e-10)
        runs_.front().add(incoming);
    else runs_.insert(runs_.begin(),incoming);
    Liquid delivered{};
    while(remaining>0) {
        valid(!runs_.empty());
        auto &exit=runs_.back();
        auto sent=exit.take(std::min(remaining,exit.kg));
        delivered.add(sent);
        remaining-=sent.kg;
        if(!exit.kg) runs_.pop_back();
    }
    valid(!runs_.empty());
    if(reverse) std::reverse(runs_.begin(),runs_.end());
    return delivered;
}
PipeStep WaterLine::advance(double dt) {
    valid(dt>0 && dt<=86400 && time_+dt>time_ && time_+dt+1./60>time_+dt);
    if(!rate()) {time_+=dt;return {};}
    auto next=*this;
    double start=head();
    bool reverse=start<0;
    auto &from=next.ends_[reverse],&to=next.ends_[!reverse];
    double inverse=(from.area?1/from.area:0.)+(to.area?1/to.area:0.);
    double kg=1000*hydraulicVolume(std::abs(start),inverse,valve_*bore_.effectiveArea,gravity,dt);
    kg=std::min({kg,from.water.kg,to.capacityKg-to.water.kg});
    auto delivered=next.displace(from.water.take(kg),reverse);
    // The single withdrawal determines displacement. Splitting it across
    // multiple fronts can round the recombined receipt up past a full rim.
    valid(std::abs(delivered.kg-kg)<=1e-9*kg);
    delivered.kg=kg;
    to.water.add(delivered);
    valid(from.water.kg<ends_[reverse].water.kg && to.water.kg>ends_[!reverse].water.kg);
    next.time_+=dt;
    next.validate();
    double signedKg=std::copysign(kg,start);
    PipeStep step{signedKg,gravity*bias_*signedKg,gravity*.5*(start+next.head())*signedKg,delivered};
    *this=std::move(next);
    return step;
}
void WaterLine::rupture(Liquid &collector,double capacityKg) {
    valid(!broken() && !valve_ && std::isfinite(capacityKg));
    auto out=collector;
    out.add(inventory());
    valid(out.kg<=capacityKg && out.kg>collector.kg);
    collector=out;
    runs_.clear();
}
save::Bytes WaterLine::checkpoint() const {
    records::Writer w;
    auto put=[&](Liquid b) {w.real(b.kg);w.real(b.joules);};
    w.put(0x314e4c57); // WLN1
    for(auto x:{bore_.length,bore_.diameter,bore_.effectiveArea,valve_,bias_,time_}) w.real(x);
    for(auto t:ends_) {w.real(t.area);w.real(t.capacityKg);put(t.water);}
    w.put(unsigned(runs_.size()));
    for(auto b:runs_) put(b);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
WaterLine WaterLine::restore(records::View data) {
    valid(data.size()>=4 && records::Reader{data.last(4)}.get()==records::checksum(data.first(data.size()-4)));
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314e4c57);
    Bore bore{r.real(),r.real(),r.real()};
    double opening=r.real(),pressure=r.real(),time=r.real();
    auto read=[&](){return Liquid{r.real(),r.real()};};
    auto tank=[&](){return PipeTank{r.real(),r.real(),read()};};
    auto a=tank();
    WaterLine result(bore,a,tank());
    result.time_=time;
    unsigned count=r.get();
    valid(count<=maxRuns && r.rest.size()==count*16ull);
    for(unsigned i=0;i<count;++i) result.runs_.push_back(read());
    result.control(opening,pressure);
    result.validate();
    return result;
}
} // namespace spatial
