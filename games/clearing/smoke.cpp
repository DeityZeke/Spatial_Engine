#include "smoke.hpp"
#include <numbers>

namespace clearing {
using namespace spatial;
// Compact spherical kernel, integral over its support equals the puff inventory.
double Puff::peak() const {
    return 105 * amount / (32 * std::numbers::pi * radius * radius * radius);
}
double Plumes::density(Vec p) const {
    double value = 0;
    for (auto &cloud : clouds) {
        Vec offset = p - cloud.centre;
        double k = 1 - dot(offset, offset) / (cloud.radius * cloud.radius);
        if (k > 0)
            value += cloud.peak() * k * k;
    }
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
    p.underEave = false;
    if (p.source == Outlet::chimney || p.clear) {
        Vec velocity = breeze + Vec{.22 * std::sin(swirl), lift, .25 * std::cos(swirl)};
        c = c + velocity * dt;
        // Stay on the exterior if wind turns back into the building.
        if (c.y < 4.45) {
            if (p.source == Outlet::doorLow || p.source == Outlet::doorHigh)
                c.z = std::min(c.z, -.72);
            else if (p.source == Outlet::intake)
                c.x = std::min(c.x, -3.60);
            else
                c.x = std::max(c.x, 3.60);
        }
        return;
    }

    // Cabin envelope in metres. Rise against the wall, slow beneath the
    // underside and turn out around the fascia before entering the free wind.
    const bool front = p.source == Outlet::doorLow || p.source == Outlet::doorHigh;
    Vec normal = front ? Vec{0, 0, -1} : Vec{p.source == Outlet::intake ? -1. : 1., 0, 0};
    Vec along = front ? Vec{1, 0, 0} : Vec{0, 0, 1};
    double edge = front ? .63 : 3.50;
    double distance = dot(c, normal);
    double underside = 4.14 - .5 * std::abs(c.x);
    double ceiling = underside - std::min(.38, p.radius * .48);
    p.underEave = c.y >= ceiling - .04 && distance < edge;
    double outward = .12 + .06 * std::cos(swirl) + .045 * dot(breeze, normal);
    if (p.underEave)
        outward = .31 + .12 * dot(breeze, normal);
    if (distance >= edge)
        outward = .51;
    c = c + (normal * outward + along * (.16 * std::sin(swirl) + .18 * dot(breeze, along))) * dt;
    c.y += lift * dt;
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
    // Group 0.2 s of smoke per band. Start near the mass-weighted position
    // even if the opening moves or flow reverses before a puff is released.
    elapsed += dt;
    for (unsigned i = 0; i < release.size(); ++i) {
        auto &bin = pending[i];
        auto &port = release[i];
        double amount = port.rate * dt;
        bin.amount += amount;
        bin.moment = bin.moment + port.origin * amount;
        if (elapsed >= .2 - 1e-10 && bin.amount > 0) {
            double phase = 2.39996323 * sequence++;
            Vec origin = bin.moment * (1. / bin.amount);
            auto source = static_cast<Outlet>(i);
            if (source == Outlet::doorLow || source == Outlet::doorHigh)
                origin.x += .26 * std::sin(phase);
            if (source == Outlet::windowLow || source == Outlet::windowHigh)
                origin.z += .14 * std::sin(phase);
            clouds.push_back({origin, source, bin.amount, phase});
            bin = {};
        }
    }
    if (elapsed >= .2 - 1e-10)
        elapsed = std::max(0., elapsed - .2);
}
void Breathing::tick(double concentration, double dt) {
    // Fictional gameplay scale. Track lifetime exposure separately from
    // reversible breathing difficulty. Clearer air can reduce strain.
    exposure += concentration * dt;
    const double severity = std::clamp(concentration / .035, 0., 1.);
    strain = std::clamp(strain + dt * (.15 * severity - .08 * (1 - severity)), 0., 1.);
    cooldown = std::max(0., cooldown - dt);
    cough = std::max(0., cough - dt);
    if (strain >= .32 && severity > .35 && cooldown == 0) {
        cough = .55;
        cooldown = 3.1 - 1.7 * strain;
    }
}
} // namespace clearing
