#include "block_motion.hpp"
#include <cstdio>
using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool ok,int line) {
    if(!ok) throw std::runtime_error("block test "+std::to_string(line));
}
#define CHECK(x) check((x),__LINE__)
void near(double x,double y,double tolerance=1e-9) {
    if(std::abs(x-y)>tolerance || !std::isfinite(x)) {
        std::fprintf(stderr,"got %.14g expected %.14g\n",x,y);
        throw std::runtime_error("wrong motion");
    }
}
void reject(auto f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    CHECK(false);
}
constexpr Block floorBox{{0,-.25,0},{20,.5,2},500,{},{},true};
constexpr Block cube{{0,.1,0},{.2,.2,.2},500};
void run(BlockRig &r,int ticks) {while(ticks--) r.advance();}
}
int main() {
    near(cube.mass(),4);
    auto wide=cube;
    wide.size.x=.4;
    near(wide.mass(),8);
    near(wide.inertia().z,8*(.16+.04)/12);
    near(wide.inertia().x,8*(.04+.04)/12);
    {
        auto a=cube,b=cube;
        a.centre={-1,2,0};b.centre={1,2,0};
        b.density=7800;
        BlockRig fall(std::array{a,b,floorBox});
        run(fall,30);
        for(auto &p:fall.bodies().first(2)) {
            near(p.centre.y,2-.5*9.81*.25);
            near(p.velocity.y,-9.81*.5);
        }
        auto restored=BlockRig::restore(fall.checkpoint());
        double impact=0;
        for(int i=0;i<40;++i) {impact+=fall.advance().impactLoss;restored.advance();}
        CHECK(impact>0 && restored.checkpoint()==fall.checkpoint());
        CHECK(fall.resting());
        for(auto &p:fall.bodies().first(2)) near(p.centre.y,.1);
        near(fall.load(2).carried,(4+62.4)*9.81);
    }
    {
        BlockRig r(std::array{cube,floorBox},Track{10,.5,.25});
        auto b=cube;
        b.force.x=19;
        r.replace(0,b);
        r.advance();
        CHECK(r.resting());
        near(r.load(0).friction,-19);
        r.restUntil(3600);
        near(r.seconds(),3600);
        reject([&]{r.restUntil(3599);});
        auto stats=r.advance();
        CHECK(stats.retained && !stats.rows && !stats.pairs);
        b.force.x=22;
        r.replace(0,b);
        CHECK(!r.resting());
        reject([&]{r.restUntil(3602);});
        double losses=0;
        for(int i=0;i<30;++i) losses+=r.advance().slidingLoss;
        near(r.bodies()[0].velocity.x,1.5);
        near(r.bodies()[0].centre.x,.375);
        near(losses,3.75);
        b=r.bodies()[0];
        b.force={};
        r.replace(0,b);
        run(r,60);
        near(r.bodies()[0].centre.x,.375+1.5*1.5/5,1e-5);
        CHECK(r.resting());
        auto raw=r.checkpoint();
        auto resume=BlockRig::restore(raw);
        resume.advance();r.advance();
        CHECK(resume.checkpoint()==r.checkpoint() && resume.resting());
        raw[17]^=2;
        reject([&]{BlockRig::restore(raw);});
        r.configure({10,0,0});
        b=r.bodies()[0];b.force.x=1e-9;
        r.replace(0,b);
        run(r,60);
        near(r.bodies()[0].velocity.x,2.5e-10,1e-19);
        CHECK(!r.resting());
    }
    {
        // Inelastic contact at 3 ms, before the first substep ends.
        auto light=cube,heavy=cube;
        light.velocity.x=20;heavy.centre.x=.26;heavy.density*=4;
        BlockRig r(std::array{light,heavy},Track{0,0,0});
        auto result=r.advance();
        near(result.impactLoss,640);
        near(result.residual,0);
        near(r.bodies()[1].centre.x,.26+4*(1./60-.003));
        for(auto &b:r.bodies()) near(b.velocity.x,4);
        light.centre.x=.06;
        BlockRig touch(std::array{light,heavy},Track{0,0,0});
        near(touch.advance().impactLoss,640);
        light.velocity.x=0;light.force.x=40;
        BlockRig push(std::array{heavy,light,floorBox},Track{10,0,0});
        run(push,30);
        for(auto &b:push.bodies().first(2)) near(b.velocity.x,1);
        near(push.load(0).side,32);
        near(push.load(1).side,-32);
    }
    {
        auto top=cube;
        top.centre.y=.3;top.density*=2;
        BlockRig stack(std::array{cube,top,floorBox});
        stack.advance();
        near(stack.load(0).support,12*9.81);
        near(stack.load(0).carried,8*9.81);
        CHECK(stack.resting());
        top.force.y=-15;
        stack.replace(1,top);
        stack.advance();
        near(stack.load(2).carried,12*9.81+15);
        auto old=stack.checkpoint();
        reject([&]{stack.replace(1,cube);});
        reject([&]{stack.configure({-1});});
        reject([&]{stack.advance(-.01);});
        CHECK(stack.checkpoint()==old && stack.resting());
        auto moved=floorBox;
        moved.centre.y-=1;
        stack.replace(2,moved);
        CHECK(!stack.resting());
        stack.advance();
        CHECK(stack.bodies()[1].centre.y<.3 && stack.load(2).carried==0);
        run(stack,60);
        CHECK(stack.resting());
        near(stack.bodies()[0].centre.y,-.9);
    }
    {
        auto thin=cube;
        thin.size.x=.01;
        Track air{10,.6,.4,10,1.2};
        BlockRig free(std::array{thin},air);
        free.advance();
        CHECK(free.bodies()[0].velocity.x>0);
        BlockRig supported(std::array{thin,floorBox},air);
        supported.advance();
        CHECK(!supported.resting());
        thin.density*=20;
        supported.replace(0,thin);
        supported.advance();
        near(supported.load(0).wind,.5*1.2*1.2*100*.04);
        CHECK(supported.resting());
        thin.fixed=true;
        thin.density=500;
        supported.replace(0,thin);
        supported.advance();
        CHECK(supported.resting() && supported.load(0).wind>0);
        auto diagonal=cube;
        diagonal.centre={-.3,.4,0};diagonal.velocity={120,-120,0};
        BlockRig corner(std::array{diagonal,cube},Track{0,0,0});
        reject([&]{corner.advance();});
        auto fast=cube;
        fast.force.x=1e6;
        BlockRig invalid(std::array{fast});
        auto bytes=invalid.checkpoint();
        reject([&]{invalid.advance();});
        CHECK(bytes==invalid.checkpoint());
    }
}
