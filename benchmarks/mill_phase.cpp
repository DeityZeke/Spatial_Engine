// M1u. Hold wind sampling at 60 Hz. Change the crossing treatment or
// integration interval separately, then compare both with the same controls.
#include "mill_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr int hz=60;
constexpr double tau=2*std::numbers::pi;
constexpr double pitch=tau/12;

struct Policy {
    const char *name;
    double arc=.003;
    bool retain=true,local=false;
    Transmission mode=Transmission::standard;

    void prepare(MillLab &m) const {
        if(mode==Transmission::phase && (!m.preparePhase() || !m.body().phaseReady()))
            throw std::runtime_error("failed to prepare regular mill crossing");
    }
    void start(MillLab &m) const {
        if(retain) m.setRetained(true);
        prepare(m);
    }
    void step(MillLab &m) const {m.advance(arc,1./hz,local,mode);}
};
constexpr Policy policies[]={
    {"detail3",.003,false},
    {"retain3"},
    {"rim3",.003,true,false,Transmission::rim},
    {"local3",.003,true,true},
    {"phase3",.003,true,false,Transmission::phase},
    {"fine",.0015,false}
};
constexpr int modes=std::size(policies),fine=modes-1;

void check(bool ok,const char *message) {
    if(!ok) throw std::runtime_error(message);
}
void values(std::initializer_list<double> data) {
    for(double d:data) std::printf(",%.12g",d);
}
double milliseconds(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
struct Counters {
    uint64_t steps{},reused{},candidates{},tests{},flanks{},rims{},retries{},flights{},
             boundSteps{},boundaries{},fallbacks{},pushes{},endPushes{},pushingTicks{};
    double impulse{},depth{};
    void add(const Encounter &q) {
        steps+=q.steps; reused+=q.reused; candidates+=q.candidates; tests+=q.tests;
        flanks+=q.flanks; rims+=q.rims; retries+=q.retries; flights+=q.flights;
        boundSteps+=q.boundSteps; boundaries+=q.boundaries; fallbacks+=q.fallbacks;
        pushes+=q.pushes; endPushes+=q.endPushes; pushingTicks+=q.pushes!=0;
        impulse=std::max(impulse,q.peakImpulse);
        depth=std::max(depth,q.depth);
    }
    static void header() {
        std::printf(",steps,reused,candidates,tests,flanks,rims,retries,flights,bound_steps,"
                    "boundaries,fallbacks,pushes,end_pushes,pushing_ticks,peak_impulse_Ns,max_depth_m");
    }
    void report() const {
        for(auto n:{steps,reused,candidates,tests,flanks,rims,retries,flights,boundSteps,
                    boundaries,fallbacks,pushes,endPushes,pushingTicks})
            std::printf(",%llu",static_cast<unsigned long long>(n));
        values({impulse,depth});
    }
};

// The M1s harness already owns allocation, serialization and scene costs.
// This timer encloses pressure sampling, integration and counter collection.
void population(const char *name,int speed,int origin,const save::Bytes &seed,Policy p,int repeat) {
    auto start=Clock::now();
    constexpr int n=100;
    std::vector<MillLab> mills;
    mills.reserve(n);
    for(int i=0;i<n;++i) {
        auto &m=seed.empty()?mills.emplace_back():mills.emplace_back(MillLab::restore(seed));
        if(!speed) m.key(' ');
    }
    auto qualification=Clock::now();
    if(p.retain) for(auto &m:mills) m.setRetained(true);
    auto phase=Clock::now();
    if(p.mode==Transmission::phase) for(auto &m:mills) p.prepare(m);
    double preparation=p.mode==Transmission::phase?milliseconds(phase):0;
    double qualify=p.retain?milliseconds(qualification):0;
    double setup=milliseconds(start);
    size_t bytes=mills.front().body().phaseBytes();
    for(int ticks:{30,90}) {
        std::array<double,90> times{};
        Counters c;
        double total=0;
        auto first=mills.front().body().accepted();
        for(int i=0;i<ticks;++i) {
            auto t=Clock::now();
            for(auto &m:mills) {
                p.step(m);
                c.add(m.body().last());
            }
            times[i]=milliseconds(t);
            total+=times[i];
        }
        std::sort(times.begin(),times.begin()+ticks);
        auto q=[&](int pct){return times[(pct*ticks+99)/100-1];};
        double work=0,error=0;
        auto last=mills.front().body().accepted();
        int ready=0;
        for(auto &m:mills) {
            ready+=m.body().phaseReady();
            auto s=m.body().accepted();
            check(s.angle==last.angle && s.speed==last.speed && s.useful==last.useful,
                  "identical population diverged");
            error=std::max(error,std::abs(s.residual(m.body().inertias())));
            work+=s.useful-first.useful;
        }
        check(error<1e-7 && c.depth<1e-7,"population conservation or overlap error");
        std::printf("%s,%d,%s,%d,%d,%d,%d",name,speed,p.name,repeat,n,origin,ticks);
        values({setup,qualify,preparation});
        std::printf(",%zu,%d",bytes,ready);
        values({total,total/ticks,q(50),q(95),q(99),q(100),total*hz/ticks,
                (last.angle.x-first.angle.x)*hz/ticks,(last.angle.z-first.angle.z)*hz/ticks,work,error});
        c.report();
        std::puts("");
        origin+=ticks;
    }
    std::fflush(stdout);
}

void timings() {
    std::printf("case,wind_m_s,mode,repeat,mills,start_tick,ticks,setup_ms,qualification_ms,"
                "phase_prepare_ms,profile_B_per_mill,ready_mills,total_ms,mean_ms,median_ms,"
                "p95_ms,p99_ms,max_ms,ms_per_sim_s,mean_spin_rad_s,mean_output_rad_s,window_load_J,"
                "max_endpoint_residual_J");
    Counters::header();
    std::puts("");
    for(auto p:policies) {
        MillLab warm;
        p.start(warm);
        for(int i=0;i<hz;++i) p.step(warm);
    }
    for(int wind:{0,14,24}) {
        save::Bytes seed;
        for(int origin:{0,480}) {
            if((!wind && origin) || (wind==24 && !origin)) continue;
            if(origin) {
                MillLab lab;
                for(int i=14;i<wind;++i) lab.key('D');
                check(lab.speed()==wind,"unexpected wind setting");
                for(int i=0;i<origin;++i) lab.advance();
                seed=lab.checkpoint();
            }
            // Alternate order. Reserve the half-arc control for the
            // numerical histories, outside the 100-mill timing comparison.
            for(int r=1;r<=3;++r) for(int j=0;j<fine;++j)
                population(!wind?"calm":origin?"late":"start",wind,origin,seed,
                           policies[r==2?fine-1-j:(j+(r==3?2:0))%fine],r);
        }
    }
}

struct Difference {
    double angle[3]{},speed[3]{},work{},mesh{},peak{};
    int mismatch{};
    void observe(const MillLab &m,const MillLab &control) {
        auto a=m.body().accepted(),b=control.body().accepted();
        auto q=m.body().last(),r=control.body().last();
        for(int j=0;j<3;++j) {
            angle[j]=std::max(angle[j],std::abs(a.angle[j]-b.angle[j]));
            speed[j]=std::max(speed[j],std::abs(a.speed[j]-b.speed[j]));
        }
        // The input and the head-relative output rotate in opposite
        // directions. Report within-pitch phase separately from shaft drift.
        Vec d=a.angle-b.angle;
        mesh=std::max(mesh,std::abs(std::remainder(d.x+d.y+d.z,pitch)));
        work=std::max(work,std::abs(a.useful-b.useful));
        peak=std::max(peak,std::abs(q.peakImpulse-r.peakImpulse));
        mismatch+=bool(q.pushes)!=bool(r.pushes);
    }
    static void header(const char *prefix) {
        for(auto s:{"spin_rad","yaw_rad","output_rad","spin_rad_s","yaw_rad_s","output_rad_s",
                    "mesh_rad","work_J","impulse_Ns","push_mismatch_ticks"})
            std::printf(",%s_%s",prefix,s);
    }
    void report() const {
        values({angle[0],angle[1],angle[2],speed[0],speed[1],speed[2],mesh,work,peak});
        std::printf(",%d",mismatch);
    }
};

struct History {
    Counters counts;
    Difference detailDiff,fineDiff;
    double residual{},brake{},positive{},negative{},work{};
    int firstPush{},firstStop{},firstReverse{},direction{};
    void observe(const MillLab &m,const MillLab &detail,const MillLab &reference,int tick) {
        auto s=m.body().accepted();
        auto q=m.body().last();
        counts.add(q);
        detailDiff.observe(m,detail);
        fineDiff.observe(m,reference);
        positive+=q.output.positiveRadians;
        negative+=q.output.negativeRadians;
        work+=q.output.work;
        brake+=q.output.brakeHeat;
        int sign=(s.speed.z>1e-7)-(s.speed.z< -1e-7);
        if(!direction) direction=sign;
        if(q.pushes && !firstPush) firstPush=tick;
        if(direction && !sign && !firstStop) firstStop=tick;
        if(sign && sign!=direction && !firstReverse) firstReverse=tick;
        double e=std::abs(s.residual(m.body().inertias()));
        residual=std::max(residual,e);
        check(e<1e-6 && q.depth<1e-7 && std::abs(positive-negative-s.angle.z)<1e-6 &&
              std::abs(s.useful-work)<1e-6,"history conservation or overlap error");
    }
    void report(const MillLab &m,const MillLab &detail,const char *name,Policy p,int seconds) const {
        auto s=m.body().accepted();
        std::printf("%s,%d,%s,%d,%d,%d,%d",name,seconds,p.name,firstPush,firstStop,
                    firstReverse,int(m.checkpoint()==detail.checkpoint()));
        values({s.angle.x,s.angle.y,s.angle.z,s.speed.x,s.speed.y,s.speed.z,positive,negative,
                s.supplied,s.returned,s.useful,brake,s.heat,s.contactLoss,s.stepLoss,residual});
        counts.report();
        detailDiff.report();
        fineDiff.report();
        std::puts("");
    }
};

enum class Event {steady,brake,turn,reverse,load,reset};
void histories() {
    std::printf("case,seconds,mode,first_push_tick,first_stop_tick,first_reverse_tick,same_as_detail,"
                "spin_rad,yaw_rad,output_rad,spin_rad_s,yaw_rad_s,output_rad_s,positive_rad,negative_rad,"
                "supplied_J,returned_J,load_J,brake_J,heat_J,contact_loss_J,step_loss_J,max_residual_J");
    Counters::header();
    Difference::header("detail_max");
    Difference::header("fine_max");
    std::puts("");
    struct Case {const char *name;unsigned kit;Event event;int seconds=16;};
    for(auto trial:{Case{"steady",2,Event::steady,180},Case{"brake",2,Event::brake},
                    Case{"turn",2,Event::turn},Case{"steering_only",3,Event::turn},
                    Case{"reverse",1,Event::reverse},Case{"load",2,Event::load},
                    Case{"reset",2,Event::reset}}) {
        std::vector<MillLab> mills;
        History h[modes]{};
        for(auto p:policies) p.start(mills.emplace_back(trial.kit));
        for(int i=0;i<trial.seconds*hz;++i) {
            for(int j=0;j<modes;++j) {
                auto &m=mills[j];
                if(i==480) switch(trial.event) {
                    case Event::steady: break;
                    case Event::brake: m.key('B');break;
                    case Event::turn: for(int k=0;k<6;++k) m.key('Q');break;
                    case Event::reverse: m.key('R');break;
                    case Event::load: for(int k=0;k<10;++k) m.key('L');break;
                    case Event::reset: m.key('X');break;
                }
                if(i==600) {
                    if(trial.event==Event::brake) m.key('B');
                    if(trial.event==Event::reset) m.key(' ');
                    if(trial.event==Event::load) for(int k=0;k<3;++k) m.key('L');
                }
                policies[j].step(m);
            }
            for(int j=0;j<modes;++j) {
                h[j].observe(mills[j],mills[0],mills[fine],i+1);
                if(i+1==16*hz || (i+1)%(60*hz)==0)
                    h[j].report(mills[j],mills[0],trial.name,policies[j],(i+1)/hz);
            }
        }
        std::fflush(stdout);
    }
}

void edits() {
    std::puts("seconds,offset,weight,mode,drop_tick,return_tick,spin_rad,yaw_rad,output_rad,load_J,"
              "accepted,same_as_detail,same_as_fine,spin_minus_fine_rad,yaw_minus_fine_rad,"
              "output_minus_fine_rad,mesh_minus_fine_rad,ready_after_drop,ready_after_return,"
              "ready_after_step,detached_fallbacks,first_step_fallbacks,first_step_pushes,first_step_residual_J");
    std::vector<MillLab> mills;
    for(auto p:policies) p.start(mills.emplace_back());
    for(int i=0;i<180*hz+30;++i) {
        int seconds=i/hz,offset=i%hz;
        if((seconds==2 || seconds==60 || seconds==180) && offset<30) {
            // Branch at the exact pre-edit state. Never let one offset's
            // success or failure affect subsequent insertion attempts.
            RotaryState saved[modes];
            bool accepted[modes];
            struct Result {bool dropped,seated,advanced;unsigned detached,fallbacks,pushes;double error;};
            Result result[modes]{};
            for(int j=0;j<modes;++j) {
                auto branch=mills[j];
                branch.key('G');
                check(branch.apart(),"failed to lower moving sleeve");
                auto &r=result[j];
                r.dropped=branch.body().phaseReady();
                for(int k=0;k<20;++k) {
                    policies[j].step(branch);
                    r.detached+=branch.body().last().fallbacks;
                    check(!branch.body().last().pushes,"detached reaction");
                }
                saved[j]=branch.body().accepted();
                auto before=branch.checkpoint();
                branch.key('G');
                accepted[j]=!branch.apart();
                check(accepted[j] || before==branch.checkpoint(),"blocked edit mutated state");
                r.seated=branch.body().phaseReady();
                policies[j].step(branch);
                auto &body=branch.body();
                r.advanced=body.phaseReady();
                r.fallbacks=body.last().fallbacks;
                r.pushes=body.last().pushes;
                r.error=std::abs(body.accepted().residual(body.inertias()));
                check((accepted[j] || !r.pushes) && r.error<1e-6,"error on post-edit step");
            }
            for(int j=0;j<modes;++j) {
                auto &s=saved[j];
                std::printf("%d,%d,%d,%s,%d,%d",seconds,offset,offset<10?4:3,policies[j].name,i,i+20);
                values({s.angle.x,s.angle.y,s.angle.z,s.useful});
                std::printf(",%d,%d,%d",int(accepted[j]),int(accepted[j]==accepted[0]),
                            int(accepted[j]==accepted[fine]));
                auto d=s.angle-saved[fine].angle;
                values({d.x,d.y,d.z,std::remainder(d.x+d.y+d.z,pitch)});
                auto &r=result[j];
                std::printf(",%d,%d,%d,%u,%u,%u,%.12g\n",int(r.dropped),int(r.seated),
                            int(r.advanced),r.detached,r.fallbacks,r.pushes,r.error);
            }
        }
        for(int j=0;j<modes;++j) policies[j].step(mills[j]);
    }
}
}

int main(int argc,char **argv) {
    if(argc==1) timings();
    else if(argc==2 && std::string_view(argv[1])=="--history") histories();
    else if(argc==2 && std::string_view(argv[1])=="--edits") edits();
    else return 2;
}
