#include "draft_site.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <source_location>
using namespace clearing;
static void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Draft site test failed at line "+std::to_string(here.line()));
}
static void rejected(DraftSite &s,const save::Bytes &bad) {
    auto before=s.checkpoint();
    try {s.restore(bad); check(false);} catch(const std::invalid_argument &) {}
    check(s.checkpoint()==before);
}
static void woodFire() {
    DraftSite s(true),copy(true),legacy;
    auto &w=*s.wood;
    auto fire=[&]() -> const Burner & {return s.air.fires.front();};
    auto near=[](double a,double b,std::source_location here=std::source_location::current()){check(std::abs(a-b)<1e-7,here);};
    double power=fire().model.watts;
    near(power,12600);
    for(unsigned i=0;i<3;++i) {
        auto left=w.remaining(fire(),i);
        near(left.waterKg,.5*w.moisture[i]);
        near(left.fuelKg+left.waterKg,.5);
        if(i) check(fire().model.watts<power);
        power=fire().model.watts;
        for(int tick=0;tick<100;++tick) s.step();
        s.swapBundle();
    }
    auto u=w.spent(fire());
    near(u.fuelKg+u.waterKg,15*4.5/3600);
    near(u.waterKg,5*4.5/3600*.6);
    near(u.releasedJ,u.airJ+u.radiantJ+u.materialJ+u.dryingJ);
    near(u.airJ,s.air.generated.joules);
    double stock=fire().fuel;
    s.cycleRate();
    near(fire().model.watts,2800);
    s.swapBundle();s.swapBundle();s.swapBundle();
    near(fire().fuel,stock);
    auto saved=s.checkpoint();
    rejected(legacy,saved);
    rejected(copy,legacy.checkpoint());
    // Header followed by held, axis and three cursor coordinates.
    // Change selected index, feed, active slot or parked stock, then
    // repair the checksum to exercise the cross-owner checks.
    for(int byte:{28,32,36,50}) {
        auto bad=saved;
        bad[byte]^=128;
        records::Writer hash;
        hash.put(records::checksum(records::View(bad).subspan(8)));
        std::copy(hash.data.begin(),hash.data.end(),bad.begin()+4);
        rejected(copy,bad);
    }
    copy.restore(saved);
    for(int i=0;i<40;++i) {s.step();copy.step();}
    check(copy.checkpoint()==s.checkpoint());
    DraftSite open(true),sealed(true);
    auto oxygen=[](const DraftSite &site) {
        return site.air.at(site.air.fires.front().position).oxygen;
    };
    sealed.arrange(3);
    for(int i=0;i<7200;++i) {open.step();sealed.step();}
    check(sealed.air.fires[0].fuel>open.air.fires[0].fuel);
    check(oxygen(sealed)<.18 && oxygen(open)>.18);
    for(int i=0;i<800;++i) {open.step();sealed.step();}
    near(open.wood->spent(open.air.fires.front()).fuelKg,.5);
    auto produced=open.air.generated;
    for(int i=0;i<2;++i) open.step();
    near(open.air.generated.joules,produced.joules);
    auto empty=[&]() -> const Burner & {return open.air.fires.front();};
    check(!empty().on && !empty().fuel);
    near(open.wood->spent(empty()).fuelKg,.5);
    copy.restore(open.checkpoint());
    open.swapBundle();
    check(!empty().on && empty().fuel>0);
    open.swapBundle();open.swapBundle();
    check(!empty().on && !empty().fuel);
    sealed.arrange(6);
    for(int i=0;i<400;++i) sealed.step();
    check(oxygen(sealed)>.18);
    sealed.wood->validate(sealed.air);
}
static void panelParity() {
    DraftSite site(true);
    IndependentAir grid(6,6),mesh(6,6);
    grid.burners()=mesh.burners()=site.air.fires;
    site.arrange(3);
    site.axis=2;
    site.cursor[1]=1;
    site.cursor[2]=2;
    auto gridPolicy=IndependentAir::series(),meshPolicy=gridPolicy;
    for(int step:{203,41,32,28}) {
        if(step==41 || step==32) check(site.toggle());
        if(step==28) site.arrange(6);
        auto before=site.checkpoint();
        gridPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::grid));
        meshPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::mesh));
        gridPolicy.wind=meshPolicy.wind=.5;
        for(int i=0;i<step;++i) {
            grid.step(gridPolicy);mesh.step(meshPolicy);
        }
        check(grid.save()==mesh.save() && site.checkpoint()==before);
        auto soot=grid.at({2.75,1.75,1.75}).smoke;
        if(step==203) check(soot==0 && grid.exports().smoke==0);
        if(step==41) check(soot>0);
    }
}
// Exercise the player path with two independent headless oracles. The
// observed branch alternates views, saves, and samples every tick.
static void paired(Style style) {
    DraftSite lab(true,style),control(true);
    // Wood Fire normally starts with a shaft. Copy the identical initial
    // sheet identities and parked stock before advancing the standalone run.
    control.air=lab.air;
    control.cursor[1]=1;
    Comparison standalone(style);
    auto &solo=standalone.field;
    solo.burners()=control.air.fires;
    auto &policy=standalone.policy;
    auto run=[&](int ticks) {
        standalone.bind(control.air);
        policy.wind=control.air.wind;
        for(int i=0;i<ticks;++i) {
            lab.step();control.step();solo.step(policy,nullptr,nullptr,nullptr,&standalone.solids);
            lab.cycleView();
            auto f=lab.faces();
            auto probe=lab.selected(f);
            double sum=probe.low+probe.high+probe.whole;
            double expected=lab.adaptive()?lab.trial->flow.through(lab.axis,lab.target()):
                                      control.air.flow(lab.axis,lab.target());
            check(std::abs(sum-expected)<1e-10);
            check(lab.at(lab.fire().position).degrees>12);
            if(i%31==0) (void)lab.checkpoint();
        }
        check(lab.air.save()==control.air.save());
        check(lab.trial->field.save()==solo.save());
        check(lab.trial->solids.stored()==standalone.solids.stored());
        lab.trial->audit();
    };
    run(1203);
    check(lab.trial->field.exports().smoke==0);
    int slot=lab.occupant(lab.target());
    check(slot>=0);
    auto hot=lab.trial->solids.slots()[slot].owner;
    auto temperatures=[](const MaterialAssembly &m) {
        auto &b=m.solid().body;
        auto t=[&](int i) {return b.degrees(b.field().regions[i].value);};
        return std::array{t(0),t(1),t(2)};
    };
    auto before=temperatures(*hot);
    check(before[2]>before[1] && before[1]>before[0]);
    check(lab.toggle() && control.toggle());
    check(!lab.trial->fresh && lab.faces().empty());
    run(400);
    for(bool series:{false,true}) {
        lab.view=series?AirView::series:AirView::control;
        auto cut=lab.selected(lab.faces());
        check(cut.tiles.size()==4 && cut.high<0 && cut.low>0);
    }
    check(lab.trial->solids.slots()[slot].owner==hot);
    auto snapshot=lab.checkpoint();
    DraftSite resumed(true,style==Style::grid?Style::mesh:Style::grid);
    resumed.restore(snapshot);
    check(resumed.held==lab.held && !resumed.trial->fresh && resumed.faces().empty());
    check(resumed.checkpoint()==snapshot);
    rejected(resumed,control.checkpoint());
    rejected(control,snapshot);
    auto invalid=snapshot;
    invalid.back()^=1;
    rejected(resumed,invalid);
    // Damage only the second fuel account, repair the file checksum.
    invalid=snapshot;
    invalid[60]^=128;
    records::Writer hash;
    hash.put(records::checksum(records::View(invalid).subspan(8)));
    std::copy(hash.data.begin(),hash.data.end(),invalid.begin()+4);
    rejected(resumed,invalid);
    for(auto *s:{&resumed,&lab}) {
        --s->cursor[0];
        check(s->toggle() && s->occupant(s->target())==slot);
        auto &m=*s->trial->solids.slots()[slot].owner;
        check(temperatures(m)==before && m.budget().stored==hot->budget().stored);
        check(m.solid().body.pose().origin!=hot->solid().body.pose().origin);
        s->setWind(.6);
        s->cursor[2]=2;
        s->moveFire();
        s->swapBundle();
        s->cycleRate();
        check(s->toggleFire() && s->toggleFire());
        for(int i=0;i<42;++i) s->step();
        s->arrange(6);
        for(int i=0;i<39;++i) s->step();
        check(s->wood->selected==1 && s->trial->wood.selected==1);
    }
    check(resumed.checkpoint()==lab.checkpoint());
    auto saved=lab.checkpoint();
    // Force a failure after staging the trial. Neither branch may advance.
    lab.air.fires.front().model.watts=-1;
    try {lab.step();check(false);} catch(const std::invalid_argument &) {}
    lab.air.fires.front().model.watts=resumed.air.fires.front().model.watts;
    check(lab.checkpoint()==saved);
}
static void measure(Style style) {
    using Clock=std::chrono::steady_clock;
    DraftSite lab(true,style);
    auto ms=[](auto start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
    auto run=[&](const char *stage,int steps) {
        std::vector<double> costs;
        double total=0,queries=0;
        for(int i=0;i<steps;++i) {
            auto start=Clock::now();
            lab.step();
            double t=ms(start);
            costs.push_back(t);total+=t;
            start=Clock::now();
            lab.view=i%2==0?AirView::series:AirView::control;
            auto cut=lab.selected(lab.faces());
            check(cut.tiles.size()<=4);
            queries+=ms(start);
        }
        std::sort(costs.begin(),costs.end());
        auto saved=lab.checkpoint();
        for(bool series:{true,false}) {
            lab.view=series?AirView::series:AirView::control;
            auto f=lab.fire();
            auto r=lab.at(f.position);
            auto u=lab.rack().spent(f);
            auto cut=lab.selected(lab.faces());
            std::cout<<(style==Style::grid?"grid":"mesh")<<','<<stage<<','<<steps<<','
                <<(series?"series":"control")<<','<<lab.air.ticks<<','<<r.degrees<<','<<r.oxygen<<','
                <<u.fuelKg<<','<<u.sootKg*1000<<','<<cut.low<<','<<cut.high<<','<<cut.whole<<','
                <<lab.lift()<<','<<total/steps<<','<<costs[steps*95/100]<<','<<queries/steps<<','
                <<saved.size()<<'\n';
        }
        check(saved==lab.checkpoint());
    };
    run("sealed",4000);
    check(lab.toggle());
    run("breach",400);
    check(lab.toggle());
    run("reseal",200);
    lab.arrange(6);
    run("shaft",600);
    lab.arrange(5);lab.cursor[1]=0;
    lab.setWind(.6);
    run("wind",400);
    lab.setWind(-.6);
    run("reverse",400);
}
// Compare the opt-in execution policy against R9c without changing either
// playable configuration. Both use the same interventions, never shared fuel.
static void pressureReuse(DraftSite baseline) {
    auto candidate=baseline;
    auto &a=*baseline.trial,&b=*candidate.trial;
    b.policy.reusePressure=.0001;
    unsigned hits=0;
    auto run=[&](int ticks) {
        for(int i=0;i<ticks;++i) {
            IndependentAir::Profile work;
            a.field.step(a.policy,nullptr,&a.flow,nullptr,&a.solids);
            b.field.step(b.policy,&work,&b.flow,nullptr,&b.solids);
            hits+=work.pressureStep==IndependentAir::PressureStep::reused;
            if(i==0) check(work.pressureStep!=IndependentAir::PressureStep::reused);
            Vec p=baseline.fire().position;
            check(std::abs(a.field.at(p).degrees-b.field.at(p).degrees)<.05);
            check(std::abs(a.flow.through(1,{{3,3,3},{4,3.01,4}})-
                           b.flow.through(1,{{3,3,3},{4,3.01,4}}))<.002);
        }
        a.audit();b.audit();
    };
    check(baseline.toggle() && candidate.toggle());
    run(400);
    auto cut=candidate.selected(b.flow.faces());
    check(cut.low>.1 && cut.high<-.1);
    baseline.arrange(6);candidate.arrange(6);
    run(1800);
    check(hits>0 && b.flow.through(1,{{3,3,3},{4,3.01,4}})>.3);
    check(baseline.toggleFire() && candidate.toggleFire());
    run(1600);
    check(b.solids.last().net()>0 && b.flow.through(1,{{3,3,3},{4,3.01,4}})>0);
}
static void coupling(bool report) {
    DraftSite lab(true,Style::grid);
    auto &trial=*lab.trial;
    auto &air=trial.field;
    IndependentAir insulated(6,6);
    insulated.burners()=air.burners();
    auto record=[&](const char *phase,int steps,const IndependentAir &a,double initial,double stored,
                    double watts,double lift) {
        double residual=a.inventory().joules+a.exports().joules+stored-initial-a.production().joules;
        check(std::abs(residual)<1e-5);
        if(report) std::cout<<phase<<','<<steps*AirField::dt<<','<<a.at({3.25,.25,3.25}).degrees<<','
            <<a.production().joules<<','<<a.inventory().joules<<','<<a.exports().joules<<','
            <<initial<<','<<stored<<','<<watts<<','<<lift<<','<<residual<<'\n';
    };
    for(int i=0;i<4000;++i) {
        lab.step();
        insulated.step(trial.policy);
    }
    trial.audit();
    if(!report) pressureReuse(lab);
    record("insulated",4000,insulated,0,0,0,0);
    record("timber",4000,air,0,trial.solids.stored(),trial.solids.last().net()/AirField::dt,0);
    check(trial.solids.stored()>0 && air.inventory().joules<insulated.inventory().joules);
    check(air.at(lab.fire().position).degrees<insulated.at(lab.fire().position).degrees);
    // Assemble an R9b file from the common header, matched control and
    // historical insulated run. Upgrading must never duplicate control heat.
    auto snapshot=lab.checkpoint();
    records::Reader reader{snapshot};
    reader.take(9*4+2*lab.wood->parked.size()*8);
    reader.take(reader.get());
    save::Bytes legacy(snapshot.begin(),snapshot.end()-reader.rest.size());
    legacy[3]=1;
    auto oldAir=insulated.save();
    legacy.insert(legacy.end(),oldAir.begin(),oldAir.end());
    auto repair=[](save::Bytes &bytes) {
        records::Writer hash;
        hash.put(records::checksum(records::View(bytes).subspan(8)));
        std::copy(hash.data.begin(),hash.data.end(),bytes.begin()+4);
    };
    repair(legacy);
    DraftSite migrated(true,Style::grid);
    migrated.restore(legacy);
    check(migrated.trial->field.save()==oldAir && migrated.trial->solids.stored()==0);
    migrated.step();
    check(migrated.trial->solids.stored()>0);
    // Valid nested material, wrong tick. Repair both checksums.
    auto part=reader.take(reader.get());
    auto wrong=MaterialCheckpoint::decode(part);
    ++wrong.ticks;
    auto changed=wrong.encode();
    check(changed.size()==part.size());
    std::copy(changed.begin(),changed.end(),snapshot.begin()+(part.data()-snapshot.data()));
    repair(snapshot);
    rejected(lab,snapshot);
    check(lab.toggleFire() && !lab.fire().on);
    lab.arrange(6);
    // A diagnostic fork isolates the solid contribution from residual hot gas.
    // Identical geometry with ambient timber provides the zero-flow control.
    IndependentAir fresh(6,6),cold(6,6);
    auto hot=trial.solids;
    double initial=hot.stored();
    Comparison control(Style::grid);
    control.bind(lab.air);
    IndependentAir::Flow flow,still;
    Box shaft{{3,3,3},{4,3.01,4}};
    for(int i=1;i<=1600;++i) {
        lab.step();
        fresh.step(trial.policy,nullptr,&flow,nullptr,&hot);
        cold.step(control.policy,nullptr,&still,nullptr,&control.solids);
        if(i!=20 && i!=200 && i!=1600) continue;
        check(!cold.materialImport() && !still.through(1,shaft));
        check(!fresh.production().joules && hot.stored()<initial && fresh.inventory().joules>0);
        record("continuation",i,air,0,trial.solids.stored(),trial.solids.last().net()/AirField::dt,lab.lift());
        record("fresh_air",i,fresh,initial,hot.stored(),hot.last().net()/AirField::dt,flow.through(1,shaft));
    }
    trial.audit();
    check(trial.solids.last().net()>0 && flow.through(1,shaft)>0);
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--coupling") {
        std::cout<<std::setprecision(12)
            <<"phase,phase_s,probe_C,fire_J,gas_J,outside_J,initial_wood_J,wood_J,wood_to_air_W,shaft_m3_s,residual_J\n";
        coupling(true);
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="--lab") {
        std::cout<<std::setprecision(12)
            <<"style,phase,ticks,view,end_tick,source_C,source_oxygen,burned_kg,produced_soot_g,"
              "lower_m3_s,upper_m3_s,whole_m3_s,lift_m3_s,pair_mean_ms,pair_p95_ms,face_query_ms,save_bytes\n";
        measure(Style::grid);
        measure(Style::mesh);
        return 0;
    }
    coupling(false);
    paired(Style::grid);
    paired(Style::mesh);
    panelParity();
    woodFire();
    DraftSite a,b;
    for(int stage:{0,1,2,3,4,5,6,7,6,0}) {
        auto before=a.air.inventory();
        auto builds=a.air.graphBuilds;
        a.arrange(stage); b.arrange(stage);
        check(a.air.graphBuilds==builds);
        // Loading reconstructs every face from geometry in canonical order.
        b.restore(b.checkpoint());
        check(!b.lastHeat);
        check(a.air.links.size()==b.air.links.size());
        for(size_t j=0;j<a.air.links.size();++j) {
            auto x=a.air.links[j],y=b.air.links[j];
            check(x.a==y.a && x.b==y.b && x.axis==y.axis && x.area==y.area &&
                  x.distance==y.distance && x.rate==y.rate);
        }
        check(a.air.inventory().joules==before.joules && a.air.inventory().smoke==before.smoke);
        check(!a.scene(Style::grid).items.empty() && !b.scene(Style::mesh).items.empty());
        for(int i=0;i<80;++i) {
            auto exported=a.air.exported.joules;
            a.step();
            check(a.lastHeat && std::abs(a.air.exported.joules-exported-a.lastHeat->total())<1e-8);
            b.air.at({.25,1.25,3.75});
            b.air.step(true);
        }
        check(a.air.save()==b.air.save());
    }
    a.arrange(3);
    auto id=a.occupant(a.target());
    auto heat=a.air.sheets[id].owner.budget().stored;
    check(heat>0 && a.toggle() && a.air.editedFaces==4);
    b.step();
    b.restore(a.checkpoint());
    check(!b.lastHeat);
    check(b.held==id && b.target()==a.target());
    a.cursor[0]=1;
    check(a.toggle() && a.occupant(a.target())==id && a.air.sheets[id].owner.budget().stored==heat);
    check(a.air.editedFaces>0 && a.air.editedFaces<=4);
    b.restore(a.checkpoint());
    a.air.step(); b.air.step();
    check(a.air.save()==b.air.save());
    auto data=b.checkpoint();
    data.back()^=1;
    try {b.restore(data); check(false);} catch(const std::invalid_argument &) {}
    check(a.air.save()==b.air.save());
}
