#include "dry_fork.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using namespace formations;
using F=DryFork;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Delta at "+std::to_string(at.line()));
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

// Integrate the original station pairs directly. Apply the one
// authorized corner edit independently of the in-game height reader.
void sections(const Landscape &land,const F &f) {
    auto &d=*f.delta();
    double most=0;
    auto compare=[&](unsigned r,int left,int front,int right,int back,bool main) {
        auto h=[&](int x,int z) {
            return land.height((x-320)/4,(z-384)/4)-(d.cut() && x==968 && z==988?.5:0.);
        };
        for(int step=0;step<=72;++step) {
            double y=std::lerp(main?f.bottom(r):d.bottom(r),main?f.ceiling(r):98.75,step/72.);
            double sum=0.;
            for(int x=left;x<right;x+=4)for(int z=front;z<back;z+=4) {
                double a=h(x,z),b=h(x+4,z),c=h(x+4,z+4),e=h(x,z+4);
                sum+=wedge(a,b,c,y)+wedge(a,e,c,y);
            }
            double v=main?f.capacity(r,y):d.capacity(r,y);
            near(sum,v,1.e-9);
            most=std::max(most,std::abs(sum-v));
        }
    };
    for(int j=0;j<32;++j)compare(j,820,928+4*j,(j==14 || j==15)?876:904,932+4*j,true);
    for(int i=0;i<16;++i)compare(i,876+4*i,984,880+4*i,992,false);
    compare(16,940,968,968,1008,false);
    compare(17,968,968,1000,1008,false);
    for(int z=968;z<=1008;z+=4) {
        auto y=land.height((968-320)/4,(z-384)/4);
        if(z==988)near(d.sill(),y-(d.cut()?.5:0.));
        else check(y>=98.75);
    }
    std::cout<<"cut "<<d.cut()<<" worst volume error "<<most<<'\n';
}

void validate(const F &f) {
    auto &s=f.state();
    auto &d=*f.delta();
    Liquid total=s.supply;
    total.add(s.exit);
    double side=0.;
    for(unsigned i=0;i<32;++i) {
        total.add(f.contents(i));
        near(f.capacity(i,f.level(i))*1000,f.contents(i).kg,1.e-6);
        check(std::abs(f.velocity(i))<50);
    }
    for(unsigned i=0;i<18;++i) {
        total.add(d.contents(i));
        side+=d.kg(i);
        near(d.capacity(i,d.level(i))*1000,d.kg(i),1.e-6);
        check(d.level(i)<=Delta::ceiling && std::abs(d.speed(i))<50);
    }
    near(s.side.kg,side);
    near(total.kg,F::supplyKg,1.e-5);
    near(total.joules,F::initialJ,.25);
    auto parcel=Geology::inventory(Rock::soil,d.cut()?8.:0.);
    near(d.earth().volume,parcel.volume);near(d.earth().mass,parcel.mass);near(d.earth().energy,parcel.energy);
}
void run(F &f,int seconds,bool refine=false) {
    auto &d=*f.delta();
    for(int i=0;i<60*seconds;++i) {
        auto s=f.state();
        double pond=d.kg(16),plain=d.kg(17);
        if(refine)f.advanceRefined();else f.advance();
        near(f.state().side.kg-s.side.kg,f.state().diversion*F::dt*1000.);
        near(d.kg(16)-pond,(d.inlet()-d.spill())*F::dt*1000.);
        near(d.kg(17)-plain,d.spill()*F::dt*1000.);
        if(!s.branch)check(!f.state().diversion);
        if(s.closed)check(!f.state().flux);
        if(i%60==59)validate(f);
    }
}
void restart(F &f,const Landscape &land) {
    auto b=f.checkpoint();
    auto other=F::restore(land,b,true);
    check(other.checkpoint()==b);
    run(f,1);run(other,1);
    check(f.checkpoint()==other.checkpoint());
    b.at(12)^=1;
    try {F::restore(land,b,true);check(false);}catch(const std::invalid_argument &){}
    try {F::restore(land,f.checkpoint());check(false);}catch(const std::invalid_argument &){}
}
}
int main() {
    Geology g;
    LandscapePlan connected(g.seed(),LandscapePlan::Profile::connected);
    Landscape land(g,connected);
    // Both the junction and the staggered dune crests cross tile edges.
    // Select the tiles in reverse and compare against all stations.
    check(connected.features().size()==675);
    unsigned changed=0;
    LandscapePlan prior(g.seed());
    for(int j=10;j>=3;--j)for(int i=11;i>=3;--i) {
        bool sand=i>=7 && j>=8;
        if(!sand && !(i<=5 && j<=5))continue;
        auto full=connected.generate(g,i,j,false);
        auto old=prior.generate(g,i,j);
        for(int z=0;z<=Landscape::tile;++z)for(int x=0;x<=Landscape::tile;++x) {
            auto k=x+z*(Landscape::tile+1);
            check(full[k]==land.station(i*Landscape::tile+x,j*Landscape::tile+z));
            if(sand && full[k].elevation!=old[k].elevation)++changed;
        }
    }
    check(changed>100);
    std::cout<<"Dune elevation changes including shared edges "<<changed<<'\n';
    F f(land,true);
    auto open=f;
    check(open.release());
    run(open,300);
    check(!open.stored() && !open.state().side.kg);
    sections(land,f);
    auto &d=*f.delta();
    f.toggleGate();f.toggleBranch();
    check(f.release());
    auto fine=f;
    run(f,10);check(!f.state().side.kg);
    run(f,10);check(d.kg(0)>100 && d.kg(16)==0);
    run(f,40);check(d.kg(16)>40000 && !d.kg(17));
    run(f,60);check(!f.state().exit.kg && d.level(16)<d.sill() && !d.kg(17));
    run(fine,120,true);
    near(fine.delta()->level(16),d.level(16),.01);
    auto reference=f;
    run(reference,10);
    check(reference.delta()->kg(17)>0);
    auto before=f.checkpoint();
    check(!f.bank(land,true) && f.checkpoint()==before);
    double current=d.kg(16);
    check(f.bank(land,false) && !f.bank(land,false));
    sections(land,f);
    near(current,d.kg(16));
    run(f,10);check(d.kg(17)>reference.delta()->kg(17)*100);
    restart(f,land);
    run(f,49);
    double retained=d.kg(17),level=d.level(16);
    check(f.bank(land,true));
    near(d.kg(17),retained);
    check(d.level(16)>level && d.soil()==0);
    restart(f,land);
    f.recover();validate(f);
    check(!f.stored() && !d.kg(0) && !d.kg(16) && !d.kg(17) && !d.spill());
    f.toggleGate();
    check(f.bank(land,false) && f.backfill() && f.backfill());
    run(f,40);
    check(f.state().diversion<0 && d.inlet()<0 && f.stored()>2000);
    restart(f,land);
    auto recession=f;
    run(recession,199);
    double high=recession.delta()->kg(17);
    check(recession.drainBowl() && recession.drainBowl() && recession.drainBowl());
    near(high,recession.delta()->kg(17));
    run(recession,1);
    check(recession.delta()->spill()<0 && recession.delta()->kg(17)<high);
    double old=d.kg(17);
    check(f.withdraw());
    check(d.kg(17)<old);
    run(f,5);
    check(d.kg(17)>0);
    f.recover();check(f.release());
    run(f,60);
    check(f.state().exit.kg>0 && f.state().side.kg>0);
    f.toggleBranch();
    auto kg=f.state().side.kg;
    run(f,10);
    near(kg,f.state().side.kg,1.e-6);
    check(!f.bank(Landscape(Geology{},true),true));
    validate(f);
}
