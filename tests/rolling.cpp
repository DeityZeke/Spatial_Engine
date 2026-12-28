#include "local_support.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
constexpr Vec g{0,-10,0};
constexpr double r=.25,dt=1./480;
constexpr ContactLaw grip{0,.4,.2};
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("rolling line "+std::to_string(at.line()));
}
void reject(auto operation) {
    try {operation();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Body3 ball(DomainId id,Vec point,Vec velocity={}) {
    return {id,1,Solid::ball,{r,0,0},48/std::numbers::pi,{point},velocity};
}
Domain solid(DomainId id,Shape shape,Rigid frame={}) {
    return {id,0,frame,std::make_shared<const Obstacles>(Scene{{{1,shape,0}}, {}})};
}
auto ground() {
    auto floor=solid(100,Box{{-5,-1,-5},{5,0,5}});
    return Domains::paged(1,{&floor,1});
}
void balance(const Body3 &a,const Body3 &b,const LocalStep &q) {
    auto delta=b.velocity-a.velocity-g*dt;
    check(length(delta*a.mass()-q.wallImpulse)<1e-10);
    check(q.frictionJ>=0 && q.frictionJ<=q.lossJ+1e-10 && q.integrationJ>=0);
    double work=a.mass()*dot(g,b.pose.origin-a.pose.origin);
    check(std::abs(a.kinetic()+work-b.kinetic()-q.lossJ-q.integrationJ)<1e-10);
}
void incline(ContactLaw c,bool rolls) {
    // The static constraint requires mu >= (2/7) tan(angle).
    constexpr double angle=.35;
    auto frame=Rigid::rotation({0,1,0},.78,{5,1,2}).compose(Rigid::rotation({0,0,1},-angle));
    auto ramp=solid(10,alignedBox({{-1,-.25,-1},{1,0,1}}),frame);
    auto fixed=Domains::paged(1,{&ramp,1});
    auto start=ball(1,frame.point({-.5,r,0}));
    LocalSupport group({start},c);
    Body3 ref=start,previous=start;
    double down=10*std::sin(angle),load=10*std::cos(angle);
    double traction=rolls?down*2/7:c.slide*load;
    for(int step=1;step<=240;++step) {
        auto q=group.step(dt,g,fixed,Journal{});
        auto b=group.bodies().front();
        double t=step*dt;
        check(q.faces==1 && q.active==1 && !q.dormant);
        check(length(b.velocity-frame.x*((down-traction)*t))<1e-9);
        check(length(b.omega()+frame.z*(2.5*traction*t/r))<1e-9);
        check(length(q.wallImpulse-(frame.y*load-frame.x*traction)*dt)<1e-9);
        check(q.wallImpulse==group.reactionImpulse(1));
        if(c.grip) {
            check(q.sticking==size_t(rolls) && q.sliding==size_t(!rolls));
            check(std::abs(q.maxSlip-(down-3.5*traction)*t)<1e-9);
        } else check(!q.sticking && !q.sliding && b.spinMomentum==Vec{});
        balance(previous,b,q);
        previous=b;
    }
    // Continuous plane control. The spatial method advances pose using
    // final speed, so its position leads the control by half a velocity step.
    ref.onPlane(.5,g,frame.y,dot(frame.origin,frame.y),c);
    check(length(previous.velocity-ref.velocity)<1e-9);
    check(length(previous.omega()-ref.omega())<1e-9);
    check(length(previous.pose.origin-ref.pose.origin-ref.velocity*(dt*.5))<1e-9);
    if(rolls) check(length(previous.pose.x-start.pose.x)>.5);
}

void skid() {
    auto floor=ground();
    auto start=ball(1,{0,r,0},{3.5,0,0});
    LocalSupport group({start},grip);
    double dissipated=0;
    auto last=start;
    for(int step=1;step<=480;++step) {
        auto q=group.step(dt,g,floor,Journal{});
        auto b=group.bodies().front();
        // Slip decreases at 3.5 mu_k g. After 0.5 s rolling at 5/7
        // of launch speed carries on without further dissipation.
        check(std::abs(q.maxSlip-std::max(0.,3.5-7*step*dt))<1e-10);
        check(q.sliding==size_t(step<240) && q.sticking==size_t(step>=240));
        check(std::abs(b.velocity.x-(3.5-2*std::min(.5,step*dt)))<1e-10);
        check(!q.dormant && q.moved==1);
        if(step<240) check(q.frictionJ>0);
        if(step>240) check(q.frictionJ+q.integrationJ<1e-12);
        dissipated+=q.lossJ+q.integrationJ;
        balance(last,b,q);
        last=b;
    }
    check(std::abs(last.omega().z+10)<1e-10);
    check(std::abs(dissipated-start.kinetic()*2/7)<1e-10);
}

void pair(double gap) {
    auto a=ball(1,{-r,2,0},{1,.4,0}),b=ball(2,{r+gap,2,0},{-1,0,0});
    auto angular=[](Body3 x){return x.spinMomentum+cross(x.pose.origin,x.velocity*x.mass());};
    LocalSupport group({b,a},grip);
    auto q=group.step(dt,{},ground(),Journal{});
    auto end=group.bodies();
    check(q.edges==1 && q.sticking==1 && !q.faces);
    check(length(angular(a)+angular(b)-angular(end[0])-angular(end[1]))<1e-10);
    check(length(a.velocity+b.velocity-end[0].velocity-end[1].velocity)<1e-10);
    check(std::abs(a.kinetic()+b.kinetic()-end[0].kinetic()-end[1].kinetic()
                   -q.lossJ-q.integrationJ)<1e-10);
    if(!gap) {
        check(collideBalls(a,b,dt,{},grip).hits==1);
        check(length(a.velocity-end[1].velocity)+length(b.velocity-end[0].velocity)<1e-10);
        check(length(a.omega()-end[1].omega())+length(b.omega()-end[0].omega())<1e-10);
    }
}

void finite() {
    // A rolling ball must traverse a finite plate and leave unsupported.
    auto plate=solid(10,Box{{-1,-.25,-1},{0,0,1}});
    auto fixed=Domains::paged(1,{&plate,1});
    auto start=ball(1,{-.2,r,0},{2,0,0});
    start.spinMomentum={0,0,-2*start.principal().z/r};
    LocalSupport group({start},grip);
    auto last=start;
    for(int i=0;i<120;++i) {
        auto q=group.step(dt,g,fixed,Journal{});
        auto now=group.bodies().front();
        check(!q.dormant && q.moved==1);
        if(i<47) check(q.sticking==1 && q.faces==1);
        if(i>60) check(!q.contacts && !group.supportId(1));
        balance(last,now,q);
        last=now;
    }
    check(last.pose.origin.x>.25 && last.velocity.y<0);
}

void rim(bool corner) {
    auto plate=solid(10,Box{{-1,-1,-1},{0,0,0}});
    auto fixed=Domains::paged(1,{&plate,1});
    Vec point=corner?Vec{}:Vec{0,0,-.5};
    Vec n=corner?Vec{.48,.64,.6}:Vec{.6,.8,0};
    Vec side{.8,-.6,0};
    auto a=ball(1,point+n*r,side*2-n);
    LocalSupport group({a},grip);
    auto q=group.step(dt,{},fixed,Journal{});
    auto b=group.bodies().front();
    check(q.sliding==1 && group.onCorner(1)==corner && group.onEdge(1)==!corner);
    check(length(q.wallImpulse-(n-side*grip.slide))<1e-10);
    check(length(b.spinMomentum-cross(n*(-r),q.wallImpulse))<1e-10);
    check(std::abs(q.maxSlip-(2-3.5*grip.slide))<1e-10);
    check(std::abs(a.kinetic()-b.kinetic()-q.lossJ-q.integrationJ)<1e-10);
}

void wedge() {
    // The lower pair closes against a wall. All three supports and the
    // pair must agree despite a tiny gap in a sticking contact loop.
    std::array parts={solid(10,Box{{-1,-.25,-1},{1,0,1}}),
                      solid(11,Box{{0,0,-1},{.25,1,1}})};
    auto fixed=Domains::paged(1,parts);
    auto a=ball(1,{-3*r-3e-12,r,0},{.005,0,0});
    auto b=ball(2,{-r,r,0},{.001,0,0});
    a.spinMomentum.z=-a.velocity.x*a.principal().z/r;
    LocalSupport group({a,b},grip);
    for(unsigned i=0;i<20;++i) {
        auto q=group.step(dt,g,fixed,Journal{});
        auto end=group.bodies();
        check(q.sticking+q.sliding==q.contacts);
        check(length(a.velocity+b.velocity+g*(2*dt)+q.wallImpulse
                    -end[0].velocity-end[1].velocity)<1e-9);
        double work=dot(g,end[0].pose.origin-a.pose.origin+end[1].pose.origin-b.pose.origin);
        check(std::abs(a.kinetic()+b.kinetic()+work-end[0].kinetic()-end[1].kinetic()
                       -q.lossJ-q.integrationJ)<1e-10);
        if(!i) check(q.largest==2 && q.edges==1 && q.faces==3);
        a=end[0];
        b=end[1];
    }
    check(!group.step(dt,g,fixed,Journal{}).active);
}

void rest() {
    auto floor=ground();
    auto a=ball(1,{0,r,0}),b=ball(2,{0,3*r,0});
    LocalSupport group({a,b},grip);
    auto step=[&]{return group.step(dt,g,floor,Journal{});};
    auto q=step();
    check(q.edges==1 && q.dormant==2 && q.sticking==2);
    check(length(q.wallImpulse+g*(2*dt))<1e-10);
    check(!step().active && step().sticking==2);
    // A spinning top has no point slip. Its orientation is still live.
    a.spinMomentum={0,.1,0};
    LocalSupport top({a},grip);
    auto before=top.bodies()[0];
    for(int i=0;i<3;++i) {
        q=top.step(dt,g,floor,Journal{});
        check(q.active==1 && q.moved==1 && !q.dormant && q.sticking==1);
    }
    check(top.bodies().front().pose.x!=before.pose.x);
    check(top.bodies().front().spinMomentum==before.spinMomentum);
}

void changedPose() {
    // Tilt one platform about the resting ball's centre. The changed
    // normal wakes just that body even with zero contact-point slip.
    Box slab{{-1,-.25,-1},{1,0,1}};
    std::array parts={solid(10,alignedBox(slab)),solid(11,alignedBox(slab),{{4,0,0}})};
    auto fixed=Domains::paged(1,parts);
    Journal edits;
    Vec centre{0,r,0};
    LocalSupport trial({ball(1,centre),ball(2,{4,r,0})},grip);
    auto step=[&]{return trial.step(dt,g,fixed,edits);};
    check(step().dormant==2 && !step().active);
    auto &tilt=parts[0].local;
    tilt=Rigid::rotation({0,0,1},-.23);
    tilt.origin=centre-tilt.y*r;
    fixed=fixed->updated(1,{parts.data(),1});
    edits=edits.stage(1,5,{{10,Channel::pose,Support{slab,{}},Support{slab,tilt}}});
    auto q=step();
    check(q.active==1 && q.dormant==1 && q.sticking==2 && trial.supportId(1)==10);
    auto rolling=trial.bodies()[0];
    check(rolling.omega().z<0 && length(rolling.velocityAt(tilt.y*(-r)))<1e-10);
    fixed=fixed->updated(2,{},std::array<DomainId,1>{10});
    edits=edits.stage(2,5,{{10,Channel::geometry,Support{slab,tilt},{}}});
    q=step();
    check(!trial.supportId(1) && trial.supportId(2)==11 && q.sticking==1 && q.active==1);
    check(trial.bodies()[0].spinMomentum==rolling.spinMomentum);
}
void invalid() {
    auto a=ball(1,{0,r,0},{2,0,0});
    for(auto c:{ContactLaw{1},ContactLaw{0,.1,-.1},ContactLaw{0,.2,.3},ContactLaw{0,NAN,.2}})
        reject([&]{LocalSupport invalid({a},c);});
    LocalSupport group({a},grip);
    auto floor=ground();
    reject([&]{group.step(.25,g,floor,Journal{});});
    check(group.bodies()[0].checkpoint()==a.checkpoint() && group.reactionImpulse(1)==Vec{});
    check(group.step(dt,g,floor,Journal{}).sliding==1);
}
}
int main() {
    incline({},false);
    incline({0,.08,.05},false);
    incline({0,.11,.05},true);
    skid();
    pair(0);
    pair(.001);
    finite();
    rim(false);
    rim(true);
    wedge();
    rest();
    changedPose();
    invalid();
}
