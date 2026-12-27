#include "spill.hpp"
#include <chrono>
#include <cstdio>

using namespace spatial;
namespace {
using Clock = std::chrono::steady_clock;
constexpr unsigned ticks = 1200;
constexpr unsigned gate = 360, edit = 840;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {
    if (!ok) throw std::runtime_error("spill benchmark control failed");
}
Liquid warm(double kg) {return {kg,kg * 20 * WaterPool::specificHeat};}

// Identical two-level 10 x 5 tray inside progressively larger represented
// terrain. The perimeter is higher than the common wet levels.
SpillField setup(unsigned n,bool dense) {
    std::vector<double> floors(n*n,dense ? 0. : .295);
    unsigned source = 3*n+2;
    if (!dense)
        for (unsigned z = 1; z <= 5; ++z)
            for (unsigned x = 1; x <= 10; ++x)
                floors[z*n+x] = x <= 4 ? .14 : .02;
    SpillField f(n,n,.2,.3,floors,{source,1.5,.04,.01,warm(dense ? 0 : 16),!dense});
    if (dense) {
        for (unsigned i = 0; i < n*n; ++i) {
            auto b = warm((i/n+i%n)%2 ? 1. : 3.);
            f.pour(i,b);
            check(b.kg == 0);
        }
    } else {
        for (unsigned z = 1; z <= 5; ++z)
            f.wall(z*n+4,z*n+5,true);
    }
    return f;
}

void intervene(SpillField &f,unsigned i,bool dense) {
    unsigned n = f.width();
    if (dense) {
        if (i == gate || i == edit)
            f.setFloor(n+1,i == gate ? .04 : 0.);
        return;
    }
    if (i == 45)
        f.aim(2*n+3);
    if (i == 30 || i == 65)
        f.valve(i == 65);
    if (i == gate)
        f.wall(3*n+4,3*n+5,false);
    if (i == edit)
        f.setFloor(3*n+7,.299);
}

struct Stats {
    double massError{},heatError{};
    void audit(const SpillField &f,Liquid expected) {
        auto total = f.tank().water;
        total.add(f.overflow());
        for (auto &p : f.falling()) total.add(p.water);
        for (unsigned j = 0; j < f.width()*f.depth(); ++j) total.add(f.tile(j).water);
        massError = std::max(massError,std::abs(expected.kg-total.kg));
        heatError = std::max(heatError,std::abs(expected.joules-total.joules));
    }
};

// Oracle run also warms both paths. Time no serialization or audit inside
// the advancement loop used for measurements below.
Stats compare(unsigned n,bool dense) {
    Stats errors;
    auto a=setup(n,dense),b=a;
    for (unsigned i=0; i<ticks; ++i) {
        intervene(a,i,dense);
        intervene(b,i,dense);
        auto sa=a.advance(),sb=b.advance(true);
        check(sa.checked<=sb.checked && sb.checked==n*n && sa.changed==sb.changed &&
              sa.transfers==sb.transfers && sa.landings==sb.landings);
        if (i==46 || i==90 || i==gate-1 || i==gate || i==edit-1 || i==edit || i==ticks-1) {
            check(a.checkpoint()==b.checkpoint());
            errors.audit(a,warm(dense ? 2*n*n : 16));
        }
        if (!dense && i==gate-1)
            check(a.resting() && !a.tile(3*n+5).water.kg && !a.tank().water.kg);
    }
    check(errors.massError<1e-7 && errors.heatError<1e-3 && a.resting());
    return errors;
}

void run(unsigned n,bool dense,bool sweep,unsigned trial,Stats errors) {
    auto start=Clock::now();
    auto f=setup(n,dense);
    auto setupUs=us(start);
    std::array<double,ticks> time;
    unsigned active=0,rest=0,arrival=0,exhausted=0,quiet=0,peakPackets=0;
    std::uint64_t checked=0,changed=0,transfer=0;
    double activeUs=0,idleUs=0;
    for (unsigned i=0; i<ticks; ++i) {
        start=Clock::now();
        intervene(f,i,dense);
        bool idle=f.resting();
        auto step=f.advance(sweep);
        time[i]=us(start);
        if (idle) {
            ++rest;
            idleUs+=time[i];
        } else {
            ++active;
            activeUs+=time[i];
            quiet=i+1;
        }
        if (!arrival && step.landings) arrival=i+1;
        if (!dense && !exhausted && !f.tank().water.kg) exhausted=i+1;
        peakPackets=std::max(peakPackets,unsigned(f.falling().size()));
        checked+=step.checked;
        changed+=step.changed;
        transfer+=step.transfers;
    }
    start=Clock::now();
    auto bytes=f.checkpoint();
    auto write=us(start);
    start=Clock::now();
    auto replay=SpillField::restore(bytes);
    auto read=us(start);
    check(replay.checkpoint()==bytes && active && rest && f.resting());
    double gateUs=time[gate],editUs=time[edit];
    double left=0,right=0;
    for (unsigned i=0; i<n*n; ++i) {
        if (i%n <= (dense ? n/2-1 : 4))
            left+=f.tile(i).water.kg;
        else
            right+=f.tile(i).water.kg;
    }
    std::sort(time.begin(),time.end());
    std::printf("%s,%u,%s,%u,%u,%u,%u,%u,%u,%u,%llu,%llu,%llu,%.9g,%.9g,%.9g,%.9g,%.9g,"
                "%.9g,%.9g,%.9g,%.9g,%.9g,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                dense?"checker":"trays",n,sweep?"sweep":"frontier",trial,
                active,rest,arrival,exhausted,quiet,peakPackets,
                static_cast<unsigned long long>(checked),static_cast<unsigned long long>(changed),
                static_cast<unsigned long long>(transfer),setupUs,(activeUs+idleUs)/ticks,
                activeUs/active,idleUs/rest,time[599],time[1139],time[1187],time.back(),
                gateUs,editUs,f.storageBytes(),bytes.size(),write,read,
                left,right,f.overflow().kg,errors.massError,errors.heatError);
}
} // namespace

int main() {
    std::puts("fixture,side,method,repeat,active_ticks,rest_ticks,arrival_tick,empty_tick,last_active_tick,"
              "peak_packets,checked,changed,transfers,setup_us,mean_us,active_mean_us,rest_mean_us,"
              "p50_us,p95_us,p99_us,max_us,wake1_us,wake2_us,owner_bytes,save_bytes,save_us,restore_us,"
              "left_kg,right_kg,collected_kg,max_kg_error,max_J_error");
    for (bool dense : {false,true}) for (unsigned n : {16u,64u,256u}) {
        if (dense && n>16) continue;
        auto errors=compare(n,dense);
        for (unsigned t=1; t<=3; ++t) {
            run(n,dense,t%2,t,errors);
            run(n,dense,!(t%2),t,errors);
        }
    }
}
