// M1t. Match M1k windmill histories, then exercise live controls. Compare
// unwrapped angles at every 60 Hz observation, including across reversals.
#include "mill_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
constexpr double tau=2*std::numbers::pi;
constexpr int hz=60;

enum class Event {steady,turn,reverse,gust,load,brake,locks,coast,rejoin};
struct Trial {
    const char *name;
    unsigned kit;
    Event event;
    int seconds=16;
    bool lock=false;
};

void check(bool ok,const char *message) {
    if(!ok) throw std::runtime_error(message);
}

void edit(MillLab &lab,Event event,int i) {
    auto press=[&](int key,int count) {for(int j=0;j<count;++j) lab.key(key);};
    switch(event) {
    case Event::steady: break;
    case Event::turn: if(i==480) press('Q',6); break;
    case Event::reverse: if(i==480) lab.key('R'); break;
    case Event::gust:
        if(i==480) press('D',10); // 24 m/s
        if(i==600) press('A',20); // 4 m/s
        if(i==720) press('D',10);
        break;
    case Event::load:
        if(i==480) press('L',10); // 12 N m
        if(i==600) press('L',3);  // back to 2
        break;
    case Event::brake: if(i==480 || i==600) lab.key('B'); break;
    case Event::locks:
        if(i==480 || i==600) lab.key('J');
        if(i==540 || i==660) lab.key('K');
        break;
    case Event::coast:
        if(i==150) {
            lab.key('G');
            check(lab.apart(),"failed to disengage the running mill");
        }
        break;
    case Event::rejoin:
        // Freeze both wheels until they have been reseated. This gives
        // every arc cap the same phase at the instant of the second edit.
        if(i==0 || i==60) {
            lab.key('G');
            lab.key(' ');
            check(lab.apart()==(i==0),"alignment change rejected at rest");
        }
        break;
    }
}

struct Sample {
    RotaryState state;
    double peak;
    bool pushing;
};
struct Trace {
    std::vector<Sample> samples;
    Vec driven{},contact{};
    double positive{},negative{},brake{},error{},depth{},peak{},peakTorque{},us{};
    uint64_t steps{},candidates{},tests{},pushes{},ends{},reuse{},entries{},exits{},flanks{},rims{},retries{};
    int firstPush{},firstStop{},firstReverse{};
    save::Bytes checkpoint;
};

Trace simulate(Trial trial,double arc,bool retained,bool local=false) {
    MillLab lab(trial.kit);
    if(trial.lock) lab.key('J');
    if(retained) lab.setRetained(true);
    auto &rig=lab.body();
    Trace t;
    int ticks=trial.seconds*hz;
    t.samples.resize(ticks);
    int direction=0;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<ticks;++i) {
        edit(lab,trial.event,i);
        lab.advance(arc,1./hz,local);
        auto q=rig.last();
        auto s=rig.accepted();
        t.samples[i]={s,q.peakImpulse,q.pushes!=0};
        t.driven=t.driven+q.driveWork;
        t.contact=t.contact+q.contactWork;
        t.positive+=q.output.positiveRadians;
        t.negative+=q.output.negativeRadians;
        t.brake+=q.output.brakeHeat;
        t.depth=std::max(t.depth,q.depth);
        t.peak=std::max(t.peak,q.peakImpulse);
        // Contact torque averaged over a whole tick, not peak impact force.
        t.peakTorque=std::max(t.peakTorque,std::abs(q.reaction.z)*hz);
        t.steps+=q.steps;
        t.candidates+=q.candidates;
        t.tests+=q.tests;
        t.pushes+=q.pushes;
        t.ends+=q.endPushes;
        t.reuse+=q.reused;
        t.entries+=q.entries;
        t.exits+=q.exits;
        t.flanks+=q.flanks;
        t.rims+=q.rims;
        t.retries+=q.retries;
        // One-based observations. A zero index means no such observation.
        if(q.pushes && !t.firstPush) t.firstPush=i+1;
        int sign=(s.speed.z>1e-7)-(s.speed.z< -1e-7);
        if(!direction) direction=sign;
        if(direction && !sign && !t.firstStop) t.firstStop=i+1;
        if(sign && sign!=direction && !t.firstReverse) t.firstReverse=i+1;

        double e=std::abs(s.residual(rig.inertias()));
        t.error=std::max(t.error,e);
        check(e<1e-7 && q.depth<1e-7 && std::abs(t.positive-t.negative-s.angle.z)<1e-7 &&
              std::abs(t.contact.x+t.contact.y+t.contact.z+s.contactLoss)<1e-7 &&
              std::abs(t.driven.x+t.driven.y-s.supplied+s.returned)<1e-7,
              "motion, energy or penetration error");
        check(!lab.apart() || (!q.pushes && q.reaction==Vec{}),"contact across separated shafts");
        check(!lab.settings().lockCarrier || !s.speed.y,"steering lock drift");
        check(!lab.settings().lockInput || !s.speed.x,"rotor lock drift");
    }
    auto elapsed=std::chrono::steady_clock::now()-start;
    t.us=std::chrono::duration<double,std::micro>(elapsed).count()/ticks;
    t.checkpoint=lab.checkpoint();
    auto end=t.samples.back().state;
    if(trial.kit==5) check(!t.pushes && !end.useful && !end.angle.z,"detached stone moved");
    if(trial.kit==3 && trial.event==Event::turn)
        check(t.positive>.1 && t.negative>.1,"lost steering-driven reversal");
    if(trial.kit==2 && !trial.lock && trial.event==Event::steady)
        check(t.samples[959].state.useful>80,"loaded mill stalled");
    if(trial.event==Event::brake) check(t.brake>0 && end.speed.z!=0,"brake did not load and release");
    if(trial.event==Event::coast)
        check(end.useful>t.samples[149].state.useful && !end.speed.z,"disconnected stone failed to coast to rest");
    if(trial.event==Event::rejoin) check(t.firstPush>60 && end.useful>0,"no contact after seating");
    return t;
}

void numbers(std::initializer_list<double> values) {
    for(double v:values) std::printf(",%.12g",v);
}

void differences(const Trace &a,const Trace &b) {
    double angle[3]{},speed[3]{},work=0,impulse=0;
    int pushMismatch=0;
    for(size_t i=0;i<a.samples.size();++i) {
        auto &p=a.samples[i],&q=b.samples[i];
        for(int j=0;j<3;++j) {
            angle[j]=std::max(angle[j],std::abs(p.state.angle[j]-q.state.angle[j]));
            speed[j]=std::max(speed[j],std::abs(p.state.speed[j]-q.state.speed[j]));
        }
        work=std::max(work,std::abs(p.state.useful-q.state.useful));
        impulse=std::max(impulse,std::abs(p.peak-q.peak));
        pushMismatch+=p.pushing!=q.pushing;
    }
    numbers({angle[0],angle[1],angle[2],speed[0],speed[1],speed[2],work,impulse});
    std::printf(",%d",pushMismatch);
}

void report(Trial trial,double arc,const char *mode,const Trace &t,const Trace &detail,const Trace &fine) {
    MillLab lab(trial.kit);
    auto &rig=lab.body();
    auto &wheel=*rig.geometry().back().wheel;
    auto s=t.samples.back().state;
    std::printf("%s,%d,%s,%u,%d,%d,%d,%.4f",trial.name,trial.seconds,mode,
                trial.kit,int(trial.lock||lab.settings().lockCarrier),lab.heading(),int(trial.event==Event::turn),arc);
    // M1k units and column order. Endpoint quantities belong to t=seconds.
    numbers({rig.inertias().y,rig.inertias().z,t.samples[479].state.angle.y*360/tau,t.samples[479].state.useful,
             t.samples[959].state.angle.y*360/tau,s.angle.x/tau,s.angle.z/tau,s.speed.x*60/tau,s.speed.z*60/tau,
             t.driven.x,t.driven.y,t.contact.x,t.contact.y,t.contact.z,t.positive/tau,t.negative/tau,
             s.useful,t.brake,s.heat,s.contactLoss,s.stepLoss,t.depth,t.error,(t.positive+t.negative)*wheel.orbit,
             wheel.roll(s.angle.z)/tau,wheel.roll(s.speed.z)*60/tau,t.us});
    numbers({s.angle.y,s.speed.y,s.supplied,s.returned,t.peak,t.peakTorque});
    for(auto n:{t.steps,t.candidates,t.tests,t.pushes,t.ends,t.reuse,t.entries,t.exits,t.flanks})
        std::printf(",%llu",static_cast<unsigned long long>(n));
    std::printf(",%d,%d,%d,%d",t.firstPush,t.firstStop,t.firstReverse,int(t.checkpoint==detail.checkpoint));
    differences(t,detail);
    differences(t,fine);
    std::printf(",%llu,%llu",static_cast<unsigned long long>(t.rims),static_cast<unsigned long long>(t.retries));
    std::puts("");
}

void compare(Trial trial) {
    auto fine=simulate(trial,.0015,false);
    for(double arc:{.0015,.003,.01}) {
        auto detail=arc==.0015?fine:simulate(trial,arc,false);
        auto retained=simulate(trial,arc,true);
        check(retained.checkpoint==detail.checkpoint,"retention changed checkpoint");
        report(trial,arc,"detail",detail,detail,fine);
        report(trial,arc,"retained",retained,detail,fine);
        report(trial,arc,"local",simulate(trial,arc,true,true),detail,fine);
    }
    std::fflush(stdout);
}

// The 100-owner stagger uses i % 30. Preserve the individual decisions
// because opposite changes can disappear in a population total.
void reinsertions() {
    std::puts("offset,owners,mode,arc,drop_tick,raise_tick,spin_rad,yaw_rad,output_rad,load_J,accepted,agrees_with_detail");
    for(int offset=0;offset<30;++offset) {
        bool reference=false;
        for(auto arc:{.003,.0015,.01}) for(int mode:{0,1,2}) {
            MillLab lab(2);
            lab.setRetained(mode!=0);
            for(int tick=0;tick<140+offset;++tick) {
                if(tick==120+offset) {
                    lab.key('G');
                    check(lab.apart(),"failed to lower sleeve");
                }
                lab.advance(arc,1./hz,mode==2);
            }
            auto s=lab.body().accepted();
            lab.key('G');
            bool accepted=!lab.apart();
            if(mode==0 && arc==.003) reference=accepted;
            if(mode==1 && arc==.003) check(accepted==reference,"changed insertion");
            std::printf("%d,%d,%s,%.4f,%d,%d,%.12g,%.12g,%.12g,%.12g,%d,%d\n",
                offset,offset<10?4:3,mode==0?"detail":mode==1?"retained":"local",arc,
                120+offset,140+offset,s.angle.x,s.angle.y,s.angle.z,s.useful,
                int(accepted),int(accepted==reference));
        }
    }
}
}

int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--edits") {reinsertions();return 0;}
    if(argc!=1) return 2;
    std::puts("case,seconds,mode,kit,locked,wind_from,turn_wind,arc,head_I,output_axis_I,heading_8_deg,"
              "output_8_J,heading_16_deg,spin_rev,output_rev,spin_rpm,output_rpm,spin_air_J,yaw_air_J,"
              "spin_contact_J,yaw_contact_J,output_contact_J,positive_rev,negative_rev,load_J,brake_J,"
              "heat_J,contact_loss_J,step_loss_J,max_depth_m,max_residual_J,track_travel_m,roll_rev,"
              "roll_rpm,us_per_tick,heading_rad,yaw_rad_s,supplied_J,returned_J,peak_impulse_Ns,"
              "peak_abs_tick_output_contact_Nm,steps,candidates,tests,pushes,end_pushes,reused,entries,"
              "exits,flanks,first_push_tick,first_stop_tick,first_reverse_tick,same_checkpoint,"
              "max_spin_delta_rad,max_yaw_delta_rad,max_output_delta_rad,max_spin_delta_rad_s,"
              "max_yaw_delta_rad_s,max_output_delta_rad_s,max_load_delta_J,max_impulse_delta_Ns,push_mismatch_ticks,"
              "fine_max_spin_delta_rad,fine_max_yaw_delta_rad,fine_max_output_delta_rad,fine_max_spin_delta_rad_s,"
              "fine_max_yaw_delta_rad_s,fine_max_output_delta_rad_s,fine_max_load_delta_J,fine_max_impulse_delta_Ns,"
              "fine_push_mismatch_ticks,rims,retries");
    for(bool turn:{false,true}) for(unsigned i=1;i<=10;++i)
        compare({"m1k",i==10?2u:i,turn?Event::turn:Event::steady,16,i==10});
    compare({"reverse",1,Event::reverse});
    compare({"gust",2,Event::gust});
    compare({"load",2,Event::load});
    compare({"brake",2,Event::brake});
    compare({"locks",2,Event::locks});
    compare({"coast",2,Event::coast});
    compare({"rejoin",2,Event::rejoin});
    compare({"sustained",2,Event::steady,60});
}
