#include "shaft_network.hpp"
#include <source_location>
#include <string>
using namespace spatial::mechanics;
namespace {
constexpr double pi=std::numbers::pi;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("network line "+std::to_string(loc.line()));
}
void rejects(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void audit(const ShaftNetwork &n) {
    double kinetic=0,work=0;
    for(unsigned i=0;i<n.size();++i) {
        kinetic+=n.read(i).kinetic();
        work+=n.delivered(i);
    }
    check(std::abs(kinetic-n.kinetic())<1e-7);
    check(std::abs(work-n.ledger().useful)<1e-7);
    check(std::abs(n.ledger().residual(kinetic))<1e-7);
}
void pair() {
    std::vector<SpurStation> station{{1,0,0,18,0},{2,.5625,0,27,pi-pi/27}};
    auto pair=GearPair(ShaftNetwork::gear(station[0]),ShaftNetwork::gear(station[1]),.09);
    auto n=ShaftNetwork(station);
    for(int i=0;i<6;++i) {
        std::array<Inputs,2> u{{{i%2?-4.:8.,0,1,.1,.2},{0,.01,1,.1,.1}}};
        pair.set(n.seconds(),{u[0],u[1]});
        n.controls(u);
        n.advance(2.5);
        auto p=pair.sample(n.seconds());
        check(std::abs(n.read(1).speed-p.speedB)<1e-10);
        check(std::abs(n.read(1).angle-p.angleB)<1e-10);
        check(std::abs(n.ledger().useful-p.a.useful)<1e-10);
        check(std::abs(n.meshTorque(0).value()-pair.read(p).torqueA)<1e-10);
        check(std::abs(n.meshTorque(1).value()-pair.read(p).torqueB)<1e-10);
        audit(n);
    }
    station[0].phase=.005;
    rejects([&]{ShaftNetwork bad(station);});
    station[0].phase=0;
    station[1].x-=.001;
    rejects([&]{ShaftNetwork bad(station);});
}
void ring() {
    // Four gears on a square have two paths between opposite corners.
    std::vector<SpurStation> s{{1,0,0,24,0},{2,.75,0,36,pi/36},{3,.75,.75,24,0},{4,0,.75,36,pi/36}};
    ShaftNetwork net(s);
    check(net.contacts()==4 && net.components()==1);
    auto duplicate=net;
    std::array<Inputs,4> u{{{10},{0,0,3},{-2},{0,0,1.5}}};
    net.controls(u);
    net.advance(2);
    double integral=0,inertia=0,meshPower=0;
    for(unsigned i=0;i<4;++i) {
        double r=i%2?-2./3:1.;
        auto v=net.read(i);
        inertia+=r*r*v.inertia;
        integral+=r*v.speed*v.inertia;
        meshPower+=v.speed*net.meshTorque(i).value();
        check(std::abs(v.angle-s[i].phase-r*net.read(0).angle)<1e-9);
    }
    check(std::abs(integral-10)<1e-9 && std::abs(net.read(0).speed-10/inertia)<1e-10);
    check(std::abs(meshPower)<1e-10);
    check(!duplicate.seconds() && !duplicate.kinetic());
    double q=net.read(0).angle;
    check(std::abs(net.ledger().supplied-10*q)<1e-8 && std::abs(net.ledger().returned-2*q)<1e-8);
    check(std::abs(net.delivered(1)-2*q)<1e-8 && std::abs(net.delivered(3)-q)<1e-8);
    audit(net);
    u={};
    u[0].drive=6;
    u[2].drive=-6;
    net.controls(u);
    net.advance(1);
    check(std::abs(net.ledger().returned-2*q-6*net.read(0).speed)<1e-8);
    net.slide(1,true);
    check(net.components()==2 && net.contacts()==2);
    net.slide(1,false);
    check(net.components()==1);
    net.slide(3,true);
    u[3].brake=40;
    net.controls(u);
    net.advance(1);
    auto before=net.checkpoint();
    rejects([&]{net.slide(3,false);});
    rejects([&]{net.advance(-.2);});
    u[2].load=-1;
    rejects([&]{net.controls(u);});
    check(before==net.checkpoint());
    auto resumed=ShaftNetwork::restore(before);
    check(resumed.id(3)==4 && resumed.contacts()==2);
    for(unsigned i=0;i<100;++i) {net.advance(.031); resumed.advance(.031);}
    check(net.checkpoint()==resumed.checkpoint());
    before.back()^=1;
    rejects([&]{ShaftNetwork::restore(before);});
    audit(net);
    s[2].id=1;
    rejects([&]{ShaftNetwork bad(s);});
}
void branch() {
    ShaftNetwork n({{1,0,0,24,0},{2,.6,0,24,pi/24},{3,1.2,0,24,0},{4,.6,.6,24,0}});
    std::array<Inputs,4> u{{{6},{},{0,10},{0,0,1}}};
    n.controls(u);
    n.advance(1);
    check(!n.kinetic() && !n.ledger().supplied && !n.meshTorque(0));
    n.slide(2,true);
    n.advance(1);
    check(n.kinetic()>0 && !n.read(2).speed && n.delivered(3)>0);
    audit(n);
    u[0].drive=-9;
    n.controls(u);
    n.advance(3);
    check(n.read(3).speed<0);
    audit(n);
}
void split() {
    ShaftNetwork n({{1,0,0,24,0,{5}},{2,.6,0,24,pi/24},{3,1.2,0,24,0},{4,.6,.6,24,0}});
    n.advance(1);
    auto aligned=n;
    double kinetic=n.kinetic();
    n.slide(1,true);
    check(n.components()==4 && !n.contacts() && std::abs(n.kinetic()-kinetic)<1e-9);
    n.slide(1,false);
    check(n.components()==1 && n.contacts()==3);
    aligned.advance(1);
    for(unsigned j=0;j<100;++j) n.advance(.01);
    for(unsigned j=0;j<n.size();++j) {
        check(std::abs(n.read(j).angle-aligned.read(j).angle)<1e-9);
        check(std::abs(n.read(j).speed-aligned.read(j).speed)<1e-9);
    }
    audit(n);
    // Three equal gears around a triangle can be indexed but an odd
    // external loop cannot retain any nonzero angular velocity.
    double phase=pi/48;
    rejects([&]{
        ShaftNetwork odd({{1,0,0,24,phase},{2,.6,0,24,phase},{3,.3,.3*std::sqrt(3.),24,phase}});
    });
}
}
int main() {pair(); ring(); branch(); split();}
