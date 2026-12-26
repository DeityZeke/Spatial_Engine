#include "air_lab_fixture.hpp"
#include <iostream>

using namespace lab_replay;
namespace {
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
    try {sequence();playable(Style::grid);playable(Style::mesh);}
    catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
