#include "lever_lab.hpp"

namespace clearing {
using namespace mechanics;
namespace {
LeverRig fixture(unsigned kit) {
    records::valid(kit>=1 && kit<=10);
    Lever beam{.8,.8,.08,.1,600,.52};
    LeverLoads load;
    LeverState initial;
    switch(kit) {
    case 1: load.left=9;break;
    case 2: break;
    case 3: case 4:
        beam.left=.5;beam.right=1;
        // The 7.2 kg beam's centre of mass lies 25 cm right of the hinge.
        load.left=kit==3?6:9.6;load.right=3;
        break;
    case 5: beam.limit=.26;load.left=9;break;
    case 6: load.torque=-10;break;
    case 7:
        initial.angle=-.2;initial.omega=1;
        load.left=7;load.right=9;
        break;
    case 8: initial.angle=.31;break;
    case 9: initial.angle=-beam.limit;load.left=6;load.right=9;break;
    case 10: beam.limit=.25;load.left=load.right=6;initial.angle=.03;break;
    }
    return LeverRig(beam,load,initial);
}
}
LeverLab::LeverLab(unsigned trial):kit(trial),rig(fixture(trial)) {
    if(kit==10) {
        // A 4 kg carriage at each end and 4 kg total in the two vessels.
        // The two moving risers extend and contract by opposite amounts.
        Bore bore{.8*(1+std::cos(.25))+2*(pivot.y-.284-.20),.032,.0007};
        auto batch=[](double kg){return Liquid{kg,kg*20*WaterPool::specificHeat};};
        PipeTank tank{.025,4,batch(2)};
        water.emplace(bore,tank,tank,std::vector<Liquid>{batch(bore.capacityKg())});
        water->control(0,elevation());
    }
}
const char *LeverLab::name() const {
    constexpr const char *names[]={"Lift","Level","Long arm","Balance","Stops","Drive","Launch","Tilt","Held","Water"};
    return names[kit-1];
}
Vec LeverLab::pin(unsigned side) const {
    double arm=side?rig.beam().right:-rig.beam().left;
    double a=rig.state().angle;
    return pivot+Vec{arm*std::cos(a),arm*std::sin(a),0};
}
double LeverLab::columns() const {
    if(!water) return 0;
    double energy=0;
    for(unsigned i:{0,1}) {
        auto &t=water->tank(i);
        energy+=.5*rig.loads().gravity*t.water.kg*t.level();
    }
    return energy;
}
void LeverLab::coupledStep(double dt) {
    // First displace at fixed port elevations, then move with the new loads.
    // The height bias is internal. Include column potential and never
    // credit pressure work again as an external drive.
    double before=columns();
    auto q=water->advance(dt);
    auto loads=rig.loads();
    loads.left=4+water->tank(0).water.kg;
    loads.right=4+water->tank(1).water.kg;
    double exchanged=rig.configure(loads);
    flowLoss+=q.headLossJ;
    error+=before-columns()-exchanged-q.headLossJ;
    last=rig.advance(dt);
    water->control(water->opening(),elevation());
}
void LeverLab::advance(double dt) {
    if(water) {
        auto next=*this;
        next.coupledStep(dt);
        *this=std::move(next);
    } else last=rig.advance(dt);
    sampled=true;
    shaftWork+=last.work;
    stopLoss+=last.stopLoss;
    error+=last.residual;
}
const char *LeverLab::key(int k) {
    if(k>='0' && k<='9') {
        *this=LeverLab(k=='0'?10:k-'0');
        if(water) return "Space  Valve   /   P  Run";
        return "Fresh lever   /   P  Run";
    }
    auto t=rig.loads();
    if(water) {
        if(k==' ') {water->control(1-water->opening(),elevation());return nullptr;}
        if(k=='A' || k=='D') {
            t.torque=k=='A'?40:-40;
            rig.configure(t);
            sampled=false;
            return nullptr;
        }
        if(k=='J' || k=='L' || k=='R') return nullptr;
    }
    auto &m=selection?t.right:t.left;
    switch(k) {
    case '\t': selection=1-selection;return nullptr;
    case 'G': gauges=!gauges;return nullptr;
    case 'A': case 'D': case 'J': case 'L': {
        int step=k=='A'?-10:k=='D'?10:k=='J'?-1:1;
        m=std::clamp(int(std::round(m*10))+step,10,180)/10.;
        break;
    }
    case 'R': std::swap(t.left,t.right);break;
    case 'Q': case 'E': t.torque=std::clamp(t.torque+(k=='Q'?5:-5),-50.,50.);break;
    case 'X': t.torque=0;break;
    default:return nullptr;
    }
    if(t!=rig.loads()) {
        massWork+=rig.configure(t);
        sampled=false;
    }
    return nullptr;
}
save::Bytes LeverLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c564c); // LVL1
    w.put(kit);w.put(selection);
    w.real(massWork);w.real(shaftWork);w.real(stopLoss);w.real(error);
    if(water) {
        w.real(flowLoss);
        auto bytes=water->checkpoint();
        w.put(unsigned(bytes.size()));
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    }
    auto data=rig.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
LeverLab LeverLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c564c);
    LeverLab lab(r.get());
    lab.selection=r.get();
    lab.massWork=r.real();lab.shaftWork=r.real();lab.stopLoss=r.real();lab.error=r.real();
    valid(lab.selection<2 && lab.stopLoss>=0);
    auto start=lab.rig.kinetic()+lab.potential();
    if(lab.water) {
        lab.flowLoss=r.real();
        auto line=WaterLine::restore(r.take(r.get()));
        auto a=lab.water->bore(),b=line.bore();
        valid(lab.massWork==0 && lab.flowLoss>=0 && line.contents().size()==1 &&
              a.diameter==b.diameter && a.length==b.length && a.effectiveArea==b.effectiveArea &&
              (line.opening()==0 || line.opening()==1));
        for(unsigned i:{0,1}) valid(line.tank(i).area==.025 && line.tank(i).capacityKg==4);
        valid(std::abs(line.tank(0).water.kg+line.tank(1).water.kg-4)<1e-9);
        for(auto x:{line.inventory(),line.tank(0).water,line.tank(1).water})
            valid(std::abs(x.joules-x.kg*20*WaterPool::specificHeat)<1e-5);
        lab.water=std::move(line);
    }
    auto loaded=LeverRig::restore(r.rest);
    auto a=lab.rig.beam(),b=loaded.beam();
    valid(a.left==b.left && a.right==b.right && a.limit==b.limit && a.depth==b.depth &&
          a.height==b.height && a.density==b.density);
    auto t=loaded.loads();
    valid(t.gravity==lab.rig.loads().gravity && std::abs(t.torque)<=50 && std::fmod(t.torque,5.)==0);
    lab.rig=loaded;
    if(lab.water) {
        auto &line=*lab.water;
        valid(line.seconds()==loaded.state().time && line.pressureHead()==lab.elevation() &&
              t.left==4+line.tank(0).water.kg && t.right==4+line.tank(1).water.kg);
    } else for(double m:{t.left,t.right}) valid(m>=1 && m<=18 && std::round(10*m)/10==m);
    double end=loaded.kinetic()+lab.potential();
    double expected=start+lab.massWork+lab.shaftWork-lab.stopLoss-lab.error-lab.flowLoss;
    valid(std::abs(end-expected)<1e-8*(1+std::abs(end)+lab.stopLoss));
    return lab;
}
} // namespace clearing
