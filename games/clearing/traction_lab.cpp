#include "traction_lab.hpp"

namespace clearing {
using namespace mechanics;
namespace {
// Matched lanes share a clock. Each comparison changes a physical input.
struct Grip {double hold,slide;};
constexpr Grip surfaces[]={{0,0},{.04,.02},{.12,.08},{.45,.30}};
unsigned gripIndex(Traction t) {
    for(unsigned i=0;i<std::size(surfaces);++i)
        if(t.grip==surfaces[i].hold && t.slide==surfaces[i].slide) return i;
    throw std::invalid_argument("unknown traction surface");
}
DiscRig fixture(unsigned kit,bool lower) {
    records::valid(kit>=1 && kit<=9);
    Disc d;
    Traction t;
    t.limit=1.4;
    d.x=-1;
    unsigned grip=3;
    switch(kit) {
    case 1: // Same launch with no initial spin.
        d.vx=.65;
        if(lower) grip=0;
        break;
    case 2: // Release a spinning wheel with a stationary centre.
        d.omega=-13;
        if(lower) grip=1;
        break;
    case 3: // Backspin can reverse the travel direction.
        d.x=0;d.vx=.72;d.omega=14;
        if(lower) grip=1;
        break;
    case 4:
        d.y=.39;d.vx=.75;d.omega=-9;
        if(lower) grip=0;
        break;
    case 5: // The standard and wide mill stones under equal axle force.
        t.force=20;
        if(lower) d.width=.144;
        break;
    case 6:
        t.torque=-40*d.radius;
        if(lower) grip=1;
        break;
    case 7: // Static traction limit for centre loading is 3 mu m g.
        grip=2;
        t.force=lower?80:70;
        break;
    case 8: // A force and couple equivalent to pushing at the bottom.
        t.force=20;t.torque=t.force*d.radius;
        d.x=-.45;
        if(lower) grip=1;
        break;
    case 9: d.x=0;break;
    }
    t.grip=surfaces[grip].hold;
    t.slide=surfaces[grip].slide;
    return DiscRig(d,t);
}
}
TractionLab::TractionLab(unsigned trial):kit(trial),tracks{fixture(kit,false),fixture(kit,true)} {}
const char *TractionLab::name() const {
    constexpr const char *names[]={"Launch","Spin","Backspin","Drop","Wide","Drive","Limit","Balance","Rest"};
    return names[kit-1];
}
Vec TractionLab::centre(unsigned i) const {
    auto &d=lane(i).body();
    return {d.x,(i?.17:.90)+d.y,0};
}
void TractionLab::advance() {
    auto next=tracks;
    for(auto &rig:next) rig.advance();
    tracks=next;
}
const char *TractionLab::key(int k) {
    if(k>='1' && k<='9') {
        *this=TractionLab(k-'0');
        return "Fresh pair   /   P  Run";
    }
    auto &rig=tracks[selection];
    auto t=rig.settings();
    switch(k) {
    case '\t':selection=1-selection;return nullptr;
    case 'F': {
        auto surface=surfaces[(gripIndex(t)+1)%std::size(surfaces)];
        t.grip=surface.hold;
        t.slide=surface.slide;
        break;
    }
    case 'A': case 'D':t.force=std::clamp(t.force+(k=='D'?10:-10),-250.,250.);break;
    case 'Q': case 'E': {
        // Change the couple by 10 N at one radius. Q winds toward -X.
        auto r=rig.body().radius;
        double force=std::round(t.torque/r)+(k=='Q'?10:-10);
        t.torque=std::clamp(force,-200.,200.)*r;
        break;
    }
    case 'X': t.torque=t.force=0;break;
    default:return nullptr;
    }
    rig.configure(t);
    return nullptr;
}
save::Bytes TractionLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c5254); // TRL1
    w.put(kit);w.put(selection);
    for(auto &rig:tracks) {
        auto payload=rig.checkpoint();
        w.put(unsigned(payload.size()));
        w.data.insert(w.data.end(),payload.begin(),payload.end());
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
TractionLab TractionLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c5254);
    TractionLab lab(r.get());
    lab.selection=r.get();
    valid(lab.selection<2);
    for(auto &rig:lab.tracks) {
        auto load=DiscRig::restore(r.take(r.get()));
        auto &expected=rig.body(),&disc=load.body();
        auto t=load.settings();
        valid(disc.radius==expected.radius && disc.width==expected.width && disc.density==expected.density);
        valid(t.limit==rig.settings().limit && t.gravity==rig.settings().gravity);
        gripIndex(t);
        valid(std::abs(t.force)<=250 && std::fmod(t.force,10.)==0);
        double units=std::round(t.torque/disc.radius/10);
        valid(std::abs(units)<=20 && t.torque==units*10*disc.radius);
        rig=load;
    }
    valid(r.rest.empty() && lab.lane(0).seconds()==lab.lane(1).seconds());
    return lab;
}
} // namespace clearing
