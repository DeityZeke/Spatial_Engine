#include "local_support.hpp"
#include <numbers>
#include <random>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
constexpr double radius=.25,dt=1./120;
constexpr Vec g{0,-9.81,0};
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("finite support line "+std::to_string(at.line()));
}
Body3 sphere(DomainId id,Vec centre,Vec velocity={}) {
    return {id,1,Solid::ball,{radius,0,0},48/std::numbers::pi,{centre},velocity};
}
Domain solid(DomainId id,Shape shape,Rigid frame={}) {
    return {id,0,frame,std::make_shared<const Obstacles>(Scene{{{1,shape,0}}, {}})};
}

// The free path is clear at BOTH endpoints. Use a chord through an
// analytical circle or sphere in feature coordinates to predict the first
// entering normal and the projection of the end velocity onto its limit.
void chord(Rigid frame,bool corner,bool grid,double nearest) {
    Box box{{-1,-1,-1},{0,0,0}};
    Vec axis=corner?Vec{.48,.64,.6}:Vec{.6,.8,0};
    Vec origin=corner?Vec{}:Vec{0,0,-.5};
    Vec tangent{.8,-.6,0};
    auto part=solid(90,grid?Shape{alignedBox(box)}:Shape{box},frame);
    auto fixed=Domains::paged(1,{&part,1});
    auto relative=axis*nearest-tangent*.05;
    check(length(relative)>radius && length(relative+tangent*.1)>radius);
    auto p=frame.point(origin+relative),v=frame.direction(tangent*(.1/dt));
    LocalSupport group({sphere(1,p,v)});
    auto q=group.step(dt,{},fixed,Journal{});
    auto b=group.bodies()[0];
    if(nearest>=radius) {
        check(!q.contacts && !group.supportId(1) && !group.onEdge(1) && !group.onCorner(1));
        check(b.velocity==v);
        return;
    }
    double extent=std::sqrt(radius*radius-nearest*nearest);
    double enter=(.05-extent)/.1;
    auto n=frame.normal((axis*nearest-tangent*extent)*(1/radius));
    auto impulse=n*(-dot(v,n)*(1-enter));
    check(q.contacts==1 && q.edgesHit==size_t(!corner) && q.corners==size_t(corner));
    check(group.supportId(1)==90 && group.onEdge(1)==!corner && group.onCorner(1)==corner);
    check(length(group.reactionImpulse(1)-impulse)<1e-9 && length(b.velocity-v-impulse)<1e-9);
    check(std::abs(dot(n,b.pose.origin-frame.point(origin))-radius)<1e-10);
    check(std::abs(.5*dot(v,v)-b.kinetic()-q.lossJ-q.integrationJ)<1e-9);
}

// Independent convex distance minimization exercises sweeps whose nearest
// feature changes inside a step, such as approach above an edge followed
// by contact on a face. Probe the free chord and accepted chord separately.
void probes() {
    std::mt19937 gen(724);
    auto frame=Rigid::rotation({-2,7,5},.68,{3,1,-4});
    Box box{{-1,-1,-1},{0,0,0}};
    auto plate=solid(9,box,frame);
    auto fixed=Domains::paged(1,{&plate,1});
    auto signedGap=[](Vec p,Vec drift) {
        auto gap=[&](double t) {
            auto q=p+drift*t;
            return length({std::max(q.x,0.),std::max(q.y,0.),std::max(q.z,0.)})-radius;
        };
        double lo=0,hi=1;
        for(int i=0;i<60;++i) {
            double a=(2*lo+hi)/3,b=(lo+2*hi)/3;
            if(gap(a)<gap(b)) hi=b; else lo=a;
        }
        return std::min({gap(0),gap(1),gap((lo+hi)*.5)});
    };
    auto coordinate=[&]{return double(gen()%10001)*.0001;};
    size_t faces=0,edges=0,corners=0,miss=0;
    for(int k=0;k<512;++k) {
        Vec p{.35*coordinate()-.15,radius+.09*coordinate(),.35*coordinate()-.15};
        Vec d{coordinate()-.5,-coordinate(),coordinate()-.5};
        d=d*(.12/length(d));
        auto gap=signedGap(p,d);
        LocalSupport group({sphere(1,frame.point(p),frame.direction(d*(1/dt)))});
        auto q=group.step(dt,{},fixed,Journal{});
        auto accepted=frame.localDirection(group.bodies().front().velocity*dt);
        check(signedGap(p,accepted)>-1e-10);
        if(gap>1e-10) {
            ++miss;
            check(!q.contacts && length(accepted-d)<1e-12);
        } else if(gap< -1e-10) check(q.contacts==1);
        faces+=q.faces;
        edges+=q.edgesHit;
        corners+=q.corners;
    }
    check(miss && faces && edges && corners);
}

void ramp() {
    // Yaw in the parent frame, tilt in both children. The plates meet
    // at x=0. A sphere crosses that seam, then clears the end of the ramp.
    double angle=.35;
    Rigid parent=Rigid::rotation({0,1,0},1.1,{3,-2,5});
    Rigid tilt=Rigid::rotation({0,0,1},-angle);
    auto left=solid(8,alignedBox({{-2,-.125,-1},{0,0,1}}),tilt);
    auto right=solid(9,Box{{0,-.125,-1},{.5,0,1}},tilt);
    left.parent=right.parent=7;
    std::array parts={right,left,Domain{7,0,parent,{}}};
    auto fixed=std::make_shared<Domains>(1,parts);
    auto pose=parent.compose(tilt);
    auto seed=sphere(1,pose.point({-1,radius,0}));
    LocalSupport group({seed});
    BallPlane support{pose.y,dot(pose.y,pose.origin)};
    Body3 ref=seed;
    bool crossed=false,departed=false;
    double dissipated=0;
    for(int k=1;k<=180;++k) {
        auto q=group.step(dt,g,fixed,Journal{});
        auto b=group.bodies().front();
        double x=-1+.5*9.81*std::sin(angle)*dt*dt*k*(k-1);
        if(x<=.5) {
            check(group.supportId(1)==(x<0?8u:9u));
            crossed|=x>0;
            check(q.faces==1 && q.contacts==1);
            check(length(q.wallImpulse-pose.y*(9.81*std::cos(angle)*dt))<1e-9);
            settleBalls({&ref,1},dt,g,{&support,1});
        } else {
            check(!group.supportId(1) && !q.contacts);
            departed=true;
            settleBalls({&ref,1},dt,g,{});
        }
        check(length(b.velocity-ref.velocity)<1e-9 && length(b.pose.origin-ref.pose.origin)<1e-9);
        dissipated+=q.lossJ+q.integrationJ;
        check(std::abs(dot(g,b.pose.origin-seed.pose.origin)-b.kinetic()-dissipated)<1e-8);
    }
    check(crossed && departed);
}

void redirected() {
    // A vertical free path would miss the narrow side stop. The ramp
    // deflects 10 cm down into 5 cm right and 5 cm down. The new path
    // must hit the stop and the two constraints then limit both to 2 cm.
    auto slope=Rigid::rotation({0,0,1},-std::numbers::pi/4);
    Vec p=slope.y*radius;
    std::array parts={
        solid(8,Box{{-1,-.125,-1},{1,0,1}},slope),
        solid(9,Box{{radius+.02,-.06,-.5},{radius+.08,.04,.5}},{p})
    };
    LocalSupport group({sphere(1,p,{0,-.1/dt,0})});
    auto q=group.step(dt,{},Domains::paged(1,parts),Journal{});
    check(q.faces==2 && q.passes==2 && group.supportId(1)==8);
    check(length(group.bodies().front().pose.origin-p-Vec{.02,-.02,0})<1e-10);
}

void bridge() {
    // The two rim normals are (+/-.6,.8,0). One sphere straddles the
    // gap. Another rests on a distant plate outside the edit.
    const Box left{{-1,-.25,-1},{-.15,0,1}},right{{.15,-.25,-1},{1,0,1}};
    std::array parts={solid(50,left),solid(51,right),solid(52,Box{{4,-.25,-1},{6,0,1}})};
    auto fixed=Domains::paged(1,parts);
    LocalSupport group({sphere(1,{0,.2,0}),sphere(2,{5,.25,0})});
    Journal journal;
    auto q=group.step(dt,g,fixed,journal);
    check(q.contacts==3 && q.edgesHit==2 && q.faces==1 && q.dormant==2);
    check(length(group.reactionImpulse(1)+g*dt)<1e-10 && group.onEdge(1));
    q=group.step(dt,g,fixed,journal);
    check(q.active==0 && q.edgesHit==2 && q.faces==1 && group.supportId(2)==52);
    DomainId remove=51;
    auto after=fixed->updated(1,{},{&remove,1});
    journal=journal.stage(1,2,{{remove,Channel::geometry,Support{right,{}},{}}});
    q=group.step(dt,g,after,journal);
    check(q.active==1 && q.edgesHit==1 && q.faces==1 && group.supportId(1)==50);
    auto b=group.bodies().front();
    check(length(b.velocity-Vec{.48,-.36,0}*(9.81*dt))<1e-10);
    for(int i=0;i<58;++i) {
        q=group.step(dt,g,after,journal);
        check(q.active==1 && q.dormant==1 && group.supportId(2)==52);
        auto p=group.bodies().front().pose.origin;
        check(length(p-Vec{-.15,std::min(0.,p.y),0})>=radius-1e-9);
    }
    check(!group.supportId(1) && group.bodies().front().pose.origin.y<0);
}

void refusal() {
    auto b=sphere(1,{0,radius,0});
    LocalSupport group({b});
    for(auto part:{solid(8,Box{{-.5,-.5,-.5},{.5,.01,.5}}),
                   solid(8,Triangle{{-1,0,-1},{1,0,-1},{1,0,1}})}) {
        auto fixed=Domains::paged(1,{&part,1});
        try {group.step(dt,g,fixed,Journal{});check(false);} catch(const std::invalid_argument &) {}
        check(group.bodies()[0].checkpoint()==b.checkpoint());
    }
    // Exact seam. The contacts describe one plane. Tie-break by ID.
    std::array ok={solid(9,Box{{-.5,-.125,-.5},{0,0,.5}}),solid(8,Box{{0,-.125,-.5},{.5,0,.5}})};
    auto receipt=group.step(dt,g,Domains::paged(1,ok),Journal{});
    check(receipt.faces==1 && receipt.contacts==1 && group.supportId(1)==8);
}
}
int main() {
    for(auto pose:{Rigid{},Rigid::rotation({3,-2,1},.93,{6,4,-1})})
        for(bool corner:{true,false}) for(bool grid:{true,false})
            for(double d:{.248,.25,.251}) chord(pose,corner,grid,d);
    probes();
    ramp();
    redirected();
    bridge();
    refusal();
}
