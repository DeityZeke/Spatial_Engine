#include "water_line.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("water line at "+std::to_string(loc.line()));
}
void near(double a,double b,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<=1e-9*std::max(1.,std::abs(b)),loc);
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Liquid water(double kg,double c) {return {kg,kg*4180*c};}
Liquid total(const WaterLine &line) {
    auto sum=line.inventory();
    for(auto i:{0,1}) sum.add(line.tank(i).water);
    return sum;
}
void inventory() {
    Bore bore{10,.10,.005};
    double kg=2.5*10*std::numbers::pi;
    PipeTank t{.25,250,water(125,20)};
    auto liquid=water(kg,66);
    WaterLine line(bore,t,t,{liquid});
    near(line.inventory().kg,78.53981633974483);
    line.control(1,0);
    check(!line.rate() && line.advance(3600).signedKg==0);
    Liquid collector=water(1,4);
    auto before=line.checkpoint();
    reject([&]{line.rupture(collector,150);});
    reject([&]{line.control(2,1);});
    reject([&]{line.advance(-1);});
    check(line.checkpoint()==before);
    line.control(0,.5);
    before=line.checkpoint();
    reject([&]{line.rupture(collector,79);});
    check(line.checkpoint()==before && collector.kg==1);
    line.rupture(collector,80);
    near(collector.kg,1+kg);
    near(collector.joules,liquid.joules+4180*4);
    check(line.broken() && line.rate()==0 && !line.inventory().kg);
    near(total(line).kg,250);
    reject([&]{line.control(.5,0);});
    reject([&]{line.rupture(collector,500);});
    check(WaterLine::restore(line.checkpoint()).broken());
    reject([&]{WaterLine bad(bore,t,t,{water(kg*.9,66)});});
    reject([&]{WaterLine bad(bore,t,t,{});});
}
void equalize() {
    Bore bore{2,.1,.003};
    WaterLine a(bore,{.25,250,water(200,50)},{.5,500,water(100,10)},{water(bore.capacityKg(),20)});
    a.control(.75,0);
    double rate=a.rate();
    auto original=total(a);
    double loss=0;
    auto b=a;
    for(int i=1;i<=600;++i) {
        // Head falls as the square of the remaining time to balance.
        double root=std::max(0.,std::sqrt(.6)-3*.75*.003*std::sqrt(19.62)*(i*.05));
        double kg=1000*(.6-root*root)/6;
        auto q=a.advance(.05);
        check(q.signedKg>=0 && q.headLossJ>=0 && !q.pressureWorkJ);
        loss+=q.headLossJ;
        near(a.head(),root*root);
        near(a.tank(1).water.kg,100+kg);
        check(a.rate()<=rate && a.rate()>=0);
        rate=a.rate();
        near(total(a).kg,original.kg);
        near(total(a).joules,original.joules);
    }
    check(!a.rate() && !a.advance(100).signedKg);
    near(loss,100*9.81*.3);
    near(a.tank(0).level(),.4);
    near(b.advance(30).signedKg,100);
    near(a.inventory().joules,b.inventory().joules);
    near(a.tank(1).water.joules,b.tank(1).water.joules);
    b.control(.75,-.2);
    check(b.rate()<0 && b.advance(1).signedKg<0);
}
void pulse() {
    // Regulated finite stores, 1 kg/s, 4 kg of resident water.
    Bore bore{.004/(std::numbers::pi*.0025),.10,.001};
    PipeTank left{0,30,water(15,14)},right{0,30,water(5,14)};
    double pressure=1./19.62;
    WaterLine line(bore,left,right,{water(4,66)});
    line.control(1,pressure);
    auto start=total(line);
    for(int i=1;i<=4;++i) {
        near(line.rate(),1);
        auto q=line.advance(1);
        near(q.delivered.joules,water(1,66).joules);
        near(q.pressureWorkJ,q.headLossJ);
        check(line.contents().size()<=2);
    }
    near(line.advance(1).delivered.joules,water(1,14).joules);
    auto q=line.advance(50);
    near(q.signedKg,10);
    check(!line.rate() && !line.tank(0).water.kg);
    near(total(line).joules,start.joules);
    WaterLine rev(bore,left,right,{water(1,14),water(1,66),water(2,14)});
    rev.control(1,pressure);
    rev.advance(.5);
    auto bytes=rev.checkpoint();
    auto replay=WaterLine::restore(bytes);
    for(auto p:{&rev,&replay}) {
        p->control(0,-pressure);
        near(p->advance(40).signedKg,0);
        p->control(1,-pressure);
        near(p->advance(1.5).delivered.joules,water(1.5,14).joules);
        near(p->advance(1).delivered.joules,water(1,66).joules);
        near(total(*p).joules,water(23,14).joules+water(1,66).joules);
    }
    check(rev.checkpoint()==replay.checkpoint());
    bytes[70]^=1;
    reject([&]{WaterLine::restore(bytes);});
    bytes.pop_back();
    reject([&]{WaterLine::restore(bytes);});
    right.capacityKg=5.75;
    WaterLine full(bore,left,right,{water(4,17)});
    full.control(1,pressure);
    near(full.advance(2).signedKg,.75);
    check(!full.rate() && full.tank(1).water.kg==5.75);
}
}
int main() {inventory();equalize();pulse();}
