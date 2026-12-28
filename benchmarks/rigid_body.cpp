#include "rigid_body.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
using namespace spatial;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr Vec gravity{0,-9.81,0};
constexpr double dt=1./60;
void check(bool ok) {
    if(!ok) throw std::runtime_error("M3a benchmark audit");
}
double us(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
double energy(std::span<const Body3> bodies) {
    double sum=0;
    for(auto &b:bodies) sum+=b.kinetic()-b.mass()*dot(gravity,b.pose.origin);
    return sum;
}
void run(std::string_view kind,unsigned count,unsigned repeat) {
    auto setup=Clock::now();
    bool adaptive=kind.starts_with("auto_");
    bool sweep=adaptive || kind.starts_with("sweep_");
    std::vector<Body3> bodies;
    bodies.reserve(count);
    for(unsigned i=0;i<count;++i) {
        double x=20.*(i/2),side=i%2?1.:-1.;
        auto p=kind.ends_with("_z")?Vec{0,0,x}:Vec{x,0,0};
        Body3 b{i+1,1,Solid::ball,{.5,0,0},6/std::numbers::pi,
                {p+Vec{side*1.515,0,0}},{-side*2,0,0}};
        if(kind=="floor" || kind=="rest") {
            b.pose.origin.y=kind=="rest"?.5:1.5;
            if(kind=="rest") b.velocity={};
        }
        if(kind=="tumble") {
            b.shape=Solid::box;
            b.size={1,2,3};
            b.density=2;
            b.spinMomentum={3,5,-1};
        }
        bodies.push_back(b);
    }
    double create=us(setup);
    std::array<double,120> ticks{};
    double t0=energy(bodies),loss=0,capture=0,total=0,impact=0;
    std::uint64_t hits=0,swept=0,xPairs=0,passes=0;
    for(double &tick:ticks) {
        auto start=Clock::now();
        auto previous=hits;
        if(sweep) {
            auto q=sweepBalls(bodies,dt,gravity,{.75},adaptive?SweepAxis::adaptive:SweepAxis::fixedX);
            loss+=q.lossJ;
            hits+=q.hits;
            swept+=q.sweptPairs;
            xPairs+=q.axisCandidates;
            passes+=q.passes;
        } else if(kind=="paired") {
            for(unsigned i=0;i<count;i+=2) {
                auto q=collideBalls(bodies[i],bodies[i+1],dt,gravity,{.75});
                loss+=q.lossJ;
                hits+=q.hits;
            }
        } else if(kind=="tumble") {
            for(auto &b:bodies) b.fly(dt,gravity);
        } else for(auto &b:bodies) {
            auto q=b.onPlane(dt,gravity,{0,1,0},0,{.5,.5,.3});
            loss+=q.lossJ;
            capture+=q.captureJ;
            hits+=q.hits;
        }
        tick=us(start);
        total+=tick;
        if(hits>previous) impact=std::max(impact,tick);
    }
    double err=std::abs(t0-energy(bodies)-loss-capture);
    check(err<1e-7*count);
    if(sweep || kind=="paired") {
        check(hits==count/2);
        for(unsigned i=0;i<count;++i)
            check(std::abs(bodies[i].velocity.x-(i%2?1.5:-1.5))<1e-8);
    }
    std::sort(ticks.begin(),ticks.end());
    std::vector<save::Bytes> files;
    auto start=Clock::now();
    for(auto &b:bodies) files.push_back(b.checkpoint());
    double saveTime=us(start);
    start=Clock::now();
    for(unsigned i=0;i<count;++i) bodies[i]=Body3::restore(files[i]);
    double restart=us(start);
    for(unsigned i=0;i<count;++i) check(bodies[i].checkpoint()==files[i]);
    if(repeat) std::printf("%s,%u,%u,%zu,%zu,%llu,%llu,%llu,%llu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        kind.data(),count,repeat,bodies.capacity()*sizeof(Body3),count*files.front().size(),
        (unsigned long long)hits,(unsigned long long)passes,(unsigned long long)xPairs,(unsigned long long)swept,
        create,total/ticks.size(),ticks[59],ticks[113],ticks[118],ticks.back(),impact,saveTime,restart,loss,capture,err);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--axes") {
        std::puts("trial,count,repeat,body_B,record_B,hits,passes,axis_candidates,swept_pairs,setup_us,mean_us,p50_us,p95_us,p99_us,max_us,impact_max_us,serialize_us,restore_us,loss_J,capture_J,error_J");
        for(unsigned r=0;r<=3;++r) for(auto n:{10,100,1000})
            for(auto trial:{"sweep_x","auto_x","sweep_z","auto_z"}) run(trial,n,r);
        return 0;
    }
    if(argc!=1) return 2;
    std::puts("trial,count,repeat,body_B,record_B,hits,passes,x_candidates,swept_pairs,setup_us,mean_us,p50_us,p95_us,p99_us,max_us,impact_max_us,serialize_us,restore_us,loss_J,capture_J,error_J");
    for(unsigned r=0;r<=3;++r) for(auto n:{10,100,1000})
        for(auto trial:{"paired","sweep_x","sweep_z","tumble","floor","rest"}) run(trial,n,r);
}
