#include "reach.hpp"
#include "basin.hpp"

namespace spatial::examples {
namespace {
OpenChannel flume() {
    Scene bed;
    bed.items.push_back({1,alignedBox({{0,0,11},{36,1,13}}),0});
    Domain land{1,0,{},std::make_shared<const Obstacles>(bed)};
    return OpenChannel(Reach::length,Reach::width,Domains(1,{&land,1}),Rigid{{0,0,12}});
}
Liquid fresh(double m3,double c) {
    auto kg=m3*SettledBasin::density;
    return {kg,kg*c*WaterPool::specificHeat};
}
}
Reach::Reach():water(flume()) {
    for(unsigned i=0;i<length;++i)
        water.pour(i,i<4?fresh(width*2.25,30):fresh(width*.75,12));
    water.gate(gate,1.);
    for(unsigned k=0;k<120;++k) advance();
}
const char *Reach::key(int key) {
    if(key=='D') {
        water.gate(gate,closed()?1.:0.);
        return closed()?"Gate closed":"Gate open";
    }
    if(key!='A' && key!='B' && key!='R') return "";
    unsigned first=key=='A'?0:length-4;
    auto staged=water;
    for(unsigned i=first;i<first+4;++i) {
        if(key=='R') {
            staged.drain(i,std::min(2000.,water.storedKg(i)));
        } else {
            if(water.depth(i)>1.75) return "Wait for the water to recede";
            staged.pour(i,fresh(2,key=='A'?40:4));
        }
    }
    water=std::move(staged);
    if(key=='R') return "Tailwater drained";
    return key=='A'?"Warm upstream pulse":"Cold tailwater pulse";
}
save::Bytes Reach::checkpoint() const {
    records::Writer w;
    w.put(0x31484352); // RCH1
    auto body=water.checkpoint();
    w.data.insert(w.data.end(),body.begin(),body.end());
    records::seal(w);
    return std::move(w.data);
}
Reach Reach::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==0x31484352);
    auto body=OpenChannel::restore(r.rest,flume());
    records::valid(body.gateIndex()==gate && (body.opening()==0 || body.opening()==1));
    return Reach(std::move(body));
}
} // namespace spatial::examples
