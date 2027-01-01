#include "gear_train.hpp"
#include "tooth_geometry.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
constexpr double pi=std::numbers::pi;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid gear train");
}
void validate(TrainInputs u) {
    require(std::abs(u.drive)<=100 && u.load>=0 && u.load<=100 && u.brake>=0 && u.brake<=100);
}
double spacing(const TrainRig &r,int i) {
    return r.gears[i].pitchRadius()+r.gears[i+1].pitchRadius();
}
double energy(Vec v,Vec inertia) {
    return .5*dot(inertia,{v.x*v.x,v.y*v.y,v.z*v.z});
}
}
double TrainState::kinetic(Vec inertia) const {return energy(speed,inertia);}
double TrainState::residual(Vec inertia) const {
    return supplied-returned-useful-brakeHeat-normalLoss-stepLoss-kinetic(inertia);
}

GearTrain::GearTrain(TrainRig r):rig(r) {
    auto &[a,b,c]=rig.gears;
    require(a.mount.id!=c.mount.id);
    // Validate the two mounting intervals. The pair controls own no runtime state here.
    (void)GearPair(a,b,r.stroke);
    (void)GearPair(b,c,r.stroke);
    for(int i=0;i<3;++i) {
        auto &g=r.gears[i];
        require(g.teeth<=32 && g.module>=.001 && g.module<=.1);
        shape[i]=gearProfile(g,i==2?r.stroke:0,r.cut[i]);
    }
    inertia={shape[0].rotor.inertia,shape[1].rotor.inertia,shape[2].rotor.inertia};
    state.angle.y=pi-pi/b.teeth;
    state.angle.z=pi-pi/c.teeth-state.angle.y*b.teeth/c.teeth;
    require(clearOutput(state.angle.z));
}
bool GearTrain::clearOutput(double angle) const {
    ContactStats test;
    teeth::query(rig.gears[1],rig.gears[2],shape[1],shape[2],state.angle.y,angle,spacing(rig,1),
                 rig.cut[1],rig.cut[2],0,true,test);
    return test.maxDepth<=1e-10;
}
bool GearTrain::insert(bool seated) {
    if(seated==state.seated) return true;
    if(seated && !clearOutput(state.angle.z)) {
        if(state.speed.y || state.speed.z) return false;
        bool found=false;
        for(int i=1;i<=256 && !found;++i) for(int sign:{1,-1}) {
            double t=state.angle.z+sign*i*pi/(256*rig.gears[2].teeth);
            if(clearOutput(t)) {state.angle.z=t;found=true;break;}
        }
        if(!found) return false;
    }
    state.seated=seated;
    evidence={};
    stats={};
    return true;
}
bool GearTrain::removeDriverTooth(unsigned index) {
    auto &g=rig.gears[0];
    if(index>=g.teeth || state.speed!=Vec{}) return false;
    auto bit=uint32_t{1}<<index;
    if(rig.cut[0]&bit) return false;
    auto cut=rig.cut[0]|bit;
    auto replacement=gearProfile(g,0,cut);
    // Removing material cannot introduce an overlap. Rebuild the mass
    // before publishing the edited profile and discard old flank evidence.
    shape[0]=std::move(replacement);
    inertia.x=shape[0].rotor.inertia;
    rig.cut[0]=cut;
    margin[0]=0;
    evidence={};
    stats={};
    return true;
}
void GearTrain::stop() {
    state.brakeHeat+=state.kinetic(inertia);
    state.speed={};
    evidence={};
    stats={};
}
// Polygonal involutes leave extra room between adjacent flanks. Measure
// that room over one repeated pitch using the actual profiles. An angular
// shift of the second profile moves each vertex by at most R_tip * shift.
// Sampling is a qualification heuristic, not continuous collision proof.
double GearTrain::flankMargin(int i) const {
    if(rig.cut[i] || rig.cut[i+1]) return 0;
    auto &l=rig.gears[i],&r=rig.gears[i+1];
    double gap=.01*l.module;
    ContactStats stats;
    for(int j=0;j<128;++j) {
        double t=2*pi*j/(128*l.teeth);
        double y=pi-pi/r.teeth+( .02*pi-l.teeth*t)/r.teeth;
        auto hits=teeth::query(l,r,shape[i],shape[i+1],t,y,spacing(rig,i),0,0,.01*l.module,true,stats);
        for(unsigned k=0;k<hits.count;++k) gap=std::min(gap,hits.near[k].gap);
    }
    // Keep the same small penetration budget across different profiles.
    return (std::max(0.,gap)/l.module+.0006)*r.pitchRadius()/r.tip();
}
void GearTrain::setAdaptive(bool enabled) {
    if(enabled==adaptive) return;
    if(enabled) margin={flankMargin(0),flankMargin(1)};
    adaptive=enabled;
    evidence={};
    stats={};
}

void GearTrain::advance(TrainInputs u,double seconds,bool reverseSearch) {
    require(seconds>1e-12 && seconds<=1 && state.time+seconds>state.time);
    validate(u);
    TrainState s=state;
    TrainStats out{};
    auto history=evidence;
    if(prior!=u) history={};
    double largest[2]{};
    auto &[a,b,c]=rig.gears;
    double module=a.module;
    auto sq=[](double x){return x*x;};
    double bound=std::sqrt(sq(a.tip())/inertia.x+sq(b.tip())/inertia.y+sq(c.tip())/inertia.z);
    double direction=std::copysign(1.,u.drive);
    for(double remaining=seconds;remaining>1e-14;) {
        require(++out.steps<=20000);
        double rate=bound*(std::sqrt(2*s.kinetic(inertia))+std::abs(u.drive)/std::sqrt(inertia.x)/960);
        double h=std::min({remaining,1./960,module*.025/std::max(1e-9,rate)});
        Vec old=s.speed;
        Vec momentum{inertia.x*old.x+h*u.drive,inertia.y*old.y,inertia.z*old.z};
        std::array<teeth::Contacts,2> sets{};
        bool held[2]{};
        double k[]={double(a.teeth)/b.teeth,double(b.teeth)/c.teeth};
        auto sign=[&](int i){return i?-direction:direction;};
        auto geometric=[&](int i) {
            held[i]=false;
            if(i && !s.seated) return;
            sets[i]=teeth::query(rig.gears[i],rig.gears[i+1],shape[i],shape[i+1],
                    s.angle[i],s.angle[i+1],spacing(rig,i),rig.cut[i],rig.cut[i+1],rate*h+1e-10,true,out.mesh[i]);
        };
        // An intact interface can offer one compressive ratio row. Its
        // reaction is still solved with every row on the other interface.
        for(int i=0;i<2;++i) {
            auto &w=history[i];
            double slip=(old[i+1]+k[i]*old[i])*sign(i);
            if(w.ready && slip>=-1e-12 && slip<.03*std::abs(old[i+1]) && old[i]*sign(i)>0) {
                held[i]=true;
                sets[i].count=1;
                sets[i].near[0]={0,-k[i]*sign(i),-sign(i)};
            } else geometric(i);
        }
        RotorSolution solution;
        int offset[2]{};
        for(;;) {
            std::array<RotorLimit,32> rows{};
            int count=0;
            for(int j=0;j<2;++j) {
                int i=reverseSearch?1-j:j;
                offset[i]=count;
                for(unsigned l=0;l<sets[i].count;++l) {
                    auto &q=sets[i].near[l];
                    rows[count++]={i?Vec{0,q.ja,q.jb}:Vec{q.ja,q.jb,0},-std::max(q.gap,0.)/h};
                }
            }
            solution=solveRotors(inertia,momentum,{rows.data(),size_t(count)},(u.brake+u.load)*h);
            bool retry=false;
            for(int i=0;i<2;++i) if(held[i]) {
                if(solution.impulse[offset[i]]<=0 || solution.speed[i]*sign(i)<=0 ||
                   std::abs(solution.speed[i]-old[i])>.1*std::abs(old[i])) {
                    geometric(i);
                    history[i]={};
                    retry=true;
                }
            }
            if(!retry) break;
        }
        Vec v=solution.speed;
        for(auto val:{&v.x,&v.y,&v.z}) if(std::abs(*val)<1e-11) *val=0;
        s.stepLoss+=energy(v-old,inertia);
        s.angle=s.angle+v*h;
        s.speed=v;
        bool both=true;
        for(int i=0;i<2;++i) {
            auto &r=out.mesh[i];
            auto &w=history[i];
            if(held[i]) ++out.held[i];
            unsigned active=0;
            double incoming=0;
            for(unsigned l=0;l<sets[i].count;++l) {
                double j=solution.impulse[offset[i]+l];
                if(!j) continue;
                auto &q=sets[i].near[l];
                double closing=q.ja*v[i]+q.jb*v[i+1];
                s.normalLoss+=j*std::max(0.,-closing);
                ++active;
                if(i) out.middleC+=q.ja*j;
                else out.middleA+=q.jb*j;
                r.impulseB+=q.jb*j;
                r.workB+=q.jb*j*v[i+1];
                if(held[i]) continue;
                ++r.impulses;
                r.normalImpulse+=j;
                if(j>largest[i]) {
                    largest[i]=j;
                    r.point=q.point;
                    r.normal=q.normal;
                    r.armA=q.ja;
                    r.armB=q.jb;
                    r.toothA=int(q.a);
                    r.toothB=int(q.b);
                }
                if(adaptive && !rig.cut[i] && !rig.cut[i+1] && u.drive &&
                   q.jb*v[i+1]>0 && q.ja*v[i]<0 && v[i]*sign(i)>0) {
                    if(std::abs(s.angle[i]-w.angle)>4*pi/rig.gears[i].teeth) w.teeth=0;
                    w.teeth|=1u<<q.a;
                    w.angle=s.angle[i];
                    incoming+=j;
                }
            }
            both&=active!=0;
            if(active>1) ++r.simultaneous;
            if(!held[i]) {
                double n=rig.gears[i+1].teeth;
                double phase=std::remainder(s.angle[i+1]+k[i]*s.angle[i]-(pi-pi/n),2*pi/n);
                double error=phase*sign(i)*n*.5-.01*pi;
                w.ready=incoming>0 && std::popcount(w.teeth)>=2 && error>=-.003 && error<=margin[i];
            }
        }
        out.coupled+=both;
        double work=u.drive*v.x*h;
        s.supplied+=std::max(work,0.);
        s.returned+=std::max(-work,0.);
        s.useful+=u.load*std::abs(v.z)*h;
        s.brakeHeat+=u.brake*std::abs(v.z)*h;
        remaining-=h;
    }
    s.time+=seconds;
    require(std::abs(s.residual(inertia))<1e-8*(1+s.supplied));
    state=s;
    stats=out;
    evidence=history;
    prior=u;
}

save::Bytes GearTrain::checkpoint() const {
    records::Writer w;
    w.put(0x314e5254); // TRN1, recipe supplied by the application
    w.real(rig.stroke);
    for(int i=0;i<3;++i) {
        w.put(rig.gears[i].teeth);
        w.put(rig.cut[i]);
        w.real(rig.gears[i].module);
        w.real(inertia[i]);
    }
    w.put(adaptive);
    w.put(state.seated);
    w.vec(state.angle);
    w.vec(state.speed);
    for(double x:{state.time,state.supplied,state.returned,state.useful,state.brakeHeat,
                  state.normalLoss,state.stepLoss,prior.drive,prior.load,prior.brake}) w.real(x);
    for(auto h:evidence) {
        w.put(h.teeth);
        w.real(h.angle);
        w.put(h.ready);
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
GearTrain GearTrain::restore(TrainRig rig,records::View bytes) {
    require(bytes.size()>4);
    records::Reader r{bytes.first(bytes.size()-4)};
    require(records::Reader{bytes.last(4)}.get()==records::checksum(r.rest));
    require(r.get()==0x314e5254 && r.real()==rig.stroke);
    GearTrain result(rig);
    for(int i=0;i<3;++i)
        require(r.get()==rig.gears[i].teeth && r.get()==rig.cut[i] &&
                r.real()==rig.gears[i].module && r.real()==result.inertia[i]);
    auto flag=[&] {auto v=r.get(); require(v<=1);return v!=0;};
    result.setAdaptive(flag());
    auto &s=result.state;
    s.seated=flag();
    s.angle=r.vec();
    s.speed=r.vec();
    for(auto x:{&s.time,&s.supplied,&s.returned,&s.useful,&s.brakeHeat,&s.normalLoss,&s.stepLoss}) {
        *x=r.real();
        require(*x>=0);
    }
    result.prior={r.real(),r.real(),r.real()};
    validate(result.prior);
    for(int i=0;i<2;++i) {
        auto &h=result.evidence[i];
        h={r.get(),r.real(),flag()};
        require(!h.teeth || (result.adaptive && !rig.cut[i] && !rig.cut[i+1] && (!i || s.seated) &&
                (rig.gears[i].teeth==32 || !(h.teeth>>rig.gears[i].teeth))));
        require(!h.ready || std::popcount(h.teeth)>=2);
    }
    require(r.rest.empty() && std::abs(s.residual(result.inertia))<1e-8*(1+s.supplied));
    return result;
}
} // namespace spatial::mechanics
