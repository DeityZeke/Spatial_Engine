#include "tailwater.hpp"

namespace spatial::examples {
namespace {
Liquid fresh(double m3,double c) {
    auto kg=m3*SettledBasin::density;
    return {kg,kg*WaterPool::specificHeat*c};
}
BasinChannel build() {
    Rigid frame{{0,0,12}};
    OpenChannel reach(Tailwater::length,Tailwater::width,*Tailwater::bed(),frame);
    for(unsigned i=0;i<Tailwater::length;++i) reach.pour(i,fresh(1.5,12));
    auto [lo,hi]=Tailwater::bounds;
    return {std::move(reach),{frame.localPoint(lo),frame.localPoint(hi)},fresh(54,30)};
}
}

std::shared_ptr<const Domains> Tailwater::bed() {
    static const auto fixed=[] {
        Scene bed;
        bed.items.push_back({1,alignedBox({{0,0,11},{36,1,13}}),0});
        Domain land{1,0,{},std::make_shared<const Obstacles>(bed)};
        return Domains::paged(1,{&land,1});
    }();
    return fixed;
}
Tailwater::Tailwater():water(build()) {}
const char *Tailwater::key(int key) {
    if(key=='D') {
        water.gate(closed()?1.:0.);
        return closed()?"Gate closed":"Gate open";
    }
    if(key=='B') {
        double before=water.overflow().kg;
        water.pour(fresh(12,30));
        return water.overflow().kg>before?"Basin full / overflow":"Added 12 m3 warm water";
    }
    if(key=='R') {
        double kg=water.pool().inventory().kg;
        if(!kg) return "Basin empty";
        water.drain(std::min(kg,12000.));
        return kg<=12000?"Basin drained":"Removed 12 m3";
    }
    if(key!='A') return "";
    auto staged=water;
    for(unsigned i=0;i<4;++i) {
        if(water.channel().depth(i)>1.75) return "Wait for the water to recede";
        staged.pour(i,fresh(2,4));
    }
    water=std::move(staged);
    return "Added 8 m3 cold upstream";
}
save::Bytes Tailwater::checkpoint() const {
    records::Writer w;
    w.put(0x314c4154); // TAL1
    auto body=water.checkpoint();
    w.data.insert(w.data.end(),body.begin(),body.end());
    records::seal(w);
    return std::move(w.data);
}
Tailwater Tailwater::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==0x314c4154);
    Tailwater next;
    next.water=BasinChannel::restore(r.rest,std::move(next.water));
    records::valid(!next.water.channel().gateIndex() && (next.closed() || next.water.opening()==1));
    return next;
}
} // namespace spatial::examples
