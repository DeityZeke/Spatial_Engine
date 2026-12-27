#include "basin_spill.hpp"
#include <source_location>
#include <string>

using namespace spatial;
namespace {
using Result=BasinSpill::Result;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if (!ok) throw std::runtime_error("basin transition failed at "+std::to_string(loc.line()));
}
void near(double a,double b) {check(std::abs(a-b)<1e-10*std::max(1.,std::abs(b)));}
void reject(auto action) {
    try {action();} catch (const std::invalid_argument &) {return;}
    check(false);
}
Liquid water(double kg,double temp=20) {return {kg,kg*WaterPool::specificHeat*temp};}
SpillTank tank(double kg=0) {return {9,1.5,.04,.01,water(kg),kg>0};}
SpillField tray(double kg=0) {
    std::vector<double> floor(64,.3);
    floor[0]=floor[1]=floor[8]=floor[9]=0.;
    return SpillField(8,8,.25,1,floor,tank(kg));
}
Liquid total(const SpillField &field) {
    auto stock=field.tank().water;
    stock.add(field.overflow());
    for (auto &p : field.falling()) stock.add(p.water);
    for (unsigned i=0; i<field.width()*field.depth(); ++i)
        stock.add(field.tile(i).water);
    return stock;
}
void rejected(BasinSpill &owner,Result reason) {
    auto old=owner.checkpoint();
    check(owner.settle().result==reason);
    check(!owner.compact() && !owner.settled() && owner.checkpoint()==old);
}
void cycle() {
    SettledBasin donor({{{0,2,0},{.25,3,.25}}});
    auto batch=water(10);
    donor.pour(batch);
    BasinSpill owner(tray());
    check(owner.settle().result==Result::accepted);
    auto dry=owner.checkpoint();
    reject([&]{owner.feed(donor,11);});
    check(owner.compact() && dry==owner.checkpoint() && donor.inventory().kg==10);
    auto control=tray(4);
    owner.feed(donor,4);
    check(donor.inventory().kg==6 && control.checkpoint()==owner.checkpoint());
    reject([&]{owner.feed(donor,1);}); // no replacement of occupied tank
    check(donor.inventory().kg==6);
    rejected(owner,Result::active);
    for (unsigned i=0; i<200 && !owner.resting(); ++i) {
        if (i==10 || i==12) {
            control.valve(i==12);
            owner.activate().valve(i==12);
            if (i==10) {
                check(!control.falling().empty());
                rejected(owner,Result::active);
            }
        }
        owner.advance();
        control.advance();
        check(owner.checkpoint()==control.checkpoint());
        auto stock=total(control);
        stock.add(donor.inventory());
        near(stock.kg,10);
        near(stock.joules,water(10).joules);
    }
    check(owner.resting() && control.resting());
    auto initial=owner.storageBytes();
    auto report=owner.settle();
    check(report.result==Result::accepted && owner.storageBytes()<initial);
    check(report.maxDepthError>0 && report.maxDepthError<=SpillField::tolerance && report.absoluteKg>0);
    check(owner.settled() && owner.settle().result==Result::unchanged);
    near(owner.settled()->level(),4./(1000*4*.25*.25));
    near(owner.settled()->inventory().kg,4);
    near(owner.settled()->inventory().joules,water(4).joules);
    for (unsigned i=0; i<64; ++i) {
        auto p=owner.tile(i), q=control.tile(i);
        check(p.floor==q.floor && p.water.kg==q.water.kg && p.water.joules==q.water.joules);
    }
    for (unsigned i=0; i<1000; ++i) {
        check(!owner.advance().checked);
        control.advance();
    }
    check(owner.checkpoint()==control.checkpoint());
    BasinSpill restored(SpillField::restore(owner.checkpoint()));
    restored.advance(); // SPL1 requalifies wet support
    owner.advance();
    control.advance();
    check(restored.settle().result==Result::accepted);
    for (int i=0; i<20; ++i) {
        owner.activate();
        check(owner.checkpoint()==control.checkpoint());
        check(owner.settle().result==Result::accepted);
    }
    // An edit exposes another low cell after the compact interval.
    restored.activate().setFloor(2,0);
    owner.activate().setFloor(2,0);
    control.setFloor(2,0);
    for (int i=0; i<100; ++i) {
        owner.advance();
        restored.advance();
        control.advance();
        check(owner.checkpoint()==control.checkpoint() && owner.checkpoint()==restored.checkpoint());
    }
    check(owner.tile(2).water.kg>0);
}
void failures() {
    BasinSpill closed(tray());
    closed.activate().wall(0,1,true);
    closed.advance();
    rejected(closed,Result::wall);
    auto t=tank();
    t.target=0;
    BasinSpill ridge(SpillField(3,1,.25,1,std::array{0.,.4,0.},t));
    rejected(ridge,Result::shape);
    BasinSpill film(tray());
    auto trace=water(.001);
    film.activate().pour(0,trace);
    film.advance();
    rejected(film,Result::boundary);
    BasinSpill temperatures(SpillField(2,1,.25,1,std::array{0.,0.},t));
    auto warm=water(1,50), cold=water(1,10);
    temperatures.activate().pour(0,warm);
    temperatures.activate().pour(1,cold);
    temperatures.advance();
    rejected(temperatures,Result::temperature);
    BasinSpill tiny(SpillField(1,1,.25,1,std::array{0.},t));
    rejected(tiny,Result::storage);

    // Every edge is below tolerance but the whole sloping film exceeds it.
    BasinSpill slope(SpillField(8,1,.25,1,std::array<double,8>{},t));
    for (unsigned i=0; i<8; ++i) {
        auto b=water(1+i*.005);
        slope.activate().pour(i,b);
    }
    slope.advance();
    check(slope.resting());
    rejected(slope,Result::head);
}
void reserve() {
    auto source=tank(2);
    source.open=false;
    SpillField f(4,4,.25,1,std::array<double,16>{},source);
    auto supply=water(5);
    f.pour(0,supply);
    f.setFloor(0,.99);
    f.setFloor(0,0);
    // Refill every tile exactly to avoid thermal or stage differences.
    for (unsigned i=0; i<16; ++i) {
        auto b=water(100);
        f.pour(i,b);
    }
    f.advance();
    check(f.resting() && f.overflow().kg>4);
    BasinSpill owner(f);
    check(owner.settle().result==Result::accepted);
    check(f.checkpoint()==owner.checkpoint());
    owner.activate().valve(true);
    f.valve(true);
    for (int i=0; i<120; ++i) {
        owner.advance();
        f.advance();
        check(owner.checkpoint()==f.checkpoint());
    }
}
} // namespace
int main() {
    cycle();
    failures();
    reserve();
}
