#include "peg_lab.hpp"
#include <numbers>

namespace clearing {
using namespace mechanics;
namespace {
std::vector<Spindle> build(unsigned kit,bool wide,bool crossed) {
    records::valid(kit>=1 && kit<=(crossed?9u:7u));
    std::vector<Spindle> result;
    for(int side:{-1,1}) {
        bool large=kit==7 && side==1;
        double radius=large?.215*4/3:.215;
        int count=large?16:12;
        double x=(kit==7?.215*7/6:.215)+(wide?.045:0);
        Spindle s{{side*x,.42,0},{}};
        // Local +Z follows the bearing, and dowels project from the -Z face.
        s.parts={{{0,0,-.28},radius,.06,680},{{0,0,-.365},.035,.11,7870},
                 {{0,0,.085},.035,.67,7870}};
        double depth=.09;
        if(crossed) {
            // At the crossing each board face is 42 mm from the other
            // dowels' centre lines. Change only length for the tip trials.
            depth=kit==8?.012:kit==9?.036:.055;
            if(side<0) s.origin={0,.60,0};
            else {
                s.orientation={{},{1,0,0},{0,0,1},{0,-1,0}};
                s.origin={0,.041,-.352-(radius-.008)-(wide?.09:0)};
                s.parts[2]={{0,0,-.125},.035,.25,7870};
            }
        }
        if(kit!=1) for(int i=0;i<count;++i) {
            int change=crossed?5:8;
            if(side==1 && kit==4 && (i==change || i==change+1)) continue;
            double t=(i+(side==1?.5:0))*2*std::numbers::pi/count;
            if(side==1 && kit==3) t+=.033*std::sin((i-5)*2.1);
            double r=side==1 && kit==5 && i==change?.043:crossed?.021:.025;
            s.parts.push_back({{(radius-.008)*std::cos(t),(radius-.008)*std::sin(t),-.31-depth*.5},r,depth,680});
        }
        result.push_back(std::move(s));
    }
    return result;
}
}
PegLab::PegLab(unsigned k,bool cross):kit(k),wide(k==6),crossed(cross),rig(build(k,wide,cross)) {}
const char *PegLab::name() const {
    constexpr const char *names[]={"Smooth","Regular","Uneven","Missing","Oversize","Regular","Larger","Short","Tips"};
    return names[kit-1];
}
const char *PegLab::key(int k) {
    if(k>='1' && k<=(crossed?'9':'7')) {
        *this=PegLab(k-'0',crossed);
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case 'G': {
        auto layout=build(kit,!wide,crossed);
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
    w.put(crossed?0x31424c58:0x31424c50);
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
    records::valid(records::Reader{bytes.last(4)}.get()==records::checksum(r.rest));
    auto tag=r.get();
    records::valid(tag==0x31424c50 || tag==0x31424c58);
    PegLab lab(r.get(),tag==0x31424c58);
    unsigned gap=r.get();
    records::valid(gap<=1);
    lab.wide=gap;
    unsigned t=r.get(),on=r.get(),load=r.get(),brake=r.get();
    records::valid(t<=24 && t!=12 && on<=1 && load<=12 && brake<=1);
    lab.torque=int(t)-12;
    lab.controls.torque.x=on?lab.torque:0;
    lab.controls.load=load;
    lab.controls.brake=brake*20;
    lab.rig=CylinderRig::restore(build(lab.kit,lab.wide,lab.crossed),r.rest);
    return lab;
}
} // namespace clearing
