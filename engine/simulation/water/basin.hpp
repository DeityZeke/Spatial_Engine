#pragma once
#include "water.hpp"

namespace spatial {
// One vented basin at rest in uniform -Y gravity. Boxes are known interior
// columns, with disjoint footprints, a common open rim and no internal walls.
// Distinct pools require distinct owners. No liquid resides in the curve.
class SettledBasin {
    struct Band {
        double floor, area, volumeAtFloor;
    };
    std::vector<Box> columns;
    std::vector<Band> curve;
    double g, capacityM3;
    Liquid stored{};

public:
    static constexpr double density = 1000; // kg/m³
    struct Sample {
        double depth, gaugePa; // depth below free surface at this point
    };
    explicit SettledBasin(std::vector<Box> interior, double gravity = 9.81);
    Liquid inventory() const { return stored; }
    double capacityKg() const { return capacityM3 * density; }
    double volumeBelow(double elevation) const;
    double level() const; // lowest floor if empty
    // Dry interior gives zero. Outside the half-open interior gives no sample.
    std::optional<Sample> sample(Vec point) const;

    // Pour up to the rim. The caller retains all excess in the same batch.
    void pour(Liquid &batch);
    void drain(double kg, Liquid &receiver);
    // Recheck connectivity and publish any displaced excess together with
    // the new floor. Rejected edits leave both owners unchanged.
    void setFloor(size_t column, double elevation, Liquid &overflow);

    size_t bands() const { return curve.size(); }
    size_t storageBytes() const {
        return sizeof(*this) + columns.capacity() * sizeof(Box) + curve.capacity() * sizeof(Band);
    }
};
} // namespace spatial
