// Matched air controls for the C3 station catalogue. Included in replay_station.cpp
// beside the existing bounded input-history and publication adapter.
namespace atmosphere {
constexpr double step=AirField::dt;
constexpr double rate=4.5/3600;
constexpr Vec source{.75,.75,.75};
constexpr Box small{{},{2,2,2}};

// The same release goes through the original multiscale field and packed
// regional pages. Local pressure activation is intentionally a separate policy.
struct Pages {
    AirField sparse{6,6,AirField::Resolution::multiscale};
    RegionalAir regional{6,6};
    bool local=true;
    unsigned reloads{};
    Pages() {
        sparse.fires.push_back(FuelCharge{}.burner({1.25,.25,1.25},.01,rate));
        regional.fires=sparse.fires;
    }
    bool key(int k) {
        if(k=='F')sparse.fires[0].on=regional.fires[0].on=!sparse.fires[0].on;
        if(k=='L')local=!local;
        if(k=='V')sparse.wind=regional.wind=sparse.wind?0.:.3;
        if(k=='C') {
            sparse=AirField::load(sparse.save());
            regional=RegionalAir::load(regional.save());
            ++reloads;
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        sparse.step();
        regional.step(local?RegionalAir::Policy::local:RegionalAir::Policy::full);
    }
    Values sample() const {
        return {double(sparse.cells.size()),double(regional.pageCount()),double(regional.work.pressureRows),
                double(regional.work.residentRows),double(local),sparse.inventory().joules-regional.thermal().total,
                double(reloads),double(sparse.fires[0].on)};
    }
};

struct Partition {
    IndependentAir field{4,4};
    IndependentAir::Policy policy;
    size_t solves{},hits{},rows{},full{};
    explicit Partition(bool reuse):policy(reuse?IndependentAir::series():IndependentAir::localPressure()) {
        if(reuse)policy.reusePressure=.001;
        field.burners().push_back(FuelCharge{}.burner({1.25,.25,1.25},.5,reuse?1e-6:rate));
    }
    bool key(int k) {
        if(k=='F')field.burners()[0].on=!field.burners()[0].on;
        if(k=='V')policy.wind=policy.wind?0.:.25;
        if(k=='C')field.discardPressure();
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        IndependentAir::Profile p;
        field.step(policy,&p);
        hits+=p.pressureStep==IndependentAir::PressureStep::reused;
        solves+=p.pressureRows!=0;
        rows+=p.pressureRows;
        full+=p.pressureBudget;
    }
    Values sample() const {
        auto count=field.stats();
        return {double(count.air.cells),double(count.smoke.cells),double(rows),double(full),
                double(solves),double(hits),double(field.burners()[0].on),field.inventory().joules};
    }
};

struct Wind : StaticExperiment {
    ImplicitFlow flow{512,6};
    std::shared_ptr<const AirPanels> wall;
    ImplicitFlow::Work last{};
    double speed=.75;
    bool blocked{};
    Wind() {
        Scene slabs;
        gridBox(slabs,{{8-1./32,0,6},{8+1./32,3,10}},1,0);
        wall=IndependentAir::panels(512,6,slabs);
        last=flow.update(speed);
    }
    bool key(int k) {
        if(k=='R')speed=-speed;
        if(k=='X')blocked=!blocked;
        last=flow.update(speed,blocked?wall:nullptr);
        return true;
    }
    Values sample() const {
        return {speed,flow.velocity({8,.75,8.25}).x,double(flow.cells()),double(last.built),
                double(last.reused),double(blocked),last.maxImbalance};
    }
};

struct Buoyant {
    static constexpr Box box{{8,0,8},{9,1,9}};
    static constexpr Vec start{8.25,.25,8.25};
    FlowParcelGrid gas{box,.5};
    ThermalFlow flow{16,6,box,ThermalFlow::Mode::basis,ThermalFlow::Boundary::open,.005};
    double wind{},fuel=30000,exported{},rise{};
    size_t solves{},hits{};
    bool fire=true;
    Buoyant(){gas.set(start,{1,7500});}
    bool key(int k) {
        if(k=='V')wind=wind?0.:.25;
        else fire=!fire;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        double heat=fire?std::min(fuel,250.):0.;
        FlowParcelGrid::Deposit input[]={{start,{0,heat}}};
        auto q=flow.advance(gas,step,wind,{},input);
        rise=flow.flux({8.25,.5,8.25},1);
        fuel-=heat;
        exported+=q.transport.exported.joules;
        solves+=q.solves;
        hits+=q.reusedPattern;
    }
    Values sample() const {
        return {gas.inventory().joules,exported,fuel,double(solves),double(hits),
                rise,wind,double(fire)};
    }
};

struct Exterior {
    SharedAir air{16,4,{{},{16,4,4}},{},{.adaptive=true,.persistent=true}};
    bool wind{};
    unsigned charges=8;
    double exported{};
    size_t splits{},merges{};
    bool pending=true;
    bool key(int k) {
        if(k=='V')wind=!wind;
        if(k=='F') {
            if(!charges || pending)return false;
            pending=true;
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        std::array<SharedAir::Deposit,8> uniform;
        for(int i=0;i<8;++i)
            uniform[i]={{3.25+.5*(i&1),.25+.5*((i>>1)&1),1.25+.5*((i>>2)&1)},{.125,.125}};
        auto q=air.advance(step,wind?.75:0.,{},std::span(uniform).first(pending?8:0));
        if(pending){--charges;pending=false;}
        exported+=q.exported.smoke;
        splits+=q.splits;
        merges+=q.merges;
    }
    Values sample() const {
        return {air.inventory().smoke,exported,double(charges),double(air.records()),double(splits),
                double(merges),double(wind),air.inventory().joules};
    }
};

struct Drift {
    DriftAir plume{16,4,{{},{16,4,4}}};
    double wind=.75,out{};
    bool key(int k) {
        if(k=='R')wind=-wind;
        else if(k=='V')wind=wind?0.:.75;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        if(tick==3)plume.release({{2,.5,2},{2.5,1,2.5}},1);
        out+=plume.advance(step,wind).exported().smoke;
    }
    Values sample() const {
        auto m=plume.moments();
        return {m.smoke,out,m.centreX,m.sigmaX,wind};
    }
};

struct Resolution {
    static constexpr Box box{{},{8,4,4}};
    static constexpr Vec start{2.25,.75,1.25};
    static SharedAir startAir(SharedAir::Resolution mode) {
        return SharedAir(8,4,box,{},{.pitch=.5,.extended=true,.movement=mode});
    }
    SharedAir fine=startAir(SharedAir::Resolution::fine);
    SharedAir coarse=startAir(SharedAir::Resolution::metre);
    size_t n{},m{};
    double wind=.3;
    bool key(int k) {
        wind=k=='R'?-wind:wind?0.:.3;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        SharedAir::Deposit pulse[]={{start,{1,-1800}}};
        auto deposits=std::span(pulse).first(tick==3?1:0);
        n=fine.advance(step,wind,{},deposits).unknowns;
        m=coarse.advance(step,wind,{},deposits).unknowns;
    }
    Values sample() const {
        return {double(n),double(m),fine.inventory().smoke,coarse.inventory().smoke,
                fine.at(start).joules,coarse.at(start).joules,wind};
    }
};

struct Oxygen {
    CombustionAir grouped{2,2,small},fixed=grouped;
    bool burning=true,moved{};
    Oxygen() {
        grouped.groupOxygen(1);
        for(auto *a:{&grouped,&fixed})a->light(source,.05,rate);
    }
    bool key(int k) {
        if(k=='F') {
            burning=!burning;
            for(auto *a:{&grouped,&fixed})a->enable(0,burning);
        } else {
            moved=!moved;
            for(auto *a:{&grouped,&fixed})a->relocate(0,moved?Vec{1.25,.75,.75}:source);
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        grouped.advance(.25);
        fixed.advance(.25);
    }
    Values sample() const {
        auto o=grouped.oxygenStorage();
        return {double(o.fine),double(o.coarse),double(fixed.oxygenRecords()),grouped.oxygen(source)*100,
                fixed.oxygen(source)*100,grouped.deficit()-fixed.deficit(),double(burning),double(moved)};
    }
};

struct Selective {
    using Mode=CombustionAir::Execution;
    static constexpr Box world{{},{16,4,16}};
    CombustionAir local{16,4,world,SharedAir::Resolution::fine,false,Mode::incremental};
    CombustionAir scan{16,4,world,SharedAir::Resolution::fine,false,Mode::scan};
    bool burning=true,moved{};
    size_t staged{},all{},added{},links{};
    Selective() {
        for(auto *a:{&local,&scan}) {
            a->light({.25,.25,.25},1e-7,rate);
            a->light({8.25,.25,8.25},.05,rate);
            a->light({14.25,.25,14.25},1e-7,rate);
        }
    }
    bool key(int k) {
        if(k=='F') {
            burning=!burning;
            for(auto *a:{&local,&scan})a->enable(1,burning);
        } else {
            moved=!moved;
            for(auto *a:{&local,&scan})a->relocate(1,moved?Vec{6.25,.25,8.25}:Vec{8.25,.25,8.25});
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        auto q=local.advance(0);
        auto c=scan.advance(0);
        staged+=q.air.gasPublished;
        all+=c.air.gasPublished;
        added+=q.appended;
        links+=q.adjacentRows;
    }
    Values sample() const {
        return {double(staged),double(all),double(added),double(links),
                local.air().inventory().joules-scan.air().inventory().joules,
                local.deficit()-scan.deficit(),double(burning),double(moved)};
    }
};

struct Renewals {
    static constexpr Box world{{},{32,4,8}};
    CombustionAir retained{32,4,world};
    CombustionAir reference{32,4,world,CombustionAir::Profile::reference};
    double wind{};
    size_t renew{},holds{},shared{},peak{};
    Renewals() {
        for(auto *a:{&retained,&reference})
            for(int i=0;i<4;++i)a->light({3.25+8*i,.25,3.25},5e-6,rate);
    }
    bool key(int k) {
        if(k=='V')wind=wind?0.:.25;
        if(k=='R')wind=wind? -wind:-.25;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        auto q=retained.advance(wind).air;
        reference.advance(wind);
        renew+=q.renewals;holds+=q.holds;
        shared+=q.sharedProjections;
        peak=std::max(peak,q.renewals);
    }
    Values sample() const {
        return {double(renew),double(holds),double(shared),double(peak),wind,
                retained.air().inventory().joules-reference.air().inventory().joules,
                retained.deficit()-reference.deficit()};
    }
};

struct Deferred {
    CombustionAir air{2,2,small};
    double wind{};
    size_t deferred{},settled{},refresh{},holds{},early{};
    std::optional<size_t> burner;
    bool active{};
    Deferred() {
        air.configureMovement(400,1);
        air.groupOxygen(0);
        for(double x=.25;x<2;x+=.5)for(double y=.25;y<2;y+=.5)for(double z=.25;z<2;z+=.5)
            air.light({x,y,z},1e-6,rate);
    }
    bool key(int k) {
        if(k=='V')wind=wind?0.:.5;
        if(k=='R')wind=wind?-wind:-.5;
        if(k=='F') {
            if(!burner)burner=air.light(source,.01,rate/10);
            active=!active;
            air.enable(*burner,active);
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        auto q=air.advance(wind).air;
        deferred+=q.deferredTiles;settled+=q.settledTiles;
        refresh+=q.movementRefreshes;holds+=q.movementHolds;
        early+=q.movementDrift;
    }
    Values sample() const {
        return {double(deferred),double(settled),double(refresh),double(holds),wind,air.deficit(),
                double(active),double(early)};
    }
};

struct Frequency {
    std::array<CombustionAir,3> volumes{CombustionAir(2,2,small),CombustionAir(2,2,small),CombustionAir(2,2,small)};
    unsigned now{};
    bool burning=true;
    double wind=.25;
    Frequency() {
        unsigned i=0;
        for(unsigned hz:{10u,12u,20u}) {
            auto &a=volumes[i++];
            a.configureRate(hz);
            a.light(source,.05,rate);
        }
    }
    bool key(int k) {
        // Settle all three pending intervals up to the event, with the old inputs.
        for(auto &a:volumes)if(a.timeUnits()<now)a.advanceTo(now,wind);
        if(k=='V')wind=-wind;
        else {
            burning=!burning;
            for(auto &a:volumes)a.enable(0,burning);
        }
        return true;
    }
    void advance(unsigned tick) {
        now=tick*1000;
        for(auto &a:volumes)if(a.nextAppointment()<=now)a.advanceTo(a.nextAppointment(),wind);
    }
    Values sample() const {
        Values v{};
        for(unsigned i=0;i<3;++i) {
            v[i]=volumes[i].air().inventory().joules;
            v[3+i]=double(volumes[i].ticks());
        }
        v[6]=wind;v[7]=burning;
        return v;
    }
};

struct Diffusion {
    static constexpr Box world{{},{8,8,8}};
    static constexpr Vec a{3.75,4.25,4.25},b{4.25,4.25,4.25};
    SharedAir events{8,8,world,{},{.pitch=.5,.threshold=1,.persistent=true}};
    SharedAir indexed=events;
    size_t owners{},crossings{};
    bool active=true;
    unsigned charges=4;
    bool inject=true;
    bool key(int k) {
        if(k=='V')active=!active;
        else {
            if(inject || !charges)return false;
            inject=true;
        }
        return true;
    }
    void advance(unsigned tick) {
        if(tick%3)return;
        SharedAir::Deposit seed[]={{a,{1e-4,0}},{b,{0,-6}}};
        AirMixing law{.02,.02,.001,1e-6,true,AirMixing::Schedule::events};
        if(!active)law.heat=law.soot=0;
        auto inputs=std::span(seed).first(inject?2:0);
        auto q=events.advance(step,0,{},inputs,law);
        law.schedule=AirMixing::Schedule::indexed;
        indexed.advance(step,0,{},inputs,law);
        if(inject){--charges;inject=false;}
        owners+=q.mixOwners;
        crossings+=q.ownerCrossings;
    }
    Values sample() const {
        return {double(owners),double(crossings),double(charges),events.inventory().joules,
                events.at(a).joules-indexed.at(a).joules,events.inventory().smoke,double(active)};
    }
};
} // namespace atmosphere
