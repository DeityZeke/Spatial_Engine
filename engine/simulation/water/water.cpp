#include "water.hpp"
#include "thermal.hpp"

namespace spatial {
namespace {
void checkWater(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid open water inventory or transfer");
}
} // namespace
void Liquid::validate() const {
    checkWater(std::isfinite(kg + joules) && kg >= 0 && joules >= 0 &&
               joules <= kg * WaterPool::specificHeat * WaterPool::boilingC * (1 + 1e-12));
}
void Liquid::add(Liquid other) {
    validate();
    other.validate();
    Liquid next{kg + other.kg, joules + other.joules};
    next.validate();
    *this = next;
}
Liquid Liquid::take(double mass) {
    validate();
    checkWater(mass >= 0 && mass <= kg);
    if (!mass)
        return {};
    // Compute the smaller share directly to avoid cancellation near empty.
    double left = kg - mass;
    double retained = left < mass ? joules * (left / kg) : joules - joules * (mass / kg);
    Liquid out{mass, mass < left ? joules * (mass / kg) : joules - retained};
    *this = {left, retained};
    return out;
}
Liquid WaterPool::withdraw(double mass) {
    validate();
    Liquid stored{kg, joules};
    auto batch = stored.take(mass);
    kg = stored.kg;
    joules = stored.joules;
    return batch;
}
Liquid WaterPool::receive(Liquid incoming, double capacityKg) {
    validate();
    incoming.validate();
    checkWater(std::isfinite(capacityKg) && kg <= capacityKg);
    auto batch = incoming.take(std::min(incoming.kg, capacityKg - kg));
    auto next = *this;
    next.kg = std::min(capacityKg, kg + batch.kg);
    next.joules += batch.joules;
    next.validate();
    *this = next;
    return incoming;
}
double UprightVessel::area() const {
    auto d = inside.hi - inside.lo;
    checkWater(id && d.x > 0 && d.y > 0 && d.z > 0 &&
               std::isfinite(length(inside.lo) + length(inside.hi)));
    return d.x * d.z;
}
double UprightVessel::capacity() const {
    double kg = 1000 * area() * (inside.hi.y - inside.lo.y);
    checkWater(kg > 0 && std::isfinite(kg));
    return kg;
}
double UprightVessel::level() const {
    water.validate();
    checkWater(water.kg <= capacity());
    return inside.lo.y + water.kg / (1000 * area());
}
double hydraulicVolume(double head, double inverseStorage, double effectiveArea, double gravity, double dt) {
    checkWater(std::isfinite(head) && inverseStorage >= 0 && effectiveArea >= 0 && gravity >= 0 &&
               dt >= 0 && std::isfinite(inverseStorage + effectiveArea + gravity + dt));
    if (!head || !effectiveArea || !gravity || !dt)
        return 0;
    // sqrt(abs(head)) falls linearly. Use the mean endpoint speed to avoid
    // cancellation on short steps and stop at equilibrium on long steps.
    double start = std::sqrt(std::abs(head));
    double k = effectiveArea * std::sqrt(2 * gravity) * dt;
    double end = start - .5 * inverseStorage * k;
    double volume = end <= 0 ? std::abs(head) / inverseStorage : .5 * (start + end) * k;
    checkWater(std::isfinite(volume));
    return std::copysign(volume, head);
}
void discharge(UprightVessel donor, double elevation, std::span<HydraulicOutlet> ports,
               double gravity, double dt) {
    donor.level();
    checkWater(elevation >= donor.inside.lo.y && elevation <= donor.inside.hi.y);
    double area = donor.area(), total = 0;
    for (auto &p : ports) {
        checkWater(p.area >= 0 && p.coefficient >= 0 && p.coefficient <= 1);
        total += p.area * p.coefficient;
    }
    double remaining = std::max(0., donor.water.kg - 1000 * area * (elevation - donor.inside.lo.y));
    double head = remaining / (1000 * area);
    double mass = std::min(remaining, 1000 * hydraulicVolume(head, 1 / area, total, gravity, dt));
    Liquid flow = donor.water.withdraw(mass);
    // Allocate from the same starting level, never draining in outlet order.
    for (auto &p : ports) {
        double share = total ? p.area * p.coefficient / total : 0;
        p.released = {flow.kg * share, flow.joules * share};
    }
}
double transferWater(WaterPool &source, WaterPool &target, double capacityKg) {
    checkWater(&source != &target && std::isfinite(capacityKg) && target.kg <= capacityKg);
    auto next = source;
    auto batch = next.withdraw(std::min(source.kg, capacityKg - target.kg));
    target.receive(batch, capacityKg);
    source = next;
    return batch.kg;
}
Delivery fall(Vec source, Liquid batch, std::span<const UprightVessel> vessels, double barrierY) {
    batch.validate();
    checkWater(std::isfinite(length(source)) && !std::isnan(barrierY));
    const UprightVessel *hit = nullptr;
    for (size_t i = 0; i < vessels.size(); ++i) {
        auto &v = vessels[i];
        v.level();
        for (auto &prior : vessels.first(i))
            checkWater(prior.id != v.id && &prior.water != &v.water);
        auto [lo, hi] = v.inside;
        if (hi.y <= barrierY || source.y < hi.y || source.x < lo.x || source.x >= hi.x ||
            source.z < lo.z || source.z >= hi.z)
            continue;
        if (!hit || hi.y > hit->inside.hi.y || (hi.y == hit->inside.hi.y && v.id < hit->id))
            hit = &v;
    }
    if (!hit)
        return {0, batch};
    return {hit->id, hit->water.receive(batch, hit->capacity())};
}

Liquid Moisture::drain(double capacity, double retainedKg, double fraction) {
    validate();
    checkWater(std::isfinite(retainedKg) && retainedKg >= 0 && fraction >= 0 && fraction <= 1);
    double kg = std::max(0., filmKg - retainedKg) * fraction;
    Liquid out{kg, kg * WaterPool::specificHeat * surfaceC(capacity)};
    out.validate();
    filmKg -= kg;
    surfaceJ -= out.joules;
    return out;
}
void WaterPool::validate() const {
    checkWater(std::isfinite(kg + joules + exportedKg + exportedJ) && kg >= 0 && joules >= 0 &&
               joules <= kg * specificHeat * boilingC * (1 + 1e-12) && exportedKg >= 0 &&
               exportedJ >= exportedKg * latent * (1 - 1e-10) &&
               exportedJ <= exportedKg * (latent + specificHeat * boilingC) * (1 + 1e-10));
}
void WaterPool::pour(double mass, double temperature) {
    validate();
    checkWater(mass > 0 && temperature >= 0 && temperature <= boilingC);
    WaterPool next = *this;
    next.kg += mass;
    next.joules += mass * specificHeat * temperature;
    next.validate();
    *this = next;
}
WaterPool::Transfer WaterPool::exchange(double offered, double demand) {
    validate();
    checkWater(std::isfinite(offered) && std::isfinite(demand) && demand >= 0);
    if (!kg)
        return {};
    const double saturated = kg * specificHeat * boilingC;
    const double accepted = std::clamp(offered, -joules, (saturated - joules) + kg * latent);
    const double energy = joules + accepted;
    WaterPool next = *this;
    double boiled = 0, surface = 0;
    if (energy > saturated || (energy == saturated && offered > 0)) {
        // Cap at dry-out. Excess offered energy stays with the source.
        double fraction = phaseFraction(energy - saturated, kg * latent);
        boiled = offered >= (saturated - joules) + kg * latent ? kg : kg * fraction;
        next.kg -= boiled;
        next.joules = next.kg * specificHeat * boilingC;
    } else {
        // Escaping mass takes its sensible heat as well as latent energy.
        double perKg = latent + energy / kg;
        surface = std::min(demand, energy / perKg);
        next.kg -= surface;
        next.joules = std::max(0., energy - surface * perKg);
    }
    next.exportedKg += boiled + surface;
    next.exportedJ += energy - next.joules;
    next.validate();
    *this = next;
    return {accepted, boiled, surface};
}
namespace {
double gasEnthalpy(double celsius) {
    return WaterPool::latent + WaterPool::specificHeat * celsius;
}
} // namespace
double Moisture::saturation(double celsius) {
    checkWater(std::isfinite(celsius) && celsius >= 0 && celsius <= 100);
    // Magnus fit over liquid water. The range only uses this near room conditions
    // and to taper the sub-boiling surface flux.
    double pascals = 611.2 * std::exp(17.67 * celsius / (celsius + 243.5));
    return pascals / (461.5 * (273.15 + celsius));
}
Moisture Moisture::initial(double volume, double t, double rh, double capacity) {
    checkWater(volume > 0 && capacity > 0 && rh >= 0 && rh <= 1);
    double mass = volume * rh * saturation(t);
    Moisture state{mass, mass * gasEnthalpy(t), 0, capacity * t};
    state.validate();
    return state;
}
double Moisture::relative(double volume, double airC) const {
    checkWater(volume > 0 && std::isfinite(volume));
    return vapourKg / (volume * saturation(airC));
}
double Moisture::surfaceC(double capacity) const {
    checkWater(capacity > 0 && std::isfinite(capacity));
    return surfaceJ / (capacity + WaterPool::specificHeat * filmKg);
}
void Moisture::validate() const {
    checkWater(vapourKg >= 0 && filmKg >= 0 && surfaceJ >= 0 &&
               vapourJ >= vapourKg * gasEnthalpy(0) * (1 - 1e-9) &&
               vapourJ <= vapourKg * gasEnthalpy(100) * (1 + 1e-9) &&
               std::isfinite(vapourKg + vapourJ + filmKg + surfaceJ + std::abs(netOutKg) + std::abs(netOutJ)));
}
double Moisture::advance(const Boundary &b, double dt, double kg, double joules) {
    validate();
    checkWater(b.volume > 0 && b.area > 0 && b.exposed >= 0 && b.exposed <= 1 &&
               b.outsideRH >= 0 && b.outsideRH <= 1 && b.airC >= 0 && b.airC <= 100 &&
               b.exchange >= 0 && dt > 0 && dt * b.exchange <= b.volume &&
               std::isfinite(dt + b.volume + b.exchange + b.area) && kg >= 0 && joules >= 0 &&
               std::isfinite(kg + joules) && joules >= kg * gasEnthalpy(0) - 1e-7 &&
               joules <= kg * gasEnthalpy(100) + 1e-7);
    Moisture next = *this;
    // Advect old mixed gas. New emissions first become available next step.
    double swept = dt * b.exchange, fraction = swept / b.volume;
    double ambient = b.outsideRH * saturation(b.outsideC);
    double imported = swept * ambient;
    double netKg = fraction * vapourKg - imported;
    double netJ = fraction * vapourJ - imported * gasEnthalpy(b.outsideC);
    next.vapourKg -= netKg;
    next.vapourJ -= netJ;
    double t = surfaceC(b.capacity), area = b.area * b.exposed;
    double filmC = b.capacity + WaterPool::specificHeat * filmKg;
    checkWater(dt * (4 * area + 35 * b.area) <= filmC);
    double roomToSurface = dt * 4 * area * (b.airC - t);
    double exterior = dt * 35 * b.area * (t - b.outsideC);
    next.surfaceJ += roomToSurface - exterior;
    // Compare vapour partial pressure at the room temperature with saturation
    // at the cooler surface. Positive transfer deposits liquid and releases heat.
    double threshold = saturation(t) * (273.15 + t) / (273.15 + b.airC);
    double transfer = dt * .012 * area * (next.vapourKg / b.volume - threshold);
    double evaporate = std::min(filmKg, std::max(0., next.surfaceJ) / gasEnthalpy(t));
    transfer = std::clamp(transfer, -evaporate, next.vapourKg);
    double heat = transfer > 0 ? next.vapourJ * (transfer / next.vapourKg) : transfer * gasEnthalpy(t);
    next.filmKg += transfer;
    next.surfaceJ += heat;
    next.vapourKg -= transfer;
    next.vapourJ -= heat;
    // Retracted area can dry to the exterior. Do not discard its wet film.
    double dry = dt * .012 * (b.area - area) * std::max(0., saturation(t) - ambient);
    dry = std::min(dry, std::min(next.filmKg, std::max(0., next.surfaceJ) / gasEnthalpy(t)));
    next.filmKg -= dry;
    next.surfaceJ -= dry * gasEnthalpy(t);
    next.netOutKg += netKg + dry;
    next.netOutJ += netJ + exterior + dry * gasEnthalpy(t);
    // Sensible relaxation only. Latent energy stays with the vapour.
    double toAir = (next.vapourJ - next.vapourKg * gasEnthalpy(b.airC)) * std::min(1., dt / 2);
    next.vapourKg += kg;
    next.vapourJ += joules - toAir;
    next.validate();
    checkWater(next.surfaceC(b.capacity) <= 100);
    *this = next;
    return toAir - roomToSurface;
}
} // namespace spatial
