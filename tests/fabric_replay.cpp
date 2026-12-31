#include "survey_pad.hpp"
#include "fabric_replay.hpp"
#include "rigid_body.hpp"
#include <numbers>

namespace {
using namespace survey_pad;
using namespace spatial::mechanics;
using fabric_trial::Cloth;
constexpr Vec gravity{0,-9.81,0};
constexpr double radius=.0625;
void cords(const Pad &pad) {
    Vec p=pad.origin+Vec{.5,2,.5};
    pad.verify(p-Vec{0,2,0});
    Cloth rope{{{p,{},.25,true},{p-Vec{0,.6,0},{},.25}},{{0,1,.5,25}}};
    auto slack=rope;
    slack.nodes[1].x=p-Vec{0,.375,0};
    auto energy=rope.energy(0,0);
    for(int i=0;i<100;++i) {
        rope.step(.001,0,1,{},0);
        slack.step(.001,0,1);
        near(rope.energy(0,0),energy,1e-9);
    }
    near(p.y-rope.nodes[1].x.y,.5+.1*std::cos(1.),1e-6);
    near(rope.nodes[1].v.y,std::sin(1.),1e-5);
    near(p.y-slack.nodes[1].x.y,.375+.5*9.81*.01);
    auto bad=rope;
    bad.links[0].k=1e9;
    auto before=bad.nodes;
    bool rejected=false;
    try{bad.step(.01,0,1);}catch(const std::invalid_argument &){rejected=true;}
    check(rejected && before==bad.nodes);
    std::cout<<"cord length "<<p.y-rope.nodes[1].x.y<<" slack "<<p.y-slack.nodes[1].x.y<<"\n";
}
void cloth(const Pad &pad,double load) {
    Cloth net;
    constexpr int cols=7,rows=5,mid=cols*rows/2;
    Vec p=pad.origin+Vec{1,1.75,1.5};
    for(int j=0;j<rows;++j)for(int i=0;i<cols;++i) {
        bool fixed=(i==0 || i==cols-1) && (j==0 || j==rows-1);
        auto x=p+Vec{.2*(i-3),0,.2*(j-2)};
        if(fixed)pad.verify(x-Vec{0,1.75,0});
        net.nodes.push_back({x,{},.04,fixed});
    }
    auto link=[&](size_t a,size_t b,double k) {
        net.links.push_back({a,b,length(net.nodes[b].x-net.nodes[a].x),k});
    };
    for(int j=0;j<rows;++j)for(int i=0;i<cols;++i) {
        int n=i+cols*j;
        if(i)link(n,n-1,350);
        if(j)link(n,n-cols,350);
        if(i && j) {
            link(n,n-cols-1,180);
            link(n-1,n-cols,180);
        }
    }
    double energy=net.energy(pad.origin.y),heat=0;
    auto settle=[&](double weight) {
        Cloth::Receipt receipt{};
        for(int i=0;i<1080;++i) {
            receipt=net.step(1./360,.95,mid,{0,-weight,0});
            energy+=receipt.work;
            heat+=receipt.heat;
            near(net.energy(pad.origin.y)+heat,energy,1e-6);
        }
        for(auto &node:net.nodes)check(length(node.v)<1e-5 && node.x.y>pad.origin.y);
        near(receipt.reaction.y,35*.04*9.81+weight,1e-5);
        near(net.nodes[mid].x.x,p.x);
        near(net.nodes[mid].x.z,p.z);
        // Independent static force balance on every free node. This
        // uses only the final geometry and the one-sided Hooke law.
        for(size_t i=0;i<net.nodes.size();++i)if(!net.nodes[i].pinned) {
            Vec f=gravity*.04;
            if(i==mid)f.y-=weight;
            for(auto &e:net.links)if(e.a==i || e.b==i) {
                Vec arm=net.nodes[e.a==i?e.b:e.a].x-net.nodes[i].x;
                if(length(arm)>e.rest)f=f+arm*(e.k*(1-e.rest/length(arm)));
            }
            near(length(f),0,1e-5);
        }
        return p.y-net.nodes[mid].x.y;
    };
    double base=settle(0),full=settle(load),empty=settle(0);
    near(base,empty,1e-6);
    check(base>0 && full>base && heat>0);
    std::cout<<"sag empty/full/recovered "<<base<<"/"<<full<<"/"<<empty<<" heat "<<heat<<"\n";
}
// A frictionless 3 x 2 bed and two upper grains in square pockets.
double gravel(const Pad &pad) {
    Vec origin=pad.origin+Vec{2.5,0,1.5};
    auto slab=[&](DomainId id,Box box) {
        Shape s=pad.style==Style::grid?Shape{alignedBox(box)}:Shape{box};
        return Domain{id,0,{origin},std::make_shared<const Obstacles>(Scene{{{1,s,0}}, {}})};
    };
    constexpr double w=3*radius,d=2*radius;
    std::array fixed{slab(41,{{-2.5,-1,-1.5},{1.5,0,1.5}}),
                     slab(42,{{-.25,-1,-1},{-w,1,1}}),
                     slab(43,{{-1.5,-1,-.25},{1.5,1,-d}}),
                     slab(44,{{-1.5,-1,d},{1.5,1,.25}}),
                     slab(45,{{w,-1,-1},{.25,1,1}})};
    auto closed=Domains::paged(1,fixed);
    auto opened=closed->updated(1,{},std::array<DomainId,1>{45});
    Box region{origin+Vec{-1,-.125,-.5},origin+Vec{1.25,.75,.5}};
    std::array<BallPlane,5> planes{{{{0,1,0},origin.y},{{1,0,0},origin.x-w},
                                   {{0,0,1},origin.z-d},{{0,0,-1},-origin.z-d},{{-1,0,0},-origin.x-w}}};
    std::vector<Body3> heap;
    auto add=[&](Vec local) {
        constexpr double density=.125/(4./3*std::numbers::pi*radius*radius*radius);
        heap.push_back({heap.size()+1,1,Solid::ball,{radius,0,0},density,{origin+local}});
    };
    for(double x:{-d,0.,d})for(double z:{-radius,radius})add({x,radius,z});
    for(double x:{-radius,radius})add({x,(1+std::sqrt(2.))*radius,0});
    auto control=heap;
    auto sealed=heap;
    auto energy=[&] {
        double sum=0;
        for(auto &b:heap)sum+=b.kinetic()+b.mass()*9.81*(b.pose.origin.y-origin.y);
        return sum;
    };
    constexpr double dt=1./240;
    BallRest rest,closedRest;
    double initial=energy(),loss=0,weight=0;
    for(int i=0;i<160;++i) {
        bool open=i>=20;
        auto q=settleRegion(heap,dt,gravity,open?*opened:*closed,region,&rest);
        settleRegion(sealed,dt,gravity,*closed,region,&closedRest);
        auto ref=settleBalls(control,dt,gravity,std::span(planes).first(open?4:5));
        near(length(q.wallImpulse-ref.wallImpulse),0);
        loss+=q.lossJ+q.integrationJ;
        near(initial,energy()+loss,1e-7);
        if(i==19) {
            check(q.reused);
            weight=q.wallImpulse.y/dt;
            near(weight,9.81);
        }
        if(i==20)check(!q.reused && heap.back().velocity.y<0);
        for(size_t k=0;k<heap.size();++k) {
            auto &b=heap[k];
            near(length(b.pose.origin-control[k].pose.origin),0);
            near(length(b.velocity-control[k].velocity),0);
            near(length(sealed[k].velocity),0);
            if(k>=6)near(sealed[k].pose.origin.y-origin.y,(1+std::sqrt(2.))*radius);
            for(size_t j=0;j<k;++j)check(length(b.pose.origin-heap[j].pose.origin)>=2*radius-1e-9);
        }
    }
    size_t escaped=0;
    for(auto &b:heap)if(b.pose.origin.x-origin.x>w+radius)++escaped;
    std::cout<<"sample weight "<<weight<<" escaped "<<escaped<<" energy lost "<<loss<<"\n";
    check(escaped && loss>0);
    return weight;
}
}
int main(int argc,char **argv) {
    run(argc,argv,[](const Pad &p){cords(p);cloth(p,gravel(p));});
}
