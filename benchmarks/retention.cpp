#include "gear_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

using namespace spatial::mechanics;
namespace {
constexpr double tick=1./60;
struct Run {
    double us{},transfer{},peakForce{},peakDepth{},maxPhase{};
    unsigned retained{},entries{},exits{},tests{},competing{},steps{};
    int first=-1;
    ContactState end;
    double residual{},afterReverse{};
};
Run measure(const GearPair &pair,ContactSetup cfg,bool adaptive,int frames,bool change=false) {
    ToothContact sim(pair,cfg);
    sim.setAdaptive(adaptive);
    Run r;
    bool previous=false;
    double initial=sim.accepted().motion.angleB;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<frames;++i) {
        PairInputs u{{6},{0,0,2}};
        if(change) {
            if(i>=120) u.b.load=3;
            if(i>=180) u.a.drive=-10;
            if(i>=330) u.a.drive=0;
        }
        sim.advance(u,tick);
        auto q=sim.last();
        auto m=sim.accepted().motion;
        if(q.retained && r.first<0) r.first=i+1;
        r.retained+=q.retained;
        r.entries+=q.retained && !previous;
        r.exits+=!q.retained && previous;
        r.tests+=q.tested;
        r.steps+=q.steps;
        r.competing+=q.simultaneous;
        r.peakForce=std::max(r.peakForce,q.normalImpulse/tick);
        r.peakDepth=std::max(r.peakDepth,q.maxDepth);
        r.maxPhase=std::max(r.maxPhase,std::abs(m.angleB-initial-pair.speedRatio()*m.a.radians));
        r.transfer+=q.workB;
        previous=q.retained;
    }
    r.us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/frames;
    r.end=sim.accepted();
    r.residual=r.end.residual(sim.shapeA().rotor.inertia,sim.shapeB().rotor.inertia);
    if(cfg.missingA && frames==180) {
        for(int i=0;i<60;++i) sim.advance({{-6},{0,0,2}},tick);
        r.afterReverse=sim.accepted().motion.speedB;
    }
    return r;
}
void compare(unsigned kit,const char *name,unsigned cut,int frames=360,unsigned step=1,unsigned detail=1,
             bool change=false) {
    auto pair=clearing::GearLab(kit).body();
    ContactSetup cfg{0,((1u<<cut)-1)<<(pair.driver().teeth-cut),step,detail};
    for(bool adaptive:{false,true}) {
        auto r=measure(pair,cfg,adaptive,frames,change);
        auto &p=r.end.motion;
        double rpm=30/std::numbers::pi;
        std::printf("%u,%s,%u,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,"
                    "%.6f,%.6f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.9f,%.4g,%.6f,%.3f,%.3f,%.6f,%.4f\n",
            kit,name,cut,step,detail,unsigned(adaptive),frames,r.first,r.retained,r.entries,r.exits,r.tests,
            r.steps,r.competing,p.a.omega*rpm,p.speedB*rpm,p.a.radians,p.angleB,p.a.supplied,p.a.useful,
            r.transfer,p.engagementHeat,r.end.stepLoss,r.end.projectionLoss,r.residual,r.maxPhase,
            r.peakForce,r.peakDepth*1e6,r.afterReverse*rpm,r.us);
    }
}

void batch(bool mixed,bool adaptive) {
    std::vector<ToothContact> pairs;
    constexpr unsigned count=96;
    for(unsigned i=0;i<count;++i) {
        auto pair=clearing::GearLab(1+i%3).body();
        unsigned cut=mixed?(i%4==3?2:i%4==2?1:0):0;
        ContactSetup cfg{0,((1u<<cut)-1)<<(pair.driver().teeth-cut)};
        pairs.emplace_back(pair,cfg);
        pairs.back().setAdaptive(adaptive);
    }
    std::array<double,360> times;
    unsigned retained=0;
    double sum=0,late=0;
    for(unsigned j=0;j<times.size();++j) {
        auto start=std::chrono::steady_clock::now();
        for(unsigned i=0;i<count;++i) {
            PairInputs u{{6},{0,0,2}};
            if(mixed && j>=120+i) u.b.load=3;
            if(mixed && j>=228+i) u.a.drive=-10;
            pairs[i].advance(u,tick);
            retained+=pairs[i].last().retained;
        }
        times[j]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        sum+=times[j];
        if(j>=300) late+=times[j];
    }
    double useful=0,peak=0;
    for(auto &s:pairs) {
        auto state=s.accepted();
        useful+=state.motion.a.useful;
        peak=std::max(peak,std::abs(state.residual(s.shapeA().rotor.inertia,s.shapeB().rotor.inertia)));
    }
    std::sort(times.begin(),times.end());
    std::printf("%s,%u,%u,%zu,%u,%.6f,%.6f,%.6f,%.6f,%.7f,%.4g\n",
        mixed?"mixed":"intact",unsigned(adaptive),count,times.size(),retained,sum/times.size(),
        times[341],times.back(),late/60,useful,peak);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--batch") {
        std::puts("trial,adaptive,pairs,ticks,retained_pair_ticks,mean_ms,p95_ms,max_ms,last_second_mean_ms,useful_J,max_balance_J");
        for(bool mixed:{false,true}) for(bool adaptive:{false,true}) batch(mixed,adaptive);
        return 0;
    }
    if(argc!=1) return 1;
    std::puts("kit,trial,cut,step_factor,profile_factor,adaptive,ticks,first_retained_tick,retained,entries,exits,SAT_tests,steps,competing_steps,"
              "A_rpm,B_rpm,A_rad,B_rad,supply_J,useful_J,transfer_B_J,normal_J,step_J,projection_J,balance_J,max_phase_rad,peak_measured_N,peak_sampled_um,reverse_B_rpm,us_per_tick");
    for(unsigned kit:{1,2,3}) {
        compare(kit,"intact",0);
        compare(kit,"changes",0,360,1,1,true);
        compare(kit,"single",1);
        compare(kit,"double",2);
    }
    for(unsigned step:{1,2,4}) for(unsigned detail:{1,2,4})
        compare(3,"jam",2,180,step,detail);
}
