#pragma once
#include "draft_site.hpp"
#include "combustion_air.hpp"
#include <source_location>
#include <string>

namespace lab_replay {
using namespace clearing;
using Mode=CombustionAir::Profile;
using History=CombustionAir::History;
constexpr Box world{{},{6,6,6}};
constexpr Vec hearth{3.25,.25,3.25};
constexpr double dt=AirField::dt;
inline void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error(std::string(loc.file_name())+" line "+std::to_string(loc.line()));
}
struct Phase {
    const char *name;
    int ticks,layout; // -1 unchanged, -2 lift or replace the selected panel
    bool lit;
    double wind=0;
};
constexpr Phase script[]{
    {"seal",4000,3,true},
    {"breach",400,-2,true},
    {"repair",200,-2,true},
    {"vent",600,6,true},
    {"wind",400,5,true,.6},
    {"reverse",400,-1,true,-.6},
    {"reseal",1400,3,true},
    {"purge",1200,6,false},
    {"cap",400,7,false},
    {"uncap",400,6,false},
    {"relight",600,-1,true},
    {"cool",2400,-1,false}
};

// Uses the same physical panel compiler and owner placement as the Series
// client. Only edits and external inputs are shared between histories.
struct Branch {
    CombustionAir gas;
    Comparison lining;
    Gas exports{};
    Branch(const DraftSite &site,Mode mode):gas(6,6,world,mode),lining(site.trial->style) {
        lining.bind(site.air);
        auto &rack=lining.wood;
        gas.light(hearth,.5,rack.rates[rack.feed]/3600,rack.charge(0));
        check(gas.sources()[0].burner.fuel==site.air.fires[0].fuel);
    }
    void step(double wind) {
        auto w=gas.advance(wind,lining.policy.panels,&lining.solids);
        exports=exports+Gas{0,w.air.exported.joules,-w.exportedDeficit,w.air.exported.smoke};
    }
    Gas residual() const {
        auto v=gas.air().inventory();
        auto spent=lining.wood.spent(gas.sources()[0].burner);
        return Gas{0,v.joules+lining.solids.stored()-spent.airJ,
            spent.oxygenKg/FuelCharge::oxygenKgPerM3-gas.deficit(),v.smoke-1000*spent.sootKg}+exports;
    }
    static double lift(const CombustionAir &gas) {
        double sum=0;
        for(double x:{3.25,3.75}) for(double z:{3.25,3.75}) sum+=gas.air().flux({x,3,z},1);
        return sum;
    }
    FieldReading at(Vec p) const {
        auto v=gas.air().at(p);
        return {AirField::ambient+v.joules/(.125*AirField::capacity),gas.oxygen(p),v.smoke/.125,1};
    }
    void write(records::Writer &w,History history) const {
        auto append=[&](const save::Bytes &bytes) {
            w.put(unsigned(bytes.size()));
            w.data.insert(w.data.end(),bytes.begin(),bytes.end());
        };
        append(gas.checkpoint(history));
        w.real(exports.joules);
        w.real(exports.oxygen);
        w.real(exports.smoke);
        for(auto &s:lining.solids.slots()) append(MaterialCheckpoint{*s.owner,gas.ticks(),{}}.encode());
    }
    void read(records::Reader &r,const DraftSite &site) {
        auto state=r.take(r.get());
        exports={0,r.real(),r.real(),r.real()};
        std::vector<SolidOwner> stock;
        for(int i=0;i<DraftSite::stock;++i) {
            auto part=MaterialCheckpoint::decode(r.take(r.get()));
            check(part.ticks==site.air.ticks && part.application.empty());
            stock.push_back(std::make_shared<MaterialAssembly>(std::move(part.material)));
        }
        lining.bind(site.air,stock);
        gas=CombustionAir::restore(state,lining.policy.panels);
        check(gas.ticks()==site.air.ticks && gas.sources().size()==1);
    }
};
struct Reading {
    double temp,oxygen,upper,room,soot,shaft,wall,wood,fire,gasJ,exportJ,core;
};
struct Replay {
    DraftSite lab;
    Branch indexed,experimental;
    explicit Replay(Style style):lab(true,style),indexed(lab,Mode::reference),experimental(lab,Mode::experimental) {}
    void edit(Phase phase) {
        if(phase.layout==-2) check(lab.toggle());
        else if(phase.layout>=0) lab.arrange(phase.layout);
        if(lab.air.wind!=phase.wind) lab.setWind(phase.wind);
        if(lab.air.fires.front().on!=phase.lit) check(lab.toggleFire());
        for(auto b:{&indexed,&experimental}) {
            if(phase.layout!=-1) b->lining.bind(lab.air);
            b->gas.enable(0,phase.lit);
        }
    }
    void step() {
        lab.step();
        indexed.step(lab.air.wind);
        experimental.step(lab.air.wind);
    }
    void audit() const {
        check(lab.air.ticks==lab.trial->field.ticks() && lab.air.ticks==indexed.gas.ticks() &&
              lab.air.ticks==experimental.gas.ticks());
        for(auto r:{lab.air.residual(),lab.trial->field.residual(),indexed.residual(),experimental.residual()})
            check(std::abs(r.joules)<.001 && std::abs(r.smoke)<1e-8 && std::abs(r.oxygen)<1e-8);
    }
    Reading sample(int mode) {
        lab.view=mode==0?AirView::series:AirView::control;
        Branch *b=mode<2?nullptr:mode==2?&indexed:&experimental;
        auto read=[&](Vec p){return b?b->at(p):lab.at(p);};
        auto r=read(hearth);
        double room=0;
        for(double x=2.25;x<4;x+=.5) for(double y=.25;y<2;y+=.5) for(double z=2.25;z<4;z+=.5)
            room+=read({x,y,z}).smoke*.125;
        auto &rack=b?b->lining.wood:lab.rack();
        auto &fire=b?b->gas.sources()[0].burner:lab.fire();
        auto reaction=planBurn(fire.model,r.oxygen,fire.on,fire.fuel,dt);
        double power=rack.charge(0).use(reaction.rate.watts).releasedJ;
        auto &series=lab.trial->field;
        auto &slots=b?b->lining.solids:lab.trial->solids;
        double wall=0,core=AirField::ambient;
        for(size_t i=0;i<DraftSite::stock;++i) {
            auto &m=mode==1?lab.air.sheets[i].owner:*slots.slots()[i].owner;
            wall+=m.budget().stored;
            auto &body=m.solid().body;
            core=std::max(core,body.degrees(body.field().regions[1].value));
        }
        auto v=b?gasInventory(*b):mode==0?series.inventory():lab.air.inventory()+Gas{0,-wall,0,0};
        auto out=b?b->exports:mode==0?series.exports():lab.air.exported;
        return {r.degrees,r.oxygen,read({3.25,1.75,3.25}).smoke,room,v.smoke,b?Branch::lift(b->gas):lab.lift(),
                wall,rack.remaining(fire,0).fuelKg,power,v.joules,out.joules,core};
    }
    static Gas gasInventory(const Branch &b) {
        auto v=b.gas.air().inventory();
        return {0,v.joules,0,v.smoke};
    }
    // Private fixture envelope. Keep both existing game file formats intact.
    save::Bytes checkpoint(History history=History::pressure) const {
        audit();
        records::Writer w;
        auto pair=lab.checkpoint();
        w.put(unsigned(pair.size()));
        w.data.insert(w.data.end(),pair.begin(),pair.end());
        indexed.write(w,history);
        experimental.write(w,history);
        w.put(records::checksum(w.data));
        return std::move(w.data);
    }
    static Replay restore(Style style,records::View data) {
        check(data.size()>=4);
        records::Reader r{data.first(data.size()-4)},tail{data.last(4)};
        check(records::checksum(r.rest)==tail.get());
        Replay fresh(style);
        fresh.lab.restore(r.take(r.get()));
        fresh.indexed.read(r,fresh.lab);
        fresh.experimental.read(r,fresh.lab);
        check(r.rest.empty());
        fresh.audit();
        return fresh;
    }
};
}
