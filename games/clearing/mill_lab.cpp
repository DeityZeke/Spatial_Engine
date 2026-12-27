#include "mill_lab.hpp"
#include "peg_lab.hpp"
#include <numbers>

namespace clearing {
using namespace mechanics;
namespace {
Vec seat(bool apart) {return {0,apart?.466:.531,0};}
std::vector<Spindle> assembly(unsigned kit,bool apart) {
    records::valid(kit>=1 && kit<=9);
    auto parts=pegAssembly(2,false,true,true);
    auto &input=parts.front(),&output=parts.back();
    // Move both origins onto the post, preserving the crossing. The input
    // spans the head and the output extends down to a separate stone.
    input.origin={0,1.09,0};
    for(auto &p:input.parts) p.centre.z+=.559;
    input.parts[1]={{0,0,.0345},.035,.429,7870};
    input.parts[2]={{0,0,.4795},.035,.341,7870};
    output.origin=seat(apart);
    output.parts[2]={{0,0,0},.035,.50,7870};
    output.parts.pop_back(); // replace the Sail Lab's coaxial stone
    output.wheel=OrbitWheel{.32,.17,kit==6?.144:.090,2600};
    return parts;
}
Carrier support(unsigned kit) {
    Carrier head{.32,{}};
    if(kit!=7) head.panels=WindTrial::vane(kit==8?-1.12:-.88,1.4);
    return head;
}
}
MillLab::MillLab(unsigned k):kit(k),separated(k==5),rig(assembly(k,separated),support(k)) {
    if(k==1) {direction=0;controls.lockCarrier=true;}
    if(k==3) controls.lockInput=true;
    if(k==4) controls.brake=40;
    if(k==9) controls.load=0;
}
const char *MillLab::name() const {
    constexpr const char *names[]={"Fixed","Free","Held rotor","Braked","Apart","Heavy","No tail","Long arm","Idle"};
    return names[kit-1];
}
Rigid MillLab::frame() const {
    return Rigid::rotation({0,1,0},rig.accepted().angle.y,rig.geometry().front().origin);
}
Vec MillLab::air() const {
    double a=heading()*std::numbers::pi/180;
    return {-speed()*std::sin(a),0,-speed()*std::cos(a)};
}
BearingLoads MillLab::loads() const {
    auto s=rig.accepted();
    return bearingLoads(frame(),s.speed.y,s.angle.x,s.speed.x,rig.support()->panels,
                        rig.geometry().front().panels,[v=air()](Vec){return Air{v,1.225};});
}
void MillLab::advance(double arc,double seconds,bool localArc,Transmission mode) {
    auto u=controls;
    auto q=loads();
    u.torque={q.spin,q.carrier+q.childOnCarrier,0};
    rig.advance(u,seconds,arc,localArc,mode);
}
const char *MillLab::key(int k) {
    if(k>='1' && k<='9') {
        bool retain=rig.requestedRetention();
        *this=MillLab(k-'0');
        setRetained(retain);
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case 'F':
        setRetained(!rig.requestedRetention());
        return !rig.requestedRetention()?"Detailed geometry":rig.retained()?"Crossing qualified":"Detailed   /   No crossing";
    case ' ': blowing=!blowing;break;
    case 'B': controls.brake=controls.brake?0:40;break;
    case 'L': controls.load=std::fmod(controls.load+1,13.);break;
    case 'J': controls.lockCarrier=!controls.lockCarrier;
        if(controls.lockCarrier) rig.stopBearings(false,true);
        break;
    case 'K': controls.lockInput=!controls.lockInput;
        if(controls.lockInput) rig.stopBearings(true,false);
        break;
    case 'G': {
        std::array origins{rig.geometry().front().origin,seat(!separated)};
        if(!rig.reposition(origins)) return "Blocked   /   Step and retry";
        separated=!separated;
        return separated?"Gear lowered":"Gear raised";
    }
    case 'A': case 'D': wind=std::clamp(wind+(k=='A'?-1:1),1,24);break;
    case 'Q': case 'E': case 'R':
        direction=(direction+36+(k=='Q'?-1:k=='E'?1:12))%24-12;
        break;
    case 'X': rig.stop();blowing=false;return "Stopped   /   Space  Wind";
    }
    return nullptr;
}
save::Bytes MillLab::checkpoint() const {
    records::Writer w;
    w.put(0x324c4d57); // WML2
    w.put(kit);w.put(direction+12);w.put(wind);w.put(blowing);w.put(separated);
    w.put(controls.lockCarrier);w.put(controls.lockInput);w.put(controls.brake!=0);w.put(unsigned(controls.load));
    auto data=rig.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
MillLab MillLab::restore(records::View bytes) {
    records::valid(bytes.size()>=4 && records::Reader{bytes.last(4)}.get()==records::checksum(bytes.first(bytes.size()-4)));
    records::Reader r{bytes.first(bytes.size()-4)};
    records::valid(r.get()==0x324c4d57);
    auto kit=r.get(),d=r.get(),wind=r.get(),on=r.get(),gap=r.get();
    auto head=r.get(),input=r.get(),brake=r.get(),load=r.get();
    records::valid(d<24 && wind>=1 && wind<=24 && on<=1 && gap<=1 &&
                   head<=1 && input<=1 && brake<=1 && load<=12);
    MillLab lab(kit);
    lab.direction=int(d)-12;lab.wind=int(wind);lab.blowing=on;lab.separated=gap;
    lab.controls.lockCarrier=head;lab.controls.lockInput=input;
    lab.controls.brake=brake*40;lab.controls.load=load;
    lab.rig=CylinderRig::restore(assembly(kit,gap),r.rest,support(kit));
    auto v=lab.rig.accepted().speed;
    records::valid((!head || !v.y) && (!input || !v.x));
    return lab;
}
} // namespace clearing
