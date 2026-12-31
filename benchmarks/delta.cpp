#include "dry_fork.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace formations;
using namespace spatial;
using F=DryFork;
using Clock=std::chrono::steady_clock;
void check(bool ok) {if(!ok)throw std::runtime_error("delta audit mismatch");}

struct Audit {
    double worstMass{},worstHeat{},maxSpeed{},enter{},back{},toBowl{},flooded{},recede{};
    unsigned armAt{},bowlAt{},plainAt{};
    void inspect(const F &f) {
        auto &s=f.state();
        auto &d=*f.delta();
        Liquid net=s.supply;
        net.add(s.exit);
        for(unsigned i=0;i<F::rows;++i) {
            net.add(f.contents(i));
            maxSpeed=std::max(maxSpeed,std::abs(f.velocity(i)));
        }
        for(unsigned i=0;i<Delta::count;++i) {
            net.add(d.contents(i));
            maxSpeed=std::max(maxSpeed,std::abs(d.speed(i)));
        }
        worstMass=std::max(worstMass,std::abs(net.kg-F::supplyKg));
        worstHeat=std::max(worstHeat,std::abs(net.joules-F::initialJ));
        check(worstMass<1.e-5 && worstHeat<1 && maxSpeed<50);
        enter+=F::dt*std::max(0.,s.diversion);
        back+=F::dt*std::max(0.,-s.diversion);
        toBowl+=F::dt*std::max(0.,d.inlet());
        flooded+=F::dt*std::max(0.,d.spill());
        recede+=F::dt*std::max(0.,-d.spill());
        if(enter>=1 && !armAt)armAt=unsigned(s.ticks);
        if(toBowl>=1 && !bowlAt)bowlAt=unsigned(s.ticks);
        if(flooded>=1 && !plainAt)plainAt=unsigned(s.ticks);
    }
    void print(std::string_view name,unsigned sec,const F &f) const {
        auto &d=*f.delta();
        auto &s=f.state();
        double bowl=d.kg(Delta::bowl),plain=d.kg(Delta::plain);
        std::cout<<name<<','<<sec<<','<<s.supply.kg/1000<<','<<f.stored()/1000<<','<<s.exit.kg/1000<<','
            <<(s.side.kg-bowl-plain)/1000<<','<<bowl/1000<<','<<plain/1000<<','<<d.level(Delta::bowl)<<','
            <<d.level(Delta::plain)<<','<<d.sill()<<','<<s.diversion<<','<<d.inlet()<<','<<d.spill()<<','
            <<enter<<','<<back<<','<<toBowl<<','<<flooded<<','<<recede<<','<<armAt*F::dt<<','<<bowlAt*F::dt<<','
            <<plainAt*F::dt<<','<<worstMass<<','<<worstHeat<<','<<maxSpeed<<'\n';
    }
};
void history(const Landscape &land,const F &base) {
    std::cout<<"run,sec,supply_m3,main_m3,exit_m3,branch_m3,bowl_m3,plain_m3,bowl_y,plain_y,sill_y,"
               "arm_m3_s,inlet_m3_s,over_m3_s,in_m3,back_m3,delivered_m3,flooded_m3,receded_m3,"
               "arm_1m3_s,bowl_1m3_s,plain_1m3_s,max_kg_error,max_J_error,max_speed_m_s\n";
    for(std::string_view trial:{"open","split","closed","divert","refined","inert","bank","back","recession"}) {
        auto f=base;
        if(trial!="open" && trial!="closed")f.toggleBranch();
        if(trial!="open" && trial!="split" && trial!="back" && trial!="recession")f.toggleGate();
        if(trial=="back" || trial=="recession") {
            check(f.bank(land,false));check(f.backfill() && f.backfill());
        } else check(f.release());
        Audit a;
        for(unsigned sec=1;sec<=(trial=="divert" || trial=="back"?3600u:600u);++sec) {
            if(trial=="bank" && sec==121)check(f.bank(land,false));
            if(trial=="bank" && sec==181)check(f.bank(land,true));
            if(trial=="recession" && sec==241)
                check(f.drainBowl() && f.drainBowl() && f.drainBowl());
            for(int i=0;i<60;++i) {
                if(trial=="inert")f.advanceWithoutMomentum();
                else if(trial=="refined")f.advanceRefined();
                else f.advance();
                a.inspect(f);
            }
            if(sec==1 || sec==5 || sec==10 || sec==20 || sec==30 || sec==40 ||
               sec==50 || sec==60 || sec==90 || sec==120 || sec==121 || sec==180 ||
               sec==181 || sec==240 || sec==241 || sec%300==0)a.print(trial,sec,f);
        }
    }
}
void scale(const F &base) {
    auto wet=base;
    wet.toggleBranch();wet.toggleGate();wet.release();
    for(unsigned i=0;i<5400;++i)wet.advance();
    std::cout<<"count,wet,sample,ticks,us_per_tick,owner_B,check\n";
    for(unsigned n:{1u,10u,100u,1000u})
        for(unsigned active:{0u,n/10,n}) {
            if(!active && n==1)continue;
            for(int repeat=0;repeat<=5;++repeat) {
                std::vector<F> all(n,base);
                for(unsigned i=0;i<active;++i)all[i]=wet;
                size_t bytes=0;
                for(auto &f:all)bytes+=f.storageBytes();
                unsigned ticks=active?std::max(6u,600u/active):600u;
                auto start=Clock::now();
                for(unsigned i=0;i<ticks;++i)for(auto &f:all)f.advance();
                double t=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/ticks;
                double audit=0;
                for(auto &f:all)audit+=f.state().ticks+f.state().diversion;
                if(repeat)std::cout<<n<<','<<active<<','<<repeat<<','<<ticks<<','<<t<<','<<bytes<<','<<audit<<'\n';
            }
        }
}
void profile(const Landscape &land,const F &base) {
    auto f=base;f.toggleGate();f.toggleBranch();f.release();
    for(unsigned i=0;i<5400;++i)f.advance();
    auto bytes=f.checkpoint();
    std::cout<<"phase,sample,reps,us,owner_B,record_B,check\n";
    for(unsigned i=0;i<=7;++i) {
        auto measure=[&](const char *phase,unsigned n,auto run) {
            double q=0;
            auto start=Clock::now();
            for(unsigned j=0;j<n;++j)q+=run();
            double t=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/n;
            if(i)std::cout<<phase<<','<<i<<','<<n<<','<<t<<','<<f.storageBytes()<<','<<bytes.size()<<','<<q<<'\n';
        };
        measure("qualify",2,[&]{F test(land,true);return test.delta()->sill();});
        measure("restart",2,[&]{auto t=F::restore(land,bytes,true);return t.stored();});
        measure("save",128,[&]{return double(f.checkpoint().back());});
        measure("edit",4,[&]{check(f.bank(land,f.delta()->cut()));return f.delta()->sill();});
        auto live=f,quiet=base;
        measure("dry",50000,[&]{quiet.advance();return double(quiet.state().ticks);});
        measure("live",600,[&]{live.advance();return live.state().diversion;});
    }
}
}
int main(int argc,char **argv) {
    Landscape terrain(Geology{},true,true);
    F base(terrain,true);
    std::cout<<std::setprecision(14);
    if(argc==1)history(terrain,base);
    else if(argc==2 && std::string_view(argv[1])=="--scale")scale(base);
    else if(argc==2 && std::string_view(argv[1])=="--profile")profile(terrain,base);
    else return 1;
}
