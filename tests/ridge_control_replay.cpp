#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <source_location>
#include <tuple>

namespace {
using namespace clearing;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("ridge_control_replay.cpp "+std::to_string(loc.line()));
}
constexpr auto landing=reach::index(-881,18);
constexpr double heat=12.*WaterPool::specificHeat;
double kg(const TerrainWater &r,unsigned i) {return 1000.*(r.level(i)-r.floor(i));}

// Audit the persisted per-pool values, independent of balance() and the
// charge, drain and impact routines. WTR3 with a resolved NAT2 stencil.
struct Reading {
    double landingKg{},landingJ{},receiverKg{},receiverJ{};
    bool operator==(const Reading &) const=default;
};
Reading audit(const Terrain &t) {
    auto &r=*t.liquid();
    auto bytes=r.checkpoint(t.world());
    auto head=records::openChecked(bytes);
    check(head.get()==0x33525457 && head.get()==records::checksum(t.world().checkpoint()));
    check(head.wide()==t.world().revision() && head.wide()==r.command());
    head.take(11*4); // origin, extent, source, receiver, overflow
    check(head.get()==1);
    head.take(16*r.size()); // horizontal momenta
    double total=0.,energy=0.;
    auto account=[&](double mass,double joules) {
        check(mass>=0. && std::abs(mass*heat-joules)<.001);
        total+=mass;energy+=joules;
    };
    for(int i=0;i<2;++i) {
        double mass=head.real(),joules=head.real();
        check(std::abs(mass-(i?0.:r.capacityKg()-19000.))<1.e-7);
        account(mass,joules);
    }
    auto data=records::openChecked(head.rest);
    check(data.get()==0x3254414e && data.get()==16 && data.get()==17);
    data.take(8+32); // time and cumulative counters
    for(unsigned i=0;i<r.size();++i) {
        int x=-892+int(i%16),z=12+int(i/16);
        check(data.real()==r.floor(i) && r.floor(i)==t.world().surface(x,z));
    }
    Reading q;
    for(unsigned i=0;i<r.size();++i) {
        double mass=data.real(),joules=data.real();
        check(std::abs(mass-kg(r,i))<1.e-7);
        account(mass,joules);
        if(i==landing){q.landingKg=mass;q.landingJ=joules;}
        if(r.inlet(i,TerrainWater::Port::receiver)){q.receiverKg+=mass;q.receiverJ+=joules;}
    }
    check(data.get()==r.flights().size());
    for(auto f:r.flights()) {
        check(data.get()==f.from && data.get()==f.to && data.get()==f.age);
        check(data.real()==f.release && data.real()==f.drop && data.real()==f.m3 && data.real()==f.joules);
        account(1000.*f.m3,f.joules);
    }
    check(std::abs(total-r.capacityKg())<1.e-6 && std::abs(energy-r.capacityKg()*heat)<.001);
    check(std::abs(q.receiverKg-r.balance().receiver)<1.e-7);
    return q;
}

struct Gauge {
    double main{},side{},through{},bypass{};
};
Gauge gauge(const TerrainWater &r) {
    Gauge q;
    for(int x:{-881,-882}) {
        auto a=reach::index(x,21),b=reach::index(x,22);
        for(int z=22;z<=24;++z)(x==-881?q.main:q.side)+=kg(r,reach::index(x,z));
        for(auto f:r.flows()) {
            int sign=int(f.from==a && f.to==b)-int(f.from==b && f.to==a);
            (x==-881?q.through:q.bypass)+=sign*1000.*f.m3s;
        }
    }
    return q;
}
void publish(Terrain &t,const Walker &w) {
    auto pages=t.prepare(w.eye);
    t.projectCorners(pages);
}
void work(Terrain &t,const Walker &w,reach::Plan plan,const char *name,int floor) {
    auto a=Clock::now();
    t.earthworks(w,plan);
    auto b=Clock::now();
    auto pages=t.prepare(w.eye);
    auto corners=t.projectCorners(pages);
    auto c=Clock::now();
    auto us=[](auto elapsed){return std::chrono::duration<double,std::micro>(elapsed).count();};
    size_t bytes=0;
    for(auto i:pages)t.page(i).ranges([&](unsigned,auto v){bytes+=v.size_bytes();});
    check(!pages.empty() && !corners.empty() && bytes && t.prepare(w.eye).empty());
    check(t.world().surface(-881,21)==floor);
    for(int x:{-881,-882})for(int z=17;z<=24;++z)for(int y=45;y<=50;++y)
        check(t.resident({x,y,z})==t.world().sample(x,y,z));
    audit(t);
    std::cout<<name<<" edit_us="<<us(b-a)<<" rebuild_us="<<us(c-b)<<" pages="<<pages.size()
             <<" bytes="<<bytes<<" corner_pages="<<corners.size()<<'\n';
}
void run(Terrain &t,int ticks,TerrainWater *control=nullptr) {
    for(int i=0;i<ticks;++i) {
        t.advance(true);
        if(control)control->advance();
    }
}
void dam(Terrain &t,Walker &w) {
    auto &r=*t.liquid();
    run(t,240);
    auto open=gauge(r);
    check(open.main>1000 && open.through>1000 && !open.side);
    auto direct=r;
    auto prior=kg(r,reach::index(-881,21));
    work(t,w,reach::Plan::barrier,"barrier",47);
    auto displaced=gauge(r);
    check(std::abs(displaced.main-open.main-prior*.5)<1.e-7);
    run(t,90,&direct);
    auto blocked=gauge(r);
    check(!blocked.through && !blocked.bypass && blocked.main<open.main &&
          blocked.main<gauge(direct).main && r.balance().receiver<direct.balance().receiver);
    auto closed=r;
    work(t,w,reach::Plan::bypass,"bypass",47);
    for(int z=20;z<=24;++z)check(t.world().surface(-882,z)==45);
    run(t,150,&closed);
    auto diverted=gauge(r);
    check(!diverted.through && diverted.bypass>500 && diverted.main>blocked.main &&
          diverted.side>1000 && diverted.main+diverted.side>gauge(closed).main);
    auto held=r;
    work(t,w,reach::Plan::barrier,"remove",45);
    run(t,120,&held);
    auto rejoined=gauge(r);
    check(rejoined.through>500 && rejoined.bypass>0 && rejoined.main>diverted.main &&
          rejoined.through>gauge(held).through && kg(r,reach::index(-881,21))>500);
    audit(t);
    std::cout<<"main_kg="<<open.main<<','<<displaced.main<<','<<blocked.main<<','<<diverted.main
             <<','<<rejoined.main<<" bypass_kg="<<diverted.side<<" through_kg_s="<<rejoined.through
             <<" bypass_kg_s="<<diverted.bypass<<" controls_main_kg="<<gauge(direct).main
             <<','<<gauge(closed).main<<','<<gauge(held).main<<'\n';
}

enum class Shelf { low,raised,lowerDuringFlight };
struct Fall {
    int impact;
    Reading at180;
};
Fall drop(const save::Bytes &channel,Shelf shelf) {
    Walker w{};
    auto t=Terrain::restore(channel,w);
    w={{-880.5,48.5,18.5},0,-1.47};
    auto dig=[&] {
        auto hit=t.target(w);
        check(hit && hit->cell==Terrain::Cell{-881,44,18});
        t.excavate(w);
        check(t.liquid()->floor(landing)==44);
    };
    dig();
    if(shelf!=Shelf::low) {
        t.replace(w);
        check(t.liquid()->floor(landing)==45);
    }
    run(t,20);
    check(!t.liquid()->flights().empty());
    auto first=t.liquid()->flights().front();
    check(first.to==landing && first.from==reach::index(-881,17) &&
          first.release==48 && first.drop==48-t.liquid()->floor(landing));
    if(shelf==Shelf::lowerDuringFlight)dig();
    auto save=t.checkpoint(w);
    if(shelf!=Shelf::raised) {
        t.replace(w);
        check(t.checkpoint(w)==save); // pending landing owns this space
    }
    auto at20=audit(t);
    check(!at20.landingKg && !at20.receiverKg);
    Walker again{};
    auto loaded=Terrain::restore(save,again);
    check(loaded.checkpoint(again)==save);
    // First contact with a dry floor from rest. Use the accepted bed,
    // including a change after launch, independently of the stored drop.
    int impact=20-int(first.age)+int(std::ceil(60.*std::sqrt(2.*(48.-t.liquid()->floor(landing))/9.81)));
    for(int tick=21;tick<=180;++tick) {
        t.advance(true);loaded.advance(true);
        if(tick<impact)check(!kg(*t.liquid(),landing) && !kg(*loaded.liquid(),landing));
        if(tick==impact) {
            auto landed=audit(loaded);
            check(std::abs(landed.landingKg-first.m3*1000)<1.e-7 &&
                  std::abs(landed.landingJ-first.joules)<.001);
            check(loaded.checkpoint(again)==t.checkpoint(w));
        }
    }
    check(loaded.checkpoint(again)==t.checkpoint(w));
    auto q=audit(loaded);
    check(q.receiverKg>0. && q.receiverJ>0.);
    std::cout<<"shelf="<<int(shelf)<<" impact="<<impact<<" first_kg="<<first.m3*1000
             <<" first_J="<<first.joules<<" received_kg="<<q.receiverKg<<" received_J="<<q.receiverJ<<'\n';
    return {impact,q};
}
auto replay(const char *name,const save::Bytes &save) {
    Walker w{};
    auto t=Terrain::restore(save,w);
    check(t.checkpoint(w)==save && t.paused && !t.liquid());
    std::cout<<name<<" bytes="<<save.size()<<'\n';
    t.visit(w,14);t.pump(19000.);
    check(t.liquid() && t.liquid()->site()==reach::site);
    publish(t,w);
    work(t,w,reach::Plan::channel,"channel",45);
    auto channel=t.checkpoint(w);
    dam(t,w);
    auto low=drop(channel,Shelf::low);
    auto raised=drop(channel,Shelf::raised);
    auto changed=drop(channel,Shelf::lowerDuringFlight);
    check(low.impact==changed.impact && low.impact>raised.impact);
    check(raised.at180.receiverKg>low.at180.receiverKg &&
          std::abs(low.at180.receiverKg-changed.at180.receiverKg)<1.e-7 &&
          std::abs(low.at180.receiverJ-changed.at180.receiverJ)<.001);
    return std::tuple{t.liquid()->checkpoint(t.world()),low.at180,raised.at180,changed.at180};
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,14);t.paused=true;
    auto expected=replay("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)check(expected==replay(argv[i],save::read(argv[i])));
}

