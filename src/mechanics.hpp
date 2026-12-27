#pragma once
#include "records.hpp"

namespace spatial::mechanics {
// SI. One signed degree of freedom around local +Z. Resistance values are
// nonnegative capacities, viscous is N m per rad/s for the support pair.
struct Inputs {
    double drive{}, brake{}, load{}, dry{}, viscous{};
    bool operator==(const Inputs &) const = default;
};
struct Motion {
    double time{}, radians{}, omega{};
    double supplied{}, returned{}, useful{}, brakeHeat{}, bearingHeat{};
    double energy(double inertia) const { return .5 * inertia * omega * omega; }
    double residual(double inertia) const {
        return supplied - returned - useful - brakeHeat - bearingHeat - energy(inertia);
    }
    bool operator==(const Motion &) const = default;
};
struct Torques {
    double brake{}, load{}, bearing{}, net{};
};
Torques torques(Inputs, double omega);
// Pure analytical kernel. Motion is a receipt since a start at rest.
// An explicit inertia lets numerical controls bypass the geometry fixture.
Motion evolve(Motion, double inertia, Inputs, double until);

struct Wheel {
    unsigned id{}, material{};
    double centre{}, width{}, radius{}, density{}; // bore fits shaft
    bool operator==(const Wheel &) const = default;
};
struct Support {
    unsigned id{};
    double centre{}, width{};
};
struct Mount {
    DomainId id{};
    Rigid frame;
    unsigned shaft{}, material{};
    double length{}, radius{}, density{};
    std::array<Support,2> bearings{};
};
struct Properties {
    double kg{}, inertia{};
};
class Assembly {
    Mount fixed;
    std::vector<Wheel> wheels;
    Properties mass;
    Motion anchor;
    Inputs inputs;
    Properties measure(std::span<const Wheel>) const;
public:
    Assembly(Mount, std::vector<Wheel>);
    const Mount &mount() const { return fixed; }
    std::span<const Wheel> parts() const { return wheels; }
    Properties properties() const { return mass; }
    Inputs settings() const { return inputs; }
    Motion accepted() const { return anchor; }
    Motion sample(double time) const { return evolve(anchor, mass.inertia, inputs, time); }
    void set(double time, Inputs);
    void refit(double time, std::vector<Wheel>);
    save::Bytes checkpoint() const;
    static Assembly restore(records::View);
};
} // namespace spatial::mechanics
