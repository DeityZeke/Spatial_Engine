#include "allocation_meter.hpp"
#include "../tests/lining_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <numeric>
#include <optional>
#include <string_view>

using namespace hearth_fixture;
namespace {
using Clock=std::chrono::steady_clock;
using R=SharedAir::Resolution;
using E=CombustionAir::Execution;
constexpr std::string_view label(E e) {
    switch(e) {
        case E::scan:return "scan";
        case E::local:return "local";
        case E::selective:return "selective";
        case E::soa:return "soa";
        case E::indexed:return "indexed";
        case E::shared:return "shared";
        case E::movement:return "movement";
        case E::interval:return "interval";
        case E::distributedMovement:return "spread-movement";
        case E::distributedInterval:return "spread-interval";
        case E::incremental:return "incremental";
        case E::distributedIncremental:return "spread-incremental";
        case E::deferred:return "deferred";
        case E::predicted:return "predicted";
        case E::equivalent:return "equivalent";
    }
    throw std::invalid_argument("Unknown execution");
}
constexpr int ticks=1200;
constexpr double stock=6;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {if(!ok) throw std::runtime_error("Coupled history invariant");}
Vec location(int site) {return {64.25,.25,site<0?256.25:96.25+16*(site%20)};}

// Translate the same local geometry and layered state at every stop.
// Rebuild both contact and pressure geometry from the new absolute placement.
void place(Chamber &box,double z,int height) {
    double before=box.lining.stored();
    Vec delta{0,0,z-source.z};
    Scene scene;
    std::vector<AirMaterials::Slot> slots;
    for(auto &s:box.lining.slots()) {
        auto owner=std::make_shared<MaterialAssembly>(*s.owner);
        unsigned id=unsigned(slots.size()+1);
        owner->place(id,{delta});
        auto b=owner->definitions().front().support;
        if(s.installed) gridBox(scene,{b.lo+delta,b.hi+delta},id,0);
        slots.push_back({owner,s.installed});
    }
    box.panels=IndependentAir::panels(512,height,scene);
    box.lining=AirMaterials(box.panels,std::move(slots));
    check(box.lining.stored()==before);
}

struct Ledger {
    double kg{},released{},other{},exportJ{},exportG{},exportO{},net{};
    void add(const CombustionAir::Work &w,AirMaterials::Receipt q) {
        kg+=w.used.fuelKg;
        released+=w.used.releasedJ;
        other+=w.used.radiantJ+w.used.materialJ+w.used.dryingJ;
        exportJ+=w.air.exported.joules;
        exportG+=w.air.exported.smoke;
        exportO+=w.exportedDeficit;
        net+=q.net();
    }
};
struct Errors {
    double energy{},wall{},soot{},oxygen{},fuel{};
    void audit(const CombustionAir &a,const Ledger &l,double stored,int burners=2) {
        auto gas=a.air().inventory();
        double left=0;
        for(auto &f:a.sources()) left+=f.charge.use(f.burner.fuel).fuelKg;
        auto update=[](double &x,double e,double limit){
            check(std::abs(e)<limit);
            x=std::max(x,std::abs(e));
        };
        update(fuel,left+l.kg-burners*stock,1e-8);
        update(energy,l.kg*16.8e6-l.released,.01);
        update(energy,l.released-l.other-gas.joules-l.exportJ-stored,.01);
        update(wall,l.net+stored,.01);
        update(soot,l.kg*2.1-gas.smoke-l.exportG,1e-7);
        update(oxygen,l.kg*1.244/FuelCharge::oxygenKgPerM3-a.deficit()-l.exportO,1e-7);
    }
};

// Buffer diagnostics outside the timed call. Trace rows never participate
// in decisions, and the allocation meter excludes this fixed storage.
struct Tick {
    double us,project,prepare,gas,oxygen,publish,support;
    size_t allocations,live,regions,tiles,expired,newWindows,invalidated,holds,renewTiles,largest,
        plans,planTiles,refusals,age,adds,resets,solves,operators,bindings,retries;
    double gasBind,oxygenBind,adjacent,runs,discard,layout;
    size_t gasTiles,oxygenTiles,gasKept,oxygenKept,edges,dropped,appended,copied,layouts,gasMerge;
    static constexpr auto header="history,sites,method,tick,us,projection_us,plan_us,gas_us,oxygen_us,"
        "publish_us,support_us,allocations,live_bytes,regions,tiles,expired,new_windows,invalidated,"
        "holds,renew_tiles,largest,plans,plan_tiles,refusals,age,basis_adds,basis_resets,solves,"
        "operators,bindings,retries,gas_bind_us,oxygen_bind_us,adjacent_us,runs_us,discard_us,layout_us,"
        "gas_probes,oxygen_probes,gas_kept,oxygen_kept,adjacent_rows,discarded,appended,order_copies,layout_copies,gas_merge";
    void capture(const CombustionAir::Work &w,double elapsed,size_t calls,size_t base) {
        using W=SharedAir::Work;
        auto &a=w.air;
        *this={elapsed,a.us[W::projection],a.planUs,a.gasUs,w.oxygenUs,a.us[W::publication],a.us[W::support],
            allocation::calls-calls,allocation::live-base,a.regions,a.cells,a.expired,a.renewals-a.expired,
            a.invalidated,a.holds,a.renewTiles,a.largestRenewal,a.planned,a.planTiles,a.refusals,a.oldest,
            a.basisAdds,a.basisResets,a.solves,a.operators,a.routeBuilds+w.oxygenBindings,w.oxygenRetries,
            a.bindingUs,w.bindingUs,w.adjacentUs,w.runsUs,w.discardUs,w.layoutUs,
            a.routeTiles,w.routeTiles,a.retainedBoxes,w.retainedBoxes,w.adjacentRows,w.discarded,
            w.appended,w.orderCopies,w.layoutCopies,a.mergedGas};
    }
    void print(std::ostream &out,std::string_view name,int count,E method,int tick,bool newline=true) const {
        out<<name<<','<<count<<','<<label(method)<<','<<tick<<','<<us<<','<<project<<','<<prepare
           <<','<<gas<<','<<oxygen<<','<<publish<<','<<support<<','<<allocations<<','<<live<<','<<regions
           <<','<<tiles<<','<<expired<<','<<newWindows<<','<<invalidated<<','<<holds<<','<<renewTiles
           <<','<<largest<<','<<plans<<','<<planTiles<<','<<refusals<<','<<age<<','<<adds<<','<<resets
           <<','<<solves<<','<<operators<<','<<bindings<<','<<retries
           <<','<<gasBind<<','<<oxygenBind<<','<<adjacent<<','<<runs<<','<<discard<<','<<layout
           <<','<<gasTiles<<','<<oxygenTiles<<','<<gasKept<<','<<oxygenKept<<','<<edges<<','<<dropped
           <<','<<appended<<','<<copied<<','<<layouts<<','<<gasMerge;
        if(newline) out<<'\n';
    }
};

// Hold unrelated history constant within each comparison. An isolated
// weak deposit alternates between creating a key and touching it again.
// Stop both steady burners after the insert series and relocate one.
void routingTrial() {
    std::cout<<Tick::header<<",gas,oxygen,gas_published,oxygen_published,air_J,soot_g,deficit_m3,export_J,export_g,export_m3\n";
    std::cout<<std::setprecision(12);
    for(int background:{0,512,4096}) {
        constexpr Box extent{{},{128,4,128}};
        constexpr std::array methods{E::indexed,E::incremental};
        auto world=[&](E e) {
            CombustionAir a(128,4,extent,R::fine,true,e);
            FuelProperties weak;
            weak.radiantShare=.999999;
            weak.materialShare=0;
            auto pilot=a.light(source,stock,rate,FuelCharge(weak));
            for(int i=0;i<background;++i) {
                a.relocate(pilot,{32.25+i%64,.25,32.25+i/64});
                check(!a.advance(0).air.regions);
            }
            a.enable(pilot,false);
            for(double x:{8.25,112.25}) a.light({x,.25,8.25},stock,rate);
            for(int t=0;t<600;++t) a.advance(0);
            a.enable(pilot,true);
            return a;
        };
        auto base=allocation::live;
        auto control=world(methods[0]);
        auto controlBytes=allocation::live-base;
        auto candidate=world(methods[1]);
        auto candidateBytes=allocation::live-base-controlBytes;
        for(int t=0;t<400;++t) {
            for(int position:{0,1}) {
                int i=position^((t/2)%2);
                auto &a=i?candidate:control;
                if(t<128) a.relocate(0,{24.25,.25,32.25+t/2});
                if(t==128) {
                    for(int j=0;j<3;++j) a.enable(j,false);
                    a.relocate(1,{12.25,.25,8.25});
                    a.enable(1,true);
                }
                auto calls=allocation::calls,live=allocation::live;
                auto start=Clock::now();
                auto w=a.advance(0);
                double us=elapsed(start);
                Tick row;
                auto &bytes=i?candidateBytes:controlBytes;
                row.capture(w,us,calls,live-bytes);
                bytes=row.live;
                auto gas=a.air().inventory();
                row.print(std::cout,t>=128?"relocate":t%2?"revisit":"insert",background,methods[i],t+1,false);
                std::cout<<','<<a.air().records()<<','<<a.oxygenRecords()<<','<<w.air.gasPublished
                         <<','<<w.oxygenPublished<<','<<gas.joules<<','<<gas.smoke<<','<<a.deficit()
                         <<','<<w.air.exported.joules<<','<<w.air.exported.smoke<<','<<w.exportedDeficit<<'\n';
            }
            check(control.air().inventory()==candidate.air().inventory());
            check(control.deficit()==candidate.deficit());
            check(control.air().records()==candidate.air().records());
            check(control.oxygenRecords()==candidate.oxygenRecords());
        }
    }
}

// The isolated fixture has one cooling source. With 20 sources the first
// two stay lit throughout the measured minute. All audits are outside advance.
void evolutionTrial(E method,int count) {
    struct Row {
        double us,audit,probe,settle,heat,soot,missing,pointJ,pointO;
        size_t bytes,gather,gas,oxygen,plans,defer,skips,settled,triggers,renew,held;
    };
    std::vector<Row> rows(ticks);
    auto base=allocation::live;
    CombustionAir a(512,6,{{},{512,6,512}},R::fine,true,method);
    for(int j=0;j<count;++j) a.light(location(j/2)+Vec{384.*(j%2),0,0},stock,rate);
    Ledger ledger;
    Errors errors;
    Vec p=location((count-1)/2);
    for(int t=-4*ticks;t<ticks;++t) {
        if(t==-3*ticks) for(int j=count==1?0:2;j<count;++j) a.enable(j,false);
        auto start=Clock::now();
        auto w=a.advance(0);
        double us=elapsed(start);
        ledger.add(w,{});
        start=Clock::now();
        errors.audit(a,ledger,0,count);
        double audit=elapsed(start);
        if(t<0) continue;
        auto &s=w.air;
        start=Clock::now();
        auto v=a.air().at(p);
        auto o=a.oxygen(p);
        double probe=elapsed(start);
        rows[t]={us,audit,probe,s.settleUs,ledger.released-ledger.other-ledger.exportJ,
            ledger.kg*2.1-ledger.exportG,ledger.kg*1.244/FuelCharge::oxygenKgPerM3-ledger.exportO,
            v.joules,o,allocation::live-base,s.gathered,s.gasPublished,w.oxygenPublished,s.planTiles,
            s.deferredTiles,s.guardSkips,s.settledTiles,s.triggerVisits,s.renewals,s.holds};
    }
    std::cout<<"sources,method,tick,advance_us,audit_us,probe_us,settle_us,live_bytes,gathered,gas_writes,oxygen_writes,"
               "plan_tiles,deferred_tiles,guard_skips,settled_tiles,trigger_visits,renewals,holds,ledger_J,ledger_g,"
               "ledger_m3,probe_J,probe_O2,error_J,error_g,error_m3\n";
    int i=0;
    for(auto &v:rows) std::cout<<count<<','<<label(method)<<','<<++i<<','<<v.us<<','<<v.audit<<','<<v.probe
        <<','<<v.settle<<','<<v.bytes<<','<<v.gather<<','<<v.gas<<','<<v.oxygen<<','<<v.plans<<','<<v.defer
        <<','<<v.skips<<','<<v.settled<<','<<v.triggers<<','<<v.renew<<','<<v.held<<','<<v.heat<<','<<v.soot
        <<','<<v.missing<<','<<v.pointJ<<','<<v.pointO<<','<<errors.energy<<','<<errors.soot<<','<<errors.oxygen<<'\n';
}

void renewalTrial(E method,int count,bool offset) {
    std::vector<Tick> trace(ticks);
    auto base=allocation::live;
    CombustionAir a(512,6,{{},{512,6,512}},R::fine,true,method);
    for(int j=0;j<count;++j) a.light(location(j/2)+Vec{384.*(j%2),0,0},stock,rate);
    Ledger ledger;
    Errors errors;
    for(int t=-4*ticks;t<ticks;++t) {
        if(t>=-3*ticks && t<-3*ticks+count) for(int j=2;j<count;++j)
            if(t+3*ticks==(offset?j-2:0)) a.enable(j,false);
        auto calls=allocation::calls;
        auto start=Clock::now();
        auto w=a.advance(0);
        double us=elapsed(start);
        if(t>=0) trace[t].capture(w,us,calls,base);
        ledger.add(w,{});
        errors.audit(a,ledger,0,count);
    }
    std::cout<<Tick::header<<'\n';
    for(int t=0;t<ticks;++t) trace[t].print(std::cout,offset?"offset":"together",count,method,t+1);
}

struct Traffic {
    double gas{},binding{},donors{},faces{},weights{},replayed{},reads{},retries{};
    size_t bytes{},windowBytes{},age{};
    double renew{},hold{},plans{},tiles{},refused{};
    void add(const CombustionAir::Work &w) {
        gas+=w.air.gasUs;
        binding+=w.air.bindingUs;
        donors+=w.air.preparedDonors;
        faces+=w.air.transfers;
        weights+=w.air.weights;
        replayed+=w.sharedFaces;
        reads+=w.sharedDonors;
        bytes=std::max(bytes,w.air.preparedBytes);
        retries+=w.oxygenRetries;
        renew+=w.air.renewals;
        hold+=w.air.holds;
        plans+=w.air.planned;
        tiles+=w.air.planTiles;
        refused+=w.air.refusals;
        windowBytes=std::max(windowBytes,w.air.planBytes);
        age=std::max(age,w.air.oldest);
    }
    static constexpr auto header=",gas_us,binding_us,prepared_donors,gas_faces,weights,replayed_faces,"
                                 "replayed_donors,prepared_bytes,oxygen_retries,renewals,holds,plans,plan_tiles,refusals,window_bytes,max_age";
    void print(int n) const {
        std::cout<<','<<gas/n<<','<<binding/n<<','<<donors/n<<','<<faces/n<<','<<weights/n
                 <<','<<replayed/n<<','<<reads/n<<','<<bytes<<','<<retries
                 <<','<<renew/n<<','<<hold/n<<','<<plans/n<<','<<tiles/n<<','<<refused/n<<','<<windowBytes<<','<<age;
    }
};

// Keep both burner slots and the same world while varying only the retained
// population. No special initialization access to either channel.
void quietSweep() {
    std::cout<<"execution,background,phase,mean_us,p99_us,allocations,idle_ticks,gas,oxygen,"
               "gas_donors,oxygen_donors,air_J,soot_g,deficit_m3,gas_staged,oxygen_staged,gas_published,oxygen_published,retries,live_bytes\n";
    for(int count:{0,64,512,2048,4096}) for(auto mode:{E::scan,E::local,E::selective,E::soa,E::indexed,E::shared}) {
        auto base=allocation::live;
        CombustionAir a(128,6,{{},{128,6,128}},R::fine,false,mode);
        constexpr Vec fire{8.25,.25,8.25};
        auto id=a.light(fire,1,rate);
        // A separate finite pilot deposits one pulse per remote address.
        FuelProperties weak;
        weak.radiantShare=.999999;
        weak.materialShare=0;
        a.enable(id,false);
        auto pilot=a.light(fire,1,rate,FuelCharge(weak));
        for(int i=0;i<count;++i) {
            a.relocate(pilot,{32.25+i%64,.25,32.25+i/64});
            check(!a.advance(0).air.regions);
        }
        a.enable(pilot,false);
        a.advance(0);
        auto prior=a.air().inventory();
        auto deficit=a.deficit();
        check(a.air().records()==size_t(count) && a.oxygenRecords()==size_t(count));
        for(bool lit:{false,true}) {
            a.enable(id,lit);
            if(lit) for(int i=0;i<ticks;++i) a.advance(0);
            auto calls=allocation::calls;
            size_t idle=0;
            double gas=0,oxygen=0,gs=0,os=0,gp=0,op=0,retries=0;
            std::array<double,ticks> times;
            for(auto &us:times) {
                auto start=Clock::now();
                auto w=a.advance(0);
                us=elapsed(start);
                idle+=w.idle;
                gas+=w.air.gasDonors;
                oxygen+=w.oxygenDonors;
                gs+=w.air.gasStaged;os+=w.oxygenStaged;
                gp+=w.air.gasPublished;op+=w.oxygenPublished;retries+=w.oxygenRetries;
            }
            auto allocations=allocation::calls-calls;
            auto total=a.air().inventory();
            if(!lit) {
                check(total==prior && a.deficit()==deficit);
                if(mode!=E::scan) check(idle==ticks && !allocations && !gas && !oxygen);
            }
            if(mode!=E::scan && mode!=E::local)
                check(gs==gas && os==oxygen && gp==gas && op==oxygen && !retries);
            check(a.air().inventory({{32,0,32},{96,1,96}})==prior);
            std::sort(times.begin(),times.end());
            std::cout<<label(mode)<<','<<count<<','<<(lit?"nearby":"idle")
              <<','<<std::accumulate(times.begin(),times.end(),0.)/ticks<<','<<times[1187]
              <<','<<allocations<<','<<idle<<','<<a.air().records()<<','<<a.oxygenRecords()
              <<','<<gas/ticks<<','<<oxygen/ticks<<','<<total.joules<<','<<total.smoke<<','<<a.deficit()
              <<','<<gs/ticks<<','<<os/ticks<<','<<gp/ticks<<','<<op/ticks<<','<<retries
              <<','<<allocation::live-base<<std::endl;
        }
    }
}

// Isolate the layout comparison inside a single process. Each candidate
// advances its own world. Rotate all six orders over the steady minute.
void layoutTrial(std::string_view trial) {
    bool residual=trial=="residual";
    const auto methods=residual?std::array{E::indexed,E::movement,E::interval}:
                       trial=="transport"?std::array{E::selective,E::indexed,E::shared}:std::array{E::local,E::selective,E::soa};
    std::cout<<"fires,phase,block,position,execution,ticks,mean_us,p99_us,projection_us,transfer_us,"
               "oxygen_us,publication_us,allocs,gas,gas_staged,gas_published,gas_bindings,solves,"
               "air_J,soot_g,deficit_m3,export_J,export_g,export_m3"<<Traffic::header<<"\n";
    for(int count:{2,20}) {
        std::array<std::optional<CombustionAir>,3> worlds;
        std::array<Ledger,3> ledgers{};
        for(size_t i=0;i<methods.size();++i) {
            auto &a=worlds[i].emplace(512,6,Box{{},{512,6,512}},R::fine,true,methods[i]);
            for(int j=0;j<count;++j) a.light(location(j/2)+Vec{384.*(j%2),0,0},stock,rate);
        }
        std::array order{0,1,2};
        for(int block=0;block<=6;++block) {
            // All sites burn for a minute. Retire all but the first pair
            // for three minutes before rotating the measured blocks.
            if(residual && block==1) for(int i:order) {
                auto &a=*worlds[i];
                for(int k=2;k<count;++k) a.enable(k,false);
                for(int k=0;k<3*ticks;++k) ledgers[i].add(a.advance(0),{});
            }
            int steps=block?ticks/6:ticks;
            int position=0;
            for(int i:order) {
                auto &a=*worlds[i];
                auto &l=ledgers[i];
                double project=0,transfer=0,oxygen=0,publish=0,staged=0,writes=0;
                Traffic traffic;
                size_t bindings=0,solves=0;
                std::array<double,ticks> times;
                auto calls=allocation::calls;
                for(int j=0;j<steps;++j) {
                    auto t=Clock::now();
                    auto w=a.advance(0);
                    times[j]=elapsed(t);
                    traffic.add(w);
                    project+=w.air.us[SharedAir::Work::projection];
                    transfer+=w.air.us[SharedAir::Work::transfer];
                    publish+=w.air.us[SharedAir::Work::publication];
                    oxygen+=w.oxygenUs;
                    staged+=w.air.gasStaged;
                    writes+=w.air.gasPublished;
                    bindings+=w.air.routeBuilds;
                    solves+=w.air.solves;
                    l.add(w,{});
                }
                auto allocs=allocation::calls-calls;
                auto gas=a.air().inventory();
                check(std::abs(l.kg*16.8e6-l.other-gas.joules-l.exportJ)<.01);
                check(std::abs(l.kg*2.1-gas.smoke-l.exportG)<1e-7);
                check(std::abs(l.kg*1.244/FuelCharge::oxygenKgPerM3-a.deficit()-l.exportO)<1e-7);
                std::sort(times.begin(),times.begin()+steps);
                std::cout<<count<<','<<(block?"steady":"growth")<<','<<block<<','<<++position
                  <<','<<label(methods[i])<<','<<steps<<','<<std::accumulate(times.begin(),times.begin()+steps,0.)/steps
                  <<','<<times[steps*99/100-1]<<','<<project/steps<<','<<transfer/steps<<','<<oxygen/steps
                  <<','<<publish/steps<<','<<allocs<<','<<a.air().records()<<','<<staged/steps<<','<<writes/steps
                  <<','<<bindings<<','<<solves<<','<<gas.joules<<','<<gas.smoke<<','<<a.deficit()
                  <<','<<l.exportJ<<','<<l.exportG<<','<<l.exportO;
                traffic.print(steps);
                std::cout<<std::endl;
            }
            if(!(residual && block && count>2)) for(int i:{1,2}) {
                check(worlds[i]->air().inventory()==worlds[0]->air().inventory());
                check(worlds[i]->deficit()==worlds[0]->deficit());
                check(ledgers[i].exportJ==ledgers[0].exportJ && ledgers[i].exportG==ledgers[0].exportG &&
                      ledgers[i].exportO==ledgers[0].exportO);
            }
            if(block) std::next_permutation(order.begin(),order.end());
        }
    }
}

// Independent end-of-phase census. Save the occupied centres immediately
// before the final step and query its published normal fluxes afterwards.
struct FaceProbe {
    std::array<Vec,12*8*12> donors;
    size_t count{},faces{},exits{},targets{};
    void before(const SharedAir &a) {
        for(double x=.25;x<6;x+=.5) for(double y=.25;y<4;y+=.5) for(double z=.25;z<6;z+=.5) {
            Vec p{x,y,z};
            if(a.at(p)!=SharedAir::Contents{}) donors[count++]=p;
        }
        check(count==a.records());
    }
    void after(const SharedAir &a) {
        std::array<bool,12*8*12> received{};
        for(size_t i=0;i<count;++i) for(int d=0;d<3;++d) for(int sign:{-1,1}) {
            constexpr Vec half[]={{.25,0,0},{0,.25,0},{0,0,.25}};
            Vec p=donors[i]+half[d]*sign;
            if(a.flux(p,d)*sign<=0) continue;
            ++faces;
            p=p+half[d]*sign;
            if(!world.contains(p)) {++exits;continue;}
            auto &seen=received[int(2*p.x)+12*(int(2*p.y)+8*int(2*p.z))];
            if(!seen) {++targets;seen=true;}
        }
    }
};

void chamberTrial() {
    std::cout<<"execution,phase,wind,mean_us,p99_us,projection_us,transfer_us,oxygen_us,publication_us,"
               "bindings,operators,gas,oxygen,last_faces,last_targets,last_exits,shaft_m3s,air_J,wall_J,"
               "soot_g,deficit_m3,export_J,export_g,export_m3"<<Traffic::header<<"\n";
    struct Phase {const char *name;bool sealed;double wind;bool lit;};
    constexpr Phase phases[]={{"sealed",true,0,true},{"vent",false,0,true},{"wind",false,.75,true},
        {"reverse",false,-.75,true},{"close",true,-.75,true},{"off",true,0,false},{"release",false,0,false}};
    for(auto method:{E::scan,E::selective,E::indexed,E::shared}) {
        Chamber box(timber);
        CombustionAir a(6,4,world,R::fine,true,method);
        a.light(source,stock,rate);
        Ledger ledger;
        bool closed=true;
        for(auto [name,sealed,wind,lit]:phases) {
            if(closed!=sealed) box.bind(sealed);
            closed=sealed;
            a.enable(0,lit);
            FaceProbe probe;
            Traffic traffic;
            constexpr int steps=300;
            std::array<double,steps> times;
            double project=0,transfer=0,oxygen=0,publish=0;
            size_t bindings=0,operators=0;
            for(int j=0;j<steps;++j) {
                if(j==steps-1) probe.before(a.air());
                auto start=Clock::now();
                auto w=a.advance(wind,box.panels,&box.lining);
                times[j]=elapsed(start);
                if(j==steps-1) {
                    probe.after(a.air());
                    check(probe.faces==w.air.transfers);
                }
                traffic.add(w);
                ledger.add(w,box.lining.last());
                project+=w.air.us[SharedAir::Work::projection];
                transfer+=w.air.us[SharedAir::Work::transfer];
                publish+=w.air.us[SharedAir::Work::publication];
                oxygen+=w.oxygenUs;
                bindings+=w.air.routeBuilds;
                operators+=w.air.operators;
            }
            auto gas=a.air().inventory();
            auto &l=ledger;
            check(std::abs(l.released-l.other-gas.joules-l.exportJ-box.lining.stored())<.01);
            check(std::abs(l.kg*2.1-gas.smoke-l.exportG)<1e-7);
            check(std::abs(l.kg*1.244/FuelCharge::oxygenKgPerM3-a.deficit()-l.exportO)<1e-7);
            std::sort(times.begin(),times.end());
            std::cout<<label(method)<<','<<name<<','<<wind<<','<<std::accumulate(times.begin(),times.end(),0.)/steps
              <<','<<times[296]<<','<<project/steps<<','<<transfer/steps<<','<<oxygen/steps<<','<<publish/steps
              <<','<<bindings<<','<<operators<<','<<a.air().records()<<','<<a.oxygenRecords()
              <<','<<probe.faces<<','<<probe.targets<<','<<probe.exits<<','<<a.air().flux(flue,1)
              <<','<<gas.joules<<','<<box.lining.stored()<<','<<gas.smoke<<','<<a.deficit()
              <<','<<l.exportJ<<','<<l.exportG<<','<<l.exportO;
            traffic.print(steps);
            std::cout<<std::endl;
        }
    }
}

// Compare the same weak history at several clocks. Sample every centre
// independently of the solver's allocated support, including ambient air.
void cadenceTrial(bool pair) {
    struct Variant {
        E mode;
        unsigned period;
        CombustionAir air;
        Chamber box{timber};
        Ledger ledger;
        Variant(E e,unsigned n,bool pair):mode(e),period(n),
            air(pair?512:6,4,pair?Box{{},{512,4,512}}:world,R::fine,true,e,n),box(timber,pair) {
            for(int i:{0,1}) air.light(source+Vec{pair?61.+384*i:0,0,0},stock,rate);
            air.enable(1,pair);
        }
    };
    struct Sample {
        Traffic traffic;
        Errors errors;
        std::vector<double> times;
        double project{},oxygen{},temp{},soot{},o2{},flow{},heat{},wall{},intensity{};
        int firstDraft=-1,firstHalf=-1;
    };
    std::vector<Variant> cases;
    cases.emplace_back(E::indexed,1,pair);
    for(unsigned n:{2,8,32}) {
        for(auto e:{E::movement,E::interval}) cases.emplace_back(e,n,pair);
        if(pair) for(auto e:{E::distributedMovement,E::distributedInterval}) cases.emplace_back(e,n,pair);
    }
    std::cout<<"phase,execution,period,ticks,mean_us,p99_us,projection_us,oxygen_us,peak_delta_K,"
               "peak_delta_g_m3,peak_delta_O2,peak_delta_flue_m3s,peak_delta_J,peak_delta_wall_J,"
               "peak_delta_intensity,first_draft_tick,first_below_half_tick,air_J,wall_J,soot_g,"
               "deficit_m3,export_J,export_g,export_m3,error_J,soot_error_g,O2_error_m3"<<Traffic::header<<"\n";
    auto phase=[&](std::string_view name,int steps,bool lit,bool walls,double speed) {
        std::vector<Sample> results(cases.size());
        for(auto &v:cases) {
            v.air.enable(0,lit);
            if(pair) v.air.enable(1,lit);
            if(name=="seal" && pair) v.box.bind(true);
            if(name=="vent") v.box.bind(false);
        }
        auto &ref=cases.front();
        auto diff=[](double &peak,double v){peak=std::max(peak,std::abs(v));};
        for(int t=1;t<=steps;++t) {
            for(size_t j=0;j<cases.size();++j) {
                auto &v=cases[j];
                auto &a=v.air;
                auto &r=results[j];
                auto start=Clock::now();
                auto w=a.advance(speed,walls?v.box.panels:nullptr,walls?&v.box.lining:nullptr);
                r.times.push_back(elapsed(start));
                r.traffic.add(w);
                r.project+=w.air.us[SharedAir::Work::projection];
                r.oxygen+=w.oxygenUs;
                v.ledger.add(w,walls?v.box.lining.last():AirMaterials::Receipt{});
                r.errors.audit(a,v.ledger,v.box.lining.stored());
                if(lit || speed || walls) check(!w.air.holds && !w.air.renewals);
                // Probe both chambers. The event times track the second
                // chamber, which receives a shortened first window.
                for(int side=0;side<(pair?2:1);++side) {
                    Vec shaft=flue+Vec{pair?61.+384*side:0,0,0};
                    auto q=a.air().flux(shaft,1);
                    if(name=="seal") check(q==0);
                    if(name=="vent" && t==1) check(q>.001);
                    auto intensity=a.sources()[side].intensity;
                    if(side==int(pair)) {
                        if(q>.001 && r.firstDraft<0) r.firstDraft=t;
                        if(lit && intensity<.5 && r.firstHalf<0) r.firstHalf=t;
                    }
                    diff(r.flow,q-ref.air.air().flux(shaft,1));
                    diff(r.intensity,intensity-ref.air.sources()[side].intensity);
                }
                if(!j) continue;
                diff(r.wall,v.box.lining.stored()-ref.box.lining.stored());
                diff(r.heat,a.air().inventory().joules-ref.air.air().inventory().joules);
                if(t!=1 && t%20 && t!=steps) continue;
                for(int side=0;side<(pair?2:1);++side)
                for(double x=.25;x<6;x+=.5) for(double y=.25;y<4;y+=.5) for(double z=.25;z<6;z+=.5) {
                    Vec p{x+(pair?61.+384*side:0),y,z};
                    auto u=a.air().at(p),b=ref.air.air().at(p);
                    diff(r.temp,(u.joules-b.joules)/150);
                    diff(r.soot,(u.smoke-b.smoke)/.125);
                    diff(r.o2,a.oxygen(p)-ref.air.oxygen(p));
                }
            }
        }
        for(size_t j=0;j<cases.size();++j) {
            auto &v=cases[j];
            auto &r=results[j];
            if(name=="seal") check(r.firstHalf>0);
            auto &l=v.ledger;
            auto gas=v.air.air().inventory();
            auto &times=r.times;
            std::sort(times.begin(),times.end());
            std::cout<<name<<','<<label(v.mode)<<','<<v.period<<','<<steps
                <<','<<std::accumulate(times.begin(),times.end(),0.)/steps<<','<<times[steps*99/100]
                <<','<<r.project/steps<<','<<r.oxygen/steps<<','<<r.temp<<','<<r.soot<<','<<r.o2
                <<','<<r.flow<<','<<r.heat<<','<<r.wall<<','<<r.intensity<<','<<r.firstDraft<<','<<r.firstHalf
                <<','<<gas.joules<<','<<v.box.lining.stored()<<','<<gas.smoke<<','<<v.air.deficit()
                <<','<<l.exportJ<<','<<l.exportG<<','<<l.exportO<<','<<r.errors.energy
                <<','<<r.errors.soot<<','<<r.errors.oxygen;
            r.traffic.print(steps);
            std::cout<<std::endl;
        }
    };
    phase("open",ticks,true,false,0);
    phase("cool",5*ticks+3,false,false,0);
    phase("gust",31,false,false,.75);
    phase("recover",407,false,false,0);
    phase("seal",2*ticks,true,true,0);
    phase("vent",ticks,true,true,0);
    phase("residual",ticks,false,true,0);
}

void trial(std::string_view schedule,std::string_view walls,R mode,int height,E execution,const char *traceFile) {
    std::ofstream out;
    std::vector<Tick> trace;
    if(traceFile) {
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(traceFile);
        out<<Tick::header<<'\n';
        trace.resize(ticks);
    }
    bool shuttle=schedule=="shuttle",leave=schedule=="leave",fade=schedule=="fade";
    bool move=schedule=="move" || shuttle || leave;
    bool films=walls=="timber";
    auto base=allocation::live;
    std::optional<Chamber> box;
    if(walls!="open") box.emplace(timber,true);
    CombustionAir air(512,height,{{},{512,double(height),512}},mode,true,execution);
    Vec origin=location(move?0:-1);
    for(int i:{0,1}) air.light(origin+Vec{384.*i,0,0},stock,rate);
    Ledger l;
    // These vented and open fixtures have enough oxygen for full feed.
    // Predict the cumulative debit from the schedule, independent of receipts.
    int commanded=0;
    int last=fade?3:leave?6:move?63:60;
    for(int minute=1;minute<=last+(fade?60:5);++minute) {
        int site=move?(std::min(minute,last)-1)/3:-1;
        if(shuttle) site%=2;
        Vec p=location(site);
        double setup=0;
        allocation::peak=allocation::live;
        if(minute==1 || (move && minute<=last && minute%3==1)) {
            auto t=Clock::now();
            if(box && (!leave || minute==1)) place(*box,p.z,height);
            for(int i:{0,1}) {
                air.relocate(i,p+Vec{384.*i,0,0});
                air.enable(i,true);
            }
            setup=elapsed(t);
        }
        if(minute==last+1) for(int i:{0,1}) air.enable(i,false);
        auto incoming=air.air().at(p);
        auto calls=allocation::calls;
        Traffic traffic;
        Errors worst;
        std::array<double,ticks> times;
        double from=0,to=0,flow=0,regions=0,unknowns=0,tiles=0,project=0,transfer=0,publish=0;
        double oxygen=0,prep=0,copy=0,exchange=0,deposit=0;
        size_t builds=0,solves=0,hits=0,copies=0,over=0;
        size_t idle=0,gasBindings=0,oxygenBindings=0,layouts=0;
        double gathered=0,donors=0,oxygenDonors=0,gs=0,os=0,gp=0,op=0,retries=0;
        for(int i=0;i<ticks;++i) {
            bool pause=move && minute%3==0 && minute<last && i==ticks-1;
            if(pause) for(int j:{0,1}) air.enable(j,false);
            if(minute<=last && !pause) ++commanded;
            auto prior=allocation::calls;
            auto t=Clock::now();
            auto w=air.advance(0,box?box->panels:nullptr,films?&box->lining:nullptr);
            times[i]=elapsed(t);
            if(traceFile) trace[i].capture(w,times[i],prior,base);
            traffic.add(w);
            over+=times[i]>50000;
            auto &a=w.air;
            auto &f=w.films;
            idle+=w.idle;
            gasBindings+=a.routeBuilds;oxygenBindings+=w.oxygenBindings;layouts+=w.oxygenLayouts;
            gs+=a.gasStaged;os+=w.oxygenStaged;gp+=a.gasPublished;op+=w.oxygenPublished;
            retries+=w.oxygenRetries;
            gathered+=a.gathered;donors+=a.gasDonors;oxygenDonors+=w.oxygenDonors;
            regions+=a.regions;tiles+=a.cells;unknowns+=a.unknowns;
            builds+=a.operators;solves+=a.solves;hits+=a.hits;
            project+=a.us[SharedAir::Work::projection];
            transfer+=a.us[SharedAir::Work::transfer];
            publish+=a.us[SharedAir::Work::publication];
            oxygen+=w.oxygenUs;prep+=f.prepareUs;copy+=f.copyUs;exchange+=f.exchangeUs;
            deposit+=f.depositUs;copies+=f.copies;
            auto q=films?box->lining.last():AirMaterials::Receipt{};
            from+=q.fromAir;to+=q.toAir;
            l.add(w,q);
            check(std::abs(l.kg-2*rate*dt*commanded)<1e-8);
            flow+=air.air().flux({p.x,2.5,p.z},1);
            worst.audit(air,l,box?box->lining.stored():0);
        }
        auto retained=allocation::live-base,peak=allocation::peak-base,allocs=allocation::calls-calls;
        auto &field=air.air();
        auto gas=field.inventory();
        double z=std::floor(p.z);
        auto c=air.census({{0,0,z-8},{512,double(height),z+8}});
        size_t oldActive=0,joined=0;
        int visited=shuttle && minute>3?2:std::min(20,site);
        for(int k=0;k<visited;++k) for(int side:{0,1}) {
            auto sample=location(k)+Vec{384.*side,0,0};
            auto id=field.operatorAt(sample);
            oldActive+=id && sample.z!=p.z;
            joined+=id && k>0 && field.sameRegion(sample,sample-Vec{0,0,16});
        }
        std::sort(times.begin(),times.end());
        auto mean=std::accumulate(times.begin(),times.end(),0.)/ticks;
        auto temp=[&](Vec v){return 12+field.at(v).joules/150;};
        std::cout<<schedule<<','<<walls<<','<<(mode==R::fine?"fine":"mixed")
          <<','<<height<<','<<minute<<','<<site<<','<<setup<<','<<mean<<','<<times[1139]<<','<<times[1187]
          <<','<<times.back()<<','<<over<<','<<project/ticks<<','<<transfer/ticks<<','<<publish/ticks
          <<','<<oxygen/ticks<<','<<prep/ticks<<','<<copy/ticks<<','<<exchange/ticks<<','<<deposit/ticks
          <<','<<copies<<','<<regions/ticks<<','<<tiles/ticks<<','<<unknowns/ticks<<','<<builds<<','<<solves
          <<','<<hits<<','<<allocs<<','<<retained<<','<<peak<<','<<c.recordBytes<<','<<field.records()
          <<','<<c.heat<<','<<c.soot<<','<<air.oxygenRecords()<<','<<c.hot<<','<<c.outsideGas<<','<<c.outsideOxygen
          <<','<<c.outsideRegions<<','<<oldActive<<','<<joined<<','<<c.outsideJ<<','<<c.outsideG<<','<<c.outsideDeficit
          <<','<<c.unprojectedGas<<','<<c.unprojectedOxygen<<','<<c.unprojectedJ<<','<<c.peakK
          <<','<<12+incoming.joules/150<<','<<incoming.smoke<<','<<temp(p)<<','<<temp(origin)<<','<<air.oxygen(p)
          <<','<<flow/ticks<<','<<from<<','<<to<<','<<(box?box->lining.stored():0)<<','<<gas.joules<<','<<l.exportJ
          <<','<<gas.smoke<<','<<l.exportG<<','<<air.deficit()<<','<<l.exportO<<','<<2*stock-l.kg<<','<<l.released
          <<','<<l.other<<','<<worst.energy<<','<<worst.wall<<','<<worst.soot<<','<<worst.oxygen<<','<<worst.fuel
          <<','<<label(execution)<<','<<idle<<','<<gasBindings<<','<<oxygenBindings<<','<<layouts
          <<','<<gathered/ticks<<','<<donors/ticks<<','<<oxygenDonors/ticks
          <<','<<gs/ticks<<','<<os/ticks<<','<<gp/ticks<<','<<op/ticks<<','<<retries;
        traffic.print(ticks);
        std::cout<<std::endl;
        if(traceFile) for(int i=0;i<ticks;++i)
            trace[i].print(out,schedule,move?20:2,execution,(minute-1)*ticks+i+1);
    }
}
}
int main(int argc,char **argv) try {
    if(argc==2 && (std::string_view(argv[1])=="layout" ||
                   std::string_view(argv[1])=="transport" || std::string_view(argv[1])=="residual")) {
        std::cout<<std::setprecision(12);
        layoutTrial(argv[1]);
        return 0;
    }
    if(argc==2 && (std::string_view(argv[1])=="cadence" || std::string_view(argv[1])=="pair")) {
        std::cout<<std::setprecision(12);
        cadenceTrial(std::string_view(argv[1])=="pair");
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="chamber") {
        std::cout<<std::setprecision(12);
        chamberTrial();
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="routing") {
        routingTrial();
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="quiet") {
        std::cout<<std::setprecision(12);
        quietSweep();
        return 0;
    }
    if(argc==4 && std::string_view(argv[1])=="evolution") {
        std::string_view count=argv[2];
        if(count!="1" && count!="20") return 2;
        for(auto e:{E::indexed,E::distributedInterval,E::distributedIncremental,E::deferred,E::predicted,E::equivalent})
            if(label(e)==argv[3]) {
                std::cout<<std::setprecision(17);
                evolutionTrial(e,count=="1"?1:20);
                return 0;
            }
        return 2;
    }
    if(argc==5 && std::string_view(argv[1])=="renew") {
        std::string_view history=argv[2],count=argv[3];
        if((history!="together" && history!="offset") || (count!="2" && count!="20")) return 2;
        for(auto e:{E::indexed,E::movement,E::interval,E::distributedMovement,E::distributedInterval,E::incremental,E::distributedIncremental,E::deferred,E::predicted,E::equivalent}) if(label(e)==argv[4]) {
            renewalTrial(e,count=="2"?2:20,history=="offset");
            return 0;
        }
        return 2;
    }
    if(argc<5 || argc>7) return 2;
    E execution=E::indexed;
    if(argc>=6) {
        for(auto e:{E::scan,E::local,E::selective,E::soa,E::indexed,E::shared,E::movement,E::interval,E::distributedMovement,E::distributedInterval,E::incremental,E::distributedIncremental,E::deferred,E::predicted,E::equivalent}) if(label(e)==argv[5]) execution=e;
        if(label(execution)!=argv[5]) return 2;
    }
    std::string_view schedule=argv[1],walls=argv[2],mode=argv[3],height=argv[4];
    if((schedule!="move" && schedule!="still" && schedule!="shuttle" && schedule!="leave" && schedule!="fade") ||
       (walls!="open" && walls!="timber" && walls!="isolated") ||
       (mode!="fine" && mode!="mixed") || (height!="6" && height!="8")) return 2;
    std::cout<<std::setprecision(12)
      <<"schedule,walls,mode,height_m,minute,site,placement_us,mean_us,p95_us,p99_us,max_us,over50ms,"
        "projection_us,transfer_us,publication_us,oxygen_us,prepare_us,copy_us,exchange_us,deposit_us,"
        "copies,regions,tiles,unknowns,builds,solves,hits,allocs,live_bytes,peak_bytes,record_bytes,gas,"
        "heat,soot,oxygen,hot,remote_gas,remote_oxygen,remote_regions,old_active,joined,remote_J,remote_g,"
        "remote_deficit_m3,unprojected_gas,unprojected_oxygen,unprojected_J,peak_K,incoming_C,incoming_g,"
        "source_C,origin_C,O2,flow_m3s,to_wall_J,to_air_J,wall_J,air_J,export_J,soot_g,export_g,deficit_m3,"
        "export_m3,left_kg,released_J,other_J,error_J,wall_error_J,soot_error_g,O2_error_m3,fuel_error_kg,"
        "execution,idle_ticks,gas_bindings,oxygen_bindings,oxygen_layouts,gathered,gas_donors,oxygen_donors,"
        "gas_staged,oxygen_staged,gas_published,oxygen_published,retries"<<Traffic::header<<"\n";
    trial(schedule,walls,mode=="fine"?R::fine:R::mixed,height=="6"?6:8,execution,argc==7?argv[6]:nullptr);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
