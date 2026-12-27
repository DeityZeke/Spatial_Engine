#include "tooth_contact.hpp"
#include <numbers>
#include <iostream>
using namespace spatial::mechanics;
namespace {
constexpr double pi=std::numbers::pi;
#define check(x) do {if(!(x)) throw std::runtime_error("contact check failed at "+std::to_string(__LINE__));} while(false)
void near(double x,double expected,double eps=1e-9) {
    if(!(std::abs(x-expected)<eps)) {
        std::cerr<<x<<" expected "<<expected<<'\n';
        throw std::runtime_error("gear discrepancy");
    }
}
template<class F> void rejects(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    throw std::runtime_error("invalid gear accepted");
}
GearPair fixture(unsigned a=18,unsigned b=27) {
    spatial::mechanics::Mount s{1,{},1,1,1,.025,7870,{{{2,-.39,.07},{3,.39,.07}}}};
    Gear first{s,4,1,a,.025,0,.04,7870};
    s.id=2;
    s.frame.origin.x=.0125*(a+b);
    return {first,{s,4,1,b,.025,0,.04,7870},.09};
}
constexpr double tick=1./60;
constexpr PairInputs load{{6},{0,0,2}};

// Independent edge intersection oracle. A small inward offset of both
// contours allows for the first-order solver's finite penetration error.
void separated(const ToothContact &t) {
    auto p=t.accepted().motion;
    auto place=[](auto vertices,double angle,double x) {
        double c=std::cos(angle),s=std::sin(angle);
        for(auto &v:vertices) {
            v=v*(1-.00025);
            v={x+c*v.x-s*v.y,s*v.x+c*v.y,0};
        }
        return vertices;
    };
    double spacing=t.driven().mount.frame.origin.x;
    auto a=place(t.shapeA().outline,p.a.radians,0);
    auto b=place(t.shapeB().outline,p.angleB,spacing);
    for(size_t i=0;i<a.size();++i) {
        auto u=a[i],v=a[(i+1)%a.size()];
        if(std::max(u.x,v.x)<spacing-t.driven().tip()) continue;
        for(size_t j=0;j<b.size();++j) {
            auto x=b[j],y=b[(j+1)%b.size()];
            if(std::min(x.x,y.x)>std::max(u.x,v.x)) continue;
            check(cross(v-u,x-u).z*cross(v-u,y-u).z>=0 ||
                  cross(y-x,u-x).z*cross(y-x,v-x).z>=0);
        }
    }
}

void run(unsigned a,unsigned b) {
    auto pair=fixture(a,b);
    pair.set(0,load);
    ToothContact t(pair),control(pair);
    for(int i=0;i<180;++i) {
        t.advance(load,tick);
        control.advance(load,tick,false);
        check(t.checkpoint()==control.checkpoint());
        check(t.last().tested<control.last().tested && t.last().maxDepth<.00003);
        if(!i) check(t.accepted().motion.a.omega>0 && !t.accepted().motion.speedB);
        auto v=t.accepted().motion;
        // Unwrapped so even a complete skipped pitch would fail.
        near(v.angleB-(pi-pi/b),-v.a.radians*a/b,.009);
        if(i%4==0) separated(t);
    }
    auto s=t.accepted();
    auto p=s.motion;
    near(s.residual(t.shapeA().rotor.inertia,t.shapeB().rotor.inertia),0);
    check(s.stepLoss>0 && p.engagementHeat>=0 && p.a.useful>0);
    std::cout<<a<<" input turn "<<p.a.radians<<" B "<<p.angleB<<" expected "<<pair.sample(3).angleB
             <<" unwrapped phase error "<<p.angleB-(pi-pi/b)+p.a.radians*a/b<<std::endl;
    near(p.angleB,pair.sample(3).angleB,.04*std::abs(pair.sample(3).angleB-(pi-pi/b)));
    near(p.speedB/p.a.omega,-double(a)/b,.04);

    auto copy=ToothContact::restore(pair,t.checkpoint());
    bool free=false;
    for(int i=0;i<300;++i) {
        PairInputs reverse{{-10,.2,0,.1,.02},{0,1}};
        t.advance(reverse,tick);
        copy.advance(reverse,tick);
        check(copy.checkpoint()==t.checkpoint());
        free|=!t.last().impulses;
    }
    check(free && t.accepted().motion.speedB>0 && t.accepted().motion.a.returned>0);

    ToothContact fast(pair);
    bool swept=false;
    for(int i=0;i<120;++i) {
        auto prev=fast.accepted().motion.a.radians;
        fast.advance({{100},{0,0,3}},tick);
        auto m=fast.accepted().motion;
        swept|=std::abs(prev-m.a.radians)>2*pi/a;
        check(fast.last().maxDepth<.00003);
        near(m.angleB-(pi-pi/b),-m.a.radians*a/b,.009);
        separated(fast);
    }
    check(swept);
    ToothContact stalled(pair);
    for(int i=0;i<180;++i) stalled.advance({{6},{0,0,12}},tick);
    check(stalled.last().normalImpulse>0 && !stalled.accepted().motion.speedB);
    near(stalled.accepted().motion.a.omega,0);
}
}

int main() {
    run(18,27);
    run(22,22);
    run(27,18);
    auto pair=fixture();
    ToothContact t(pair);
    double ia=t.shapeA().rotor.inertia,ib=t.shapeB().rotor.inertia;
    bool touched=false;
    for(int i=0;i<100 && !touched;++i) {
        auto old=t.accepted().motion;
        t.advance({{6},{}},1./960);
        auto q=t.last();
        if(!q.impulses) continue;
        touched=true;
        check(q.steps==1 && q.normalImpulse>0);
        near(dot(q.normal,q.normal),1);
        near(q.armA,-cross(q.point,q.normal).z);
        near(q.armB,cross(q.point-t.driven().mount.frame.origin,q.normal).z);
        auto p=t.accepted().motion;
        near(ia*(p.a.omega-old.a.omega),6./960+q.normalImpulse*q.armA);
        near(ib*(p.speedB-old.speedB),q.impulseB);
        near(q.impulseB,q.normalImpulse*q.armB);
    }
    check(touched && t.insert(false));
    double speed=t.accepted().motion.speedB;
    t.advance({{6},{}},.1);
    near(speed,t.accepted().motion.speedB);
    auto saved=t.checkpoint();
    check(!t.insert(true) && t.checkpoint()==saved);
    t.advance({{0,20},{0,20}},.3);
    check(t.insert(true));
    t.advance(load,.25);
    check(t.last().impulses && t.accepted().motion.speedB<0);

    for(auto cfg:{ContactSetup{.003,0},ContactSetup{0,1u<<17},ContactSetup{0,3u<<16},ContactSetup{.05,0}}) {
        ToothContact gear(pair,cfg),all(pair,cfg);
        if(cfg.missingA) check(gear.shapeA().rotor.inertia<ia && gear.shapeA().rotor.kg<pair.shapeA().rotor.kg);
        bool pushed=false,coast=false,recovered=false;
        for(int i=0;i<90;++i) {
            gear.advance(load,tick);
            all.advance(load,tick,false);
            check(gear.checkpoint()==all.checkpoint());
            auto q=gear.last();
            if(q.impulses) {
                check(!(cfg.missingA&(1u<<q.toothA)));
                pushed=true;
                recovered|=coast;
            } else coast|=pushed;
            separated(gear);
        }
        if(cfg.clearance==.05) check(!pushed && !gear.accepted().motion.speedB);
        else check(pushed);
        if(cfg.missingA==(3u<<16)) check(coast && recovered);
    }
    ToothContact moving(pair);
    moving.insert(false);
    moving.advance({{6},{}},tick);
    double initial=moving.accepted().motion.a.omega;
    check(moving.insert(true) && moving.accepted().motion.a.omega==initial &&
          moving.accepted().motion.speedB==0);
    moving.advance({{6},{}},.1);
    check(moving.accepted().motion.speedB<0);
    saved=t.checkpoint();
    rejects([&]{t.advance({{1},{1}},tick);});
    rejects([&]{t.advance({},0);});
    rejects([&]{ToothContact bad(pair,{-.001,0});});
    rejects([&]{ToothContact bad(pair,{0,1u<<18});});
    check(saved==t.checkpoint());
    saved[40]^=1;
    rejects([&]{ToothContact::restore(pair,saved);});
}
