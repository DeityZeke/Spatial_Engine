#include "air_drive_sites.hpp"
#include "combustion_air.hpp"
#include "mill_lab.hpp"
#include <cstdio>
#include <variant>

namespace clearing::shared {
namespace {
using namespace spatial;
using records::valid;
using Values=std::array<double,8>;
constexpr double dt=AirField::dt;
constexpr Vec flame{3.25,.25,3.25},moved{1.25,.25,3.25};
constexpr double rate=.00125;

// A square metre of wall occupies one material slot. Sliding the inlet
// preserves the same wall's heat when it enters its insulated pocket.
struct BoxFire {
    AirField air;
    std::vector<std::optional<Box>> walls;
    std::vector<int> travel;
    size_t inlet{};
    BoxFire() {
        air.wind=.5;
        air.fires.push_back(FuelCharge{}.burner(flame,.01,rate));
        auto panel=[&](Vec p,int axis) {
            Vec n{double(axis==0),double(axis==1),double(axis==2)};
            walls.emplace_back(Box{p-n*(1./32),p+Vec{1,1,1}-n*(31./32)});
        };
        for(double x:{2.,3.})for(double y:{0.,1.}) {
            if(x==3 && y==0)inlet=walls.size();
            panel({2,y,x},0);panel({4,y,x},0);
            panel({x,y,2},2);panel({x,y,4},2);
            if(x!=3 || y!=1)panel({x,2,2+y},1);
        }
        // Continuous open flue from the single gap in the roof.
        for(double y:{2.,3.})for(double x:{3.,4.}) {
            panel({x,y,3},0);panel({3,y,x},2);
        }
        travel.resize(walls.size());
        travel[inlet]=AirField::Sheet::steps;
        air.layout(walls,travel);
    }
    bool key(int k) {
        if(k=='F')air.fires[0].on=!air.fires[0].on;
        else if(k=='R')air.wind=-air.wind;
        else {
            travel[inlet]=travel[inlet]?0:AirField::Sheet::steps;
            air.layout(walls,travel);
        }
        return true;
    }
    void step() {air.step();}
    Values sample() const {
        auto p=air.at(flame);
        return {air.flow(0,{{2,0,3},{2.01,1,4}}),air.flow(1,{{3,3,3},{4,3.01,4}}),
                p.degrees,100*p.oxygen,air.inventory().smoke*1000,
                air.sheets[inlet].opening(),double(air.fires[0].on),air.wind};
    }
};

struct Front {
    AirField adaptive,fixed{6,6,AirField::Resolution::fine};
    size_t prepared{};
    double first{},reference{};
    Front() {
        adaptive.wind=fixed.wind=.3;
        // Short fuel supply allows the refinement to relax during a run.
        adaptive.fires.push_back(FuelCharge{}.burner(flame,.000625,rate));
        fixed.fires=adaptive.fires;
    }
    bool key(int k) {
        for(auto *field:{&adaptive,&fixed}) {
            auto &f=field->fires[0];
            if(k=='V')f.position=f.position==flame?moved:flame;
            if(k=='F')f.on=!f.on;
            if(k=='R')field->wind=-field->wind;
        }
        return true;
    }
    void step() {
        adaptive.step();fixed.step();
        prepared+=adaptive.work.prepared;
        constexpr Vec probe{3.25,1.25,3.25};
        if(!first && adaptive.at(probe).smoke>1.e-6)first=adaptive.ticks*dt;
        if(!reference && fixed.at(probe).smoke>1.e-6)reference=fixed.ticks*dt;
    }
    Values sample() const {
        return {double(adaptive.cells.size()),double(fixed.cells.size()),double(prepared),double(adaptive.merges),
                first,reference,adaptive.inventory().joules,fixed.inventory().joules};
    }
};

// Keep all physical inputs synchronized. Compare two partitions of the
// tracer or vary the thermal refinement policy under series resistance.
struct Partitions {
    IndependentAir left{8,4},right{8,4};
    bool thermal;
    double wind=.25,advected{},mixed{};
    explicit Partitions(bool heat):thermal(heat) {
        left.burners().push_back(FuelCharge{}.burner(flame,.0025,rate));
        right.burners()=left.burners();
    }
    bool key(int k) {
        if(k=='R')wind=-wind;
        for(auto *air:{&left,&right}) {
            auto &f=air->burners()[0];
            if(k=='V')f.position=f.position==flame?moved:flame;
            if(k=='F')f.on=!f.on;
        }
        return true;
    }
    void step() {
        using Air=IndependentAir;
        auto a=thermal?Air::thermal():Air::plume();
        auto b=thermal?Air::series():Air::plume();
        if(thermal)a.mixing=Air::Mixing::series;
        else b.smoke=Air::Smoke::aligned;
        a.wind=b.wind=wind;
        BoundaryHeat out;
        left.step(a,nullptr,nullptr,&out);
        right.step(b);
        advected+=out.top.advected+out.other.advected;
        mixed+=out.top.mixed+out.other.mixed;
    }
    Values sample() const {
        auto l=left.stats(),r=right.stats();
        if(thermal)
            return {double(l.air.cells),double(r.air.cells),left.inventory().joules,right.inventory().joules,
                    advected,mixed,left.residual().joules,wind};
        constexpr Vec probe{3.25,.75,3.25};
        return {double(l.air.cells),double(l.smoke.cells),double(r.smoke.cells),
                left.inventory().smoke*1000,right.inventory().smoke*1000,
                FuelCharge::transmission(left.at(probe).smoke,1)*100,
                FuelCharge::transmission(right.at(probe).smoke,1)*100,wind};
    }
};

std::shared_ptr<const AirPanels> screen(int width,double x,double bottom) {
    Scene geometry;
    gridBox(geometry,{{x-1./32,bottom,0},{x+1./32,4,4}},1,0);
    return IndependentAir::panels(width,4,geometry);
}
struct Mixing {
    SharedAir field{16,4,{{},{16,4,4}},{},{.pitch=.5,.threshold=1,.persistent=true}};
    AirMixing law{.02,.04};
    double wind{};
    std::shared_ptr<const AirPanels> panel;
    SharedAir::Work last{};
    unsigned opening{};
    static constexpr Vec source{3.75,.25,1.25},east{4.25,.25,1.25};
    Mixing() {
        std::array initial{SharedAir::Deposit{source,{1.,-60.}}};
        field.advance(dt,0,{},initial,law);
    }
    bool key(int k) {
        if(k=='V')law.heat=law.heat?0.:.02;
        if(k=='B')law.soot=law.soot?0.:.04;
        if(k=='R')wind=wind>0?-.5:wind<0?0.:.5;
        if(k=='X') {
            opening=(opening+1)%3;
            panel=opening?screen(16,4,opening==1?1./64:0.):nullptr;
        }
        return true;
    }
    void step() {last=field.advance(dt,wind,panel,{},law);}
    Values sample() const {
        auto p=field.at(east);
        return {p.joules,p.smoke,last.mixed.joules,last.mixed.smoke,
                double(last.transfers),wind,double(opening),double(bool(law.heat)+2*bool(law.soot))};
    }
};

// A change in the next boundary input is separate from the evidence that
// produced the previous pressure solve. Reload against that prior geometry.
struct Restart {
    static constexpr auto history=CombustionAir::History::pressure;
    static constexpr Vec probe{3,.25,2.25};
    CombustionAir control{4,4,{{},{4,4,4}}},branch{4,4,{{},{4,4,4}}};
    std::shared_ptr<const AirPanels> panels=screen(4,3,.5),lastPanels;
    double wind=.5,fluxA{},fluxB{};
    unsigned restores{};
    size_t bytes{};
    bool shut{};
    Restart() {
        control.light({2.25,.25,2.25},.01,rate);
        branch.light({2.25,.25,2.25},.01,rate);
        step();
    }
    bool key(int k) {
        if(k=='V') {
            shut=!shut;
            panels=screen(4,3,shut?0:.5);
        }
        if(k=='R')wind=-wind;
        if(k=='C') {
            auto saved=branch.checkpoint(history);
            auto replacement=CombustionAir::restore(saved,lastPanels);
            valid(replacement.checkpoint(history)==saved);
            branch=std::move(replacement);
            bytes=saved.size();
            ++restores;
        }
        return true;
    }
    void step() {
        control.advance(wind,panels);
        branch.advance(wind,panels);
        lastPanels=panels;
        fluxA=control.air().flux(probe,0);
        fluxB=branch.air().flux(probe,0);
    }
    Values sample() const {
        return {fluxA,fluxB,double(restores),double(bytes),
                control.air().inventory().joules-branch.air().inventory().joules,
                control.deficit()-branch.deficit(),wind,double(shut)};
    }
};

struct Crossing {
    MillLab full{2},retained{2};
    std::uint64_t visits{},evaluated{},reused{},contacts{};
    Crossing() {valid(retained.setRetained(true));}
    bool key(int k) {
        if(k=='V')retained.setRetained(!retained.body().requestedRetention());
        else {
            auto separated=full.apart();
            full.key(k);retained.key(k);
            if(k=='G' && (full.apart()==separated || retained.apart()!=full.apart()))return false;
        }
        return true;
    }
    void step() {
        full.advance();retained.advance();
        auto &a=full.body(),&b=retained.body();
        visits+=a.last().candidates;
        evaluated+=b.last().candidates;
        reused+=b.last().reused;
        contacts+=b.last().pushes;
        valid(a.accepted().angle==b.accepted().angle && a.accepted().speed==b.accepted().speed &&
              a.accepted().useful==b.accepted().useful);
    }
    Values sample() const {
        auto &r=retained.body();
        return {double(visits),double(evaluated),double(reused),double(contacts),r.accepted().useful,
                r.accepted().angle.z,double(r.retained()),double(retained.apart())};
    }
};

struct Profile {
    MillLab donor{2},twin{2};
    bool shared{};
    std::uint64_t flights{},bounds{},fallbacks{};
    Profile() {
        valid(donor.setRetained(true) && donor.preparePhase() && twin.setRetained(true));
        valid(twin.sharePhase(donor));
        shared=true;
    }
    bool key(int k) {
        if(k=='G') {
            auto apart=twin.apart();
            twin.key(k);
            if(twin.apart()==apart)return false;
            shared=false;
        } else if(k=='V') {
            if(shared) {
                twin.setRetained(false);
                shared=false;
            } else {
                auto attached=twin;
                if(!attached.setRetained(true) || !attached.sharePhase(donor))return false;
                twin=std::move(attached);
                shared=true;
            }
        } else {
            donor.key(k);twin.key(k);
        }
        return true;
    }
    void step() {
        using mechanics::Transmission;
        donor.advance(.003,1./60,false,Transmission::phaseRim);
        twin.advance(.003,1./60,false,Transmission::phaseRim);
        auto q=twin.body().last();
        flights+=q.flights;bounds+=q.boundSteps;fallbacks+=q.fallbacks;
    }
    Values sample() const {
        auto &a=donor.body(),&b=twin.body();
        return {a.accepted().angle.z,b.accepted().angle.z,double(flights),double(bounds),double(fallbacks),
                double(shared),double(a.phaseBytes()),double(twin.apart())};
    }
};

using Model=std::variant<BoxFire,Front,Partitions,Mixing,Restart,Crossing,Profile>;
Model create(Trial id) {
    switch(id) {
    case Trial::sourceAir:return BoxFire{};
    case Trial::airPair:return Front{};
    case Trial::canopyAir:return Partitions(false);
    case Trial::wallAir:return Partitions(true);
    case Trial::fuelAir:return Mixing{};
    case Trial::residualAir:return Restart{};
    case Trial::bearingDrive:return Crossing{};
    case Trial::toothDrive:return Profile{};
    default:throw std::invalid_argument("unknown air or drive station");
    }
}
} // namespace

struct AirDriveSite::State {
    Trial id;
    Model model;
    explicit State(Trial t):id(t),model(create(t)) {}
};
AirDriveSite::AirDriveSite(Trial t):state(std::make_unique<State>(t)) {}
AirDriveSite::~AirDriveSite()=default;
AirDriveSite::AirDriveSite(const AirDriveSite &s):state(std::make_unique<State>(*s.state)) {}
AirDriveSite &AirDriveSite::operator=(const AirDriveSite &s) {
    if(this!=&s)state=std::make_unique<State>(*s.state);
    return *this;
}
AirDriveSite::AirDriveSite(AirDriveSite &&) noexcept=default;
AirDriveSite &AirDriveSite::operator=(AirDriveSite &&) noexcept=default;
bool AirDriveSite::key(int k) {
    auto &site=stations.at(stationIndex(unsigned(state->id)));
    if(k<'A' || k>'Z' || site.keys.find(char(k))==std::string_view::npos)return false;
    return std::visit([&](auto &x){return x.key(k);},state->model);
}
void AirDriveSite::advance(unsigned tick) {
    if(tick%3 && state->id!=Trial::bearingDrive && state->id!=Trial::toothDrive)return;
    std::visit([](auto &x){x.step();},state->model);
}
Values AirDriveSite::sample() const {
    return std::visit([](const auto &x){return x.sample();},state->model);
}

std::array<std::string,2> airDriveLines(Trial t,const Values &v) {
    auto line=[](const char *fmt,auto...args) {
        char text[108]{};
        std::snprintf(text,sizeof(text),fmt,args...);
        return std::string(text);
    };
    const auto &[a,b,c,d,e,f,g,h]=v;
    switch(t) {
    case Trial::sourceAir:return {
        line("Intake %+.4f    Flue %+.4f m3/s    %s    Wind %+.1f m/s",a,b,f?"Open":"Shut",h),
        line("Flame %s    %.1f C    O2 %.2f %%    Soot %.4f mg",g?"on":"off",c,d,e)};
    case Trial::airPair:return {
        line("Cells %.0f / %.0f    Prepared %.0f    Merges %.0f",a,b,c,d),
        line("Arrival %.2f / %.2f s    Heat %.2f / %.2f J",e,f,g,h)};
    case Trial::canopyAir:return {
        line("Carrier %.0f    Soot cells %.0f / %.0f aligned    Wind %+.2f m/s",a,b,c,h),
        line("Soot %.4f / %.4f mg    Light at 1 m %.3f / %.3f %%",d,e,f,g)};
    case Trial::wallAir:return {
        line("Thermal / series %.0f / %.0f cells    %.2f / %.2f J",a,b,c,d),
        line("Out %.3f J carried    %.3f J mixed    Gap %.2g J",e,f,g)};
    case Trial::fuelAir:return {
        line("Next %.4f J    %.4f mg    %s    %s",a,b*1000,g==2?"Closed":g?"Slit":"Open",
             h==3?"Both":h==2?"Soot":h==1?"Heat":"Neither"),
        line("Mixed %.4f J    %.4f mg    %.0f transfers    Wind %+.1f m/s",c,d*1000,e,f)};
    case Trial::residualAir:return {
        line("Flow %+.6f / %+.6f m3/s    %.0f reloads    %.0f B",a,b,c,d),
        line("Gap %.2g J    O2 %.2g m3    Wind %+.1f m/s    %s",e,f,g,h?"Shut":"Open")};
    case Trial::bearingDrive:return {
        line("Candidates %.0f / %.0f    Reused %.0f    Pushes %.0f",a,b,c,d),
        line("%s    %s    Work %.3f J    Output %.3f rad",g?"Retained":"Detailed",h?"Apart":"Seated",e,f)};
    case Trial::toothDrive:return {
        line("Output %.3f / %.3f rad    %s    Donor %.0f B",a,b,f?"Shared":"Independent",g),
        line("Flights %.0f    Bound %.0f    Fallback %.0f    %s",c,d,e,h?"Apart":"Seated")};
    default:throw std::invalid_argument("unknown air or drive readings");
    }
}
} // namespace clearing::shared
