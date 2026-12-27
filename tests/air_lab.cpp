#include "air_lab_fixture.hpp"
#include <iostream>

using namespace lab_replay;
namespace {
void cutMeters() {
    // A single pulse. On the second step the only way heat can reach the
    // cell above the fire is through its bottom face. Measure independently.
    for(int mode=0;mode<4;++mode) {
        DraftSite site(true,Style::grid);
        auto &a=site.air;
        auto &b=site.trial->field;
        auto policy=IndependentAir::series();
        if(mode==2) policy.mixInteriorHeat=false;
        if(mode==3) policy.mixing=IndependentAir::Mixing::advectionOnly;
        BoundaryHeat meter;
        Box aperture{{3,.5,3},{3.5,.51,3.5}};
        meter.cuts[1]={1,aperture};
        meter.cuts[1].forward=999;
        auto control=a;
        auto series=b;
        for(int i=0;i<20;++i) {
            double q;
            if(mode==0) {
                a.step(false,nullptr,&meter);
                control.step();
                q=a.flow(1,aperture);
            } else {
                IndependentAir::Flow flow;
                b.step(policy,nullptr,&flow,&meter);
                series.step(policy);
                q=flow.through(1,aperture);
            }
            auto &cut=meter.cuts[1];
            check(std::abs(cut.forward-cut.backward-q*dt)<1e-12);
            if(i==1) {
                auto v=mode==0?a.at({3.25,.75,3.25}):b.at({3.25,.75,3.25});
                double gained=(v.degrees-AirField::ambient)*150*v.density;
                check(cut.carried>0 && (mode>=2?cut.mixed==0:cut.mixed>0));
                check(std::abs(gained-cut.carried-cut.mixed)<1e-9 && meter.total()==0);
            }
        }
        check(mode==0?a.save()==control.save():b.save()==series.save());
    }
}
void compare(Replay &a,Replay &b) {
    for(int i=0;i<4;++i) {
        auto x=a.sample(i),y=b.sample(i);
        check(x.temp==y.temp && x.oxygen==y.oxygen && x.upper==y.upper && x.room==y.room);
        check(x.wood==y.wood && x.fire==y.fire && x.wall==y.wall && x.shaft==y.shaft && x.core==y.core);
    }
}
void playable(Style style) {
    DraftSite lab(true,style,LabModels::all);
    auto opposite=style==Style::grid?Style::mesh:Style::grid;
    DraftSite legacy(true,style);
    auto old=legacy.checkpoint();
    auto initial=lab.checkpoint();
    lab.restore(initial);
    check(lab.extra && lab.checkpoint()==initial);
    auto observer=lab;
    std::array<double,3> costs{};
    Branch standalone(legacy,Mode::experimental);
    // Compare the actual playable path with the R10z standalone history.
    for(int i=0;i<280;++i) {
        if(i==120) {
            check(lab.toggle() && observer.toggle() && legacy.toggle());
            standalone.lining.bind(legacy.air);
        }
        lab.step(&costs);
        observer.step();
        legacy.step();
        standalone.step(0);
        lab.cycleView();
        check(lab.air.ticks==lab.extra->gas.ticks() && lab.air.ticks==lab.trial->field.ticks());
        check(lab.extra->gas.air().inventory()==standalone.gas.air().inventory());
        check(lab.extra->gas.deficit()==standalone.gas.deficit());
        check(lab.extra->solids.stored()==standalone.lining.solids.stored());
        if(lab.experimental()) {
            auto q=lab.selected(lab.faces());
            check(q.tiles.size()==(i>=120?4u:0u));
            check(lab.at(lab_replay::hearth).oxygen==standalone.at(lab_replay::hearth).oxygen);
            check(lab.lift()==Branch::lift(standalone.gas));
        }
    }
    for(auto ms:costs) check(ms>0);
    check(lab.checkpoint()==observer.checkpoint());
    check(lab.air.save()==legacy.air.save() && lab.trial->field.save()==legacy.trial->field.save());
    auto id=lab.held;
    auto panel=lab.extra->solids.slots()[id].owner;
    check(panel->budget().stored>0);
    --lab.cursor[0];
    check(lab.toggle());
    check(lab.extra->solids.slots()[id].owner->budget().stored==panel->budget().stored);
    lab.view=AirView::experimental;
    lab.setWind(.6);
    lab.swapBundle();
    lab.cycleRate();
    lab.moveFire();
    auto paused=lab.checkpoint();
    DraftSite resumed(true,opposite,LabModels::all);
    resumed.restore(paused);
    check(!resumed.trial->fresh && resumed.faces().empty() && resumed.checkpoint()==paused);
    check(resumed.extra->wood.selected==1 && resumed.extra->wood.feed==0);
    for(auto s:{&lab,&resumed}) {
        for(int i=0;i<40;++i) s->step();
        check(s->extra->gas.sources()[0].last.waterKg>0);
        s->arrange(6);
        check(s->toggleFire());
        for(int i=0;i<30;++i) s->step();
        check(!s->extra->fire().on && s->toggleFire());
        s->setWind(-.6);
        for(int i=0;i<30;++i) s->step();
    }
    check(resumed.checkpoint()==lab.checkpoint());
    // Fail the last solver after both older histories have staged.
    auto before=lab.checkpoint();
    auto solids=lab.extra->solids;
    lab.extra->solids={};
    try {lab.step();check(false);} catch(const std::invalid_argument &) {}
    lab.extra->solids=solids;
    check(lab.checkpoint()==before);
    auto bad=paused;
    bad.back()^=1;
    try {lab.restore(bad);check(false);} catch(const std::invalid_argument &) {}
    check(lab.checkpoint()==before);
    // A valid but stale third history must not be accepted with a newer pair.
    records::Reader prior{paused},current{before};
    prior.take(8);
    current.take(8);
    prior.take(prior.get());
    current.take(current.get());
    bad.assign(before.begin(),before.end()-current.rest.size());
    bad.insert(bad.end(),prior.rest.begin(),prior.rest.end());
    records::Writer hash;
    hash.put(records::checksum(records::View(bad).subspan(8)));
    std::copy(hash.data.begin(),hash.data.end(),bad.begin()+4);
    try {lab.restore(bad);check(false);} catch(const std::invalid_argument &) {}
    check(lab.checkpoint()==before);
    lab.restore(old);
    check(!lab.extra && lab.adaptive() && lab.checkpoint()==old);
    lab.cycleView();
    check(lab.view==AirView::control);
    lab.cycleView();
    check(lab.adaptive());
}
void construction(Style style) {
    DraftSite site(true,style,LabModels::all);
    auto id=site.occupant(site.target());
    check(id>=0 && !site.setMaterial(site.stock,1) && !site.setMaterial(id,site.materials.size()));
    check(site.setMaterial(-1,1) && site.setMaterial(id,2));
    for(int i=0;i<site.stock;++i) check(site.material(i)==(i==id?2u:1u));
    check(site.setMaterial(0,3) && site.setMaterial(1,4));
    auto cold=site.checkpoint();
    for(int i=0;i<160;++i) site.step();
    auto hot=site.checkpoint();
    check(!site.setMaterial(-1,0) && !site.setMaterial(id,0) && site.checkpoint()==hot);
    std::array<double,3> heat;
    for(int i=0;i<3;++i) {
        site.view=AirView(i);
        auto &m=site.panel(id);
        check(m.definitions()[0].conductivity==400 && m.budget().balanced());
        heat[i]=m.budget().stored;
        check(heat[i]>0);
    }
    check(site.toggle() && site.held==id);
    auto held=site.checkpoint();
    DraftSite copy(true,style==Style::grid?Style::mesh:Style::grid,LabModels::all);
    copy.restore(held);
    check(copy.checkpoint()==held && copy.material(id)==2);
    for(int i=0;i<20;++i) copy.step();
    --copy.cursor[0];
    check(copy.toggle() && copy.occupant(copy.target())==id);
    for(int i=0;i<3;++i) {
        copy.view=AirView(i);
        check(copy.panel(id).budget().stored==heat[i]);
    }
    copy.setWind(-.6);
    copy.moveFire();
    copy.swapBundle();
    copy.cycleRate();
    check(copy.toggleFire());
    copy.restart();
    check(copy.occupant(copy.target())==id && copy.material(id)==2 && copy.air.wind==-.6);
    for(int i=0;i<3;++i) {
        copy.view=AirView(i);
        check(!copy.fire().on && copy.fire().position.x==1.25 && copy.rack().selected==1 &&
              copy.rack().feed==0 && !copy.panelEnergy() && !copy.rack().spent(copy.fire()).fuelKg);
    }
    check(copy.toggleFire());
    copy.step();
    copy.restore(hot);
    copy.restart();
    check(copy.checkpoint()==cold);
    // A different material with a valid owner id and matching geometry must
    // still fail the shared construction contract on load.
    DraftSite other(true,style,LabModels::all);
    auto mismatch=other.extra->solids.slots();
    std::vector<AirMaterials::Slot> stock(mismatch.begin(),mismatch.end());
    stock[id]=copy.extra->solids.slots()[id];
    other.extra->solids=AirMaterials(other.trial->policy.panels,std::move(stock));
    auto wrong=other.checkpoint();
    try {copy.restore(wrong);check(false);} catch(const std::invalid_argument &) {}
    check(copy.checkpoint()==cold);
}
void shutters(Style style) {
    DraftSite lab(true,style,LabModels::all);
    lab.arrange(8);
    auto id=lab.occupant(lab.target());
    check(id>=0 && lab.setMaterial(id,2));
    for(int i=0;i<80;++i) lab.step();
    auto before=lab.checkpoint();
    check(!lab.slide(65) && !lab.slide(-65) && lab.checkpoint()==before);
    for(int off:{1,-1,8,-8,32,-32,41,-55,63,64,-64,0}) {
        double stored[3];
        for(int j=0;j<3;++j) {
            lab.view=AirView(j);
            stored[j]=lab.panel(id).budget().stored;
        }
        check(lab.slide(off) && lab.faces().empty() && lab.material(id)==2);
        auto file=lab.checkpoint();
        DraftSite resumed(true,style==Style::grid?Style::mesh:Style::grid);
        resumed.restore(file);
        check(resumed.checkpoint()==file && resumed.travel()==off);
        check(lab.opening()==std::abs(off)/64.);
        for(int j=0;j<3;++j) {
            resumed.view=AirView(j);
            check(resumed.panel(id).budget().stored==stored[j]);
        }
        for(int i=0;i<3;++i) {lab.step();resumed.step();}
        check(lab.checkpoint()==resumed.checkpoint());
        for(int j=0;j<3;++j) {
            lab.view=AirView(j);
            auto cut=lab.selected(lab.faces());
            double open=0;
            for(auto f:cut.tiles) {
                open+=f.area;
                check(!lab.air.sheets[id].exposed() || !lab.air.sheets[id].exposed()->contains(f.centre));
            }
            check(open==lab.opening());
            if(std::abs(off)==64) check(lab.panel(id).budget().stored==stored[j]);
        }
    }
    check(lab.slide(-8));
    lab.restart();
    check(lab.travel()==-8 && lab.material(id)==2 && lab.panelEnergy()==0);
    check(lab.toggle() && !lab.slide(1) && lab.opening()==1);
    check(lab.toggle() && lab.travel()==0);
    lab.arrange(9);
    lab.axis=1;
    lab.cursor[0]=3;
    lab.cursor[1]=4;
    check(lab.slide(16));
    lab.setWind(.6);
    lab.step();
    check(lab.opening()==.25 && lab.selected(lab.faces()).tiles.size()==2);
    lab.arrange(0);
    lab.step();
    lab.view=AirView::experimental;
    check(!lab.faces().empty());
}
void movementSetup(Style style) {
    DraftSite lab(true,style,LabModels::all);
    using Setup=LabAir::Setup;
    check(lab.extra->setup==Setup::original);
    lab.arrange(8);
    check(lab.slide(8) && lab.cycleSetup() && lab.extra->setup==Setup::mixed);
    auto other=style==Style::grid?Style::mesh:Style::grid;
    for(auto setup:{Setup::mixed,Setup::guarded}) {
        check(lab.extra->setup==setup && lab.setMaterial(-1,1));
        check(lab.extra->setup==setup && lab.travel()==8);
        lab.view=AirView::experimental;
        bool held=false;
        for(int i=0;i<120;++i) {
            lab.step();
            held|=lab.extra->holds!=0;
        }
        check(held==(setup==Setup::guarded) && !lab.cycleSetup());
        // A paused edit changes the current panels while the held
        // velocities in the checkpoint belong to the previous layout.
        check(lab.slide(-8));
        auto save=lab.checkpoint();
        DraftSite loaded(true,other,LabModels::all);
        loaded.restore(save);
        check(loaded.extra->setup==setup && loaded.checkpoint()==save);
        for(int i=0;i<20;++i) {
            for(auto *s:{&lab,&loaded}) {
                if(i==5 || i==14) check(s->toggleFire());
                s->step();
            }
            check(loaded.extra->gas.checkpoint()==lab.extra->gas.checkpoint());
        }
        check(lab.lift()>0);
        lab.restart();
        check(lab.extra->setup==setup && lab.slide(8) && lab.cycleSetup());
    }
    check(lab.extra->setup==Setup::original);
}
void sequence() {
    Replay grid(Style::grid),mesh(Style::mesh);
    for(auto phase:script) {
        auto name=std::string_view(phase.name);
        grid.edit(phase);
        mesh.edit(phase);
        int count=name=="seal"?300:name=="purge"?200:40;
        for(int i=0;i<count;++i) {
            for(auto s:{&grid,&mesh}) {
                s->step();
                s->audit();
            }
            compare(grid,mesh);
            if(i==19 && (name=="breach" || name=="wind" || name=="purge")) {
                auto bytes=mesh.checkpoint();
                auto cold=Replay::restore(Style::mesh,bytes);
                check(bytes==cold.checkpoint());
                auto live=mesh;
                for(int j=0;j<12;++j) {
                    cold.step();
                    live.step();
                    cold.audit();
                    check(cold.lab.checkpoint()==live.lab.checkpoint());
                    for(int mode:{2,3}) {
                        auto x=cold.sample(mode),y=live.sample(mode);
                        check(std::abs(x.temp-y.temp)<1 && std::abs(x.oxygen-y.oxygen)<.001);
                        check(std::abs(x.room-y.room)<.001 && std::abs(x.wood-y.wood)<.0001);
                    }
                }
            }
        }
        for(int mode=0;mode<4;++mode) {
            auto v=grid.sample(mode);
            check(phase.lit?v.fire>0:!v.fire);
            if(name=="vent" || name=="uncap") check(v.shaft>.01);
            if(name=="cap") check(std::abs(v.shaft)<.02);
            if(name=="purge") check(v.wall>0 && v.room<.04);
        }
    }
}
}
int main() {
    try {
        cutMeters();
        sequence();
        for(auto style:{Style::grid,Style::mesh}) {playable(style);construction(style);shutters(style);movementSetup(style);}
    }
    catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
