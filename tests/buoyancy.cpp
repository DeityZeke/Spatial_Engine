#include "float_tank.hpp"
#include "checkpoint.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using examples::FloatTank;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("buoyancy check failed at "+std::to_string(loc.line()));
}
void near(double got,double want,std::source_location loc=std::source_location::current()) {
    check(std::abs(got-want)<=1e-9*std::max(1.,std::abs(want)),loc);
}
void reject(auto action,std::source_location loc=std::source_location::current()) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false,loc);
}
Liquid batch(double kg,double c=20) {return {kg,kg*c*WaterPool::specificHeat};}

// Independent oracle. Clip every occupied fragment directly at the
// reported level. Free volume is strictly increasing, so a matching
// inventory also establishes that the solved level is unique.
void audit(const Buoyancy &rig) {
    auto wet=rig.tank();
    wet.hi.y=rig.level();
    double occupied=0;
    auto &stock=rig.stock().solid();
    auto pose=stock.body.pose();
    for(auto [box,source]:stock.fragments)
        occupied+=volume(intersection(wet,pose.bounds(box)));
    near(rig.kg(),stock.inventory().mass);
    near(rig.displacedM3(),occupied);
    near(rig.m3(),volume(wet)-occupied);
    near(rig.liftN(),9810*occupied);
    check(rig.bottom()>=wet.lo.y && wet.hi.y<=rig.tank().hi.y);
}
void settle(Buoyancy &rig) {
    for(unsigned i=0;i<2400 && !rig.resting();++i) {
        rig.advance();
        audit(rig);
    }
    check(rig.resting());
}
constexpr Box basin{{-2,0,-2},{2,4,2}},cube{{0,0,0},{1,1,1}};
MaterialAssembly block(double density,Vec at,SolidGeometry kind=SolidGeometry::boxes) {
    return {kind,5,Rigid{at},{{cube,density,1000,.2,10}},0};
}
}
int main() {
    // A partially immersed cube. Water rises by the mass-equivalent
    // volume divided by 16 m². A dry drop follows the free-fall parabola.
    for(auto kind:{SolidGeometry::boxes,SolidGeometry::grid,SolidGeometry::mesh}) {
        Buoyancy rig(basin,block(400,{0,3,0},kind),batch(32000));
        auto retained=rig.stock().solid().body.snapshot();
        for(int i=0;i<12;++i) rig.advance();
        near(rig.speed(),-9.81*.2);
        near(rig.bottom(),3-9.81*.2*.2/2);
        settle(rig);
        near(rig.draft(),.4);
        near(rig.level(),2.025);
        near(rig.kg(),400);
        near(rig.inventory().joules,batch(32000).joules);
        auto &owner=rig.stock().solid().body;
        auto current=owner.snapshot();
        near(retained->world(5).origin.y,3);
        near(current->world(5).origin.y,rig.bottom());
        check(retained->get(5).geometry==current->get(5).geometry);
        check(owner.journal().affects(owner.journal().revision()-1,5,{Channel::pose}));
        near(*current->obstacles().distance({.5,5,.5},{0,-1,0},5),4-rig.bottom());
        for(int i=0;i<120;++i) rig.advance();
        check(current==owner.snapshot());
        rig.depress(.6);
        near(rig.draft(),1);
        settle(rig);
        near(rig.draft(),.4);
    }
    Buoyancy neutral(basin,block(1000,{0,.75,0}),batch(32000));
    check(neutral.resting());
    neutral.advance();
    near(neutral.bottom(),.75);
    near(neutral.liftN(),9810);

    // Small oscillations retain a constant waterplane and damping
    // coefficient. A finite tank increases stiffness by A/(A-a).
    auto bob=FloatTank{}.rig;
    double eq=bob.bottom();
    bob.depress(.01);
    double omega=std::sqrt(9.81*3.75/1.6875*24/(24-3.75)-1.5*1.5);
    for(int i=0;i<180;++i) {
        bob.advance();
        double t=bob.seconds();
        double analytic=eq-.01*std::exp(-1.5*t)*(std::cos(omega*t)+1.5/omega*std::sin(omega*t));
        check(std::abs(bob.bottom()-analytic)<.00002);
    }

    // A non-rectangular, stepped waterplane on a raised bed. Adding
    // 1/8 m³ traverses two pieces, crossing their join and the rim.
    Box elevated{{0,1,0},{4,5,4}};
    MaterialAssembly shape(SolidGeometry::grid,7,{{0,1,0}},
        {{{{1,0,1},{3,1,3}},1800,400,.2,10},{{{1.5,1,1.5},{2.5,2,2.5}},2000,400,.2,10}},0);
    Buoyancy steps(elevated,shape);
    for(int i=1;i<=512;++i) {
        steps.pour(batch(125,i%2?20:40));
        audit(steps);
        near(steps.m3()+steps.spillM3(),i*.125);
    }
    near(steps.spillM3(),5);
    near(steps.inventory().joules+steps.spill().joules,batch(64000,30).joules);
    check(steps.grounded() && steps.resting());

    FloatTank lab;
    auto &rig=lab.rig;
    check(rig.resting());
    near(rig.level(),1.5703125);
    near(rig.draft(),.45);
    lab.key('D');
    near(rig.displacedM3(),2.8125);
    lab.advance();
    check(rig.speed()>0);
    for(int i=0;i<3;++i) {
        auto old=rig.stock().highWater();
        lab.key('B');
        check(rig.stock().highWater()>old);
        settle(rig);
        near(rig.kg(),1687.5+(i+1)*613.28125);
        if(i==0) near(rig.draft(),2.30078125/3.75);
        if(i==1) near(rig.draft(),.75+(2.9140625-2.8125)/.625);
        check(rig.grounded()==(i==2));
    }
    lab.key('B');
    check(lab.ballast()==3);
    near(rig.displacedM3(),3.046875);
    check(rig.liftN()<rig.kg()*9.81);
    lab.key('X');
    lab.advance();
    check(rig.speed()>0 && !rig.grounded());
    auto resume=FloatTank::restore(lab.checkpoint());
    for(int i=0;i<600;++i) {
        if(i==45) {lab.key('D'); resume.key('D');}
        lab.advance();
        resume.advance();
    }
    check(lab.checkpoint()==resume.checkpoint());
    for(int i=0;i<10;++i) lab.key('R');
    settle(rig);
    check(rig.grounded() && !rig.m3() && !rig.liftN());
    for(int i=0;i<9;++i) lab.key('A');
    settle(rig);
    check(!rig.grounded());
    for(int i=0;i<9;++i) lab.key('A');
    settle(rig);
    lab.key('D');
    settle(rig);
    near(rig.m3()+rig.spillM3(),72);
    near(rig.inventory().joules+rig.spill().joules,batch(72000,12).joules);
    check(rig.spillM3()>2.9);
    auto before=lab.checkpoint();
    reject([&]{rig.drain(rig.inventory().kg+1);});
    reject([&]{rig.pour({-1,0});});
    reject([&]{rig.depress(-1);});
    reject([&]{rig.replace(rig.stock());});
    check(before==lab.checkpoint());
    before.back()^=1;
    reject([&]{FloatTank::restore(before);});
    // Correct checksums alone do not authorize a different fixture.
    auto record=MaterialCheckpoint::decode(FloatTank{}.rig.checkpoint());
    record.material.cut({{0,0,0},{.5,.5,.5}},2);
    reject([&]{Buoyancy::restore(record.encode());});
    record.material.reattach();
    auto rebuilt=Buoyancy::restore(record.encode());
    records::Writer w;
    w.put(0x31544c46);
    auto state=rebuilt.checkpoint();
    w.data.insert(w.data.end(),state.begin(),state.end());
    records::seal(w);
    reject([&]{FloatTank::restore(w.data);});
    record.application[4+6*8+7]=0x7f; // corrupt BOY1 vertical velocity to +infinity
    record.application[4+6*8+6]=0xf0;
    reject([&]{Buoyancy::restore(record.encode());});
    reject([&]{Buoyancy(basin,block(500,{1,1,0}));}); // touches wall
    reject([&]{Buoyancy(basin,block(500,{0,-.1,0}));});
    auto cut=block(500,{0,1,0});
    cut.cut({{0,0,0},{.5,1,1}},6);
    reject([&]{Buoyancy(basin,cut);});
    auto tilted=block(500,{0,1,0});
    tilted.place(5,Rigid::rotation({0,0,1},.4,{0,1,0}));
    reject([&]{Buoyancy(basin,tilted);});
}
