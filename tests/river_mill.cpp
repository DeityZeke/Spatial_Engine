#include "river_mill.hpp"
#include "terrain.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <random>
#include <source_location>
#include <string_view>

// Single-threaded ordinary allocations only. Keep verification, startup
// and metric storage outside the sampled interval.
namespace requests {
bool recording{};
size_t count{},bytes{},fail=SIZE_MAX;
void start(size_t fault=SIZE_MAX) {recording=true; count=bytes=0; fail=fault;}
void stop() {recording=false;}
}
void *operator new(std::size_t n) {
    if(requests::recording) {
        requests::bytes+=n;
        if(requests::count++==requests::fail) throw std::bad_alloc();
    }
    if(auto p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,std::size_t) noexcept {std::free(p);}
void operator delete[](void *p) noexcept {std::free(p);}
void operator delete[](void *p,std::size_t) noexcept {std::free(p);}

namespace {
using namespace clearing;
using namespace clearing::shared;
using Mill=RiverMill;
using Op=Mill::Operation;
using D=Mill::Definition;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("mill test at "+std::to_string(at.line()));
}
void close(double a,double b,double tolerance=1.e-7,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>tolerance) std::cerr<<"expected "<<b<<" observed "<<a<<'\n';
    check(std::abs(a-b)<=tolerance,at);
}
void reject(auto op,std::source_location at=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,at);
}
void run(Mill &mill,int n) {while(n-->0)mill.advance();}
void wire(const Mill &m) {
    auto before=m.checkpoint();
    auto v=m.view();
    records::Writer w;
    Mill::writeView(w,v);
    records::Reader r{w.data};
    check(Mill::readView(r)==v && r.rest.empty() && before==m.checkpoint());
    close(v.upstreamKg+v.downstreamKg+v.transitKg+v.exportKg,v.definition.upstreamKg+v.definition.downstreamKg);
    const auto &wheel=m.body();
    const auto &gate=wheel.gate();
    const auto &a=gate.ledger();
    const auto &d=m.definition();
    double start=9.81*((d.upstreamKg*d.upstreamKg+d.downstreamKg*d.downstreamKg)/(2000*d.area)+20*.30);
    double external=a.externalJ-wheel.train().ledger().rackJ;
    close(start+external,gate.energy()+wheel.rotationalEnergy()+wheel.transit().headJ+
          a.frictionJ+a.stopJ+v.lossJ+wheel.independentLoadJ(),1.e-4);
}
void ledger(const Mill &m) {
    wire(m);
    const auto v=m.view();
    const auto &body=m.body();
    const auto &gate=body.gate();
    std::cout<<std::setprecision(12)<<"id="<<v.definition.id<<" ticks="<<v.ticks
             <<" upstream_kg="<<v.upstreamKg<<" race_kg="<<v.transitKg
             <<" receiver_kg="<<v.downstreamKg<<" exported_kg="<<v.exportKg
             <<" gate_and_columns_J="<<gate.energy()<<" race_J="<<body.transit().headJ
             <<" rotor_J="<<body.rotationalEnergy()<<" head_J="<<v.headJ
             <<" useful_J="<<v.loadJ<<" loss_J="<<v.lossJ
             <<" gate_losses_J="<<gate.ledger().frictionJ+gate.ledger().stopJ
             <<" external_J="<<gate.ledger().externalJ-body.train().ledger().rackJ<<'\n';
}
void continuation(const Mill &m,int n=32) {
    Mill a=m,b=Mill::restore(m.checkpoint());
    check(a.checkpoint()==b.checkpoint() && a.view()==b.view());
    for(int i=0;i<n;++i) {
        wire(b);
        a.advance();
        b.advance();
    }
    check(a.checkpoint()==b.checkpoint() && a.view()==b.view());
}

void physics(D d) {
    Mill a(d);
    ledger(a);
    auto start=a.checkpoint();
    check(!a.active());
    run(a,10000);
    check(a.checkpoint()==start && !a.withdraw(-1) && !a.withdraw(.27) &&
          !a.withdraw(d.downstreamKg+1) && !a.apply(Op(999)) && a.checkpoint()==start);
    auto eye=a.approach().eye;
    auto centre=d.origin+Mill::rotor(d);
    check(!a.blocks(eye,eye) && a.blocks(eye,centre));
    check(a.blocks(d.origin+Vec{0,-2,0},d.origin+Vec{0,.05,0}));
    check(!a.blocks(eye,eye+Vec{0,2,0}));
    check(a.apply(Op::gate) && a.active());
    const int delay=int(d.slots/4);
    run(a,delay);
    auto early=a.view();
    check(early.transitKg>0 && early.raceMask && !early.speed && early.gateLift>0);
    close(early.downstreamKg,d.downstreamKg);
    close(early.upstreamKg+early.transitKg,d.upstreamKg);
    auto pending=a.checkpoint();
    check(!a.withdraw(.25) && a.checkpoint()==pending);
    continuation(a);
    Mill loose=a,braked=a;
    check(loose.apply(Op::load) && braked.apply(Op::brake));
    run(loose,75);
    run(braked,75);
    run(a,75);
    auto moving=a.view();
    ledger(a);
    check(moving.speed>0 && moving.angle>0 && moving.loadJ>0 && moving.headJ>moving.loadJ);
    check(loose.view().speed>moving.speed && braked.view().speed<moving.speed);
    close(loose.view().downstreamKg,moving.downstreamKg);
    close(braked.view().upstreamKg,moving.upstreamKg);
    check(a.apply(Op::gate));
    run(a,60+delay);
    auto stopped=a.view();
    check(stopped.gateLift==0 && !stopped.transitKg && stopped.downstreamKg>d.downstreamKg);
    check(a.withdraw(.25) && a.withdraw(.75));
    close(a.view().downstreamKg,stopped.downstreamKg-1);
    close(a.view().exportKg,1);
    ledger(a);
    close(a.view().upstreamKg,stopped.upstreamKg);
    continuation(a,90);
    check(a.apply(Op::gate));
    run(a,120);
    check(a.view().transitKg>0 && a.view().exportKg==1);
    continuation(a);
    auto linked=a;
    check(linked.apply(Op::clutch) && linked.view().clutch && !linked.view().load);
    auto coupled=linked.checkpoint();
    check(!linked.apply(Op::load) && linked.checkpoint()==coupled);
    continuation(linked);
    run(linked,240);
    check(linked.apply(Op::clutch) && !linked.view().clutch);
    continuation(linked);
    // Equal-area columns, finite supply. With the port held open and no
    // external transfer, the independent final depth is the arithmetic mean.
    Mill balance(d);
    check(balance.apply(Op::gate));
    for(int i=0;i<18000 && balance.active();++i) balance.advance();
    auto v=balance.view();
    check(!v.active && !v.transitKg && v.headJ>0 && v.loadJ>0 && v.lossJ>0);
    close(v.downstreamKg,.5*(d.upstreamKg+d.downstreamKg));
    close(v.upstreamKg,v.downstreamKg);
    double expected=9.81*std::pow(d.upstreamKg-d.downstreamKg,2)/(4*1000*d.area);
    close(v.headJ,expected,1.e-5);
    // The manually lifted rack also loses its own kinetic energy on
    // reaching the upper stop. That loss did not come from the jet.
    close(v.headJ+balance.body().train().ledger().impactJ,v.lossJ+v.loadJ,1.e-5);
    ledger(balance);
    auto rest=balance.checkpoint();
    run(balance,6000);
    check(balance.checkpoint()==rest);
    check(balance.withdraw(.25) && balance.active());
    continuation(balance,80);
    std::cout<<"id="<<d.id<<" ticks="<<v.ticks<<" head_J="<<v.headJ<<" load_J="<<v.loadJ
             <<" loss_J="<<v.lossJ<<" pending_bytes="<<pending.size()<<" rest_bytes="<<rest.size()<<'\n';
}

void direct() {
    SluiceSetup setup;
    Waterwheel w(Sluice(setup,{20,200},.3),{},false,{},Race{120,240});
    auto initial=w.checkpoint();
    reject([&]{w.withdraw(2,.25);});
    reject([&]{w.withdraw(1,201);});
    reject([&]{w.withdraw(0,-1);});
    check(w.checkpoint()==initial);
    auto joules=w.gate().energy();
    auto transfer=w.withdraw(1,50);
    close(transfer.joules,50*15*WaterPool::specificHeat);
    close(w.gate().energy()-joules,-9.81*50*.175);
    close(w.gate().ledger().externalJ,-9.81*50*.175);
    close(w.residual(),0);
    w.advance();
    auto before=w.checkpoint();
    reject([&]{w.withdraw(1,.25);});
    check(w.checkpoint()==before && Waterwheel::restore(before).checkpoint()==before);
}

void authored(Terrain &t,const MillPlan &plan) {
    auto d=plan.sites.at(0);
    auto current=plan;
    auto bad=d;
    bad.id=0;
    reject([&]{current.set(t,0,bad);});
    bad=d;
    bad.radius=std::numeric_limits<double>::quiet_NaN();
    reject([&]{current.set(t,0,bad);});
    bad=d;
    bad.area=.025;
    reject([&]{current.set(t,0,bad);});
    bad=d;
    bad.origin.y+=.25;
    reject([&]{current.set(t,0,bad);});
    bad=d;
    bad.upstreamKg=1.e6;
    reject([&]{current.set(t,0,bad);});
    bad=d;
    bad.slots=0;
    reject([&]{current.set(t,0,bad);});
    check(current.sites==plan.sites);
    current.sites.resize(1);
    if(d.id==401 && d.origin.x==-480 && d.origin.z==-298) {
        auto cluster=current;
        for(unsigned i=1;i<Mill::capacity;++i)cluster.duplicateNear(t,0,900+i);
        const auto full=cluster.sites;
        check(full.size()==Mill::capacity);
        reject([&]{cluster.duplicateNear(t,0,998);});
        check(cluster.sites==full);
        auto duplicate=full[1];
        duplicate.id=d.id;
        reject([&]{cluster.insert(t,duplicate);});
        check(cluster.sites==full);
        std::cout<<"validated local cluster, "<<full.size()<<" sites, excess rejected\n";
    }
    reject([&]{current.insert(t,d);});
    auto duplicate=d;
    duplicate.id=999;
    reject([&]{current.insert(t,duplicate);});
    duplicate.origin={-480,0,-106};
    current.insert(t,MillPlan::place(t,duplicate));
    reject([&]{current.insert(t,d);});
    current.erase(0);
    check(current.sites.size()==1 && current.sites[0].id==999);
    auto file=std::filesystem::temp_directory_path()/
        ("mill-check-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".mills");
    current.save(file,t);
    check(current.sites==MillPlan::load(file).sites);
    {std::ofstream extra(file,std::ios::app);extra<<"invalid";}
    reject([&]{MillPlan::load(file);});
    std::filesystem::remove(file);
    Mill a(d),b(current.sites[0]);
    auto previous=b.checkpoint();
    check(a.apply(Op::gate));
    run(a,35);
    check(b.checkpoint()==previous);
    check(b.apply(Op::gate) && b.apply(Op::brake));
    run(a,63);
    run(b,63);
    continuation(a);
    continuation(b);
    auto data=a.checkpoint();
    auto corrupt=data;
    corrupt.back()^=1;
    reject([&]{Mill::restore(corrupt);});
    // Alter authored water or elapsed time, then recompute the envelope
    // checksum. The independent solver ledger must still reject both.
    for(size_t at:{size_t(4+4+24+6*8+5),size_t(4+4+24+10*8+4)}) {
        records::Writer w;
        w.data.assign(data.begin(),data.end()-4);
        w.data.at(at)^=1;
        records::seal(w);
        reject([&]{Mill::restore(w.data);});
    }
    auto impossible=a.view();
    impossible.downstreamKg+=100;
    records::Writer w;
    reject([&]{Mill::writeView(w,impossible);});
}

void repeated(D d) {
    Mill m(d);
    check(m.apply(Op::gate));
    run(m,43);
    auto data=m.checkpoint();
    bool failed=false;
    requests::start(0);
    try {m.advance();} catch(const std::bad_alloc &) {failed=true;}
    requests::stop();
    check(failed && m.checkpoint()==data);
    std::minstd_rand rng(627);
    for(int i=0;i<1000;++i) {
        auto before=m.checkpoint();
        bool accepted=i%11?m.apply(Op(rng()%4)):m.withdraw(.25);
        if(!accepted) check(before==m.checkpoint());
        run(m,int(rng()%20));
        if(i%25==0)continuation(m,5);
    }
}

void profile(Terrain &t,const MillPlan &plan) {
    using Clock=std::chrono::steady_clock;
    auto measure=[](const char *name,unsigned n,auto operation) {
        std::vector<double> us(n);
        requests::start();
        for(double &x:us) {
            auto start=Clock::now();
            operation();
            x=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        }
        requests::stop();
        std::ranges::sort(us);
        std::cout<<name<<','<<n<<','<<us[n/2]<<','<<us[n*95/100]<<','<<us[n*99/100]<<','<<us.back()
                 <<','<<requests::count<<','<<requests::bytes<<'\n';
    };
    check(plan.sites.size()>=2);
    Mill a(plan.sites[0]),b(plan.sites[1]);
    std::cout<<"operation,samples,p50_us,p95_us,p99_us,max_us,alloc_requests,requested_bytes\n";
    measure("pair_held",4096,[&]{a.advance();b.advance();});
    check(a.apply(Op::gate) && b.apply(Op::gate));
    run(a,61);
    run(b,61);
    auto single=a,staged=a;
    measure("single_active",400,[&]{single.advance();});
    measure("extra_copy_active",400,[&]{auto next=staged;next.advance();staged=std::move(next);});
    measure("pair_active",400,[&]{a.advance();b.advance();});
    check(a.active() && b.active() && a.checkpoint()==single.checkpoint() && a.checkpoint()==staged.checkpoint());
    auto bytes=a.checkpoint();
    std::uint64_t sink=0;
    measure("pair_view",1024,[&]{sink+=a.view().raceMask+b.view().raceMask;});
    measure("pair_collision",1024,[&]{sink+=a.blocks(a.approach().eye,a.definition().origin)+
                                            b.blocks(b.approach().eye,b.definition().origin);});
    measure("single_save",1024,[&]{sink+=a.checkpoint().size();});
    measure("single_restore",128,[&]{sink+=Mill::restore(bytes).active();});
    measure("pair_validate",128,[&]{Mill::validate(t,{plan.sites.data(),2});});
    check(sink>0);
}
}
int main(int argc,char **argv) try {
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    bool timing=argc>1 && std::string_view(argv[1])=="--profile";
    int arg=timing?2:1;
    auto plan=MillPlan::load(argc>arg?std::filesystem::path(argv[arg]):Mill::path());
    Mill::validate(t,plan.sites);
    if(timing) {profile(t,plan);return 0;}
    direct();
    authored(t,plan);
    for(auto d:plan.sites) {
        physics(d);
        repeated(d);
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
