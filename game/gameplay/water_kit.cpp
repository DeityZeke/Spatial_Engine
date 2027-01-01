#include "clearing.hpp"

namespace clearing {
Box WaterKit::cavity(unsigned i) const {
    constexpr double z[]{outlets[0], 2.453125, outlets[1], 2.453125, 2.953125};
    unsigned slot = slots.at(i);
    if (slot > tap)
        throw std::invalid_argument("unknown vessel placement");
    Vec centre{slot >= yard ? 4.125 : 2.625, shelf + .0078125, z[slot]};
    double depth = i ? .046875 : .0625, width = i ? .0625 : .078125;
    return {centre - Vec{depth, 0, width}, centre + Vec{depth, i ? .03125 : .046875, width}};
}
bool WaterKit::move(unsigned i, unsigned destination) {
    if (i >= slots.size() || destination > tap || slots[1 - i] == destination)
        return false;
    slots[i] = destination;
    return true;
}
double WaterKit::level() const {
    auto copy = reservoir;
    return UprightVessel{3, tank, copy}.level();
}
double WaterKit::drainable() const {
    auto copy = reservoir;
    return std::max(0., reservoir.kg - 1000 * UprightVessel{3, tank, copy}.area() * (throat.lo.y - tank.lo.y));
}
double WaterKit::refill(unsigned i) {
    return transferWater(cups.at(i), reservoir, UprightVessel{3, tank, reservoir}.capacity());
}
void WaterKit::validate() const {
    level();
    if (valve > 4 || !(dischargeRate >= 0 && std::isfinite(dischargeRate)) ||
        reservoir.exportedKg || reservoir.exportedJ)
        throw std::invalid_argument("invalid reservoir");
    if (slots[0] == slots[1] || dripRate < 0 || rainRate < 0 || !std::isfinite(dripRate + rainRate))
        throw std::invalid_argument("invalid vessel state");
    for (unsigned i = 0; i < cups.size(); ++i) {
        auto pool = cups[i];
        UprightVessel{i + 1, cavity(i), pool}.level();
    }
    for (auto batch : {travelling, missed, overflow, rainIn})
        batch.validate();
}
double WaterKit::accountedKg() const {
    return travelling.kg + missed.kg + overflow.kg + cups[0].kg + cups[1].kg - rainIn.kg +
           (reservoir.kg - initialKg);
}
double WaterKit::accountedJ() const {
    return travelling.joules + missed.joules + overflow.joules + cups[0].joules + cups[1].joules -
           rainIn.joules + (reservoir.joules - initialJ);
}
// Called on the staged shelter state. Return signed sensible joules to the room.
double WaterKit::advance(Moisture &m, const Moisture::Boundary &b, const Openings &air,
                         bool raining, double dt) {
    auto geometry = air.obstacles.get();
    dripRate = rainRate = dischargeRate = 0;
    bool flowing = valve && drainable() > 0;
    if (!flowing && !m.filmKg && !travelling.kg && !cups[0].kg && !cups[1].kg && !raining)
        return 0;
    std::array receivers{UprightVessel{1, cavity(0), cups[0]}, UprightVessel{2, cavity(1), cups[1]}};
    double toAir = 0;
    for (unsigned i = 0; i < receivers.size(); ++i) {
        auto &v = receivers[i];
        auto &water = v.water;
        auto [lo, hi] = v.inside;
        Vec rim{(lo.x + hi.x) * .5, hi.y, (lo.z + hi.z) * .5};
        bool outside = !World::indoors(rim);
        if (water.kg) {
            double t = std::clamp(water.degrees(), 0., 100.);
            double ambient = outside ? b.outsideC : b.airC;
            double vapour = outside ? b.outsideRH * Moisture::saturation(ambient) : m.vapourKg / b.volume;
            double deficit = std::max(0., Moisture::saturation(t) - vapour);
            // Thin patches wet only part of the floor. Limit heat to equilibrium.
            double wet = std::min(v.area(), water.kg / .25);
            double heat = (ambient - t) * std::min(5 * wet * dt, water.kg * WaterPool::specificHeat);
            auto before = water;
            auto delta = water.exchange(heat, .001 * wet * dt * deficit);
            double kg = water.exportedKg - before.exportedKg, j = water.exportedJ - before.exportedJ;
            if (outside) {
                m.netOutKg += kg;
                m.netOutJ += j - delta.acceptedJ;
            } else {
                m.vapourKg += kg;
                m.vapourJ += j;
                toAir -= delta.acceptedJ;
            }
        }
        // The room roof or optional canopy can obstruct the vertical rain column.
        if (raining && geometry && !geometry->distance(rim + Vec{0, .01, 0}, {0, 1, 0}, 10)) {
            double kg = .001 * dt * v.area() * 1000;
            Liquid batch{kg, kg * WaterPool::specificHeat * b.outsideC};
            rainIn.add(batch);
            rainRate += kg / dt;
            overflow.add(water.receive(batch, v.capacity()));
        }
    }
    if (flowing) {
        std::array ports{HydraulicOutlet{air.tap.area, .62}};
        discharge({3, tank, reservoir}, throat.lo.y, ports, 9.81, dt);
        auto flow = ports[0].released;
        dischargeRate = flow.kg / dt;
        auto result = fall(air.tap.centre, flow, receivers, air.streamStop);
        (result.receiver ? overflow : missed).add(result.excess);
    }
    // Drain excess film into a finite travelling inventory. Only water already
    // in transit can detach this step. The fixed sill divides flow equally.
    if (travelling.kg) {
        double kg = travelling.kg < 1e-12 ? travelling.kg : travelling.kg * -std::expm1(-dt / 2);
        auto drops = travelling.take(kg);
        dripRate = kg / dt;
        for (double z : outlets) {
            auto result = fall({2.625, .796875, z}, {drops.kg / 2, drops.joules / 2}, receivers);
            (result.receiver ? overflow : missed).add(result.excess);
        }
    }
    if (m.filmKg > .00035 * b.area)
        travelling.add(m.drain(b.capacity, .00035 * b.area, -std::expm1(-dt / 6)));
    m.validate();
    return toAir;
}
} // namespace clearing
