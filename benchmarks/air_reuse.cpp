#include "draft_site.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace clearing;
using Air=IndependentAir;
using Clock=std::chrono::steady_clock;
void check(bool ok) {
    if(!ok) throw std::runtime_error("Atmospheric pressure reuse comparison failed");
}
struct Timing {
    std::vector<double> costs;
    double sum{};
    size_t rows{},budget{};
    std::array<int,7> decisions{};
    void step(Comparison &c,bool coupled) {
        Air::Profile p;
        auto start=Clock::now();
        c.field.step(c.policy,&p,&c.flow,nullptr,coupled?&c.solids:nullptr);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        costs.push_back(ms);
        sum+=ms;
        rows+=p.pressureRows;
        budget+=p.pressureBudget;
        ++decisions[size_t(p.pressureStep)];
    }
    double p95() {
        std::sort(costs.begin(),costs.end());
        return costs[costs.size()*95/100];
    }
};
constexpr Box shaft{{3,3,3},{4,3.01,4}},lower{{2,1,3},{2.01,1.5,4}},upper{{2,1.5,3},{2.01,2,4}};
void phase(const char *name,int steps,Comparison &ref,Comparison &trial,bool coupled=true) {
    Timing base,test;
    double temp=0,oxygen=0,smoke=0,flux=0,ledger=0;
    auto total=[](const Comparison &c) {
        return c.field.inventory().joules+c.field.exports().joules+c.solids.stored()-c.field.production().joules;
    };
    double initialRef=total(ref),initialTrial=total(trial);
    size_t bytes=0;
    auto &fires=ref.field.burners();
    Vec a=fires.empty()?Vec{3.25,.25,3.25}:fires.front().position;
    Vec b=fires.empty()?a:fires.back().position;
    auto probe=[&](Vec p) {
        auto x=ref.field.at(p),y=trial.field.at(p);
        temp=std::max(temp,std::abs(x.degrees-y.degrees));
        oxygen=std::max(oxygen,100*std::abs(x.oxygen-y.oxygen));
        smoke=std::max(smoke,1000*std::abs(x.smoke-y.smoke));
    };
    for(int i=0;i<steps;++i) {
        if(i%2) test.step(trial,coupled);
        base.step(ref,coupled);
        if(!(i%2)) test.step(trial,coupled);
        for(auto c:{&ref,&trial}) {
            auto r=c->field.residual();
            check(std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-6);
            ledger=std::max(ledger,std::abs(total(*c)-(c==&ref?initialRef:initialTrial)));
        }
        probe(a);probe(a+Vec{0,1.5,0});probe(b);probe(b+Vec{0,1.5,0});
        if(coupled) {
            probe({2.75,1.75,3.25});probe({3.25,3.25,3.25});
            for(auto cut:{shaft,lower,upper}) {
                int axis=cut==shaft?1:0;
                flux=std::max(flux,std::abs(ref.flow.through(axis,cut)-trial.flow.through(axis,cut)));
            }
        } else probe((a+b)*.5+Vec{0,1.5,0});
        if(i%10==0 || i==steps-1) bytes=std::max(bytes,trial.field.stats().pressureBytes);
    }
    check(ledger<.001 && base.rows==base.budget && test.rows<=test.budget);
    if(coupled && !fires.empty()) for(auto c:{&ref,&trial}) {
        c->audit();
        c->wood.validate(c->field.burners().front(),c->field.production());
    }
    auto &x=ref.field,&y=trial.field;
    std::cout<<name<<','<<trial.policy.reusePressure<<','<<steps<<','<<base.sum/steps<<','<<test.sum/steps
        <<','<<base.p95()<<','<<test.p95()<<','<<test.rows<<','<<test.budget<<','<<bytes;
    for(size_t i=1;i<test.decisions.size();++i) std::cout<<','<<test.decisions[i];
    std::cout<<','<<temp<<','<<oxygen<<','<<smoke<<','<<flux<<','<<ledger
        <<','<<y.production().joules-x.production().joules<<','<<y.inventory().joules-x.inventory().joules
        <<','<<trial.solids.stored()-ref.solids.stored()<<','<<y.inventory().smoke-x.inventory().smoke;
    for(auto c:{&ref,&trial}) {
        std::cout<<','<<c->field.at(a).degrees<<','<<c->field.at(a).oxygen<<','<<c->field.inventory().smoke;
        if(coupled) std::cout<<','<<c->flow.through(1,shaft)<<','<<c->flow.through(0,lower)<<','
                             <<c->flow.through(0,upper)<<','<<c->solids.last().net()/AirField::dt;
        else std::cout<<",,,,";
    }
    std::cout<<'\n'<<std::flush;
}
void lab(double tolerance) {
    DraftSite a(true,Style::grid),b(true,Style::grid);
    b.trial->policy.reusePressure=tolerance;
    auto run=[&](const char *label,int steps){phase(label,steps,*a.trial,*b.trial);};
    run("sealed",4000);
    // Identical hot solids in two initially empty atmospheres. Leave both
    // continuous histories untouched for the following wall edit.
    {
        DraftSite heated=a;
        heated.arrange(6);
        auto x=*heated.trial;
        x.field=Air(6,6);
        auto y=x;
        y.policy.reusePressure=tolerance;
        phase("stored_heat",1600,x,y);
    }
    for(auto s:{&a,&b}) check(s->toggle());
    run("breach",400);
    for(auto s:{&a,&b}) {--s->cursor[0];check(s->toggle());}
    run("relocate",200);
    for(auto s:{&a,&b}) s->arrange(6);
    run("shaft",1200);
    run("established",1200);
    for(auto s:{&a,&b}) s->arrange(7);
    run("cap",200);
    for(auto s:{&a,&b}) {
        s->arrange(6);
        s->cursor[0]=2;s->cursor[1]=0;
        check(s->toggle());
    }
    run("blocked_inlet",200);
    for(auto s:{&a,&b}) check(s->toggle());
    run("reopen",200);
    for(auto s:{&a,&b}) s->cycleRate();
    run("feed",200);
    for(auto s:{&a,&b}) s->trial->policy.wind=.6;
    run("wind",200);
    for(auto s:{&a,&b}) s->trial->policy.wind=-.6;
    run("reverse",200);
    for(auto s:{&a,&b}) {s->trial->policy.wind=0;check(s->toggleFire());}
    run("cool",1600);
}
void history(const std::filesystem::path &root) {
    for(bool move:{false,true}) {
        auto dir=root/(move?"move-wood":"still-wood");
        auto read=[&](int minute) {
            return save::read(dir/(std::to_string(minute)+".ism"),save::Budget::largeField);
        };
        Comparison a(Style::grid);
        a.field=Air::load(read(60));
        for(auto &b:a.field.burners()) {
            b.on=move;
            if(move) b.position.z=96.25;
        }
        auto b=a;
        b.policy.reusePressure=.0001;
        phase(move?"return_61":"shutdown_61",1200,a,b,false);
        check(a.field.save()==read(61));
    }
}
void openAir(double tolerance,bool pair) {
    Comparison a(Style::grid);
    a.field=Air(pair?512:16,8);
    for(int i=0;i<(pair?2:10);++i) {
        auto b=a.wood.full(0);
        b.position=pair?Vec{64.25+384*i,.25,96.25}:Vec{5.25+i%5,.25,6.25+i/5};
        a.field.burners().push_back(b);
    }
    auto b=a;
    b.policy.reusePressure=tolerance;
    phase(pair?"distant":"cluster",1200,a,b,false);
}
}
int main(int argc,char **argv) {
    std::cout<<std::setprecision(12)
        <<"phase,tolerance,ticks,full_ms,trial_ms,full_p95_ms,trial_p95_ms,rows,budget,sampled_cache_bytes,"
          "cold,topology,forcing,expired,drift,reused,max_C,max_oxygen_pp,max_soot_mg_m3,max_flow_m3_s,"
          "max_residual_J,fire_delta_J,air_delta_J,wood_delta_J,soot_delta_g,"
          "full_C,full_oxygen,full_soot_g,full_shaft,full_lower,full_upper,full_to_air_W,"
          "trial_C,trial_oxygen,trial_soot_g,trial_shaft,trial_lower,trial_upper,trial_to_air_W\n";
    if(argc==3 && std::string_view(argv[1])=="--history") {
        history(argv[2]);
        return 0;
    }
    for(double tol:{.00001,.0001,.001}) {
        lab(tol);
        if(argc==1 || std::string_view(argv[1])!="--lab") {
            openAir(tol,true);
            openAir(tol,false);
        }
    }
}
