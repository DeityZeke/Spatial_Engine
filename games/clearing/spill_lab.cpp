#include "spill_lab.hpp"

namespace clearing {
namespace {
constexpr double low=.12,high=.47,normal=.38;
}
SpillField SpillLab::setup(unsigned kit) {
    records::valid(kit>=1 && kit<=6);
    std::array<double,w*d> floors;
    for(int z=0;z<int(d);++z) for(int x=0;x<int(w);++x) {
        int u=std::abs(x-9);
        double y=low+.012*std::max(0,std::abs(u-5)-2)+.018*std::max(0,std::abs(z-3)-2);
        if(!u) y=.38;
        if(z>=5 && u<=2) y=.282+.026*(z-5)+.010*(2-u);
        floors[z*w+x]=y;
    }
    floors[landing]=normal;
    double kg=kit==5?9.:kit==6?96.:48.;
    SpillField f(w,d,.124,.50,floors,{landing,.94,.20,.018,{kg,kg*20*WaterPool::specificHeat},true});
    for(unsigned x=7;x<=11;++x) f.wall(4*w+x,5*w+x,true);
    for(unsigned z=5;z<d;++z) {
        if(z!=5 || kit==3 || kit==4 || kit==6) f.wall(z*w+6,z*w+7,true);
        if(z!=5 || kit==2 || kit==4 || kit==6) f.wall(z*w+11,z*w+12,true);
    }
    return f;
}
const char *SpillLab::name() const {
    constexpr const char *names[]={"Split","Left","Right","Hold","Small","Overflow"};
    return names[kit-1];
}
bool SpillLab::closed(bool right) const {
    unsigned i=port(right);
    return field.blocked(i,right?i+1:i-1);
}
SpillLab::Reading SpillLab::measure() const {
    Reading r{};
    for(auto p:field.falling()) r.flight+=p.water.kg;
    for(unsigned i=0;i<w*d;++i) {
        unsigned x=i%w;
        auto &total=(i/w>=5 && x>=7 && x<=11) || x==9?r.upper:x<9?r.left:r.right;
        total+=field.tile(i).water.kg;
    }
    return r;
}
const char *SpillLab::key(int k) {
    if(k>='1' && k<='6') {
        *this=SpillLab(k-'0');
        return "Ready   /   P  Run";
    }
    if(k==' ') field.valve(!field.tank().open);
    if(k=='A' || k=='D') {
        bool right=k=='D';
        unsigned i=port(right);
        field.wall(i,right?i+1:i-1,!closed(right));
    }
    if(k=='B') field.setFloor(split,joined()?.38:low);
    if(k=='F') {
        try {field.setFloor(landing,field.tile(landing).floor==normal?high:normal);}
        catch(const std::invalid_argument &) {return "Drop in the way   /   Close valve";}
    }
    return nullptr;
}
save::Bytes SpillLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c5357); // WSL1
    w.put(kit);
    auto data=field.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
SpillLab SpillLab::restore(records::View bytes) {
    using records::valid;
    valid(bytes.size()>=4 && records::checksum(bytes.first(bytes.size()-4))==records::Reader{bytes.last(4)}.get());
    records::Reader r{bytes.first(bytes.size()-4)};
    valid(r.get()==0x314c5357);
    SpillLab lab(r.get());
    auto f=SpillField::restore(r.rest);
    auto t=f.tank(),initial=lab.field.tank();
    valid(f.width()==w && f.depth()==d && f.pitch()==lab.field.pitch() && f.rim()==lab.field.rim() &&
          t.target==landing && t.area==initial.area && t.releaseY==initial.releaseY && t.opening==initial.opening);
    if(f.tile(split).floor==low) lab.key('B');
    if(f.tile(landing).floor==high) lab.key('F');
    for(bool right:{false,true}) {
        unsigned i=port(right);
        if(f.blocked(i,right?i+1:i-1)!=lab.closed(right)) lab.key(right?'D':'A');
    }
    Liquid sum=t.water;
    sum.add(f.overflow());
    for(auto p:f.falling()) {valid(p.target==landing);sum.add(p.water);}
    for(unsigned i=0;i<w*d;++i) {
        valid(f.tile(i).floor==lab.field.tile(i).floor && f.tile(i).walls==lab.field.tile(i).walls);
        sum.add(f.tile(i).water);
    }
    valid(std::abs(sum.kg-initial.water.kg)<1e-8 && std::abs(sum.joules-initial.water.joules)<.001);
    lab.field=std::move(f);
    return lab;
}
} // namespace clearing
