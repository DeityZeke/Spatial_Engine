#include "moving_fixture.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

using namespace spatial;
using namespace spatial::mechanics;
using examples::MovingFixture;
namespace {
using Clock=std::chrono::steady_clock;
struct Times {
    std::vector<double> us;
    void take(Clock::time_point begin) {
        us.push_back(std::chrono::duration<double,std::micro>(Clock::now()-begin).count());
    }
    double mean() const {
        return us.empty()?0.:std::accumulate(us.begin(),us.end(),0.)/us.size();
    }
    double tail(unsigned percent) const {return us[(us.size()*percent+99)/100-1];}
};
void run(const char *name,unsigned preset,int cut,int release) {
    constexpr unsigned count=60;
    Times setup,step,split,pull,wake,hit,save,load;
    step.us.reserve(count*MovingFixture::duration);
    for(int k=-1;k<int(count);++k) {
        auto start=Clock::now();
        MovingFixture lab(preset);
        if(k>=0) setup.take(start);
        const auto &m=lab.motion();
        const double kg=m.mass(1).kg,initial=m.kinetic(),spin=m.angular(1);
        const auto centre=m.centre(1);
        size_t solved=0,reused=0,impacts=0,candidates=0;
        double maxEnergy=0,maxOrbit=0,maxAngular=0;
        while(!lab.finished()) {
            int tick=int(m.ticks());
            if(tick==cut) {
                start=Clock::now();
                lab.key('B');
                if(k>=0) split.take(start);
            }
            if(tick==release) {
                start=Clock::now();
                lab.key('X');
                if(k>=0) pull.take(start);
            }
            start=Clock::now();
            lab.advance();
            if(k>=0) step.take(start);
            auto &q=lab.report();
            if(k>=0 && q.impacts) hit.us.push_back(step.us.back());
            if(k>=0 && tick==release) wake.us.push_back(step.us.back());
            solved+=q.solved;
            reused+=q.reused;
            candidates+=q.candidates;
            impacts+=q.impacts;
            double sum=0,angular=0;
            Vec offset{};
            for(unsigned i=1;i<=(lab.split()?2u:1u);++i) {
                auto d=m.centre(i)-centre;
                offset=offset+d*(m.mass(i).kg/kg);
                sum+=m.mass(i).kg;
                angular+=m.angular(i)+cross(d,m.momentum(i)).y;
            }
            records::valid(std::abs(sum-kg)<1e-10);
            double energy=m.kinetic()-initial+lab.lossJ()+kg*9.81*offset.y;
            maxEnergy=std::max(maxEnergy,std::abs(energy));
            maxOrbit=std::max(maxOrbit,std::hypot(offset.x,offset.z));
            maxAngular=std::max(maxAngular,std::abs(angular-spin));
        }
        records::valid(maxEnergy<1e-8 && maxOrbit<1e-10 && maxAngular<1e-9);
        start=Clock::now();
        auto bytes=m.checkpoint();
        if(k>=0) save.take(start);
        start=Clock::now();
        auto restored=MovingMaterial::restore(bytes);
        if(k>=0) load.take(start);
        records::valid(bytes==restored.checkpoint());
        if(k!=int(count)-1) continue;
        std::sort(step.us.begin(),step.us.end());
        std::printf("%s,%u,%zu,%zu,%zu,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%zu,%zu,"
                    "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                    name,count,size_t(m.ticks()),solved,reused,candidates,impacts,kg,initial,
                    lab.lossJ(),maxOrbit,maxAngular,maxEnergy,bytes.size(),m.storageBytes(),setup.mean(),
                    split.mean(),pull.mean(),wake.mean(),hit.mean(),step.mean(),step.tail(95),
                    step.tail(99),step.us.back(),save.mean(),load.mean());
    }
}
}
int main() {
    std::puts("case,repeats,ticks,solved,reused,candidates,impacts,kg,initial_kinetic_J,loss_J,"
              "max_com_drift_m,max_yaw_momentum_error,max_energy_error_J,checkpoint_bytes,tracked_bytes,"
              "setup_us,cut_us,withdraw_us,first_after_withdraw_us,impact_us,mean_us,p95_us,p99_us,worst_us,save_us,restore_us");
    run("rest",1,-1,-1);
    run("spin",0,-1,-1);
    run("wake",1,-1,30);
    run("drop",0,-1,30);
    run("split_rest",1,15,30);
    run("split_spin",0,15,-1);
    run("split_air",0,42,30);
    run("split_after",2,70,30);
}
