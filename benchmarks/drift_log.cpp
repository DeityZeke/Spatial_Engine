#include "drift_log.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace {
using namespace spatial;
using examples::DriftLog;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}

double mechanical(const DriftLog &s) {
    auto &m=s.motion();
    return m.kinetic()+9.81*m.mass(s.id).kg*m.centre(s.id).y;
}
void run(unsigned kind,int mode,bool print) {
    constexpr unsigned sample=480;
    auto start=Clock::now();
    DriftLog log(kind,mode!=1);
    if(mode==0) log.key('X');
    auto setup=us(start);
    double initial=mechanical(log),peak=0,push=0,first=-1,maxError=0;
    double q8=0,volume8=0,wet8=0,yaw8=0,integral=0;
    auto inventory=log.water().inventory();
    std::array<double,DriftLog::duration> times{};
    for(unsigned t=1;t<=times.size();++t) {
        auto tick=Clock::now();
        if(mode==3 && t==sample+1) log.key('X');
        log.advance();
        times[t-1]=us(tick);
        auto q=log.water().channel().discharge(log.face-1);
        integral+=q*OpenChannel::dt;
        if(t==sample) {
            volume8=integral;
            q8=q;
            wet8=log.draft();
            yaw8=log.yaw();
        }
        peak=std::max(peak,log.blocked());
        push=std::max(push,log.pushN());
        if(first<0 && log.pushN()>1e-6) first=t*OpenChannel::dt;
        auto error=mechanical(log)-initial-log.workJ()+log.impactJ()+log.groundJ();
        maxError=std::max(maxError,std::abs(error));
    }
    auto save=Clock::now();
    auto blob=log.checkpoint();
    auto saving=us(save);
    auto load=Clock::now();
    auto copy=DriftLog::restore(blob);
    auto replay=us(load);
    auto total=log.water().inventory();
    if(copy.water().checkpoint()!=log.water().checkpoint() || copy.motion().checkpoint()!=log.motion().checkpoint() ||
       maxError>1e-7 || std::abs(total.kg-inventory.kg)>1e-6 || std::abs(total.joules-inventory.joules)>.01)
        throw std::runtime_error("drift benchmark failed validation");
    std::sort(times.begin(),times.end());
    const char *names[]={"open","contact_only","obstruct","release_8s"};
    if(print) std::cout<<std::setprecision(11)<<log.density()<<','<<names[mode]<<','<<first<<','<<peak*100<<','
        <<push<<','<<wet8<<','<<yaw8<<','<<q8<<','<<volume8<<','<<integral<<','<<log.motion().centre(log.id).x
        <<','<<log.workJ()<<','<<log.impactJ()<<','<<log.groundJ()<<','<<maxError<<','<<total.kg-inventory.kg
        <<','<<total.joules-inventory.joules<<','<<log.motion().storageBytes()<<','<<log.water().storageBytes()
        <<','<<blob.size()<<','<<setup<<','<<saving<<','<<replay<<','
        <<std::accumulate(times.begin(),times.end(),0.)/times.size()<<','<<times[854]<<','<<times[890]<<','<<times.back()<<'\n';
}
}

int main() {
    std::cout<<"kg_m3,mode,first_push_s,peak_projected_pct,peak_push_N,draft8_m,yaw8_rad,q8_m3_s,v8_m3,v15_m3,x15_m,"
               "water_work_J,screen_loss_J,bed_loss_J,max_body_error_J,mass_error_kg,heat_error_J,motion_B,water_B,"
               "save_B,setup_us,save_us,replay_us,tick_us,p95_us,p99_us,max_us\n";
    for(int trial=0;trial<=5;++trial)
        for(unsigned k=0;k<3;++k)
            for(int i=0;i<4;++i) run(k,(i+trial)%4,trial>0);
}
