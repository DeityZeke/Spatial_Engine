#include "dry_fork.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using namespace formations;
using F=DryFork;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Dry Fork at "+std::to_string(at.line()));
}
void near(double a,double b,double limit=1.e-8,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>limit)std::cerr<<a<<" vs "<<b<<'\n';
    check(std::abs(a-b)<=limit,at);
}

// Direct triangle integration, independent of the convex graph and its
// retained polynomials. Dry-corner and wet-corner formulas cover partial
// immersion. A flat end of a wedge contributes its own nonzero area.
double wedge(double a,double b,double c,double y) {
    std::array<double,3> h{a,b,c};
    std::sort(h.begin(),h.end());
    auto [l,m,r]=h;
    if(y<=l)return 0;
    if(y<m)return (8./3)*(y-l)*(y-l)*(y-l)/((m-l)*(r-l));
    double full=8.*(y-(l+m+r)/3.);
    if(y>=r)return full;
    return full+(8./3)*(r-y)*(r-y)*(r-y)/((r-m)*(r-l));
}
void support(const Landscape &land,const F &f) {
    double worst=0;
    for(unsigned j=0;j<F::rows;++j) {
        check(f.centerX(j)>=858 && f.centerX(j)<=862);
        if(j)check(f.bottom(j)<f.bottom(j-1));
        for(unsigned n=0;n<=144;++n) {
            double y=std::lerp(f.bottom(j),f.ceiling(j),n/144.);
            double expected=0,area=0;
            for(int x=F::x0;x<F::x1;x+=4) {
                int i=(x-Landscape::x0)/4,k=(F::z0-Landscape::z0)/4+j;
                double a=land.height(i,k),b=land.height(i+1,k),c=land.height(i+1,k+1),d=land.height(i,k+1);
                expected+=wedge(a,b,c,y)+wedge(a,d,c,y);
                double h=std::max(0.,y-c),g=std::max(0.,y-d);
                if(h && g)area+=2.*(h+g);
                else if(h || g)area+=2.*(h*h+g*g)/std::abs(c-d);
            }
            near(f.capacity(j,y),expected,1.e-9);
            near(f.area(j,y),area,1.e-11);
            worst=std::max(worst,std::abs(f.capacity(j,y)-expected));
        }
    }
    std::cout<<"Worst capacity residual m3 "<<worst<<'\n';
}
void verify(const F &f) {
    auto &s=f.state();
    Liquid total;
    for(auto p:{s.exit,s.supply,s.side})total.add(p);
    double kg=0;
    for(unsigned j=0;j<F::rows;++j) {
        auto p=f.contents(j);
        total.add(p);
        kg+=p.kg;
        near(f.capacity(j,f.level(j))*1000,p.kg,1.e-6);
        check(f.level(j)<=f.ceiling(j) && std::abs(f.velocity(j))<12);
        if(!p.kg)check(!f.velocity(j) && f.level(j)<f.bottom(j));
    }
    near(total.kg,F::supplyKg,1.e-5);near(total.joules,F::initialJ,1.);
    near(f.stored(),kg);
}
void run(F &f,unsigned n) {
    for(unsigned i=0;i<n;++i) {
        auto &s=f.state();
        double oldExit=s.exit.kg,oldSide=s.side.kg;
        f.advance();
        near(s.exit.kg-oldExit,1000*s.outflow*F::dt);
        near(s.side.kg-oldSide,1000*s.diversion*F::dt);
        if(s.closed)check(s.flux==0);
        if(!s.branch)check(s.diversion==0);
        if(i%60==0 || i+1==n)verify(f);
    }
}
void stepChecks(const F &base) {
    auto f=base;
    run(f,60);check(f.stored()==0 && f.state().ticks==60);
    check(f.release());
    run(f,1);near(f.stored(),400.);
    check(f.contents(0).kg>0 && f.contents(1).kg>0);
    for(unsigned j=2;j<F::rows;++j)check(!f.contents(j).kg);
    run(f,299);
    check(!f.state().exit.kg && f.stored()>119999);
    f.stop();run(f,60);
    near(f.state().supply.kg,F::supplyKg-120000.);
    check(f.state().flux>0 || f.velocity(1)>0);
    f.recover();
    check(!f.stored() && !f.state().exit.kg && !f.state().side.kg && !f.state().feed);
    near(f.state().supply.kg,F::supplyKg);

    auto inert=base;
    f.release();inert.release();
    run(f,60*30);
    for(int i=0;i<60*30;++i)inert.advanceWithoutMomentum();
    check(!inert.velocity(1) && f.velocity(1)>1.);
    check(f.state().flux>15 && inert.state().flux<1.);
    run(f,60*210);
    check(f.stored()<.005); // less than five millilitres left at four minutes
    run(f,60*60);
    near(f.state().exit.kg,F::supplyKg,1.e-5);
    check(!f.stored() && !f.release() && !f.state().side.kg);

    f=base;f.toggleGate();f.release();
    run(f,60*60);
    check(!f.state().exit.kg && !f.state().side.kg && f.level(15)>98);
    for(unsigned j=F::gate;j<F::rows;++j)check(!f.contents(j).kg);
    auto split=f;
    f.toggleGate();run(f,60);
    check(f.state().flux>0 && f.contents(16).kg>0);
    run(f,60*299);
    near(f.state().exit.kg,F::supplyKg,1.e-5);
    split.toggleBranch();run(split,60*300);
    near(split.state().side.kg,F::supplyKg,1.e-5);
    check(!split.state().exit.kg);
    f=base;f.release(true);run(f,60*45);
    check(f.state().flux<0 && !f.state().exit.kg && f.contents(15).kg>0);
    f.stop();run(f,60*30);check(f.state().flux>0 && f.state().exit.kg>0);
    run(f,60*200);check(!f.stored());
}
void levelPool(const F &base,const Landscape &land) {
    // Assemble an independent hydrostatic state at a common elevation
    // immediately behind the closed gate, with a dry downstream bed.
    constexpr double stage=96.9375;
    std::array<double,F::rows> mass{};
    double kg=0;
    for(unsigned j=0;j<F::gate;++j) {
        mass[j]=base.capacity(j,stage)*1000.;
        kg+=mass[j];
    }
    auto bytes=base.checkpoint();
    records::Writer w;
    w.data.insert(w.data.end(),bytes.begin(),bytes.begin()+16);
    w.put(5); // gate closed, no feed
    auto put=[&](double x){w.real(x);w.real(x*12*WaterPool::specificHeat);};
    put(F::supplyKg-kg);put(0);put(0);
    w.real(0);w.real(0);w.real(0);
    for(double m:mass){put(m);w.real(0);}
    records::seal(w);
    auto f=F::restore(land,w.data);
    run(f,1800);
    for(unsigned j=0;j<F::rows;++j) {
        near(f.contents(j).kg,mass[j],1.e-6);
        near(f.velocity(j),0.,1.e-9);
    }
    f.toggleGate();
    run(f,1);check(f.state().flux>0 && f.contents(F::gate).kg>0 && !f.state().exit.kg);
}
void persistence(const F &base,const Landscape &land) {
    F a=base;
    a.release();
    run(a,60*25);
    a.toggleBranch();run(a,90);
    auto wet=a.checkpoint();
    auto b=F::restore(land,wet);
    check(b.checkpoint()==wet);
    for(unsigned k=0;k<420;++k) {
        for(auto t:{&a,&b}) {
            if(k%5==0)t->toggleGate();
            if(k%7==0)t->toggleBranch();
            if(k%43==0)t->release(k%2);
            if(k%91==0)t->recover();
            run(*t,31);
        }
        if(k%37==0)b=F::restore(land,b.checkpoint());
        check(a.checkpoint()==b.checkpoint());
    }
    auto reject=[&](records::View bytes) {
        try {F::restore(land,bytes);check(false);}catch(const std::invalid_argument &) {}
    };
    reject(records::View{wet}.first(wet.size()-1));
    wet[24]^=1;reject(wet);
    records::Writer altered;
    altered.data.assign(wet.begin(),wet.end()-4);
    altered.data[4]^=1; // geometry stamp mismatch with valid outer record
    records::seal(altered);reject(altered.data);
    altered.data.resize(altered.data.size()-4);
    altered.data[4]^=1;
    altered.data[24]^=1;altered.data[26]^=1; // inconsistent supply
    records::seal(altered);reject(altered.data);
}
}
int main() {
    Landscape land(Geology{});
    F f(land);
    support(land,f);levelPool(f,land);stepChecks(f);persistence(f,land);
}
