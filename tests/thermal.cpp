#include "thermal.hpp"
#include "water.hpp"
#include <iostream>
#include <chrono>

using namespace spatial;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (false)
namespace {
constexpr DomainId stone = 641;
constexpr Box solid{{-8, -8, -8}, {8, 8, 8}}, corner{{7, 7, -8}, {8, 8, -7}};
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point t) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
}
auto place(Revision rev, Rigid pose, std::shared_ptr<const Obstacles> index) {
    std::array d{Domain{stone, 0, pose, index}};
    return std::make_shared<const Domains>(rev, d);
}
auto grid(Box b) {
    Scene scene;
    gridBox(scene, b, 8, 0);
    return std::make_shared<const Obstacles>(scene);
}
ThermalBody body(Box b) {
    return {stone, place(1, {}, grid(b)), {{b, 1, 1000, 30, 20}}, 20};
}
double sample(const ThermalBody &s, Vec p) {
    auto *r = s.field().sample(p);
    CHECK(r);
    return s.degrees(r->value);
}
void reject(auto run) {
    try {
        run();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("expected rejection");
}
void surfaceLayers() {
    auto b=body({{0,0,0},{1,1,1}});
    ThermalStencil unsplit(b);
    reject([&]{b.layers(-1,.25);});
    reject([&]{b.layers(1,0);});
    b.layers(2,.25);
    CHECK(!unsplit.matches(b) && !b.budget().stored && b.field().regions.size()==3);
    reject([&]{b.exchange(unsplit,{},.1);});
    ThermalStencil plan(b);
    double area=0;
    for(auto &face:plan.faces()) area+=face.patch.area();
    CHECK(area==6);
    auto snapshot=b.field();
    // Three media including two touching the same layer. All read the same time level.
    std::array films{Film{0,10,40},Film{0,5,0},Film{2,20,10}};
    auto heat=b.exchange(plan,films,.25);
    CHECK(heat==std::vector<double>({-50,25,50}) && b.budget().exported==25 &&
          b.budget().stored==-25 && snapshot.regions[0].value.joules==0);
    CHECK(sample(b,{.5,.5,.125})==20.1 && sample(b,{.5,.5,.875})==19.8);
    auto reference=b;
    // 30 W/mK * 1 m2 / 0.375 m between layer centres.
    b.exchange(plan,{},.25);
    CHECK(std::abs(b.field().regions[0].value.joules-23)<1e-10);
    reference.advance({.25});
    for(int i=0;i<3;++i)
        CHECK(b.field().regions[i].value.joules==reference.field().regions[i].value.joules);
    for(auto bad:{Film{3,1,0},Film{1,-1,10},Film{1,1,-300},Film{0,1e6,10}}) {
        std::array invalid{films[0],bad};
        reject([&]{b.exchange(plan,invalid,.25);});
        CHECK(b.budget().exported==25 && b.field().regions[0].value.joules==reference.field().regions[0].value.joules);
    }
}
void moistureExchange() {
    using M = Moisture;
    CHECK(std::abs(M::saturation(20) - .01728) < .00005);
    M::Boundary b{10, 20, 20, .5, 1, 10000, 1, 1};
    auto air = M::initial(10, 20, .75, b.capacity);
    CHECK(air.relative(10, 30) < air.relative(10, 20));
    double initial = air.vapourKg, energy = air.vapourJ + air.surfaceJ;
    auto balance = [&] { return air.vapourJ + air.surfaceJ + air.netOutJ; };
    double returned = air.advance(b, 1, 0, 0);
    CHECK(std::abs(air.relative(10, 20) - .725) < 1e-12);
    CHECK(!air.filmKg && std::abs(air.vapourKg + air.netOutKg - initial) < 1e-12);
    CHECK(std::abs(balance() + returned - energy) < 1e-8);
    b.exchange = 0;
    air.surfaceJ = b.capacity * 5;
    energy = balance();
    auto dry = air;
    dry.vapourKg = dry.vapourJ = 0;
    dry.advance(b, 1, 0, 0);
    returned = air.advance(b, 1, 0, 0);
    CHECK(air.filmKg > 0 && air.surfaceC(b.capacity) > dry.surfaceC(b.capacity));
    CHECK(std::abs(air.vapourKg + air.filmKg + air.netOutKg - initial) < 1e-12);
    CHECK(std::abs(balance() + returned - energy) < 1e-8);
    CHECK(std::abs(air.surfaceJ - dry.surfaceJ -
                   air.filmKg * (WaterPool::latent + 20 * WaterPool::specificHeat)) < 1e-8);
    b.exchange = 10;
    b.outsideRH = 0;
    returned += air.advance(b, 1, 0, 0);
    CHECK(!air.filmKg && air.vapourKg > 0);
    CHECK(std::abs(balance() + returned - energy) < 1e-8);
    double before = balance();
    reject([&] { air.advance(b, 2, 0, 0); });
    reject([&] { air.advance(b, 1, 1, 1); });
    CHECK(balance() == before);
}
void hydraulics() {
    // Fixed head. 10 mm diameter opening under 0.8 m of water.
    double area = .000025 * std::acos(-1.);
    double q = hydraulicVolume(.8, 0, .62 * area, 9.81, 1);
    CHECK(std::abs(q - .00019292) < 1e-7);
    CHECK(hydraulicVolume(0, 1, area, 9.81, 10) == 0);
    CHECK(hydraulicVolume(-.8, 0, .62 * area, 9.81, 1) == -q);
    CHECK(hydraulicVolume(1, 1, area, 0, 1) == 0);
    CHECK(hydraulicVolume(1, 1, 0, 9.81, 1) == 0);
    // Ideal vented sections of 1 and 2 m². Start at 3 and 0 m.
    double a = 3, b = 0, last = 3;
    for (int i = 0; i < 100; ++i) {
        double dv = hydraulicVolume(a-b, 1.5, .01, 9.81, 1);
        CHECK(dv >= 0 && dv <= last);
        a -= dv;
        b += dv/2;
        last = dv;
        CHECK(a >= b && std::abs(a + 2*b - 3) < 1e-12);
    }
    CHECK(std::abs(a-1) < 1e-12 && a == b);
    WaterPool pool;
    UprightVessel donor{1, {{0,0,0},{1,2,1}}, pool};
    std::array ports{HydraulicOutlet{.001,.5}, HydraulicOutlet{.002,.75}};
    discharge(donor, .25, ports, 9.81, 1);
    CHECK(!ports[0].released.kg);
    pool.pour(1250, 35);
    auto copy = pool;
    discharge(donor, .25, ports, 2, 250);
    // sqrt(h) = 1 - .002*t, giving 0.25 m of head after 250 seconds.
    CHECK(pool.kg == 500 && ports[0].released.kg == 187.5 && ports[1].released.kg == 562.5);
    CHECK(ports[0].released.joules + ports[1].released.joules + pool.joules == copy.joules);
    std::array combined{HydraulicOutlet{.002,1}};
    for (int i = 0; i < 250; ++i)
        discharge({2,donor.inside,copy}, .25, combined, 2, 1);
    CHECK(std::abs(copy.kg - pool.kg) < 1e-9);
    ports[1].area = -1;
    reject([&] { discharge(donor, .25, ports, 2, 1); });
    CHECK(pool.kg == 500 && ports[0].released.kg == 187.5);
    discharge(donor, .25, combined, 2, 1000);
    CHECK(pool.kg == 250 && pool.degrees() == 35);
    discharge(donor, .25, combined, 2, 1);
    CHECK(!combined[0].released.kg);
    reject([&] { transferWater(pool, pool, 500); });
    CHECK(pool.kg == 250);
}
void containment() {
    WaterPool lower, upper;
    Box opening{{0, 0, 0}, {.125, .0625, .125}};
    std::array vessels{UprightVessel{7, opening, lower}, UprightVessel{4, opening, upper}};
    Vec source{0, .25, 0};
    Liquid drop{.25, .25 * 40 * WaterPool::specificHeat};
    CHECK(fall(source, drop, vessels).receiver == 4);
    CHECK(!lower.kg && upper.kg == .25 && vessels[1].level() == .016);
    vessels[0].inside.hi.y = .125;
    CHECK(fall(source, drop, vessels).receiver == 7);
    CHECK(fall({0, .1, 0}, drop, vessels).receiver == 4);
    auto miss = fall({.125, .25, 0}, drop, vessels);
    CHECK(!miss.receiver && miss.excess.joules == drop.joules);
    auto spill = fall(source, {2, 0}, vessels);
    CHECK(spill.receiver == 7 && lower.kg == vessels[0].capacity());
    CHECK(spill.excess.kg == 2.25 - lower.kg && !spill.excess.joules && upper.kg == .5);
    CHECK(fall(source, drop, vessels).excess.kg == .25 && upper.kg == .5);
    auto portion = upper.withdraw(.125);
    CHECK(portion.joules == drop.joules / 2 && upper.degrees() == 40);
    vessels[1].id = 7;
    reject([&] { fall(source, drop, vessels); });
    reject([&] { upper.withdraw(.5); });
    reject([&] { upper.receive({.1, -1}, .5); });
    CHECK(upper.kg == .375);
    auto film = Moisture::initial(10, 20, .5, 1000);
    film.filmKg = .5;
    film.surfaceJ += 20 * .5 * WaterPool::specificHeat;
    auto initial = film.surfaceJ;
    auto flow = film.drain(1000, .25, .5);
    CHECK(flow.kg == .125 && film.filmKg == .375 && film.surfaceC(1000) == 20);
    CHECK(film.surfaceJ + flow.joules == initial);
}
void waterAndResistance() {
    Box left{{0, 0, 0}, {1, 2, 1}}, right{{1, 0, 0}, {2, 2, 1}};
    CHECK(faceConductance(left, right, 2, 2) == 4);
    CHECK(faceConductance(left, right, 2, 2, .5) == 2);
    CHECK(faceConductance(right, left, 2, 2, .5) == 2);
    reject([&] { faceConductance(left, right, 2, 2, -.1); });
    WaterPool pool;
    CHECK(!pool.exchange(123, 1).acceptedJ);
    pool.pour(.25, 20);
    CHECK(pool.joules == 20900);
    CHECK(pool.exchange(83600, 0).acceptedJ == 83600 && pool.degrees() == 100);
    auto half = pool.exchange(282125, 0);
    CHECK(half.boiledKg == .125 && pool.kg == .125 && pool.degrees() == 100);
    CHECK(pool.exportedJ == 334375);
    auto rest = pool.exchange(1e6, 0);
    CHECK(rest.acceptedJ == 282125 && rest.boiledKg == .125);
    CHECK(!pool.kg && !pool.joules && pool.exportedJ == 668750 && pool.exportedKg == .25);
    pool.pour(.25, 20);
    double start = pool.joules + pool.exportedJ;
    auto cooling = pool.exchange(0, .001);
    CHECK(cooling.evaporatedKg == .001 && !cooling.boiledKg && pool.degrees() < 20);
    CHECK(std::abs(pool.joules + pool.exportedJ - start) < 1e-8);
    double liquid = pool.kg;
    reject([&] { pool.pour(.1, 101); });
    reject([&] { pool.exchange(100, -.1); });
    CHECK(pool.kg == liquid);
    pool.exchange(-1e9, 1);
    CHECK(!pool.joules && pool.kg == liquid);
}
void phases() {
    constexpr Box unit{{0, 0, 0}, {1, 1, 1}};
    ThermalMaterial m{unit, 2, 100, 0, 10, {50, 10000}};
    auto make = [&](double reference = 0.) {
        return ThermalBody(stone, place(1, {}, grid(unit)), {m}, reference);
    };
    for (double reference : {0., 50., 80.}) {
        auto s = make(reference);
        auto check = [&](double t, double liquid) {
            auto state = s.state(s.field().regions.front().value);
            CHECK(std::abs(state.degrees - t) < 1e-10 && std::abs(state.liquid - liquid) < 1e-10 &&
                  s.budget().balanced());
        };
        check(10, 0);
        s.advance({2, 4000, unit});
        check(50, 0);
        s.advance({1, 5000, unit});
        check(50, .25);
        s.advance({1, 15000, unit});
        check(50, 1);
        s.advance({1, 6000, unit});
        check(80, 1);
        s.advance({1, 0, {}, 0, 1, 0});
        check(50, .5);
        s.advance({1, 0, {}, 0, 1, 0});
        check(50, 0);
        s.advance({1, 0, {}, 0, 1, 10});
        check(10, 0);
        s.advance({1, 34000, unit});
        check(80, 1);
        auto before = s.budget().stored;
        reject([&] { s.advance({2, 0, {}, 0, 1, 0}); });
        CHECK(s.budget().stored == before);
    }
    // Equal temperature on a plateau does not imply equal phase fraction.
    auto s = make();
    s.advance({1, 8000, unit});
    s.advance({1, 5000, {{0, 0, 0}, {.5, 1, 1}}, .5});
    auto count = s.field().regions.size();
    CHECK(count > 1);
    s.compact();
    CHECK(s.field().regions.size() == count && s.budget().balanced());
    m.phase.latentJPerKg = -1;
    reject([&] { make(); });
}
void materials() {
    constexpr Box a{{0, 0, 0}, {1, 1, 1}}, b{{1, 0, 0}, {1.5, 1, 1}};
    Scene scene;
    meshBox(scene, a, 1, 0);
    meshBox(scene, b, 2, 0);
    auto frames = place(1, {}, std::make_shared<const Obstacles>(scene));
    ThermalMaterial left{a, 2, 10, 2, 60}, right{b, 5, 10, 4, 20};
    ThermalBody s(stone, frames, {left, right}, 20);
    CHECK(s.budget().initial == 800);
    s.refine(b, .5);
    CHECK(s.field().regions.size() == 5);
    CHECK(!s.journal().affects(1, stone, {Channel::temperature, Channel::geometry}));
    CHECK(s.journal().affects(1, stone, {Channel::representation}));
    s.advance({.1});
    // Four quarter-area faces. 40 K across 0.5/2 + 0.25/4 m² K/W.
    CHECK(std::abs(sample(s, {.5, .5, .5}) - (60 - 12.8 / 20)) < 1e-12);
    CHECK(std::abs(sample(s, {1.25, .5, .5}) - (20 + 12.8 / 25)) < 1e-12);
    CHECK(std::abs(s.budget().residual()) < 1e-10);
    s.compact();
    CHECK(s.field().regions.size() == 2);
    right.initial = 60;
    ThermalBody equal(stone, frames, {left, right}, 20);
    equal.advance({.1});
    equal.compact(.1);
    CHECK(equal.field().regions.size() == 2 && equal.budget().stored == 1800);
    // A shaped support declared as two filled boxes, including an empty notch.
    right.support.hi.y = .5;
    Scene partial;
    meshBox(partial, a, 1, 0);
    meshBox(partial, right.support, 2, 0);
    auto shape = place(1, {}, std::make_shared<const Obstacles>(partial));
    ThermalBody clipped(stone, shape, {left, right}, 20);
    CHECK(clipped.budget().stored == 1300 && !clipped.field().sample({1.3, .75, .5}));
    reject([&] { clipped.advance({1, 10, {{1, .6, 0}, {1.5, 1, 1}}, .25}); });
    reject([&] { ThermalBody bad(stone, shape, {left, left}, 20); });
    CHECK(clipped.budget().stored == 1300 && clipped.journal().revision() == 1);
}
void recovery() {
    auto s = body(solid);
    auto first = s;
    auto shortPulse = s;
    shortPulse.advance({.2, 8000, corner, .25});
    CHECK(shortPulse.budget().stored == 1600);
    auto pulseRevision = shortPulse.field().revision;
    auto *hot = shortPulse.field().sample({7.5, 7.5, -7.5});
    CHECK(hot && spanOf(hot->support) == .25);
    CHECK(shortPulse.field().sample({7.5001, 7.5001, -7.4999}) == hot);
    CHECK(shortPulse.field().revision == pulseRevision);
    CHECK(!shortPulse.journal().affects(1, stone,
                                        {Channel::geometry, Channel::permeability, Channel::appearance}));
    auto bath = s;
    bath.advance({.5, 0, {}, 0, .5, 16});
    CHECK(sample(bath, {}) == 19 && bath.budget().exported == 4096000 && bath.budget().residual() == 0);
    s.advance({.1});
    CHECK(s.field().regions.size() == 1 && s.journal().revision() == 1);
    s.refine(corner, .25);
    auto n = s.field().regions.size();
    CHECK(n > 64 && s.field().active() == 0);
    auto v = s.journal().revision();
    s.compact();
    CHECK(s.field().regions.size() == 1 && !s.journal().affects(v, stone, {Channel::temperature}));
    s.advance({.1, 100, corner, .25});
    auto previous = s;
    auto rev = s.journal().revision();
    CHECK(s.budget().stored == 10 && sample(s, {7.5, 7.5, -7.5}) == 20.01);
    CHECK(s.compact(.001) == 0 && s.journal().revision() == rev);
    CHECK(std::abs(s.compact(.02) - .01) < 1e-12);
    CHECK(s.journal().affects(rev, stone, {Channel::temperature}) && s.field().regions.size() == 1);
    CHECK(std::abs(sample(s, {}) - 20 - 10. / 4096000) < 1e-12);
    CHECK(first.budget().stored == 0 && previous.field().regions.size() > 64);
    s.refine(corner, .25);
    CHECK(sample(s, {7.5, 7.5, -7.5}) == sample(s, {}));
    auto saved = s.field().regions.data();
    rev = s.journal().revision();
    reject([&] { s.advance({10, 100, corner, .125}); });
    reject([&] { s.refine(solid, .01); });
    reject([&] { s.advance({.1, 100, {{9, 9, 9}, {10, 10, 10}}, .25}); });
    reject([&] { s.place(place(2, {}, grid({{0, 0, 0}, {1, 1, 1}}))); });
    reject([&] { s.place(first.snapshot()); });
    CHECK(s.field().regions.data() == saved && s.journal().revision() == rev && s.budget().stored == 10);
}
// Independent, row-major, six-neighbour explicit stencil with insulated edges.
std::vector<double> dense(int n, double dt) {
    std::vector<double> t(n * n * n, 20), next = t;
    double dx = 2. / n;
    for (int step = 0; step < std::lround(2 / dt); step++) {
        for (int i = 0; i < n * n * n; i++) {
            double lap = 0;
            for (int stride : {1, n, n * n}) {
                int x = (i / stride) % n;
                if (x)
                    lap += t[i - stride] - t[i];
                if (x + 1 < n)
                    lap += t[i + stride] - t[i];
            }
            bool hot = i % n < n / 4 && i / n % n < n / 4 && i / (n * n) < n / 4;
            next[i] = t[i] + dt * (.03 * lap / (dx * dx) + (hot ? 16. : 0));
        }
        t.swap(next);
    }
    return t;
}
void comparison() {
    auto reference = dense(16, .0125), same = dense(8, .025);
    auto run = [&](double dx, double dt, bool full) {
        auto s = body({{0, 0, 0}, {2, 2, 2}});
        if (full)
            s.refine({{0, 0, 0}, {2, 2, 2}}, dx);
        for (int i = 0; i < std::lround(2 / dt); i++)
            s.advance({dt, 2000, {{0, 0, 0}, {.5, .5, .5}}, dx});
        CHECK(std::abs(s.budget().stored - 4000) < 1e-8);
        double squared = 0, worst = 0;
        for (int i = 0; i < 4096; i++) {
            Vec p{(i % 16 + .5) / 8, (i / 16 % 16 + .5) / 8, (i / 256 + .5) / 8};
            double error = std::abs(sample(s, p) - reference[i]);
            squared += error * error;
            worst = std::max(worst, error);
        }
        if (full)
            for (int i = 0; i < 512; i++) {
                Vec p{(i % 8 + .5) / 4, (i / 8 % 8 + .5) / 4, (i / 64 + .5) / 4};
                CHECK(std::abs(sample(s, p) - same[i]) < 1e-10);
            }
        double rms = std::sqrt(squared / 4096);
        std::cout << "Dense comparison dx " << dx << " dt " << dt << " regions " << s.field().regions.size()
                  << " RMS " << rms << " max " << worst << " K\n";
        return rms;
    };
    run(.25, .025, true);
    double coarse = run(.5, .05, false);
    run(.25, .05, false);
    double fine = run(.25, .025, false);
    double matched = run(.125, .0125, false);
    CHECK(matched < fine && fine < coarse && fine < 1);
}
void lifecycle(double side) {
    Box b{{8 - side, 8 - side, -8}, {8, 8, side - 8}};
    Scene compact;
    gridBox(compact, b, 8, 0);
    auto population = std::get<GridBox>(compact.items.at(0).shape).count();
    CHECK(compact.items.size() == 1);
    if (side == 16)
        CHECK(population == (1ull << 42));
    std::cout << "Geometry records " << compact.items.size() << " logical cells " << population << "\n";
    auto s = body(b);
    auto geometry = s.snapshot()->get(stone).geometry;
    auto start = Clock::now();
    size_t initial = s.storageBytes(), peak = 0, recovered = 0, records = 0;
    ThermalWork work;
    double worst = 0;
    for (int cycle = 0; cycle < 4; cycle++) {
        for (int i = 0; i < 80; i++) {
            s.advance({.05, 30000, corner, .25}, &work);
            worst = std::max(worst, std::abs(s.budget().residual()));
        }
        auto t = Clock::now();
        auto held = s;
        auto point = Vec{7.875, 7.875, -7.875};
        auto old = s.pose().point(point);
        auto revision = s.field().revision;
        auto next = place(cycle + 2,
                          Rigid::rotation({1, 2, 3}, .4 * (cycle + 1), {double((cycle + 1) * 128), 0, -12}),
                          geometry);
        s.place(next);
        CHECK(s.field().regions.data() == held.field().regions.data() && s.field().revision == revision);
        CHECK(!s.worldSample(old) && held.worldSample(old));
        CHECK(s.worldSample(s.pose().point(point)) == s.field().sample(point));
        CHECK(s.budget().stored == held.budget().stored && sample(s, point) > 60);
        CHECK(!s.journal().affects(s.journal().revision() - 1, stone,
                                   {Channel::temperature, Channel::geometry}));
        auto moveMs = ms(t);
        if (!cycle) {
            records = s.field().regions.size();
            double fineVolume = 0;
            for (auto &r : s.field().regions)
                if (spanOf(r.support) <= .25)
                    fineVolume += volume(r.support);
            std::cout << "Solid " << side << " records " << records << " active " << s.field().active()
                      << " fine m3 " << fineVolume << " initial bytes " << initial << " hot bytes "
                      << s.storageBytes() << " move ms " << moveMs << "\n";
            t = Clock::now();
            double sum = 0;
            for (int j = 0; j < 10000; j++)
                sum += s.worldSample(s.pose().point({8 - .125 * (1 + j % 32), 7.9, -7.9}))->value.joules;
            CHECK(sum > 0);
            std::cout << "10000 queries ms " << ms(t) << "\n";
        }
        CHECK(records == s.field().regions.size());
        peak = std::max(peak, s.storageBytes());
        for (int i = 0; i < 220; i++) {
            s.advance({.05, 0, {}, 0, 1, 20}, &work);
            if (i % 10 == 9)
                s.compact(.02, &work);
            peak = std::max(peak, s.storageBytes());
            worst = std::max(worst, std::abs(s.budget().residual()));
        }
        CHECK(s.field().regions.size() == 1 && s.snapshot()->get(stone).geometry == geometry);
        CHECK(s.budget().stored < 3 && s.budget().exported > 120000 * (cycle + 1) - 3);
        if (cycle)
            CHECK(s.storageBytes() == recovered);
        recovered = s.storageBytes();
        CHECK(held.field().regions.size() == records && sample(held, point) > 60);
    }
    CHECK(worst < 1e-6);
    std::cout << "Four cycles ms source " << work.sourceMs << " transport " << work.transportMs << " refine "
              << work.refineMs << " compact " << work.compactMs << " publish " << work.publishMs << " total "
              << ms(start) << " peak bytes " << peak << " recovered " << recovered << " scratch "
              << work.scratchBytes << " worst J " << worst << std::endl;
}
} // namespace
int main() {
    surfaceLayers();
    moistureExchange();
    waterAndResistance();
    containment();
    hydraulics();
    phases();
    materials();
    recovery();
    comparison();
    for (double side : {8, 16, 32})
        lifecycle(side);
}
