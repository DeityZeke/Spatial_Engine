#pragma once
#include "spatial.hpp"
#include "changes.hpp"
#include "environment.hpp"
#include <memory>
#include "smoke.hpp"
#include "workshop.hpp"
#include "hearth.hpp"
#include "timber.hpp"

namespace clearing {
using namespace spatial;
enum class Style { grid, mesh };
enum Object : unsigned {
    scenery = 1,
    door = 2,
    window = 3,
    hearth = 4,
    lantern = 5,
    bucket = 6,
    flue = 7,
    sawbench = 8,
    sidingPanel = 9
};
enum class Action {
    door,
    window,
    narrower,
    wider,
    ventHeight,
    boards,
    canopy,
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
    double fireboxArea{};
    Aperture tap{};
    double streamStop{};
    bool bucketCovered{};
    struct Gap {
        WallOpening bands;
        Vec normal;
    };
    std::array<Gap, maxGaps> gaps{};
    unsigned count = 0;
    std::shared_ptr<const Obstacles> obstacles;
};
struct Draft : Flow {
    double entrance, side, shaft, intake, gapFlow;
    std::vector<Vent> vents;
};
Vec exposedWind(Vec wind,Vec point,const Obstacles *shelter);
struct WindSample {
    Vec velocity; // estimated m/s at the query, independent of the listener's facing
    bool indoors;
};
struct WoodBox {
    Box bounds{};
    unsigned color{}, id{};
};
std::array<WoodBox, Timber::count + 2> woodGeometry(const Timber &);
// Index spans of structural proxies in a generated scene. Presentation
// may replace primary visibility while keeping the full shadow geometry.
struct Shell {
    size_t floor{},equipment{},roof{},range{},stack{},damper{},lamp{},end{};
    bool contains(size_t i) const {
        return (floor<=i && i<equipment) || (roof<=i && i<range) ||
               (stack<=i && i<damper) || (lamp<=i && i<end);
    }
};
struct Frame {
    Shell shell;
    Scene geometry;
    std::vector<Box> blockers;
    Openings air;
    size_t fixedItems{}, fixedBlockers{};
    bool rangeFurniture{};
};
struct Shelter;
struct WaterKit {
    static constexpr unsigned yard = 3, tap = 4;
    static constexpr double shelf = .625;
    static constexpr Box supports[]{{{2.46875, shelf-.0390625, 1.5}, {2.8125, shelf, 3.40625}},
                                    {{3.6875, shelf-.046875, 2.15625}, {4.375, shelf, 3.25}}};
    static constexpr Box tank{{3.796875, .9375, 2.890625}, {3.875, 1.5625, 3.015625}};
    static constexpr Box throat{{4.12109375, 1, 2.94921875}, {4.12890625, 1.03125, 2.95703125}};
    static constexpr double initialKg = 4, initialJ = initialKg * 12 * WaterPool::specificHeat;
    WaterPool reservoir{initialKg, initialJ};
    unsigned valve{};
    bool board{};
    double dischargeRate{};
    double level() const;
    double drainable() const;
    double refill(unsigned i);
    static constexpr double outlets[]{2.9375, 1.96875};
    std::array<unsigned, 2> slots{0, 2};
    std::array<WaterPool, 2> cups{};
    Liquid travelling, missed, overflow, rainIn;
    double dripRate{}, rainRate{};
    Box cavity(unsigned i) const;
    bool move(unsigned i, unsigned destination);
    void validate() const;
    double accountedKg() const;
    double accountedJ() const;
    double advance(Moisture &, const Moisture::Boundary &, const Openings &, bool rain, double dt);
};
// The placement belongs to the material owner. No separate installed flag.
struct Panel {
    static constexpr DomainId first=2000;
    static constexpr int width=219,height=338,start=22,end=start+width;
    static Rigid socket(bool rack);
    static SolidOwner make(unsigned plot);
    static SolidOwner restore(std::span<const uint8_t>,bool legacy);
    static const ThermalStencil &skin();
    static bool stored(const SolidPart &);
    static Box bounds(const SolidPart &);
};
struct PanelReading {
    // Near-surface material temperatures, by original inner/outer face.
    double degrees[2]{}, area[2]{};
    double low{}, high{}, outside{}; // watts from panel to each medium
};
struct World {
    SolidOwner panel;
    double panelToRoom{},panelToOutside{}; // signed cumulative joules
    PanelReading panelReading() const;
    SolidOwner advancePanel(double dt,Environment &,double &roomJ,double &outsideJ) const;
    bool opened = false, burning = false, lit = true, damper = true, raining = false, windy = true,
         reversed = false, day = true;
    int windowSteps = 0;
    Workshop workshop;
    std::optional<Hearth> stove;
    ContactStep contact;
    bool fixedCooling{}; // comparison with the original 14 W/K per piece
    double plateRate{};  // last completed step for plate or tray, degrees Celsius per second
    bool canopy = false;
    Sash sash = Sash::sliding;
    static constexpr ThermalShell shell{180000, 250, 250};
    ThermalShell residualShell() const {
        // The original surrogate represents the four gross walls (6 m x 5 m
        // plan, equal height). Its share stays retired even after removal.
        double share=panel ? 1.-Panel::width/(128.*22.) : 1.;
        return {shell.capacity*share,shell.film*share,shell.exterior*share};
    }
    static constexpr double minVolume = 6;
    Atmosphere airState{.room = {{69, 12, 0}, {6, 12, 0}, 12}, .plumes = {}};
    static constexpr double glassCapacity = 16000, glassArea = 2.13, dryWeatherRH = .83;
    Moisture moisture = Moisture::initial(75, 12, dryWeatherRH, glassCapacity);
    WaterKit vessels;
    double humidity() const { return moisture.relative(airState.room.volume(), airState.room.mean()); }
    double glassC() const { return moisture.surfaceC(glassCapacity); }
    double water = 0, spilled = 0;
    static constexpr double ambientOxygen = AirLayer::ambientOxygen;
    // Equivalent cubic metres at 25 C and 101325 Pa. NIST TN 2077, total heat release.
    static constexpr double fullWatts = 21000, joulesPerKgO2 = 13.1e6;
    static constexpr double oxygenDensity = 101325 * .032 / (8.314462618 * 298.15);
    static constexpr double fuelOxygenRate = fullWatts / (joulesPerKgO2 * oxygenDensity);
    static constexpr double acceleratedRate = .045;
    bool legacyOxygen{}; // historical test runs only
    int shutter = 8;
    // The playable stove starts with one charge and seven in the wood rack.
    // Standalone atmosphere fixtures without a stove use prescribed supply.
    static constexpr double yieldJPerKg = Timber::yield, chargeJ = yieldJPerKg * .075;
    static constexpr unsigned charges = 8;
    double starterJ = chargeJ;
    Timber wood;
    double fuelJ() const { return starterJ + wood.loadedJ(); }
    unsigned rack = charges - 1;
    bool refuel();
    save::Bytes saveCabin(Vec origin = {}) const;
    static World loadCabin(std::span<const std::uint8_t>, Vec eye, Style,
                           std::optional<Vec> lot = {}, unsigned deliveredQuarters = 0);
    static constexpr Profile profile{.075, 24., .12};
    static constexpr Combustion hearthModel{.145, .18, fullWatts, .065, fuelOxygenRate};
    Combustion combustion() const {
        auto model = hearthModel;
        if (legacyOxygen)
            model.oxygenRate = acceleratedRate;
        return model;
    }
    bool range() const { return stove && stove->range(); }
    double boundary() const { return profile.boundary(airState.room); }
    double outside() const { return day ? 12 : 6; }
    Vec windVelocity() const {
        double speed = windy ? (reversed ? -3. : 3.) : 0.;
        return {speed, 0, speed};
    }
    Environment settings(const Openings &, double seconds = step, Burn *prepared = nullptr) const;
    static constexpr double floorY=.075;
    static bool indoors(Vec);
    AirSample sample(Vec) const;
    double degreesAt(Vec eye) const;
    double oxygenAt(Vec position) const;
    double firePower() const;
    double firePower(const Openings &air) const { return range() ? draft(air).fire.intensity : firePower(); }
    double concentration(Vec position) const;
    double transmission(Vec eye) const;
    static constexpr double extinction = 31., blend = profile.blend;
    void apply(Action);
    Draft draft(const Openings &) const;
    WindSample windAt(Vec point, const Draft &, const Obstacles *shelter) const;
    void tick(const Openings &, double dt = step, AtmosphereWork *work = nullptr);
    static constexpr double step = 1. / 60;
    static constexpr double capacity = .012;
};
struct Shelter {
    World &world;
    const Openings &air;
    Vec translation;
};
void tickShelters(std::span<const Shelter>, double dt = World::step, AtmosphereWork *work = nullptr,
                  OutdoorSearch = OutdoorSearch::exhaustive);
struct Walker {
    Vec eye{2, 1.57, -7.4};
    double yaw = -.26, pitch = -.023;
    Vec forward() const;
    Vec breathPoint() const { return eye - Vec{0, .07, 0}; }
    unsigned target(const Frame &) const;
    bool inDoorway() const { return std::abs(eye.z) < .45 && std::abs(eye.x) < 1; }
    void walk(const Frame &, double ahead, double strafe, double dt, bool village = false);
    bool inside() const { return eye.z > 0 && eye.z < 5 && std::abs(eye.x) < 3; }
};
enum class Layout { clearing, valley, screen, gap, bare, village };
Frame build(Style, const World &, Layout = Layout::clearing, const Scene *customScreen = nullptr);
void refreshConstruction(Frame &, Style, const World &);
Scene makeScreen(Style, int missing, bool painted);
std::vector<Vent> screenVents(const Scene &);
struct EditWork {
    double author{}, journal{}, discovery{}, openings{}, index{};
};
// Separate, repeatable two-cabin trial. Keep the player's original clearing intact.
struct Ridge {
    static constexpr Vec offset{-5.25, 4.875, -5.5};
    World valley, uphill;
    Atmosphere porch;
    bool warm = false;
    std::vector<Vent> screen;
    std::vector<AirLink> links;
    Frame view;
    Scene terrace;
    static constexpr DomainId lower = 101, upper = 202, vestibule = 303, panel = 404;
    Scene boards, surround;
    Journal journal;
    Style style{};
    int missing = 0; // -1 removes the entire screen including its frame
    bool painted = false;
    std::shared_ptr<const Domains> frames;
    bool shifted = false, turned = false;
    void place(bool shift, bool turn);
    Openings receiver;
    Layout layout = Layout::screen;
    double elapsed = 0, firstArrival = -1;
    double receivedRate = 0;
    void reset(Style);
    void edit(int count, bool paint, EditWork *work = nullptr);
    void adjust(int delta);
    void cycle();
    std::array<Region, 3> regions();
    void reverse();
    void tick(AtmosphereWork *work = nullptr);
};
Openings measure(const Scene &);
int play(Style, int argc, char **argv);
} // namespace clearing
