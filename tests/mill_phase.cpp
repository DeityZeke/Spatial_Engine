#include "mill_lab.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace clearing;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("mill phase line "+std::to_string(at.line()));
}
constexpr double dt=1./60;

void firstHit(Transmission mode,int sign) {
    MillLab lab(1);
    CylinderRig rig(lab.body().geometry(),lab.body().support());
    check(rig.setRetained(true));
    RotaryDrive drive{{sign*5.,0,0}};
    drive.lockCarrier=true;
    for(int i=0;i<2000;++i) {
        auto before=rig.accepted();
        rig.advance(drive,.0005,.003,false,mode);
        auto q=rig.last();
        if(!q.pushes) {
            check(!rig.accepted().angle.z);
            continue;
        }
        // Independent circle-to-rim distance for the adjacent peg.
        double phi=std::numbers::pi/6-sign*before.angle.x;
        double x=.207*(std::sin(phi)-std::sin(std::numbers::pi/12))-.021;
        double y=.194-.207*std::cos(phi);
        double gap=std::hypot(x,y)-.021;
        check(gap>=0 && gap<.00015);
        check(q.parts[0]==size_t(12-sign) && q.parts[1]==size_t(sign>0?6:5));
        check(q.endPushes && sign*q.normal.x>.8 && q.normal.y<-.3);
        check(q.reaction.x*sign<0 && rig.accepted().speed.z*sign<0);
        return;
    }
    check(false);
}

void history(Transmission mode,unsigned kit) {
    MillLab m(kit);
    check(m.setRetained(true) && !m.body().phaseReady());
    auto start=m.checkpoint();
    bool phase=mode!=Transmission::rim;
    if(phase) check(m.preparePhase() && m.body().phaseBytes()>0);
    check(start==m.checkpoint());
    MillLab replay=m;
    unsigned flights=0,bound=0,knots=0,rims=0,miss=0;
    for(int i=0;i<960;++i) {
        auto key=[&](int k) {m.key(k);replay.key(k);};
        if(i==180) for(int j=0;j<10;++j) key('D');
        if(i==400) key('R');
        if(i==480 || i==520) key('B');
        if(i==550) key('L');
        if(i==610 || i==650) key('J');
        if(i==810 || i==840) key('K');
        m.advance(.003,dt,false,mode);
        replay.advance(.003,dt,false,mode);
        auto &r=m.body();
        auto q=r.last();
        flights+=q.flights;bound+=q.boundSteps;knots+=q.boundaries;rims+=q.rims;miss+=q.fallbacks;
        auto s=r.accepted();
        check(std::abs(s.residual(r.inertias()))<1e-7 && q.depth<1e-7);
        check(s.angle==replay.body().accepted().angle && s.speed==replay.body().accepted().speed);
        if(phase) check(q.flights+q.boundSteps+q.fallbacks==q.steps);
        if(i%13==0 || i==959) {
            // Restore uses the original finite cylinder validation at the
            // actual pose, regardless of the trial policy that produced it.
            auto snapshot=m.checkpoint();
            check(replay.checkpoint()==snapshot);
            replay=MillLab::restore(snapshot);
            check(!replay.body().phaseReady() && replay.setRetained(true));
        }
    }
    if(phase) check(flights && bound && knots);
    else check(rims && !flights && !bound && !miss);
}

void sharing() {
    MillLab twin(6),control(6);
    check(twin.setRetained(true) && control.setRetained(true));
    {
        MillLab first;
        auto original=twin.checkpoint();
        check(!twin.sharePhase(first));
        check(first.setRetained(true) && first.preparePhase());
        check(twin.sharePhase(first) && original==twin.checkpoint());
        auto mounts=first.body().geometry();
        for(auto &p:mounts[0].parts) if(p.centre.x || p.centre.y) p.radius*=.98;
        CylinderRig other(mounts,first.body().support());
        check(other.setRetained(true) && !other.sharePhase(first.body()) && !other.phaseReady());
        first.key('G');
        check(!first.body().phaseReady() && twin.body().phaseReady() && !twin.sharePhase(first));
    }
    check(twin.body().phaseReady());
    for(int i=0;i<240;++i) {
        twin.advance(.003,dt,false,Transmission::phaseRim);
        control.advance(.003,dt,false,Transmission::phaseRim);
        check(twin.checkpoint()==control.checkpoint());
    }
    twin.key('G');
    check(!twin.body().phaseReady() && control.body().phaseReady());
}
void changeSupport() {
    MillLab lab;
    lab.setRetained(true);
    check(lab.preparePhase());
    auto copy=lab;
    lab.key('G');
    check(lab.apart() && !lab.body().phaseReady() && copy.body().phaseReady());
    lab.key('G');
    check(!lab.apart() && !lab.body().phaseReady());
    lab.advance(.003,dt,false,Transmission::phase);
    check(lab.body().phaseReady());
    auto saved=lab.checkpoint();
    try {lab.advance(.003,dt,true,Transmission::phase);check(false);}
    catch(const std::invalid_argument &) {}
    check(saved==lab.checkpoint());
    lab.setRetained(false);
    check(!lab.body().phaseBytes());
    auto mounts=copy.body().geometry();
    mounts.back().parts.pop_back();
    CylinderRig a(mounts,copy.body().support()),b=a;
    check(!b.setRetained(true) && !b.preparePhase());
    for(int i=0;i<90;++i) {
        a.advance({{5,0,0}},dt);
        b.advance({{5,0,0}},dt,.003,false,Transmission::phase);
        check(b.last().fallbacks==b.last().steps);
    }
    check(a.checkpoint()==b.checkpoint());
}
}

int main() {
    sharing();
    changeSupport();
    for(auto mode:{Transmission::rim,Transmission::phase,Transmission::phaseRim,Transmission::phaseShort}) {
        firstHit(mode,1);
        firstHit(mode,-1);
        history(mode,1);
        history(mode,2);
    }
}
