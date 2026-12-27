#include "mechanics.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>
using namespace spatial::mechanics;
namespace {
using Clock=std::chrono::steady_clock;
struct Rotor { Motion m; Inputs u; };
// Independent small-step reference for the constant dry torques in this sweep.
// Solve at most one stop within a step. No viscous resistance here.
void step(Rotor &r, double end) {
    auto &m=r.m;
    auto u=r.u;
    double loss=u.brake+u.load;
    while (m.time<end) {
        double v=m.omega;
        if (!v && std::abs(u.drive)<=loss) {m.time=end;return;}
        double a=(u.drive-std::copysign(loss,v?v:u.drive))/2;
        double h=end-m.time;
        bool stops=a*v<0 && std::abs(a*h)>=std::abs(v);
        if(stops) h=-v/a;
        double w=stops?0:v+a*h, d=(v+w)*h*.5;
        m.supplied+=std::max(0.,u.drive*d);
        m.returned+=std::max(0.,-u.drive*d);
        m.useful+=u.load*std::abs(d);
        m.brakeHeat+=u.brake*std::abs(d);
        m.radians+=d;
        m.omega=w;
        m.time=stops?m.time+h:end;
    }
}
struct Published { double speed,angle,energy; };
double run(int n,std::string_view name,bool fixed,int hz) {
    std::vector<Rotor> rotors(n);
    std::vector<Published> samples(n);
    std::vector<int> changing;
    for(int i=0;i<n;++i) {
        auto mode=name=="mixed"?std::array{"rest","spin","drive","brake","switch"}[i%5]:name;
        auto &r=rotors[i];
        if(mode=="spin" || mode=="brake") r.m={0,0,6,36};
        if(mode=="drive") r.u={4};
        if(mode=="brake") r.u={0,2};
        if(mode=="switch") changing.push_back(i);
    }
    constexpr int seconds=12;
    std::array<double,seconds*10> times{};
    double events=0,publish=0,checksum=0,error=0;
    size_t steps=0,edits=0;
    auto start=Clock::now();
    for(int i=0;i<int(times.size());++i) {
        auto before=Clock::now();
        if(i%5==0) for(int index:changing) {
            auto &r=rotors[index];
            if(!fixed) {
                r.m=evolve(r.m,2,r.u,i*.1);
                ++steps;
            }
            r.u=i%20<10?Inputs{4,0,1}:Inputs{-3,0,.5};
            ++edits;
        }
        auto after=Clock::now();
        if(fixed) for(int j=1;j<=12;++j)
            for(auto &r:rotors) {step(r,(i*12+j)/120.); ++steps;}
        auto queried=Clock::now();
        bool read=(i+1)%(10/hz)==0;
        if (read) for(int j=0;j<n;++j) {
            auto &r=rotors[j];
            auto m=fixed?r.m:evolve(r.m,2,r.u,(i+1)*.1);
            samples[j]={m.omega,m.radians,m.energy(2)};
            error=std::max(error,std::abs(m.residual(2)));
        }
        auto done=Clock::now();
        events+=std::chrono::duration<double,std::micro>(after-before).count();
        publish+=std::chrono::duration<double,std::micro>(done-queried).count();
        if (read) for(auto p:samples) checksum+=p.speed+p.angle+p.energy;
        times[i]=std::chrono::duration<double,std::micro>(Clock::now()-before).count();
    }
    double total=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    std::sort(times.begin(),times.end());
    if(error>1e-7 || !std::isfinite(checksum)) throw std::runtime_error("bad population");
    std::printf("%.*s,%d,%d,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%zu,%zu,%zu,%zu,%zu,%.12g,%.6g\n",
        int(name.size()),name.data(),n,hz,fixed?"fixed120":"retained",total/seconds,total/times.size(),
        times[118],events/seconds,publish/seconds,steps,edits,size_t(n)*seconds*hz,
        rotors.capacity()*sizeof(Rotor)+changing.capacity()*sizeof(int),samples.capacity()*sizeof(Published),
        checksum,error);
    return checksum;
}
}
int main() {
    std::puts("case,count,read_hz,path,us_per_sim_s,mean_100ms_us,p99_100ms_us,event_us_s,publication_us_s,commits,edits,reads,retained_bytes,published_bytes,checksum,max_balance_J");
    for(int n:{1,10,100,1000,10000})
        for(auto mode:{"rest","spin","drive","brake","switch","mixed"})
            for(int hz:{1,10}) {
                auto retained=run(n,mode,false,hz);
                auto fixed=run(n,mode,true,hz);
                if(std::abs(fixed-retained)>1e-9*(1+std::abs(fixed)))
                    throw std::runtime_error("population disagreement");
            }
}
