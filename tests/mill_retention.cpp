#include "mill_lab.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace clearing;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("mill retention line "+std::to_string(at.line()));
}

// The retained geometry changes the search. At identical integration
// settings even the reported contact witnesses and within-tick work agree.
void compare(const CylinderRig &control,const CylinderRig &candidate) {
    auto a=control.last(),b=candidate.last();
    check(a.steps==b.steps && b.reused<=b.steps);
    check(a.pushes==b.pushes && a.endPushes==b.endPushes);
    check(a.peakImpulse==b.peakImpulse && a.reaction==b.reaction);
    check(a.parts==b.parts && a.owners==b.owners && a.point==b.point && a.normal==b.normal);
    check(a.contactWork==b.contactWork && a.driveWork==b.driveWork);
    check(a.output.work==b.output.work && a.output.brakeHeat==b.output.brakeHeat);
    check(a.output.positiveRadians==b.output.positiveRadians &&
          a.output.negativeRadians==b.output.negativeRadians);
    auto s=candidate.accepted(),r=control.accepted();
    check(s.angle==r.angle && s.speed==r.speed && s.time==r.time);
    check(s.supplied==r.supplied && s.returned==r.returned && s.useful==r.useful);
    check(s.contactLoss==r.contactLoss && s.stepLoss==r.stepLoss && s.heat==r.heat);
    check(b.depth<1e-7 && std::abs(s.residual(candidate.inertias()))<1e-8);
}

// In a section through the upper rim of the output dowel, its near edge
// meets the adjacent input peg before the bottom peg reaches a flank.
// At that height the rim lies within the length of the input cylinder.
void firstContact(int sign,bool local) {
    MillLab lab(1);
    CylinderRig rig(lab.body().geometry(),lab.body().support());
    check(rig.setRetained(true));
    constexpr double skin=2e-6;
    auto gap=[](double t) {
        double phi=std::numbers::pi/6-t;
        double dx=.207*(std::sin(phi)-std::sin(std::numbers::pi/12))-.021;
        double dy=.2215-.207*std::cos(phi)-.0275;
        return std::hypot(dx,dy)-.021;
    };
    double lo=0,first=std::asin(std::sin(std::numbers::pi/12)-(.042+skin)/.207);
    check(gap(lo)>skin && gap(first)<skin);
    for(int i=0;i<48;++i) {
        double mid=(first+lo)*.5;
        if(gap(mid)>skin) lo=mid; else first=mid;
    }
    RotaryDrive drive{{sign*5.,0,0}};
    drive.lockCarrier=true;
    for(int i=0;i<1000;++i) {
        auto before=rig.accepted();
        rig.advance(drive,.001,.003,local);
        auto hit=rig.last();
        auto after=rig.accepted();
        if(hit.pushes) {
            check(sign*before.angle.x<=first+1e-8 && sign*after.angle.x>=first-1e-7);
            check(hit.parts[0]==size_t(3+9-sign) && hit.parts[1]==size_t(3+(sign>0?3:2)));
            check(hit.endPushes && sign*hit.normal.x>.89 && hit.normal.y<-.4);
            check(sign*hit.reaction.x<0 && sign*after.speed.z<0);
            return;
        }
        check(after.speed.z==0 && after.angle.z==0 && sign*after.angle.x<=first+1e-8);
    }
    check(false);
}

void operatingCases() {
    for(unsigned kit=1;kit<=9;++kit) {
        MillLab control(kit),candidate(kit);
        check(!control.body().retained());
        check(candidate.setRetained(true)==(kit!=5));
        check(candidate.checkpoint()==control.checkpoint());
        unsigned reused=0,contacts=0;
        uint64_t visits=0,fullVisits=0;
        for(int tick=0;tick<360;++tick) {
            auto key=[&](int k){control.key(k);candidate.key(k);};
            if(kit==2) {
                if(tick==100) {key('D');key('L');}
                if(tick==140) key('R');
                if(tick==180 || tick==210) key('B');
                if(tick==240 || tick==260) key('J');
                if(tick==280 || tick==300) key('K');
                if(tick==320) key(' ');
            }
            if(tick==155) {
                auto bytes=candidate.checkpoint();
                candidate=MillLab::restore(bytes);
                check(!candidate.body().retained());
                check(candidate.setRetained(true)==(kit!=5));
                check(candidate.checkpoint()==bytes);
            }
            control.advance();
            candidate.advance();
            compare(control.body(),candidate.body());
            auto q=candidate.body().last();
            reused+=q.reused;
            contacts+=q.pushes;
            visits+=q.candidates;
            fullVisits+=control.body().last().candidates;
        }
        check(control.checkpoint()==candidate.checkpoint());
        if(kit==1 || kit==2) check(reused && contacts && visits>0 && visits<fullVisits);
        if(kit==1) check(candidate.body().accepted().angle.x>2*std::numbers::pi);
        if(kit==5) check(!contacts && candidate.body().accepted().useful==0);
    }
}

void defects() {
    MillLab mill(1);
    for(int edit=0;edit<3;++edit) {
        // The edited peg is opposite the active crossing at startup.
        // A successful initial clearance check alone cannot qualify it.
        auto mounts=mill.body().geometry();
        auto &ring=mounts.back().parts;
        constexpr size_t index=3+8;
        if(edit==0) ring.erase(ring.begin()+index);
        if(edit==1) ring[index].radius+=.004;
        if(edit==2) ring[index].centre.x+=.002;
        CylinderRig a(mounts,mill.body().support()),b(mounts,mill.body().support());
        check(!b.setRetained(true) && !b.retained());
        RotaryDrive drive{{5,0,0},.075,2};
        drive.lockCarrier=true;
        for(int i=0;i<240;++i) {
            a.advance(drive,1./60);
            b.advance(drive,1./60);
            compare(a,b);
            check(!b.last().reused);
        }
        check(a.checkpoint()==b.checkpoint());
    }
}

// The local interval policy can change impact timing. Compare cumulative
// delivery, independently validate saved poses with the detailed solver
// and replay from mid-motion, including the conservative retry path.
void localIntervals() {
    unsigned retries=0,rims=0;
    for(unsigned kit:{1,2,5,9}) {
        MillLab detailed(kit),fast(kit),replay(kit);
        fast.setRetained(true);
        replay.setRetained(true);
        for(int i=0;i<960;++i) {
            if(kit==1 && i==480) {
                detailed.key('R');fast.key('R');replay.key('R');
            }
            detailed.advance();
            fast.advance(.01,1./60,true);
            replay.advance(.01,1./60,true);
            auto q=fast.body().last();
            auto s=fast.body().accepted();
            check(std::abs(s.residual(fast.body().inertias()))<1e-7 && q.depth<1e-7);
            check(std::abs(s.useful-detailed.body().accepted().useful)<1.5);
            if(kit==5) check(!q.reused && !q.pushes && s.useful==0);
            retries+=q.retries;
            rims+=q.rims;
            if(i%29==0 || i==959) {
                auto bytes=fast.checkpoint();
                check(replay.checkpoint()==bytes);
                replay=MillLab::restore(bytes);
                replay.setRetained(true);
            }
        }
    }
    check(retries && rims);
}

void edits() {
    MillLab a,b;
    b.key('F');
    b.key('5');
    check(b.body().requestedRetention() && !b.body().retained());
    b.key('2');
    check(b.body().retained() && b.checkpoint()==a.checkpoint());
    auto toggle=[&] {
        a.key('G');b.key('G');
        check(a.checkpoint()==b.checkpoint());
        check(b.body().retained()==!b.apart());
    };
    toggle();toggle();
    for(int i=0;i<150;++i) {a.advance();b.advance();}
    toggle();
    check(b.apart());
    auto coast=b.body().accepted();
    for(int i=0;i<30;++i) {
        a.advance();b.advance();
        compare(a.body(),b.body());
        check(!b.body().last().pushes);
    }
    check(b.body().accepted().useful>coast.useful);
    b.key('F');
    check(!b.body().requestedRetention() && !b.body().retained());

    // Failed edits and exhausted travel budgets cannot publish a state or
    // invalidate the earlier qualification. Disabling it leaves saves intact.
    MillLab lab;
    CylinderRig rig(lab.body().geometry(),lab.body().support());
    check(rig.setRetained(true));
    auto before=rig.checkpoint();
    auto &m=rig.geometry();
    try {
        rig.reposition(std::array{m.front().origin,m.back().origin+Vec{.01,0,0}});
        check(false);
    } catch(const std::invalid_argument &) {}
    try {rig.advance({{5,0,0}},.02,1e-10);check(false);}
    catch(const std::invalid_argument &) {}
    check(rig.retained() && rig.checkpoint()==before);
    rig.setRetained(false);
    check(!rig.retained() && rig.checkpoint()==before);
}
}

int main() {
    for(int sign:{-1,1}) for(bool local:{false,true}) firstContact(sign,local);
    operatingCases();
    defects();
    edits();
    localIntervals();
}
