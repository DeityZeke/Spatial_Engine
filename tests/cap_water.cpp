#include "../examples/cap_water.hpp"
#include <source_location>
#include <string>

namespace {
using sculpt::CapWater;
using spatial::Liquid;
using spatial::WaterPool;
void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok)throw std::runtime_error("cap water "+std::to_string(l.line()));
}
template<class F> void reject(F f) {
    try{f();}catch(const std::invalid_argument &){return;}
    check(false);
}
Liquid water(double kg,double c=12) {return {kg,c*kg*WaterPool::specificHeat};}
void audit(const CapWater &w,Liquid initial) {
    auto a=w.stock(),b=w.tail();
    a.validate();b.validate();
    check(std::abs(a.kg+b.kg-initial.kg)<1e-7);
    check(std::abs(a.joules+b.joules-initial.joules)<.001);
    check(std::abs(w.volume(w.level())*1000-a.kg)<1e-8);
}
// Integrate the notch as many thin horizontal slots. The sampling
// width comes from the two actual sloped edge segments.
double slotControl(const CapWater &w) {
    double high=std::max(w.level(),w.tailLevel());
    double low=std::min(w.level(),w.tailLevel());
    double dy=(high-w.sill())/65536;
    double sum=0;
    for(int i=0;i<65536;i++) {
        double y=w.sill()+(i+.5)*dy;
        double width=0;
        for(int x:{-1,0}) {
            auto p=w.bed().patch(x,0);
            width+=(y-w.sill())/std::abs(p.elevation(1,1)-p.elevation(0,1));
        }
        sum+=dy*width*std::sqrt(2*CapWater::gravity*(high-std::max(y,low)));
    }
    return (w.level()>w.tailLevel()?1:-1)*sum*CapWater::dt*CapWater::coefficient;
}
void curve() {
    CapWater w(1,water(125));
    check(w.level()==.5 && w.sill()==1 && w.cutM3()==0);
    check(!w.sample({-.9,.1,-.9}) && !w.sample({2,.1,0}));
    auto s=w.sample({0,.25,0});
    check(s && s->gaugePa==2452.5 && s->depth==.25);
    check(w.sample({0,.6,0})->depth==0);
    for(int cut:{0,1}) {
        if(cut)check(w.edit(0,true));
        for(int i=0;i<=1024;i++) {
            double h=i/1024.;
            check(std::abs(w.volume(h)-w.bed().below(h))<1e-14);
        }
    }
    check(std::abs(w.cutM3()-.25)<1e-14 && std::abs(w.volume(.5)-1./6)<1e-14);
    check(w.level()<.5 && w.advance()==0 && w.tail().kg==0);
    check(w.edit(1,false) && w.level()==.5);
    reject([&]{w.volume(1.1);});
    reject([]{CapWater x(1,water(1001));});
    reject([]{CapWater x(1,water(0),water(1001));});
}
void release() {
    CapWater w(1,water(1000)),direct(1,water(1000),{},false);
    for(auto p:{&w,&direct}) {
        check(p->advance()==0 && p->tail().kg==0);
        check(p->edit(0,true) && p->level()<1 && p->level()>.9 && p->tail().kg==0);
        auto prior=p->checkpoint();
        check(!p->edit(0,false) && !p->edit(1,true) && prior==p->checkpoint());
    }
    bool drowned=false;
    for(int i=0;i<1200;i++) {
        double prior=w.stock().kg;
        bool probe=i==0 || (!drowned && w.tailLevel()>.53);
        if(w.tailLevel()>.53)drowned=true;
        double expected=probe?slotControl(w):0;
        double moved=w.advance();
        if(probe)check(std::abs(moved-expected)<1e-9);
        check(moved>=0 && std::abs(prior-w.stock().kg-moved*1000)<1e-10);
        check(w.level()+1e-11>=w.tailLevel());
        direct.advance();
        check(std::abs(w.stock().kg-direct.stock().kg)<1e-8);
        audit(w,water(1000));
    }
    check(drowned && std::abs(w.level()-w.tailLevel())<1e-11);
    check(w.advance()==0);
    // The final level solves the independent sum of the two capacity
    // curves. Removing and restoring the wedge must not change inventory.
    double h=w.tailLevel();
    check(std::abs(w.bed().below(h)+h-1)<1e-10);
    check(w.edit(1,false) && w.level()>h && w.advance()==0);
    audit(w,water(1000));
}
void reverse() {
    CapWater w(8,water(1000,18),water(7600,4));
    check(w.edit(0,true));
    auto expected=slotControl(w);
    check(expected<0 && std::abs(w.advance()-expected)<1e-9);
    auto before=w.checkpoint();
    check(w.stock().kg>1000 && !w.edit(1,false) && before==w.checkpoint());
    auto resumed=CapWater::restore(before);
    for(int i=0;i<240;i++) {
        check(w.advance()<=0);
        resumed.advance();
    }
    check(resumed.checkpoint()==w.checkpoint());
    Liquid initial=water(1000,18);
    initial.add(water(7600,4));
    audit(w,initial);
    check(w.stock().joules>water(1000,18).joules);
    before[10]^=1;
    reject([&]{CapWater::restore(before);});
    spatial::records::Writer wrap;
    wrap.data.assign(before.begin(),before.end()-4);
    // A valid checksum cannot make a hot, over-full pool fit the uncut bed.
    wrap.data[4]=0;
    spatial::records::seal(wrap);
    reject([&]{CapWater::restore(wrap.data);});
}
void closeDuringRelease() {
    CapWater w(8,water(1000));
    check(w.edit(0,true));
    for(int i=0;i<30;i++)check(w.advance()>0);
    check(w.edit(1,false));
    auto hold=w.stock();
    for(int i=0;i<120;i++)check(w.advance()==0);
    check(w.stock().kg==hold.kg);
    check(w.edit(2,true) && w.advance()>0);
    for(int i=0;i<900;i++)w.advance();
    check(w.tailLevel()<w.sill() && w.stock().kg>1000./6);
    audit(w,water(1000));
}
void freeDrain() {
    // Exact free-outfall time for the cut geometry. With u = h - .5,
    // the eight independent triangles give V' = 2u² + 4u + 1. Dividing
    // by Q = k u^(5/2) and integrating gives the elapsed time below.
    CapWater w(8,water(1000));
    check(w.edit(0,true));
    auto primitive=[](double u) {
        double s=std::sqrt(u);
        return 4*s-8/s-2/(3*u*s);
    };
    double k=16./15*CapWater::coefficient*std::sqrt(2*CapWater::gravity);
    auto volume=[](double u){double h=u+.5;return (4*h*h*h-2*u*u*u)/3;};
    auto solve=[](auto f,double target) {
        double lo=0,hi=.5;
        for(int n=0;n<56;n++) {
            double mid=(lo+hi)*.5;
            if(f(mid)<target)lo=mid;
            else hi=mid;
        }
        return hi;
    };
    double start=primitive(solve(volume,1));
    for(int tick=1;tick<=3600;tick++) {
        w.advance();
        check(w.tailLevel()<.5);
        double u=solve(primitive,start-k*CapWater::dt*tick);
        check(std::abs(w.level()-.5-u)<.0004);
        check(std::abs(w.stock().kg-1000*volume(u))<.8);
    }
}
void fractionalFootprint() {
    // A capacity expressed first in kg rounded the footprint on reload.
    // The old checkpoint re-encoded identically but later steps diverged.
    CapWater w(4.4579522692233127,water(174.58173085363825),
               water(4325.6199950611463,10));
    check(w.edit(0,true));
    for(int i=0;i<100;i++)w.advance();
    auto next=CapWater::restore(w.checkpoint());
    for(int i=0;i<50;i++){w.advance();next.advance();}
    check(w.checkpoint()==next.checkpoint());
}
}
int main(){curve();release();reverse();closeDuringRelease();freeDrain();fractionalFootprint();}
