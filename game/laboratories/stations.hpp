#pragma once
#include "records.hpp"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace clearing::shared {
// Stable save IDs, independent of browser ordering. Each instrument samples an
// isolated local frame with a 12 m observation radius at (x, surface + 5, z).
// The local frame uses its native SI dimensions and boundary conditions.
enum class Trial : unsigned {
    wheel=1, feedback=2, governor=3, gate=4, winch=5, leverWater=6,
    spill=10, pipe=11, valley=12, flume=13, tank=14, pool=15, timber=16,
    beam=20, shelf=21, traction=22, impact=23, stack=24, columns=25, ramp=26, rolling=27,
    shaft=30, pair=31, teeth=32, train=33, pegs=34, crossed=35, lever=36, pendulum=37,
    sails=40, yaw=41, mill=42, air=43, heat=50, forge=51, range=52,
    lightBob=90,heavyBob=91,
    plane=130,twins=131,workshop=132,plumes=133,observer=134,population=135,
    seam=160,boards=161,firewood=162,panel=163,plates=164,copper=165,pane=166,tap=167,
    openings=168,breath=169,hillside=170,settlement=171,charges=172,breach=173,awning=174,
    ear=175,panSound=176,jetSound=177,
    caveSurvey=200,signedProbe=201,bore=202,outcrop=203,shapedRidge=204,foldedRidge=205,
    fittedTower=206,habitat=207,regionalTile=208,massif=209,
    sourceAir=230,airPair=231,canopyAir=232,wallAir=233,fuelAir=234,residualAir=235,
    bearingDrive=236,toothDrive=237,
    closest=250,stoveProbe=251,stoveFaces=252,stoveCopies=253,
    cabinBuild=254,panelMove=255,archEdit=256,oakStock=257,
#include "replay_ids.inl"
};
struct Station {
    Trial id;
    int x,z;
    const char *category,*title,*ids,*controls;
    std::string_view keys;
};
inline constexpr auto stations=std::to_array<Station>({
    {Trial::wheel,-820,-600,"Hydraulic machinery","Delayed waterwheel","HYD-03 HYD-05","V Gate    F Brake    J/K Load -/+","VFJK"},
    {Trial::feedback,-720,-600,"Hydraulic machinery","Wheel and rack","HYD-04","J/K Counterweight -/+","JK"},
    {Trial::governor,-600,-605,"Hydraulic machinery","Flyweight governor","HYD-06","J Obstruct    L Load    V Close gate","JLV"},
    {Trial::gate,-520,-600,"Hydraulic machinery","Counterweighted sluice","HYD-01","V Weight    B Pin    R Swap tanks","VBR"},
    {Trial::winch,-420,-600,"Hydraulic machinery","Geared winch","HYD-02","Z Reverse torque    F Brake    X Coast","ZFX"},
    {Trial::leverWater,-305,-595,"Hydraulic machinery","Moving water lever","WATER-10","V Valve    J/K Axle torque    X Coast","VJKX"},

    {Trial::spill,-820,-700,"Water","Split spillway","WATER-07","V Valve    J/K Ports    B Join    F Landing","VJKBF"},
    {Trial::pipe,-720,-700,"Water","Warm pulse line","WATER-09","V Valve    J/K Head    X Equalize    B Rupture when closed","VJKXB"},
    {Trial::valley,-620,-700,"Water","Valley and falls","WATER-11 WATER-12","K Dam    B Bypass    L Landing    O Outlet","KBLO"},
    {Trial::flume,-520,-700,"Water","Dynamic flume","WATER-13","K Gate    J Warm pulse    B Cold tail    R Drain","KJBR"},
    {Trial::tank,-420,-700,"Water","Guided buoyancy","WATER-14","K Dip    B/X Ballast +/-    J/R Water +/-","KBXJR"},
    {Trial::pool,-320,-700,"Water","Warm basin junction","WATER-15","K Gate    B Warm fill    J Cold inlet    R Drain","KBJR"},
    {Trial::timber,-220,-700,"Water","Log and obstruction","WATER-16","X Remove screen","X"},

    {Trial::beam,-820,-800,"Rigid bodies","Iron tipped beam","RIG-10","B Split    X Remove platform","BX"},
    {Trial::shelf,-720,-800,"Rigid bodies","Loaded shelf","RIG-01","G Shelf    F Grip    J/K Force -/+    X Coast","GFJKX"},
    {Trial::traction,-620,-800,"Rigid bodies","Spinning discs","RIG-02","F Grip    J/K Force -/+    X Coast","FJKX"},
    {Trial::impact,-520,-800,"Rigid bodies","Opposed impact","RIG-05","Space to release opposed balls in zero gravity",""},
    {Trial::stack,-420,-800,"Rigid bodies","Ball pyramid","RIG-06","X Rails    K Tap    Both restart the trial","XK"},
    {Trial::columns,-320,-800,"Rigid bodies","Supported columns","RIG-07","X Pull base    K Drop striker","XK"},
    {Trial::ramp,-220,-800,"Rigid bodies","Finite landing","RIG-08","X Pull receiver","X"},
    {Trial::rolling,-120,-800,"Rigid bodies","Inclined tracks","RIG-09","Space to release the rolling comparison",""},

    {Trial::shaft,-820,-900,"Mechanical drives","Iron flywheel","DRIVE-01","V Drive    R Reverse    L Load    J/K Brake -/+","VRLJK"},
    {Trial::pair,-715,-910,"Mechanical drives","Ideal gear pair","DRIVE-02","V Drive    R Reverse    G Engage    L Load","VRGL"},
    {Trial::teeth,-620,-900,"Mechanical drives","Geometric teeth","DRIVE-03 DRIVE-04","V Drive    G Engage    I Adaptive    M Damage at rest","VGIM"},
    {Trial::train,-520,-900,"Mechanical drives","Three shaft train","DRIVE-05","V Drive    R Reverse    G Output    B Brake","VRGB"},
    {Trial::pegs,-420,-900,"Mechanical drives","Parallel pegs","DRIVE-06","V Drive    G Supports    B Brake    L Load","VGBL"},
    {Trial::crossed,-320,-900,"Mechanical drives","Crossed pegs","DRIVE-07","V Drive    G Supports    B Brake    L Load","VGBL"},
    {Trial::lever,-220,-900,"Mechanical drives","Counterweight lever","DRIVE-14","J/K Load -/+    R Swap weights","JKR"},
    {Trial::pendulum,-120,-900,"Mechanical drives","Damped pendulum","TIME-02","J/K Impulse -/+ 0.2 N m s","JK"},

    {Trial::sails,-820,-1000,"Air and wind","Sails and grindstone","DRIVE-08","V Wind    R Reverse    F Screen    L Load","VRFL"},
    {Trial::yaw,-720,-1000,"Air and wind","Yawing rotor","DRIVE-09","V Wind    R Reverse    B Lock    L Drag","VRBL"},
    {Trial::mill,-620,-1000,"Air and wind","Wind driven mill","DRIVE-10","V Wind    R Reverse    B Brake    L Load","VRBL"},
    {Trial::air,-520,-1000,"Air and wind","Three air models","AIR-09 AIR-16 AIR-17","F Fire    B Bundle    X Panel    R Wind","FBXR"},

    {Trial::heat,-810,-1110,"Heat and fire","Localized heat","HEAT-01 RUN-01","F Pulse    C Cool    X Cut/join    B Split","FCXB"},
    {Trial::forge,-720,-1100,"Heat and fire","Finite forge","HEAT-07 HEAT-08","F Fire    G Refuel    T Flue    I Radiation","FGTI"},
    {Trial::range,-620,-1100,"Heat and fire","Cabin range","HEAT-09 WATER-02 FIRE-05","F Fire    G Refuel    T Flue    V Water    O Door    R Rain","FGTVOR"},
#include "replay_stations.inl"
#include "land_stations.inl"
#include "air_drive_stations.inl"
#include "geometry_stations.inl"
    {Trial::ear,180,-1000,"Sound","Listen to the hearth","SND-01 SND-02","F Fire    R Reverse wind    X Outside    V Turn    F7 Mute","FRXV"},
    {Trial::panSound,280,-1000,"Sound","Pan on hot iron","SND-03","F Fire    V Add cold water    X Outside    F7 Mute","FVX"},
    {Trial::jetSound,395,-1010,"Sound","Tap and receiver","SND-04","V Valve    X Move cup    B Board    F7 Mute","VXB"},
    {Trial::lightBob,-820,-1500,"Material trials","Short timber pendulum","TIME-02","J/K Impulse -/+ 0.2 N m s    Timber bob","JK"},
    {Trial::heavyBob,-720,-1500,"Material trials","Long iron pendulum","TIME-02","J/K Impulse -/+ 0.2 N m s    Iron bob","JK"},
    {Trial::plane,-820,-1900,"Reference controls","Bounce and collision","RIG-04","V Restitution    F Friction","VF"},
    {Trial::twins,-720,-1900,"Reference controls","Twin pool transfer","WATER-17 WATER-19","J/K Unload both and restore north/south first","JK"},
    {Trial::workshop,-620,-1900,"Reference controls","Machine population","DRIVE-11 RUN-08","V Start eight shafts    B Brake all    G Gate","VBG"},
    {Trial::plumes,-520,-1900,"Reference controls","Four finite fires","RUN-07","V Combustion    R Wind    Compare three spacings","VR"},
    {Trial::observer,-420,-1900,"Reference controls","Catch up a water reader","RUN-11","V Miss six frames    G Gate","VG"},
    {Trial::population,-320,-1900,"Reference controls","Placement publication","RUN-06 SP-04","V Update one or sixteen    X Expand    R Retain reader","VXR"},
    {Trial::seam,180,-600,"Materials and shelter","Hot seam","MAT-01 MAT-02","X Cut or rejoin    B Split piece    F Heat","XBF"},
    {Trial::boards,280,-600,"Materials and shelter","Cabin boards","MAT-05","X Move cabin boards to fence or back    R Reverse wind","XR"},
    {Trial::firewood,380,-600,"Materials and shelter","Timber to hearth","MAT-06","V Saw, split, take or load in order    F Fire after loading","VF"},
    {Trial::panel,480,-600,"Materials and shelter","Movable wall","MAT-07","X Rack or install    F Fire    R Wind","XFR"},
    {Trial::plates,580,-600,"Materials and shelter","Selective heat links","HEAT-02","V One or eight sources    F Pulse    B Sweep all","VFB"},
    {Trial::copper,680,-600,"Materials and shelter","Copper stack","HEAT-03 HEAT-04 HEAT-05 HEAT-06","V Stack copper    X Move stone cap    F Fire    I Radiation","VXFI"},
    {Trial::pane,180,-700,"Cabin water","Wet window","WATER-03 WATER-04","V Add pan water    X Shift collector    O Window    F Fire","VXOF"},
    {Trial::tap,270,-685,"Cabin water","Gravity feed","WATER-05","V Valve    X Shift receiver    B Board across jet","VXB"},
    {Trial::awning,380,-700,"Cabin water","Rain collector","WATER-01","X Canopy    V Move cup    R Rain","XVR"},
    {Trial::breach,480,-700,"Cabin water","Two basins and a rim","WATER-18","X Cut or seal rim    B Bypass    V Fill or drain south","XBV"},
    {Trial::openings,180,-800,"Smoke and fire","Hearth ventilation","FIRE-01 FIRE-04","R Reverse wind    T Flue    O Door    F Fire","RTOF"},
    {Trial::breath,280,-800,"Smoke and fire","Breathing height","FIRE-02 FIRE-03","V Change probe height    O Window    F Fire    T Flue","VOFT"},
    {Trial::hillside,380,-800,"Smoke and fire","Ridge neighbours","FIRE-06 FIRE-07","V Screen    R Reverse wind    X Shift cabin","VRX"},
    {Trial::settlement,480,-800,"Smoke and fire","Village inlets","FIRE-08","V Shared or exhaustive search    R Reverse wind    F Fire","VRF"},
    {Trial::charges,580,-800,"Smoke and fire","Equal wood charges","FIRE-09","V Burners    R Wind    Same fuel at two rates","VR"}
});
struct Measurement {
    std::array<double,8> values{};
    std::uint64_t steps{};
    bool running{},failed{};
};
// Command, save and network IDs use Trial. A menu sort may change indices.
constexpr int stationIndex(std::uint64_t id) {
    for(unsigned i=0;i<stations.size();++i)
        if(unsigned(stations[i].id)==id)return int(i);
    return -1;
}
using Readings=std::array<std::string,3>;
Readings readingsFor(unsigned index,const Measurement &);

class Laboratory {
public:
    // Reviewed retains the C3 transaction path for matched checks.
    enum class Advancement {reviewed, staged};
private:
    Advancement advancement;
    struct State;
    std::array<std::unique_ptr<State>,stations.size()> active;
    mutable std::array<std::optional<Measurement>,stations.size()> initial;
    std::vector<unsigned> running;
public:
    Laboratory();
    explicit Laboratory(Advancement);
    ~Laboratory();
    // No state allocation or advancement for an unstarted trial.
    Measurement inspect(unsigned index) const;
    bool operate(unsigned index,unsigned key);
    void advance();
    bool empty() const;
    void write(spatial::records::Writer &) const;
    void restore(spatial::records::Reader &);
};
}
