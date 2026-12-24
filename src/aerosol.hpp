#pragma once
#include "parcels.hpp"
namespace spatial {
namespace records {
struct Reader;
struct Writer;
} // namespace records
inline Vec ventTangent(Vec normal) {
    // Choose a consistent direction along the opening regardless of facing.
    if (normal.x == 0)
        return {1, 0, 0};
    return Vec{-normal.z, 0, normal.x} * (normal.x < 0 ? -1. : 1.);
}
struct Emission {
    spatial::Vec origin{};
    double rate{};
    spatial::Vec normal{};
    double width{};
    double inflowSpeed{}, height{};
};
struct Dispersion {
    double batch, lifetime, radius, growth, decay, aging, lift;
};
struct Puff : spatial::Parcel {
    unsigned source;
    double phase;
    spatial::Vec normal;
    double age = 0;
    bool underObstacle = false, clear = false;
};
struct Plumes {
    std::vector<Puff> clouds;
    double dispersed = 0;
    void tick(std::span<const Emission>, Vec wind, const Dispersion &, const ObstacleField &, double dt,
              Vec translation = {});
    void tickPlaced(std::span<const Emission>, Vec wind, const Dispersion &, const ObstacleField &, double dt,
                    const Rigid &emitter);
    void tickShared(std::span<const Emission>, Vec wind, const Dispersion &,
                    std::shared_ptr<const ObstacleField>, double dt, const Rigid &emitter);
    // Outdoor positions are relative to a stationary, world-aligned origin.
    Vec storageOrigin(Vec initial = {}) const { return previous ? offset : initial; }
    double density(spatial::Vec p) const;
    double retained() const;
    // Store local coordinates. The enclosing record owns the stationary pose.
    void writeStationary(records::Writer &, Vec origin = {}) const;
    static Plumes readStationary(records::Reader &, unsigned ports, const Dispersion &, ObstacleField,
                                 Vec origin = {});
    void rebind(std::shared_ptr<const ObstacleField> obstacles) {
        if (!obstacles)
            throw std::invalid_argument("missing plume obstacles");
        field = std::move(obstacles);
    }

  private:
    std::shared_ptr<const ObstacleField> field;
    Vec offset{};
    std::optional<Rigid> previous;
    struct Pending {
        spatial::Vec moment{};
        spatial::Vec normal{};
        double width{};
        double amount{};
    };
    std::vector<Pending> pending;
    double elapsed = 0;
    unsigned sequence = 0;
};

} // namespace spatial
