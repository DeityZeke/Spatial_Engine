#include "spill.hpp"
#include <limits>
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok, std::source_location loc = std::source_location::current()) {
    if (!ok)
        throw std::runtime_error("finite spill check failed at " + std::to_string(loc.line()));
}
void near(double a, double b, std::source_location loc = std::source_location::current()) {
    check(std::abs(a - b) <= 1e-10 * std::max(1.,std::abs(b)),loc);
}
Liquid water(double kg, double degrees = 20) {
    return {kg,kg * WaterPool::specificHeat * degrees};
}
void reject(auto f) {
    try { f(); } catch (const std::invalid_argument &) { return; }
    check(false);
}
SpillTank source(double kg = 4) {
    return {0,1.5,.04,.01,water(kg),true};
}
void audit(const SpillField &field, Liquid expected) {
    auto total = field.tank().water;
    total.add(field.overflow());
    for (auto &p : field.falling())
        total.add(p.water);
    for (unsigned i = 0; i < field.width()*field.depth(); ++i) {
        total.add(field.tile(i).water);
        check(field.level(i) <= field.rim()+1e-12);
    }
    near(total.kg,expected.kg);
    near(total.joules,expected.joules);
}
unsigned arrival(double drop) {
    return unsigned(std::ceil(60 * std::sqrt(2*drop/9.81)));
}
void discharge() {
    // A vented cylinder draining into one partly filled well. Integrate
    // dh/dt = -(opening/area) * sqrt(2gh) independently of the solver.
    SpillField f(1,1,.1,.2,std::array{.05},source());
    auto initial = water(.5);
    f.pour(0,initial);
    near(initial.kg,0);
    const unsigned first = arrival(1.5-.1);
    double inFlight = 0;
    for (unsigned t = 1; t <= 180; ++t) {
        auto q = f.advance();
        double root = std::max(0.,std::sqrt(.1)-.5*.25*std::sqrt(2*9.81)*t/60);
        near(f.tank().water.kg,40*root*root);
        inFlight += q.releasedKg-q.landedKg;
        double cargo = 0;
        for (auto &p : f.falling()) {
            near(p.height(1.5),1.5-.5*9.81*std::pow(p.age/60.,2));
            cargo += p.water.kg;
        }
        near(cargo,inFlight);
        if (t < first)
            check(q.landings == 0 && f.tile(0).water.kg == .5);
        if (t == first)
            check(q.landings == 1 && q.landedKg > 0 && f.tile(0).water.kg > .5);
        audit(f,water(4.5));
    }
    check(f.resting() && f.tank().water.kg == 0 && f.falling().empty());
    near(f.tile(0).water.kg,1.5);
    near(f.overflow().kg,3);
    near(f.overflow().joules,water(3).joules);

    // The head-to-mass round trip used to leave a sub-ULP final packet
    // for this ordinary aperture. The tank should empty on the analytical
    // last tick, and the last arrival must still be creditable.
    SpillTank t{0,1.,.03,.003,water(2),true};
    SpillField last(1,1,.25,.5,std::array{0.},t);
    unsigned exhausted = unsigned(std::ceil(60 * 2*t.area/t.opening *
                                          std::sqrt(2./(1000*t.area*2*9.81))));
    for (unsigned i = 1; i <= 150; ++i) {
        last.advance();
        check((last.tank().water.kg == 0) == (i >= exhausted));
        audit(last,t.water);
    }
    check(last.resting());
    near(last.tile(0).water.kg,2);
}
void flight() {
    SpillField f(2,1,.25,1.,std::array{0.,0.},source());
    f.wall(0,1,true);
    auto a = f.advance();
    f.aim(1);
    auto b = f.advance();
    f.valve(false);
    check(f.falling().size() == 2 && !f.resting());
    check(f.falling()[0].target == 0 && f.falling()[1].target == 1);
    // Raise only the first landing site after release.
    f.setFloor(0,.5);
    auto bytes = f.checkpoint();
    auto replay = SpillField::restore(bytes);
    check(replay.checkpoint() == bytes);
    for (unsigned t = 3; t <= 45; ++t) {
        if (t == 26) {
            auto prior = f.checkpoint();
            reject([&]{f.setFloor(0,.9);}); // the packet is now below this floor
            check(f.checkpoint() == prior);
        }
        auto q = f.advance();
        replay.advance();
        check(replay.checkpoint() == f.checkpoint());
        bool one = t == arrival(1.), two = t == 1+arrival(1.5);
        near(q.landedKg,one ? a.releasedKg : two ? b.releasedKg : 0.);
        audit(f,water(4));
    }
    near(f.tile(0).water.kg,a.releasedKg);
    near(f.tile(1).water.kg,b.releasedKg);
    check(f.resting() && f.falling().empty());
    f.valve(true);
    check(!f.resting() && f.advance().releasedKg > 0);
    bytes.back() ^= 1;
    reject([&]{ SpillField::restore(bytes); });
    bytes.resize(7);
    reject([&]{ SpillField::restore(bytes); });
}
void ridge() {
    // S-08. Equal square metres on either side of a 100 mm crest.
    // Both depressions already hold water at independent levels.
    SpillField f(3,1,1,.5,std::array{0.,.1,0.},source(0));
    auto left=water(100),right=water(25);
    f.pour(0,left);
    f.pour(2,right);
    check(f.advance().transfers==0 && f.resting());
    near(f.level(0),.1);
    near(f.level(2),.025);
    auto extra=water(20);
    f.pour(0,extra);
    check(f.advance().transfers==1);
    near(f.tile(1).water.kg,4);
    near(f.tile(2).water.kg,25);
    for(int i=0;i<120 && !f.resting();++i) {
        f.advance();
        audit(f,water(145));
    }
    check(f.resting() && f.tile(1).water.kg==0);
    check(std::abs(f.level(0)-.1)<=SpillField::tolerance);
    check(std::abs(f.level(2)-.045)<=SpillField::tolerance);
    near(f.overflow().kg,0);
}
void spreading() {
    SpillField f(3,3,1,1,std::array<double,9>{},source(0));
    auto inlet = water(100,70);
    f.pour(4,inlet);
    near(inlet.kg,0);
    f.wall(4,7,true);
    check(f.blocked(7,4) && f.blocked(4,7));
    auto q = f.advance();
    check(q.transfers == 3);
    near(f.tile(4).water.kg,40);
    for (unsigned i : {1,3,5})
        near(f.tile(i).water.kg,20);
    for (unsigned i : {0,2,6,7,8})
        near(f.tile(i).water.kg,0); // no diagonal or two-hop transfer
    audit(f,water(100,70));

    // Four individually steep drops compete for the same small batch.
    std::array<double,9> raised{};
    raised[4] = .5;
    SpillField mesa(3,3,1,1,raised,source(0));
    auto drop = water(1);
    mesa.pour(4,drop);
    mesa.advance();
    near(mesa.tile(4).water.kg,0);
    for (unsigned i : {1,3,5,7})
        near(mesa.tile(i).water.kg,.25);
    audit(mesa,water(1));
}
void gate() {
    SpillField f(6,1,.25,.5,std::array{.2,.2,.05,.05,.1,.1},source());
    f.wall(1,2,true);
    for (int i = 0; i < 240; ++i) {
        auto q = f.advance();
        if (i + 1 == int(arrival(1.3))) {
            check(q.landedKg > 0);
            near(f.tile(1).water.kg,0); // first landing spreads on next tick
        }
        check(f.tile(2).water.kg == 0);
        audit(f,water(4));
    }
    check(f.resting());
    auto resting = SpillField::restore(f.checkpoint());
    for (int i = 0; i < 30; ++i) {
        check(f.advance().checked == 0);
        resting.advance();
        check(f.checkpoint() == resting.checkpoint());
    }
    f.wall(2,1,false);
    check(!f.resting() && f.advance().transfers > 0);
    for (int i = 0; i < 240; ++i) {
        f.advance();
        audit(f,water(4));
    }
    check(f.resting());
    // The flat high shelf may retain at most a tolerance-thick film on
    // the non-edge tile once its neighbour drains over the drop.
    double film = f.tile(0).water.kg;
    check(film <= 1000*.25*.25*SpillField::tolerance);
    near(f.tile(2).water.kg + f.tile(3).water.kg + film,4);
    check(std::abs(f.level(2)-f.level(3)) <= SpillField::tolerance);
    f.setFloor(4,0); // even a dry neighbour may expose a lower path
    check(!f.resting());
    f.advance();
    check(f.tile(4).water.kg > 0);
    audit(f,water(4));
}
void edits() {
    auto closed = source();
    closed.opening = 0;
    SpillField f(2,2,.1,.5,std::array<double,4>{},closed);
    auto inlet = water(6,60);
    f.pour(0,inlet);
    near(inlet.kg,1);
    f.setFloor(0,.3);
    near(f.tile(0).water.kg,2);
    near(f.overflow().kg,3);
    near(f.overflow().joules,water(3,60).joules);
    f.setFloor(0,0);
    near(f.tile(0).water.kg,2);
    auto before = f.checkpoint();
    auto nan = std::numeric_limits<double>::quiet_NaN();
    reject([&]{ f.wall(0,3,true); });
    reject([&]{ f.wall(1,2,true); }); // row wrap
    reject([&]{ f.aim(4); });
    reject([&]{ f.setFloor(0,nan); });
    reject([&]{ f.setFloor(0,.6); });
    auto bad = Liquid{1,nan};
    reject([&]{ f.pour(0,bad); });
    check(f.checkpoint() == before);
    for (int i = 0; i < 100; ++i)
        check(f.advance().releasedKg == 0);
    check(f.resting() && f.falling().empty());
    auto total = water(4);
    total.add(water(5,60));
    audit(f,total);
    reject([&]{ SpillField(2,1,.1,1,std::array{0.},closed); });
    reject([&]{ SpillField(1,1,.001,1,std::array{0.},closed); });
    reject([&]{ SpillField(1,1,.1,2,std::array{0.},closed); });
}
void sweepControl() {
    // Deliberately stagger changes while pockets are still settling.
    constexpr unsigned w = 9, d = 6;
    std::array<double,w*d> bed{};
    for (unsigned i = 0; i < bed.size(); ++i)
        bed[i] = .025 * ((i % w + 2*(i / w)) % 4);
    SpillField active(w,d,.125,.4,bed,source(12));
    SpillField sweep = active;
    Liquid expected = water(12);
    for (unsigned t = 0; t < 700; ++t) {
        for (auto f : {&active,&sweep}) {
            if (t == 0 || t == 150)
                for (unsigned row = 0; row < d; ++row)
                    f->wall(row*w+3,row*w+4,t == 0);
            if (t == 20)
                f->aim(w*(d-1)+8);
            if (t == 45 || t == 80)
                f->valve(t == 80);
            if (t == 100) {
                auto add = water(1.25,73);
                f->pour(12,add);
                near(add.kg,0);
            }
            if (t == 260 || t == 300)
                f->setFloor(0,t == 260 ? .39 : .0);
        }
        if (t == 100)
            expected.add(water(1.25,73));
        if (t == 17 || t == 101 || t == 225 || t == 520)
            active = SpillField::restore(active.checkpoint());
        auto a = active.advance();
        auto b = sweep.advance(true);
        check(a.checked <= b.checked && b.checked == bed.size());
        check(a.transfers == b.transfers && a.landings == b.landings && a.changed == b.changed);
        check(active.checkpoint() == sweep.checkpoint());
        audit(active,expected);
    }
    check(active.resting() && active.tank().water.kg == 0);
}
} // namespace

int main() {
    discharge();
    flight();
    spreading();
    ridge();
    gate();
    edits();
    sweepControl();
}
