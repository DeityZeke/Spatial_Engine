#include "rigid_body.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
constexpr Vec g{0,-9.81,0};
constexpr double dt=1./60;
constexpr BallPlane floorPlane{{0,1,0},0};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("settling line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Body3 ball(unsigned id,Vec centre) {
    return {id,1,Solid::ball,{.5,0,0},6/std::numbers::pi,{centre}};
}
void column() {
    std::array planes={floorPlane};
    std::vector<Body3> stack;
    for(unsigned i=0;i<8;++i) stack.push_back(ball(i+1,{0,i+.5,0}));
    BallRest rest;
    auto step=[&]{return settleBalls(stack,dt,g,planes,&rest);};
    auto first=step();
    check(first.contacts==8 && first.largestIsland==8 && !first.reused);
    check(length(first.wallImpulse+g*(8*dt))<1e-10);
    auto uncached=stack;
    for(int i=0;i<30;++i) {
        check(step().reused);
        settleBalls(uncached,dt,g,planes);
    }
    for(size_t i=0;i<stack.size();++i) check(stack[i].checkpoint()==uncached[i].checkpoint());
    // Changes to geometry, mass, gravity, timing or membership force a fresh solve.
    stack[2].density*=2;
    check(std::abs(step().wallImpulse.y-9*dt*9.81)<1e-10 && step().reused);
    check(!settleBalls(stack,dt*.5,g,planes,&rest).reused);
    check(!step().reused && step().reused);
    check(!settleBalls(stack,dt,g*2,planes,&rest).reused);
    check(!step().reused && step().reused);
    stack[0].pose.origin.y+=.25;
    auto bad=stack;
    reject([&]{step();});
    for(size_t i=0;i<stack.size();++i) check(stack[i].checkpoint()==bad[i].checkpoint());
    stack[0].pose.origin.y-=.25;
    check(step().reused);
    stack.erase(stack.begin());
    auto fall=step();
    check(!fall.reused && !fall.contacts);
    for(auto &b:stack) check(length(b.velocity-g*dt)<1e-10);
    for(int i=0;i<60;++i) step();
    check(step().reused);
    for(size_t i=0;i<stack.size();++i) check(std::abs(stack[i].pose.origin.y-(.5+i))<1e-9);
    check(!settleBalls(stack,dt,g,{},&rest).reused && stack.front().velocity.y<0);
}
void basin() {
    // Five balls. Each base ball touches two walls, the floor and the
    // apex. The complete wall impulse must carry the full weight.
    constexpr std::array planes={floorPlane,BallPlane{{1,0,0},-1},BallPlane{{-1,0,0},-1},
                                 BallPlane{{0,0,1},-1},BallPlane{{0,0,-1},-1}};
    std::vector<Body3> heap;
    for(double x:{-.5,.5}) for(double z:{-.5,.5})
        heap.push_back(ball(unsigned(heap.size()+1),{x,.5,z}));
    heap.push_back(ball(5,{0,2,0}));
    BallRest cache;
    double budget=4*9.81;
    for(int tick=0;tick<90;++tick) {
        auto q=settleBalls(heap,dt,g,planes,&cache);
        budget-=q.lossJ+q.integrationJ;
        double current=0;
        for(auto &b:heap) {
            current+=b.kinetic()-dot(g,b.pose.origin)*b.mass();
            for(auto &other:heap) if(other.id!=b.id)
                check(length(other.pose.origin-b.pose.origin)>=1-1e-9);
        }
        check(std::abs(current-budget)<1e-8);
        if(tick>60) check(q.reused && length(q.wallImpulse+g*(5*dt))<1e-10);
    }
    check(std::abs(heap.back().pose.origin.y-(.5+std::sqrt(.5)))<1e-9);
    auto before=heap;
    heap.back().velocity.y=500;
    reject([&]{settleBalls(heap,dt,g,planes,&cache);});
    check(heap.back().velocity.y==500 && heap.front().checkpoint()==before.front().checkpoint());
    heap=before;
    check(settleBalls(heap,dt,g,planes,&cache).reused);
    // Without side walls the lower balls can no longer support the top.
    auto release=settleBalls(heap,dt,g,{planes.data(),1},&cache);
    check(!release.reused && heap.front().velocity.x<0 && heap.back().velocity.y<0);
}
void passage() {
    // The centre ball can move through a diameter-wide channel. Neither
    // opposing tangent can transfer load during the grazing crossing.
    std::array row={ball(1,{-1,0,0}),ball(2,{0,.05,0}),ball(3,{1,0,0})};
    row[1].velocity.y=-6;
    auto q=settleBalls(row,dt,{},{});
    check(!q.contacts && row[1].velocity.y==-6 && std::abs(row[1].pose.origin.y+.05)<1e-12);
    // This gap only becomes unsafe after the first two bodies exchange
    // momentum. Their combined projection must include the third.
    row={ball(1,{-1,0,0}),ball(2,{}),ball(3,{1.025,0,0})};
    row[0].velocity.x=6;
    q=settleBalls(row,dt,{},{});
    check(q.contacts==2 && q.islands==1 && q.largestIsland==3);
    check(std::abs(row[2].velocity.x-1)<1e-10 && std::abs(row[0].velocity.x-2.5)<1e-10);
}
}
int main() {column();basin();passage();}
