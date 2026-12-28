#include "drift_log.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using examples::DriftLog;
namespace {
constexpr double dt=OpenChannel::dt;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("drift log line "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1e-8*(1+std::abs(b)),at);
}
double mechanical(const DriftLog &lab) {
    auto &m=lab.motion();
    return m.kinetic()+9.81*m.mass(lab.id).kg*m.centre(lab.id).y;
}
void crossing(unsigned preset) {
    DriftLog coupled(preset),open(preset),transparent(preset,false);
    open.key('X');
    auto start=coupled.water().inventory();
    auto energy=mechanical(coupled);
    auto &m=coupled.motion();
    auto id=coupled.id;
    auto &owner=m.stock().solid().body;
    auto fixed=owner.snapshot();
    double kg=coupled.density()*volume(DriftLog::stock);
    near(m.mass(id).kg,kg);
    near(coupled.liftN(),600*volume(DriftLog::stock)*9.81);
    near(m.centre(id).x,31);
    bool arrived=false,changed=false;
    for(unsigned i=1;i<=DriftLog::duration;++i) {
        double vx=m.velocity(id).x;
        auto begin=owner.pose();
        auto depth=coupled.water().channel().depth(27);
        coupled.advance();
        open.advance();
        transparent.advance();
        auto &reach=coupled.water().channel();
        auto liquid=coupled.water().inventory();
        near(start.kg,liquid.kg);
        near(start.joules,liquid.joules);
        near(reach.seconds(),dt*m.ticks());
        near(energy+coupled.workJ(),mechanical(coupled)+coupled.impactJ()+coupled.groundJ());
        near(kg*(m.velocity(id).x-vx),dt*(coupled.dragN()+coupled.pushN()));
        near(m.centre(id).z,12.);
        check(owner.pose().origin.y>=1 && owner.snapshot()->get(id).geometry==fixed->get(id).geometry);
        check(coupled.gap()>=-1e-9 && coupled.pushN()>=-1e-9);
        near(reach.opening(),1-coupled.blocked());
        near(transparent.water().channel().opening(),1);
        auto q=transparent.water().channel().discharge(26);
        near(q,open.water().channel().discharge(26));
        if(coupled.pushN()>1e-4) arrived=true;
        if(std::abs(q-reach.discharge(26))>.05) changed=true;
        if(i==120) {
            check(m.velocity(id).x<-1 && coupled.yaw()>.8 && !arrived);
            if(preset==2) {
                near(owner.pose().origin.y,1);
                check(coupled.groundJ()>1);
            } else check(owner.pose().origin.y>1.25);
        }
        if(i==480) {
            near(coupled.gap(),0);
            near(coupled.yaw(),.5*std::acos(-1.));
            check(coupled.blocked()>.10 && coupled.pushN()>100 && coupled.impactJ()>0);
            // A restored held log must stay on the upstream side in both
            // hydraulic modes, including the submerged heavy control.
            for(const auto *held:{&coupled,&transparent}) {
                auto resumed=DriftLog::restore(held->checkpoint());
                for(int step=0;step<60;++step) {
                    resumed.advance();
                    near(resumed.gap(),0.);
                    near(resumed.water().channel().opening(),held==&coupled?1-resumed.blocked():1);
                }
            }
            if(!preset) {
                // At broadside the wetted silhouette spans 1.5 m of
                // the 2 m reach. The previous endpoint was sampled.
                near(reach.opening(),1-.75*(1+depth-begin.origin.y)/depth);
                check(begin.origin.y>1);
            }
        }
    }
    check(arrived && changed && coupled.finished());
    check(open.motion().centre(id).x<20 && transparent.motion().centre(id).x>27);
    check(owner.snapshot()->revision()>fixed->revision());
    // Terminal release is legal but the clock cannot advance further.
    coupled.key('X');
    auto end=coupled.checkpoint();
    coupled.key('X');
    coupled.advance();
    check(coupled.checkpoint()==end);
    auto resumed=DriftLog::restore(end);
    check(!resumed.boom() && resumed.finished() && resumed.water().channel().opening()==1.);
    check(resumed.water().checkpoint()==coupled.water().checkpoint());
}
void release(unsigned when) {
    DriftLog lab;
    for(unsigned i=0;i<when;++i) lab.advance();
    auto copy=DriftLog::restore(lab.checkpoint());
    lab.key('X');
    copy.key('X');
    check(!lab.boom() && !lab.blocked() && lab.water().channel().opening()==1);
    auto immediate=DriftLog::restore(lab.checkpoint());
    check(!immediate.boom());
    while(!lab.finished()) {
        lab.advance(); copy.advance(); immediate.advance();
    }
    check(lab.motion().checkpoint()==copy.motion().checkpoint() &&
          lab.motion().checkpoint()==immediate.motion().checkpoint());
    check(lab.water().checkpoint()==copy.water().checkpoint() &&
          lab.water().checkpoint()==immediate.water().checkpoint());
    check(lab.motion().centre(lab.id).x<24);
    near(lab.workJ(),copy.workJ());
}
}
int main() {
    try {DriftLog invalid(3); check(false);} catch(const std::invalid_argument &) {}
    for(unsigned i=0;i<3;++i) crossing(i);
    for(unsigned tick:{0u,206u,208u,480u}) release(tick);
    DriftLog lab;
    lab.key('K'); check(lab.preset()==1);
    lab.key('X'); lab.key('R');
    check(lab.preset()==1 && lab.boom() && !lab.motion().ticks());
    auto bad=lab.checkpoint();
    bad.back()^=1;
    try {DriftLog::restore(bad); check(false);} catch(const std::invalid_argument &) {}
}
