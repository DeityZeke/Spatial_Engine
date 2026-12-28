// M1v. Generate each initial state once, then give every treatment the
// identical physical pose, velocities, controls, ledger and bearing state.
#include "mill_lab.hpp"
#include <bit>
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
void check(bool ok) {if(!ok) throw std::runtime_error("matched mill audit");}
struct Policy {
    const char *name;
    Transmission mode{};
    double arc=.003;
    bool local=false;
    void start(MillLab &m) const {
        if(arc==.003) m.setRetained(true);
        if(!m.apart() && phased()) check(m.preparePhase());
    }
    bool phased() const {return mode!=Transmission::standard && mode!=Transmission::rim;}
    void step(MillLab &m) const {m.advance(arc,1./60,local,mode);}
};
constexpr Policy policies[]={{"fine",{},.0015},{"retain3"},{"rim3",Transmission::rim},
    {"local3",{},.003,true},{"phase3",Transmission::phase},{"phaseRim",Transmission::phaseRim},
    {"phaseShort",Transmission::phaseShort}};
struct Trace {
    std::array<RotaryState,30> state;
    unsigned steps{},fallbacks{},rims{},mask{},first{},stopped{},reversed{};
    double error{},depth{},peak{};
    bool seated{};
};
Trace run(MillLab m,Policy p,bool insert) {
    p.start(m);
    Trace t{};
    if(insert) {
        auto before=m.checkpoint();
        m.key('G');
        check(!m.apart() || before==m.checkpoint());
    }
    t.seated=!m.apart();
    double initial=m.body().accepted().speed.z;
    for(unsigned i=0;i<t.state.size();++i) {
        p.step(m);
        auto &g=m.body();
        auto q=g.last();
        auto &s=t.state[i]=g.accepted();
        if(q.pushes) {
            check(t.seated);
            t.mask|=1u<<i;
            if(!t.first) t.first=i+1;
        }
        if(!t.stopped && std::abs(s.speed.z)<1e-7) t.stopped=i+1;
        if(!t.reversed && initial*s.speed.z<0 && std::abs(s.speed.z)>1e-7) t.reversed=i+1;
        t.steps+=q.steps;
        t.rims+=q.rims;
        t.fallbacks+=q.fallbacks;
        t.peak=std::max(t.peak,q.peakImpulse);
        t.error=std::max(t.error,std::abs(s.residual(g.inertias())));
        t.depth=std::max(t.depth,q.depth);
        // The ordinary finite cylinders validate each sampled pose.
        if(p.phased()) check(MillLab::restore(m.checkpoint()).body().accepted().angle==s.angle);
    }
    check(t.error<1e-7 && t.depth<1e-7);
    return t;
}
void compare(const char *name,int tick,const MillLab &base,bool insert=false) {
    auto ref=run(base,policies[0],insert);
    for(auto p:policies) {
        auto t=run(base,p,insert);
        check(t.seated==ref.seated);
        double arm=0,mesh=0,work=0,speed=0;
        for(size_t i=0;i<t.state.size();++i) {
            auto d=t.state[i].angle-ref.state[i].angle;
            arm=std::max(arm,std::abs(d.z));
            mesh=std::max(mesh,std::abs(std::remainder(d.x+d.y+d.z,std::numbers::pi/6)));
            speed=std::max(speed,std::abs(t.state[i].speed.z-ref.state[i].speed.z));
            work=std::max(work,std::abs(t.state[i].useful-ref.state[i].useful));
        }
        std::printf("%s,%d,%s,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",name,tick,p.name,
                    int(t.seated),t.first,ref.first,t.stopped,ref.stopped,t.reversed,ref.reversed,
                    unsigned(std::popcount(t.mask^ref.mask)),t.steps,t.fallbacks,t.rims);
        for(auto x:{arm,mesh,speed,work,t.peak,t.error,t.depth}) std::printf(",%.12g",x);
        std::puts("");
    }
}
void branches() {
    std::puts("case,start_tick,policy,seated,first_push,fine_push,stop,fine_stop,reverse,fine_reverse,"
              "push_disagreements,steps,fallbacks,rims,max_arm_rad,max_mesh_rad,max_speed_rad_s,max_work_J,"
              "peak_impulse_Ns,residual_J,depth_m");
    MillLab free,reverse(1);
    int count=0;
    bool pushed=false;
    for(int i=0;i<1800;++i) {
        if(i==480) reverse.key('R');
        if(i>=596 && i<606) compare("reversal",i,reverse);
        if(i<608) reverse.advance();
        if(i>=480 && i<540) {
            auto m=free;
            m.key('B');
            compare("brake",i,m);
            m=free;
            m.key('G');
            check(m.apart());
            for(int j=0;j<20;++j) m.advance();
            compare("insert",i+20,m,true);
        }
        auto previous=free;
        free.advance();
        if(!pushed && free.body().last().pushes && count<60) {
            compare("catch",i,previous);
            ++count;
        }
        pushed=free.body().last().pushes;
        if(i>=608 && count==60) break;
    }
    check(count==60);
}
using Clock=std::chrono::steady_clock;
void shared(int count,int repeat,bool reuse) {
    // Distinct assemblies, including heavier stones, independent controls.
    std::vector<MillLab> mills;
    mills.reserve(count);
    for(int i=0;i<count;++i) {
        auto &m=mills.emplace_back(i%2?6:2);
        if(i%3==1) m.key('D');
        if(i%3==2) m.key('B');
    }
    auto begin=Clock::now();
    unsigned owners=0;
    for(auto &m:mills) {
        check(m.setRetained(true));
        if(!reuse || !owners) {
            check(m.preparePhase());
            ++owners;
        } else check(m.sharePhase(mills.front()));
    }
    auto prepared=Clock::now();
    for(int tick=0;tick<60;++tick)
        for(auto &m:mills) m.advance(.003,1./60,false,Transmission::phaseRim);
    auto end=Clock::now();
    // Byte comparisons and per-configuration independent controls are
    // deliberately outside the timer. No sharing of physical state.
    std::array<save::Bytes,6> controls;
    for(int i=0;i<6;++i) {
        MillLab m(i%2?6:2);
        if(i%3==1) m.key('D');
        if(i%3==2) m.key('B');
        policies[5].start(m);
        for(int tick=0;tick<60;++tick) policies[5].step(m);
        controls[i]=m.checkpoint();
    }
    for(int i=0;i<count;++i) check(mills[i].checkpoint()==controls[i%6]);
    if(repeat) std::printf("%d,%d,%d,%u,%zu,%.9g,%.9g,%d\n",count,repeat,int(reuse),owners,
        owners*mills.front().body().phaseBytes(),std::chrono::duration<double,std::milli>(prepared-begin).count(),
        std::chrono::duration<double,std::milli>(end-prepared).count()/60,count);
}
void continuous() {
    std::puts("policy,seconds,steps,flights,boundaries,fallbacks,arm_rad,work_J,peak_arm_rad,peak_mesh_rad,peak_work_J,push_disagreements,residual_J");
    struct Sample {
        MillLab m;
        unsigned steps{},flights{},boundaries{},fallbacks{},different{};
        double arm{},mesh{},work{},error{};
    };
    std::array<Sample,std::size(policies)> samples;
    for(size_t j=0;j<samples.size();++j) policies[j].start(samples[j].m);
    for(int tick=1;tick<=180*60;++tick) {
        for(size_t j=0;j<samples.size();++j) {
            auto &t=samples[j];
            policies[j].step(t.m);
            auto &ref=samples[0].m.body();
            auto &g=t.m.body();
            auto s=g.accepted(),control=ref.accepted();
            auto q=g.last();
            auto d=s.angle-control.angle;
            t.steps+=q.steps;
            t.flights+=q.flights;
            t.boundaries+=q.boundaries;
            t.fallbacks+=q.fallbacks;
            t.different+=bool(q.pushes)!=bool(ref.last().pushes);
            t.arm=std::max(t.arm,std::abs(d.z));
            t.mesh=std::max(t.mesh,std::abs(std::remainder(d.x+d.y+d.z,std::numbers::pi/6)));
            t.work=std::max(t.work,std::abs(s.useful-control.useful));
            t.error=std::max(t.error,std::abs(s.residual(g.inertias())));
            check(t.error<1e-6 && q.depth<1e-7);
            if(tick%3600==0)
                std::printf("%s,%d,%u,%u,%u,%u,%.12g,%.12g,%.12g,%.12g,%.12g,%u,%.12g\n",
                            policies[j].name,tick/60,t.steps,t.flights,t.boundaries,t.fallbacks,
                            s.angle.z,s.useful,t.arm,t.mesh,t.work,t.different,t.error);
        }
    }
}
void timeSwitch(const MillLab &seed,Policy p,int repeat) {
    std::vector<MillLab> mills(100,seed);
    auto start=Clock::now();
    for(auto &m:mills) p.start(m);
    double setup=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    for(int count:{30,90}) {
      std::array<double,90> times{};
      double sum=0;
      unsigned fallback=0,steps=0;
      for(int i=0;i<count;++i) {
        auto before=Clock::now();
        for(auto &m:mills) {
            p.step(m);
            auto q=m.body().last();
            steps+=q.steps;
            fallback+=q.fallbacks;
        }
        times[i]=std::chrono::duration<double,std::milli>(Clock::now()-before).count();
        sum+=times[i];
      }
      double first=times[0];
      std::sort(times.begin(),times.begin()+count);
      auto &g=mills.front().body();
      auto s=g.accepted();
      check(std::abs(s.residual(g.inertias()))<1e-7);
      if(!repeat) continue;
      std::printf("%s,%d,%d,%d,%u,%u",p.name,seed.speed(),repeat,count,steps,fallback);
      for(auto x:{setup,first,sum/count,times[(count*95+99)/100-1],times[count-1],s.angle.z,s.useful})
          std::printf(",%.12g",x);
      std::puts("");
    }
}
}
int main(int argc,char **argv) {
    if(argc==1) {branches();return 0;}
    if(argc==2 && std::string_view(argv[1])=="--share") {
        std::puts("count,repeat,shared,profiles,profile_B,prepare_ms,mean_ms,identical");
        for(int n:{100,1000}) for(int r=0;r<=5;++r) {
            shared(n,r,r%2);
            shared(n,r,!(r%2));
        }
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="--long") {continuous();return 0;}
    if(argc!=2 || std::string_view(argv[1])!="--switch") return 2;
    std::puts("policy,wind,repeat,ticks,steps,fallbacks,prepare_ms,first_ms,mean_ms,p95_ms,max_ms,arm_rad,load_J");
    for(int wind:{14,24}) {
        MillLab seed;
        while(seed.speed()<wind) seed.key('D');
        for(int i=0;i<480;++i) seed.advance();
        for(int r=0;r<=5;++r) for(int i=0;i<3;++i) timeSwitch(seed,policies[4+((i+r)%3)],r);
    }
}
