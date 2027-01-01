#include "peg_lab.hpp"
#include <numbers>

namespace clearing {
using namespace mechanics;
std::vector<Spindle> pegAssembly(unsigned kit,bool wide,bool crossed,bool wind) {
    unsigned layout=wind && kit<7?2:kit;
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
        if(layout!=1) for(int i=0;i<count;++i) {
            int change=crossed?5:8;
            if(side==1 && layout==4 && (i==change || i==change+1)) continue;
            double t=(i+(side==1?.5:0))*2*std::numbers::pi/count;
            if(side==1 && layout==3) t+=.033*std::sin((i-5)*2.1);
            double r=side==1 && layout==5 && i==change?.043:crossed?.021:.025;
            s.parts.push_back({{(radius-.008)*std::cos(t),(radius-.008)*std::sin(t),-.31-depth*.5},r,depth,680});
        }
        result.push_back(std::move(s));
    }
    if(wind) WindTrial::fit(result,kit);
    return result;
}
PegLab::PegLab(unsigned k,bool cross,bool driven):kit(k),wide(!driven && k==6),crossed(cross||driven),
    rig(pegAssembly(k,wide,crossed,driven)) {
    if(driven) {
        wind.emplace();
        controls={{},.075,2,0};
    }
}
void PegLab::advance(double arc,double seconds) {
    auto u=controls;
    if(wind) u.torque.x=dot(wind->sample(rig).moment,rig.geometry().front().orientation.z);
    rig.advance(u,seconds,arc);
}
const char *PegLab::name() const {
    constexpr const char *sails[]={"Flat","+30 deg","-30 deg","One off","Light","Balanced","Larger","Short","Tips"};
    if(wind) return sails[kit-1];
    constexpr const char *names[]={"Smooth","Regular","Uneven","Missing","Oversize","Regular","Larger","Short","Tips"};
    return names[kit-1];
}
const char *PegLab::key(int k) {
    if(k>='1' && k<=(crossed?'9':'7')) {
        *this=PegLab(k-'0',crossed,bool(wind));
        return "Fresh trial   /   P  Run";
    }
    if(wind) switch(k) {
    case ' ': wind->enabled=!wind->enabled;return nullptr;
    case 'R': wind->speed*=-1;return nullptr;
    case 'A': case 'D':
        wind->speed=(wind->speed<0?-1:1)*std::clamp(std::abs(wind->speed)+(k=='A'?-1:1),1,24);
        return nullptr;
    case 'Q': case 'E':
        wind->heading=std::clamp(wind->heading+(k=='Q'?-1:1),-6,6);return nullptr;
    case 'F': wind->screen=(wind->screen+1)%3;return nullptr;
    case 'X': wind->enabled=false;rig.stop();return "Stopped   /   Space  Wind";
    }
    switch(k) {
    case 'G': {
        auto layout=pegAssembly(kit,!wide,crossed,bool(wind));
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
    w.put(wind?0x31424c57:crossed?0x31424c58:0x31424c50);
    for(unsigned n:{kit,unsigned(wide),unsigned(torque+12),unsigned(controls.torque.x!=0),unsigned(controls.load),
                    unsigned(controls.brake!=0)}) w.put(n);
    if(wind) wind->write(w);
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
    bool driven=tag==0x31424c57;
    records::valid(driven || tag==0x31424c50 || tag==0x31424c58);
    PegLab lab(r.get(),tag==0x31424c58,driven);
    unsigned gap=r.get();
    records::valid(gap<=1);
    lab.wide=gap;
    unsigned t=r.get(),on=r.get(),load=r.get(),brake=r.get();
    records::valid(t<=24 && t!=12 && on<=1 && load<=12 && brake<=1);
    lab.torque=int(t)-12;
    lab.controls.torque.x=on?lab.torque:0;
    lab.controls.load=load;
    lab.controls.brake=brake*20;
    if(driven) {
        records::valid(!on);
        lab.wind=WindTrial::read(r);
    }
    lab.rig=CylinderRig::restore(pegAssembly(lab.kit,lab.wide,lab.crossed,driven),r.rest);
    return lab;
}
} // namespace clearing
