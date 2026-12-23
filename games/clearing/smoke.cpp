#include "smoke.hpp"

namespace clearing {
using namespace spatial;
double Plumes::density(Vec p) const {
    double value = 0;
    for (auto &cloud : clouds)
        value += cloud.density(p);
    return value;
}
double Plumes::retained() const {
    double amount = 0;
    for (auto &p : pending)
        amount += p.amount;
    for (auto &p : clouds)
        amount += p.amount;
    return amount;
}
namespace {
void drift(Puff &p, double wind, double dt) {
    auto &c = p.centre;
    const double swirl = p.phase + 2.4 * p.age;
    const double lift = 1.02 + .2 * std::sin(swirl);
    const Vec breeze{wind * .84, 0, wind * .84};
    Vec normal = p.normal;
    double edge = normal.z ? (normal.z < 0 ? .63 : 5.53) : 3.50;
    p.underEave = false;
    if (p.source == Outlet::chimney || p.clear) {
        Vec velocity = breeze + Vec{.22 * std::sin(swirl), lift, .25 * std::cos(swirl)};
        c = c + velocity * dt;
        // Stay on the exterior if wind turns back into the building.
        if (c.y < 4.45 && !normal.y)
            c = c + normal * std::max(0., edge + .1 - dot(c, normal));
        return;
    }

    // Cabin envelope in metres. Rise against the wall, slow beneath the
    // underside and turn out around the fascia before entering the free wind.
    Vec along = normal.z ? Vec{1, 0, 0} : Vec{0, 0, 1};
    double distance = dot(c, normal);
    double underside = 4.14 - .5 * std::abs(c.x);
    double ceiling = underside - std::min(.38, p.radius * .48);
    p.underEave = c.y >= ceiling - .04 && distance < edge;
    double outward = .12 + .06 * std::cos(swirl) + .045 * dot(breeze, normal);
    outward += .87 * std::max(0., 1 - p.age / .36);
    if (p.underEave)
        outward = .31 + .12 * dot(breeze, normal);
    if (distance >= edge)
        outward = .51;
    c = c + (normal * outward + along * (.16 * std::sin(swirl) + .18 * dot(breeze, along))) * dt;
    c.y += lift * dt * std::clamp(.30 + 2.2 * p.age, .30, 1.);
    if (distance < edge)
        c.y = std::min(c.y, ceiling);
    if (dot(c, normal) > edge + .18)
        p.clear = true;
}
} // namespace
void Plumes::tick(const Exhaust &release, double wind, double dt) {
    for (auto &cloud : clouds) {
        cloud.age += dt;
        drift(cloud, wind, dt);
        cloud.radius = .37 + .23 * cloud.age;
        double amount = cloud.amount * std::exp(-dt * (.12 + cloud.age * .07));
        dispersed += cloud.amount - amount;
        cloud.amount = amount;
    }
    std::erase_if(clouds, [&](const Puff &p) {
        if (p.age < 7.)
            return false;
        dispersed += p.amount;
        return true;
    });
    // Group 0.1 s of smoke per band. Flush before reusing a slot for another gap.
    elapsed += dt;
    for (unsigned i = 0; i < release.size(); ++i) {
        auto &bin = pending[i];
        auto &port = release[i];
        auto emit = [&] {
            double phase = 2.39996323 * sequence++;
            Vec origin = bin.moment * (1. / bin.amount);
            auto source = static_cast<Outlet>(i);
            Vec across = bin.normal.x ? Vec{0, 0, 1} : Vec{1, 0, 0};
            if (!bin.normal.y)
                origin = origin + across * (.27 * bin.width * std::sin(phase));
            clouds.push_back({{origin, bin.amount, .37}, source, phase, bin.normal});
            bin = {};
        };
        if (bin.amount > 0 && (port.rate == 0 || dot(bin.normal, port.normal) != 1 ||
                               length(bin.moment * (1 / bin.amount) - port.origin) > .5))
            emit();
        double amount = port.rate * dt;
        bin.amount += amount;
        bin.normal = port.normal;
        bin.width = port.width;
        bin.moment = bin.moment + port.origin * amount;
        if (elapsed >= .1 - 1e-10 && bin.amount > 0)
            emit();
    }
    if (elapsed >= .1 - 1e-10)
        elapsed = std::max(0., elapsed - .1);
}
void Breathing::tick(double concentration, double oxygen, double dt) {
    // Fictional gameplay scale. Track lifetime exposure separately from
    // reversible breathing difficulty. Clearer air can reduce strain.
    exposure += concentration * dt;
    const double severity = std::clamp(concentration / .035, 0., 1.);
    strain = std::clamp(strain + dt * (.15 * severity - .08 * (1 - severity)), 0., 1.);
    // Track oxygen independently. Smoke alone drives the cough reflex.
    double deficit = std::clamp((lowOxygen - oxygen) / .035, 0., 1.);
    oxygenStrain = std::clamp(oxygenStrain + dt * (deficit > 0 ? .12 * deficit : -.10), 0., 1.);
    cooldown = std::max(0., cooldown - dt);
    cough = std::max(0., cough - dt);
    if (strain >= .32 && severity > .35 && cooldown == 0) {
        cough = .55;
        cooldown = 3.1 - 1.7 * strain;
    }
}
} // namespace clearing
