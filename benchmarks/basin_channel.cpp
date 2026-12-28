#include "basin_channel.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
double micros(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
constexpr unsigned end=36,extended=48,steps=60*60;
enum Case {idle,release,upstream,pulse,gate,quarter,raise,wetting,spill};
constexpr const char *names[]={"idle","release","upstream","pulse","gate","quarter","raise","wetting","spill"};
Liquid fresh(double m3,double c) {return {1000*m3,1000*m3*WaterPool::specificHeat*c};}
double poolDepth(Case trial) {
    if(trial==release || trial==gate || trial==quarter) return 2.25;
    if(trial==upstream) return .25;
    if(trial==spill) return 2.75;
    return 1;
}
double depth(Case trial,unsigned i) {
    if(i>=end) return poolDepth(trial);
    if(trial==release || trial==gate || trial==quarter) return .75;
    if(trial==upstream) return 1.5;
    if(trial==pulse && i<4) return 2;
    if(trial==wetting) return 0;
    if(trial==spill) return 3;
    return 1;
}
template<bool mixed>
auto build(Case trial) {
    Scene bed;
    constexpr unsigned n=mixed?end:extended;
    bed.items.push_back({1,alignedBox({{0,0,11},{n,1,13}}),0});
    Domain land{1,0,{},std::make_shared<const Obstacles>(bed)};
    OpenChannel reach(n,2,Domains(1,{&land,1}),Rigid{{0,0,12}});
    for(unsigned i=0;i<n;++i) reach.pour(i,fresh(2*depth(trial,i),i<end?12:30));
    double opening=trial==quarter?.25:1.;
    if constexpr(mixed) {
        BasinChannel result(std::move(reach),{{36,1,-2},{42,3.75,2}},fresh(24*poolDepth(trial),30));
        result.gate(opening);
        return result;
    } else {
        reach.gate(end,opening);
        return reach;
    }
}

template<bool mixed>
void measure(Case trial,unsigned repeat) {
    auto before=Clock::now();
    auto w=build<mixed>(trial);
    double setup=micros(before),edit=0;
    const auto &water=[&]() -> const OpenChannel & {
        if constexpr(mixed) return w.channel();
        else return w;
    }();
    auto tailM3=[&] {
        if constexpr(mixed) return w.pool().inventory().kg*.001;
        double volume=0;
        for(unsigned i=end;i<extended;++i) volume+=water.storedKg(i)*.001;
        return volume;
    };
    auto energy=[&] {
        double joules=water.energy();
        if constexpr(mixed)
            joules+=w.pool().inventory().kg*9.81*(1+.5*(w.pool().level()-1));
        return joules;
    };
    auto stock=w.inventory();
    std::vector<double> samples;
    samples.reserve(steps);
    double maxMass=0,maxHeat=0,maxMomentum=0,maxRise=0,maxFluxError=0,spilled=0;
    double headArrival=-1,thermalArrival=-1,onset=-1,reversal=-1,sign=0,minimum=0,maximum=0;
    double upM3=0,downM3=0,initial=energy(),terminal=0,high=0;
    double z10=0,q10=0,z20=0,q20=0;
    for(unsigned k=0;k<steps;++k) {
        if(trial==gate && (k==120 || k==600)) {
            before=Clock::now();
            if constexpr(mixed) w.gate(k==120?0.:1.);
            else w.gate(end,k==120?0.:1.);
            edit+=micros(before);
        }
        if(trial==raise && k==300) {
            before=Clock::now();
            if constexpr(mixed) w.pour(fresh(12,30));
            else for(unsigned i=end;i<extended;++i) w.pour(i,fresh(1,30));
            edit=micros(before);
            stock.add(fresh(12,30));
            initial+=12*1000*9.81*2.25;
        }
        double oldMass=tailM3()+spilled,p=water.momentum(),prior=energy();
        double impulse,q;
        before=Clock::now();
        if constexpr(mixed) {
            auto step=w.advance();
            samples.push_back(micros(before));
            impulse=step.impulse;
            terminal+=step.terminalImpulse;
            q=w.discharge();
        } else {
            impulse=w.advance();
            samples.push_back(micros(before));
            q=water.discharge(end-1);
        }
        auto combined=w.inventory();
        if constexpr(mixed) {
            spilled=w.overflow().kg*.001;
            combined.add(w.overflow());
        }
        maxMass=std::max(maxMass,std::abs(combined.kg-stock.kg));
        maxHeat=std::max(maxHeat,std::abs(combined.joules-stock.joules));
        maxMomentum=std::max(maxMomentum,std::abs(water.momentum()-p-impulse));
        maxFluxError=std::max(maxFluxError,std::abs(tailM3()+spilled-oldMass-OpenChannel::dt*q));
        maxRise=std::max(maxRise,energy()-prior);
        for(unsigned i=0;i<end;++i) high=std::max(high,water.level(i));
        minimum=std::min(minimum,q);
        maximum=std::max(maximum,q);
        if(q<0) upM3-=q*OpenChannel::dt;
        else downM3+=q*OpenChannel::dt;
        double time=water.seconds();
        if(onset<0 && std::abs(q)>.01) {onset=time;sign=q>0?1:-1;}
        if(reversal<0 && sign*q<-.01) reversal=time;
        if(headArrival<0 && std::abs(water.depth(18)-depth(trial,18))>.01) headArrival=time;
        if(thermalArrival<0 && water.depth(18)>.01 && water.temperature(18)>12.25) thermalArrival=time;
        if(k+1==600) {z10=1+tailM3()/24;q10=q;}
        if(k+1==1200) {z20=1+tailM3()/24;q20=q;}
    }
    records::valid(maxMass<1e-6 && maxHeat<.01 && maxMomentum<1e-7 && maxFluxError<1e-9);
    if(!repeat) return;
    before=Clock::now();
    auto bytes=w.checkpoint();
    double saveTime=micros(before);
    before=Clock::now();
    auto loaded=decltype(w)::restore(bytes,build<mixed>(trial));
    double loadTime=micros(before);
    records::valid(loaded.checkpoint()==bytes);
    double first=samples[trial==raise?300:trial==gate?600:0];
    std::sort(samples.begin(),samples.end());
    double mean=std::accumulate(samples.begin(),samples.end(),0.)/steps;
    std::printf("%s,%s,%u,%.6f,%.6f,%.6f,%.6f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,"
                "%.7f,%.7f,%.7f,%.4g,%.4g,%.4g,%.4g,%.4g,%zu,%zu,"
                "%.2f,%.2f,%.5f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
        names[trial],mixed?"basin":"long",repeat,headArrival,thermalArrival,onset,reversal,
        minimum,maximum,upM3,downM3,z10,q10,z20,q20,high,tailM3(),spilled,
        terminal,initial-energy(),maxMass,maxHeat,maxMomentum,maxFluxError,maxRise,
        w.storageBytes(),bytes.size(),setup,edit,mean,samples[steps*95/100-1],
        samples[steps*99/100-1],samples.back(),saveTime,loadTime,first);
}
}
int main() {
    std::puts("case,model,repeat,arrival_s,thermal_s,first_flow_s,reversal_s,min_q,max_q,to_reach_m3,to_pool_m3,"
              "tail_at_10_m,q_at_10,tail_at_20_m,q_at_20,max_reach_level_m,tail_final_m3,spill_m3,"
              "terminal_impulse_Ns,mechanical_drop_J,max_mass_error_kg,max_heat_error_J,max_momentum_error_Ns,"
              "max_interface_error_m3,max_step_gain_J,bytes,save_bytes,setup_us,edit_us,mean_us,"
              "p95_us,p99_us,worst_us,save_us,rebuild_restore_us,activation_us");
    for(auto trial:{idle,release,upstream,pulse,gate,quarter,raise,wetting,spill})
        for(unsigned repeat=0;repeat<=3;++repeat) {
            measure<true>(trial,repeat);
            if(trial!=spill) measure<false>(trial,repeat);
        }
}
