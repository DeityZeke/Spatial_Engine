#include "aerosol.hpp"
namespace spatial {
double Plumes::density(Vec p) const {
    double value = 0;
    for (auto &cloud : clouds)
        value += cloud.density(p, field, offset);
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
// Probe from the current centre. Sweep sideways first, then rise only as
// far as the nearest overhead surface permits. Retest after every edit.
void drift(Puff &p, Vec wind, double dt, const ObstacleField &field, Vec offset, double rise) {
    auto &c = p.centre;
    constexpr Vec up{0, 1, 0};
    auto ray = [&](Vec o, Vec d, double reach) { return field.distance(o, d, reach, offset); };
    double swirl = p.phase + 2.4 * p.age;
    double lift = rise * (1 + .2 * std::sin(swirl));
    double margin = std::min(.38, p.radius * .48);
    Vec normal = p.normal;
    Vec along = ventTangent(normal);
    auto above = ray(c, up, 2.5 + lift * dt);
    p.underObstacle = above && *above <= margin + .04;
    Vec slide{};
    if (normal.y || (!above && p.age > .36)) {
        slide = wind + Vec{.22 * std::sin(swirl), 0, .25 * std::cos(swirl)};
        slide.y = 0;
        if (p.underObstacle && length(slide) < .35)
            slide = {.42 * std::cos(p.phase), 0, .42 * std::sin(p.phase)};
    } else {
        // A short jet crosses the opening. Impingement redirects the rise
        // along the underside until a probe can see open space again.
        double outward = .12 + .06 * std::cos(swirl) + .045 * dot(wind, normal);
        if (p.underObstacle)
            outward = .46 + .13 * dot(wind, normal);
        outward += .87 * std::max(0., 1 - p.age / .36);
        slide = normal * std::max(.08, outward) + along * (.16 * std::sin(swirl) + .18 * dot(wind, along));
    }
    auto move = [&](Vec delta) {
        double step = length(delta);
        if (step == 0)
            return true;
        auto hit = ray(c, delta, step);
        if (hit)
            return false;
        c = c + delta;
        return true;
    };
    if (!move(slide * dt)) {
        Vec side{-slide.z, 0, slide.x};
        if (std::sin(p.phase) < 0)
            side = side * (-1.);
        if (!move(side * dt))
            move(side * (-dt));
    }
    double dy = lift * dt * (normal.y ? 1. : std::clamp(.30 + 2.2 * p.age, .30, 1.));
    auto roof = ray(c, up, margin + dy + .04);
    p.underObstacle = roof.has_value();
    if (roof)
        dy = std::min(dy, std::max(0., *roof - margin));
    c.y += dy;
    p.clear = !above && !roof;
}
} // namespace
void Plumes::tick(std::span<const Emission> release, Vec wind, const Dispersion &model,
                  const ObstacleField &obstacles, double dt, Vec translation) {
    tickPlaced(release, wind, model, obstacles, dt, Rigid{translation});
}
void Plumes::tickPlaced(std::span<const Emission> release, Vec wind, const Dispersion &model,
                        const ObstacleField &obstacles, double dt, const Rigid &emitter) {
    emitter.validate();
    if (length(emitter.y - Vec{0, 1, 0}) > 1e-12)
        throw std::invalid_argument("tilted plume source");
    if (!(dt > 0 && model.batch > 0 && model.radius > 0 && model.lifetime > 0 && model.growth >= 0 &&
          model.decay >= 0 && model.aging >= 0 && model.lift >= 0 &&
          std::isfinite(dt + length(wind) + model.batch + model.lifetime + model.radius + model.growth +
                        model.decay + model.aging + model.lift)))
        throw std::invalid_argument("invalid plume step");
    for (auto &e : release)
        if (!(e.rate >= 0 && e.width >= 0 && std::isfinite(e.rate + e.width + length(e.origin)) &&
              (e.rate == 0 || std::abs(length(e.normal) - 1) < 1e-9)))
            throw std::invalid_argument("invalid emission");
    field = obstacles;
    offset = storageOrigin(emitter.origin);
    bool moved =
        previous && (length(emitter.origin - previous->origin) > 0 || length(emitter.x - previous->x) > 0);
    previous = emitter;
    for (auto &cloud : clouds) {
        cloud.age += dt;
        drift(cloud, wind, dt, field, offset, model.lift);
        cloud.radius = model.radius + model.growth * cloud.age;
        double amount = cloud.amount * std::exp(-dt * (model.decay + cloud.age * model.aging));
        dispersed += cloud.amount - amount;
        cloud.amount = amount;
    }
    std::erase_if(clouds, [&](const Puff &p) {
        if (p.age < model.lifetime)
            return false;
        dispersed += p.amount;
        return true;
    });
    // Group emissions per band. Flush before reusing a slot for another gap.
    elapsed += dt;
    pending.resize(std::max(pending.size(), release.size()));
    for (unsigned i = 0; i < pending.size(); ++i) {
        auto &bin = pending[i];
        auto port = i < release.size() ? release[i] : Emission{};
        port.origin = (emitter.origin - offset) + emitter.displacement(port.origin);
        port.normal = emitter.normal(port.normal);
        auto emit = [&] {
            double phase = 2.39996323 * sequence++;
            Vec origin = bin.moment * (1. / bin.amount);
            auto source = i;
            Vec across = ventTangent(bin.normal);
            if (!bin.normal.y)
                origin = origin + across * (.27 * bin.width * std::sin(phase));
            clouds.push_back({{origin, bin.amount, model.radius}, source, phase, bin.normal});
            bin = {};
        };
        if (bin.amount > 0 &&
            (moved || port.rate == 0 || dot(bin.normal, port.normal) < 1. - 1e-9 || bin.width != port.width ||
             length(bin.moment * (1 / bin.amount) - port.origin) > .5))
            emit();
        double amount = port.rate * dt;
        bin.amount += amount;
        bin.normal = port.normal;
        bin.width = port.width;
        bin.moment = bin.moment + port.origin * amount;
        if (elapsed >= model.batch - 1e-10 && bin.amount > 0)
            emit();
    }
    if (elapsed >= model.batch - 1e-10)
        elapsed = std::fmod(std::max(0., elapsed - model.batch), model.batch);
}

} // namespace spatial
