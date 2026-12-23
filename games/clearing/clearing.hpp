#pragma once
#include "spatial.hpp"
#include "layers.hpp"
#include "smoke.hpp"

namespace clearing {
using namespace spatial;
enum class Style { grid, mesh };
enum Object : unsigned { scenery = 1, door = 2, window = 3, hearth = 4, lantern = 5, bucket = 6, flue = 7 };
enum class Action {
    door,
    window,
    narrower,
    wider,
    ventHeight,
    boards,
    fire,
    lamp,
    flue,
    rain,
    wind,
    reverse,
    daylight
};
enum class Sash { sliding, topOpen, bottomOpen };
struct WallOpening {
    Aperture lower, upper;
    double area() const { return lower.area + upper.area; }
};
struct Openings {
    WallOpening entrance, side;
    Aperture shaft, intake;
    struct Gap {
        WallOpening bands;
        Vec normal;
    };
    std::array<Gap, maxGaps> gaps{};
    unsigned count = 0;
};
struct Draft {
    double entrance, side, shaft, intake;
    double exchange;
    std::array<double, 4> bands; // lower and upper door, lower and upper window
    LayerFlow low, high;
    Exhaust release{};
    std::vector<Inlet> incoming;
    double gapFlow = 0;
};
struct Frame {
    Scene geometry;
    std::vector<Box> blockers;
    Openings air;
};
struct Shelter;
struct World {
    bool opened = false, burning = false, lit = true, damper = true, raining = false, windy = true,
         reversed = false, day = true;
    int windowSteps = 0;
    bool missingBoards = false;
    Sash sash = Sash::sliding;
    static constexpr ThermalShell shell{180000, 250, 250};
    static constexpr double minVolume = 6;
    LayeredAir room{{69, 12, 0}, {6, 12, 0}, 12};
    Plumes plumes;
    double seconds = 0, emitted = 0, exhausted = 0, water = 0, spilled = 0;
    double heated = 0, lost = 0;
    double oxygenIn = 0, oxygenOut = 0, oxygenUsed = 0;
    static constexpr double ambientOxygen = AirLayer::ambientOxygen;
    static constexpr double fuelOxygenRate = .045, fullWatts = 21000;
    double returned = 0;
    double boundary() const { return .075 + room.low.volume / 24.; }
    double outside() const { return day ? 12 : 6; }
    double degreesAt(Vec eye) const;
    double oxygenAt(Vec position) const;
    double firePower() const;
    double concentration(Vec position) const;
    double transmission(Vec eye) const;
    static constexpr double extinction = 31., blend = .12;
    void apply(Action);
    Draft draft(const Openings &) const;
    void tick(const Openings &, double dt = step);
    static constexpr double step = 1. / 60;
    static constexpr double capacity = .012;

  private:
    void advanceRoom(Draft &, double dt);
    friend void tickShelters(std::span<const Shelter>, double);
};
struct Shelter {
    World &world;
    const Openings &air;
    Vec translation;
};
void tickShelters(std::span<const Shelter>, double dt = World::step);
struct Walker {
    Vec eye{2, 1.57, -7.4};
    double yaw = -.26, pitch = -.023;
    Vec forward() const;
    Vec breathPoint() const { return eye - Vec{0, .07, 0}; }
    unsigned target(const Frame &) const;
    bool inDoorway() const { return std::abs(eye.z) < .45 && std::abs(eye.x) < 1; }
    void walk(const Frame &, double ahead, double strafe, double dt);
    bool inside() const { return eye.z > 0 && eye.z < 5 && std::abs(eye.x) < 3; }
};
Frame build(Style, const World &);
Openings measure(const Scene &);
int play(Style, int argc, char **argv);
} // namespace clearing
