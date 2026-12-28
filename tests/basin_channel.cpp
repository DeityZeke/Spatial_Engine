#include "tailwater.hpp"
#include "valley.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using examples::Tailwater;
namespace {
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok) throw std::runtime_error("basin channel check at "+std::to_string(where.line()));
}
void near(double a,double b,double error=1e-8,std::source_location where=std::source_location::current()) {
    check(std::abs(a-b)<=error,where);
}
void reject(auto action,std::source_location where=std::source_location::current()) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false,where);
}
Liquid batch(double kg,double c=12) {return {kg,kg*WaterPool::specificHeat*c};}
OpenChannel flat(unsigned n=4,double dx=1.) {
    Scene bed;
    bed.items.push_back({1,alignedBox({{0,-1,-1},{double(n),0,1}}),0});
    Domain d{10,0,{},std::make_shared<const Obstacles>(bed)};
    return OpenChannel(n,1,Domains(1,{&d,1}),{},dx);
}
constexpr Box tail{{4,0,-.5},{6,3,.5}};
void balanced() {
    auto channel=flat();
    for(unsigned i=0;i<4;++i) channel.pour(i,batch(1000));
    // Entire surface is level, including across an exposed bed step.
    BasinChannel lake(channel,{{4,.5,-.5},{6,3,.5}},batch(1000,30));
    for(int i=0;i<40;++i) {
        auto q=lake.advance();
        check(lake.resting() && !lake.discharge() && !q.impulse);
        near(q.terminalImpulse,-9810*.5/60);
    }
    lake.pour(batch(1000,30));
    check(!lake.resting());
    auto partial=lake,shut=lake;
    partial.gate(.25);
    shut.gate(0);
    for(auto *w:{&lake,&partial,&shut}) {
        auto q=w->advance();
        double expected=-.5*std::sqrt(9.81)*.5*w->opening();
        near(w->discharge(),expected);
        near(w->channel().storedKg(3),1000-1000*expected/60);
        near(w->pool().inventory().kg,2000+1000*expected/60);
        near(w->channel().momentum(),q.impulse);
        near(q.impulse,q.terminalImpulse+9810*.5/60);
        near(w->inventory().joules,batch(4000).joules+batch(2000,30).joules,1e-5);
    }
    check(lake.channel().temperature(3)>12 && shut.channel().temperature(3)==12);
    check(shut.resting());
    // A transmitting face can carry momentum even at equal elevation.
    auto flowing=flat();
    for(unsigned i=0;i<4;++i) flowing.pour(i,batch(1000),.8);
    BasinChannel inertial(flowing,tail,batch(2000));
    inertial.advance();
    near(inertial.discharge(),.4);
}
void finite() {
    // A tiny perched donor feeds a dry reach below a sill, without
    // borrowing any channel water or overdrawing its entire initial stock.
    BasinChannel pool(flat(),{{4,1,-.5},{4.125,3,.5}},batch(125,20));
    for(unsigned i=0;i<1200;++i) {
        pool.advance();
        near(pool.inventory().kg,125);
        near(pool.inventory().joules,batch(125,20).joules,1e-5);
        check(pool.discharge()<=0 && pool.pool().inventory().kg>=0);
    }
    check(pool.pool().inventory().kg<.1);
    check(pool.channel().temperature(0)>19.99);
    pool.drain(pool.pool().inventory().kg);
    pool.advance();
    check(!pool.discharge());
    // More than one CFL substep. Outflow into a full basin goes straight
    // to the receipt, leaving the retained grade undisturbed.
    auto fast=flat(32,.125);
    for(unsigned i=0;i<32;++i) fast.pour(i,batch(500,4),1.2);
    BasinChannel full(fast,tail,batch(6000,20));
    auto prior=fast.momentum();
    auto q=full.advance();
    near(full.channel().momentum()-prior,q.impulse);
    near(full.pool().inventory().kg,6000);
    near(full.temperature(),20);
    check(full.overflow().kg>0 && full.discharge()>0);
    near(full.overflow().kg,full.discharge()*1000/60);
    near(full.m3()+full.overflow().kg*.001,22);
    near(full.inventory().joules+full.overflow().joules,batch(16000,4).joules+batch(6000,20).joules,1e-5);
}
void reversal() {
    Tailwater lab;
    auto &w=lab.water;
    auto start=w.inventory();
    auto copy=Tailwater::restore(lab.checkpoint());
    for(int k=1;k<=2400;++k) {
        double p=w.channel().momentum(),kg=w.pool().inventory().kg;
        auto q=w.advance();
        near(w.channel().momentum()-p,q.impulse);
        near(w.pool().inventory().kg-kg,w.discharge()*1000/60);
        near(w.inventory().kg,start.kg);
        near(w.inventory().joules,start.joules,.001);
        if(k==1080) check(w.discharge()<0);
        if(k==1200) check(w.discharge()>1 && w.pool().level()>1.9);
        if(k==1800) check(w.discharge()<0 && w.temperature()<30);
        copy.advance();
        if(k==610 || k==1110) copy=Tailwater::restore(lab.checkpoint());
        if(k%30==0) check(copy.checkpoint()==lab.checkpoint());
    }
    lab.key('D');
    check(lab.closed() && !w.discharge());
    auto before=w.pool().inventory();
    for(unsigned i=0;i<120;++i) lab.advance();
    near(before.kg,w.pool().inventory().kg);
    for(unsigned i=0;i<6;++i) lab.key('B');
    check(w.overflow().kg>0);
    for(unsigned i=0;i<6;++i) lab.key('R');
    check(!w.pool().inventory().kg);
    lab.key('D');
    lab.advance();
    check(w.discharge()>0);
    lab.key('A');
    check(w.channel().temperature(0)<12);
    check(Tailwater::restore(lab.checkpoint()).checkpoint()==lab.checkpoint());
}
void internalGate() {
    Tailwater lab;
    auto &w=lab.water;
    w.gate(22,0.);
    for(int i=0;i<300;++i) lab.advance();
    check(!lab.closed() && w.channel().gateIndex()==22 && !w.channel().opening());
    check(!w.channel().discharge(21) && w.discharge()<0);
    near(w.channel().depth(21),.75);
    check(w.channel().depth(22)>.80);
    auto copy=BasinChannel::restore(w.checkpoint(),Tailwater{}.water);
    // The original playable tailwater recipe has no internal screen.
    reject([&]{Tailwater::restore(lab.checkpoint());});
    for(auto *trial:{&w,&copy}) {
        trial->gate(0.);
        trial->gate(22,.6);
        trial->advance();
        check(!trial->discharge() && trial->channel().discharge(21)<0);
    }
    check(copy.checkpoint()==w.checkpoint());
}

void terraceTransfer() {
    using examples::Valley;
    Valley terrain;
    Tailwater experiment;
    auto &valley=terrain.water;
    auto &w=experiment.water;
    for(unsigned i=0;i<1200;++i) experiment.advance();
    // Operator-controlled transfer at one common tick. The two lab beds
    // are independent. There is no implied hydraulic connection or fall.
    auto move=[&](double kg) {
        check(valley.seconds()==w.channel().seconds());
        auto left=valley;
        auto right=w;
        if(kg>0) right.pour(left.drain(Valley::lake,kg));
        else left.pour(Valley::lake,right.drain(-kg));
        // This fixture has no destination for spill on the transfer.
        records::valid(right.overflow().kg==w.overflow().kg);
        valley=std::move(left);
        w=std::move(right);
    };
    auto total=[&] {
        auto amount=w.inventory();
        amount.add(w.overflow());
        amount.add(valley.inventory());
        return amount;
    };
    auto a=terrain.checkpoint(),b=experiment.checkpoint();
    auto start=total();
    check(valley.storedM3(Valley::lake)>60);
    reject([&]{move(60000);});
    check(terrain.checkpoint()==a && experiment.checkpoint()==b);
    double warm=w.temperature();
    move(24000);
    check(w.temperature()<warm);
    for(unsigned i=0;i<180;++i) {
        terrain.advance();
        experiment.advance();
    }
    check(w.discharge()<0);
    terrain=Valley::restore(terrain.checkpoint());
    experiment=Tailwater::restore(experiment.checkpoint());
    move(-24000);
    near(total().kg,start.kg,1e-6);
    near(total().joules,start.joules,.01);
}

void rollback() {
    // A downstream pool exchange is prepared. Publish nothing if an
    // earlier section subsequently fails its maximum-depth check.
    auto bad=flat();
    bad.pour(0,batch(128000),50);
    bad.pour(1,batch(128000));
    bad.pour(2,batch(128000));
    BasinChannel w(bad,tail,batch(2000));
    auto saved=w.checkpoint();
    reject([&]{w.advance();});
    reject([&]{w.gate(1.1);});
    reject([&]{w.drain(2001);});
    reject([&]{w.pour({-1,0});});
    reject([&]{w.pour(0,batch(1));});
    check(saved==w.checkpoint());
    reject([&]{BasinChannel(flat(),{{3,0,-.5},{5,3,.5}});});
    reject([&]{BasinChannel(flat(),{{4,0,-.25},{5,3,.5}});});
    reject([&]{BasinChannel::restore(saved,BasinChannel(flat(),{{4,0,-.5},{7,3,.5}}));});
    // Corrupt the pool mass without updating the combined ledger.
    saved.resize(saved.size()-4);
    records::Writer altered{saved};
    altered.data[4+48+16+5]^=1;
    records::seal(altered);
    reject([&]{BasinChannel::restore(altered.data,w);});
}
}
int main() {balanced();finite();reversal();internalGate();terraceTransfer();rollback();}
