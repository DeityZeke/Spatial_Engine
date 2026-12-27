#include "yaw_lab.hpp"
#include "wind_trial.hpp"
#include <numbers>

namespace clearing {
namespace {
constexpr double degree=std::numbers::pi/180;
mechanics::BearingGeometry assembly(unsigned kit) {
    records::valid(kit>=1 && kit<=9);
    mechanics::BearingGeometry g;
    g.base.origin={0,1,0};
    g.carrierInertia=kit==6?4.2:.32;
    g.childInertia=.012;
    if((kit>=2 && kit<=6) || kit==9) g.child=WindTrial::boards(2,.36);
    if(kit!=5) {
        double arm=kit==1?0:kit==3?-1.08:kit==8?.74:-.74;
        constexpr double widths[]={.32,.43,.49,.50,.50,.49,.43,.32};
        for(int j=0;j<8;++j) {
            double width=widths[j]*(kit==4?1.4:1);
            g.carrier.push_back({{0,.30+(j-3.5)*.05,arm},{0,.049,0},{0,0,width},.008,450,1.25});
        }
    }
    return g;
}
}
YawLab::YawLab(unsigned k,mechanics::BearingState initial):kit(k),rig(assembly(k),initial) {
    if(k==9) locked=true;
}
const char *YawLab::name() const {
    constexpr const char *names[]={"Centred","Standard","Long arm","Wide tail","No tail",
                                   "Ballast","Vane only","Forward","Locked start"};
    return names[kit-1];
}
double YawLab::drag() const {
    constexpr double values[]={.12,1.45,8.};
    return values[resistance];
}
double YawLab::error() const {
    return std::remainder(heading()-rig.accepted().carrier.radians/degree,360.);
}
mechanics::Air YawLab::air() const {
    double a=heading()*degree;
    return {{-speed()*std::sin(a),0,-speed()*std::cos(a)},1.225};
}
mechanics::BearingLoads YawLab::loads() const {
    return rig.loads([a=air()](Vec){return a;});
}
void YawLab::advance(double seconds) {
    rig.advance([a=air()](Vec){return a;},seconds,drag(),.16,locked);
}
const char *YawLab::key(int k) {
    if(k>='1' && k<='9') {
        *this=YawLab(k-'0');
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case ' ': blowing=!blowing;break;
    case 'B': locked=!locked;if(locked) rig.stop();break;
    case 'L': resistance=(resistance+1)%3;break;
    case 'A': case 'D': wind=std::clamp(wind+(k=='A'?-1:1),1,24);break;
    case 'Q': case 'E': case 'R':
        direction=(direction+36+(k=='Q'?-1:k=='E'?1:12))%24-12;
        break;
    case 'X': rig.stop(true);blowing=false;return "Stopped   /   Space  Wind";
    }
    return nullptr;
}
save::Bytes YawLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c5759); // YWL1 binds the nine fixed assemblies and their constants
    w.put(kit);w.put(direction+12);w.put(wind);w.put(blowing);w.put(locked);w.put(resistance);
    auto &s=rig.accepted();
    w.real(s.time);
    for(auto a:{s.carrier,s.child}) {
        w.real(a.radians);w.real(a.speed);w.real(a.supplied);w.real(a.returned);w.real(a.heat);
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
YawLab YawLab::restore(records::View bytes) {
    records::valid(bytes.size()>=4 && records::Reader{bytes.last(4)}.get()==records::checksum(bytes.first(bytes.size()-4)));
    records::Reader r{bytes.first(bytes.size()-4)};
    records::valid(r.get()==0x314c5759);
    auto kit=r.get(),d=r.get(),wind=r.get(),on=r.get(),held=r.get(),drag=r.get();
    records::valid(d<24 && wind>=1 && wind<=24 && on<=1 && held<=1 && drag<3);
    mechanics::BearingState s;
    s.time=r.real();
    for(auto p:{&s.carrier,&s.child}) *p={r.real(),r.real(),r.real(),r.real(),r.real()};
    records::valid(r.rest.empty() && (!held || !s.carrier.speed));
    YawLab lab(kit,s);
    lab.direction=int(d)-12;lab.wind=int(wind);lab.blowing=on;lab.locked=held;lab.resistance=drag;
    return lab;
}
} // namespace clearing
