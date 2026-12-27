#include "peg_lab.hpp"
#include <numbers>

namespace clearing {
using namespace mechanics;
namespace {
std::vector<Spindle> build(unsigned kit,bool wide) {
    records::valid(kit>=1 && kit<=7);
    std::vector<Spindle> result;
    for(int side:{-1,1}) {
        bool large=kit==7 && side==1;
        double radius=large?.215*4/3:.215;
        int count=large?16:12;
        double x=(kit==7?.215*7/6:.215)+(wide?.045:0);
        Spindle s{{side*x,.42,0},{}};
        // Turned backboard and two steel stub shafts. The dowels project
        // forward from the same plane on both boards.
        s.parts={{{0,0,-.28},radius,.06,680},{{0,0,-.365},.035,.11,7870},
                 {{0,0,.085},.035,.67,7870}};
        if(kit!=1) for(int i=0;i<count;++i) {
            if(side==1 && kit==4 && (i==8 || i==9)) continue;
            double t=(i+(side==1?.5:0))*2*std::numbers::pi/count;
            if(side==1 && kit==3) t+=.033*std::sin((i-5)*2.1);
            double r=side==1 && kit==5 && i==8?.043:.025;
            s.parts.push_back({{(radius-.008)*std::cos(t),(radius-.008)*std::sin(t),-.355},r,.09,680});
        }
        result.push_back(std::move(s));
    }
    return result;
}
}
PegLab::PegLab(unsigned k):kit(k),wide(k==6),rig(build(k,wide)) {}
const char *PegLab::name() const {
    constexpr const char *names[]={"Smooth","Regular","Uneven","Missing","Oversize","Regular","Larger"};
    return names[kit-1];
}
const char *PegLab::key(int k) {
    if(k>='1' && k<='7') {
        *this=PegLab(k-'0');
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case 'G': {
        auto layout=build(kit,!wide);
        std::array<Vec,2> seats{layout[0].origin,layout[1].origin};
        if(!rig.reposition(seats)) return "Blocked   /   Step and retry";
        wide=!wide;
        return wide?"Supports apart":"Supports together";
    }
    case ' ': controls.torque.x=controls.torque.x?0:torque;break;
    case 'R': case 'A': case 'D':
        torque=k=='R'?-torque:(torque<0?-1:1)*std::clamp(std::abs(torque)+(k=='A'?-1:1),1,12);
        if(controls.torque.x) controls.torque.x=torque;
        break;
    case 'B': controls.brake=controls.brake?0:20;break;
    case 'L': controls.load=std::fmod(controls.load+1,13.);
        break;
    case 'X': controls.torque.x=0;rig.stop();return "Stopped   /   Space  Drive";
    }
    return nullptr;
}
save::Bytes PegLab::checkpoint() const {
    records::Writer w;
    w.put(0x31424c50);
    for(unsigned n:{kit,unsigned(wide),unsigned(torque+12),unsigned(controls.torque.x!=0),unsigned(controls.load),
                    unsigned(controls.brake!=0)}) w.put(n);
    auto b=rig.checkpoint();
    w.data.insert(w.data.end(),b.begin(),b.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
PegLab PegLab::restore(records::View bytes) {
    records::valid(bytes.size()>4);
    records::Reader r{bytes.first(bytes.size()-4)};
    records::valid(records::Reader{bytes.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31424c50);
    PegLab lab(r.get());
    unsigned gap=r.get();
    records::valid(gap<=1);
    lab.wide=gap;
    unsigned t=r.get(),on=r.get(),load=r.get(),brake=r.get();
    records::valid(t<=24 && t!=12 && on<=1 && load<=12 && brake<=1);
    lab.torque=int(t)-12;
    lab.controls.torque.x=on?lab.torque:0;
    lab.controls.load=load;
    lab.controls.brake=brake*20;
    lab.rig=CylinderRig::restore(build(lab.kit,lab.wide),r.rest);
    return lab;
}
} // namespace clearing
