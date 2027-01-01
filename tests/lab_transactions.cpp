#include "draft_site.hpp"
#include "heat_lab.hpp"
#include "replay_station.hpp"
#include "wheel_lab.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <source_location>

// Single-threaded failure injection for the ordinary allocation path. Arm only
// around the operation under test, never while building or checking its oracle.
namespace faults {
std::size_t calls{},at=SIZE_MAX;
bool track{};
void arm(std::size_t i=SIZE_MAX) {calls=0;at=i;track=true;}
std::size_t stop() {track=false;return calls;}
}
void *operator new(std::size_t n) {
    if(faults::track && faults::calls++==faults::at)throw std::bad_alloc();
    if(auto *p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,std::size_t) noexcept {std::free(p);}
void operator delete[](void *p) noexcept {std::free(p);}
void operator delete[](void *p,std::size_t) noexcept {std::free(p);}

namespace {
using namespace clearing;
using namespace clearing::shared;
using enum Laboratory::Advancement;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("transaction check at "+std::to_string(where.line()));
}
unsigned index(Trial t) {return unsigned(stationIndex(unsigned(t)));}
bool same(Measurement a,Measurement b) {
    return a.values==b.values && a.steps==b.steps && a.running==b.running && a.failed==b.failed;
}
save::Bytes saveLab(const Laboratory &lab) {
    records::Writer w;
    lab.write(w);
    return std::move(w.data);
}
void load(Laboratory &lab,records::View bytes) {
    records::Reader r{bytes};
    lab.restore(r);
    check(r.rest.empty());
}
save::Bytes payload(const Laboratory &lab,Trial t) {
    auto bytes=saveLab(lab);
    records::Reader r{bytes};
    check(r.get()==1 && r.get()==1 && r.get()==unsigned(t));
    auto s=lab.inspect(index(t));
    check(r.wide()==s.steps && r.get()==s.running && r.get()==s.failed);
    auto n=r.get();
    check(n==r.rest.size());
    return {r.rest.begin(),r.rest.end()};
}
void catalogue() {
    for(unsigned i=0;i<stations.size();++i)try {
        Laboratory control(reviewed),candidate(staged);
        auto compare=[&]{
            check(same(control.inspect(i),candidate.inspect(i)) && !candidate.inspect(i).failed);
            check(saveLab(control)==saveLab(candidate));
        };
        check(control.operate(i,' ') && candidate.operate(i,' '));
        for(int tick=0;tick<13;++tick) {
            control.advance();
            candidate.advance();
            for(int n=0;n<7;++n)(void)candidate.inspect(i);
            if(tick==4) {
                char key=stations[i].keys.front();
                check(control.operate(i,key)==candidate.operate(i,key));
            }
            compare();
        }
        check(control.operate(i,' ')==candidate.operate(i,' '));
        compare();
    } catch(const std::exception &e) {
        throw std::runtime_error(std::string(stations[i].title)+" / "+e.what());
    }
}
void independentOwners() {
    using enum Trial;
    WheelLab rotor(2,{180,240});
    HeatLab thermal(Style::grid);
    DraftSite site(true,Style::grid,LabModels::all);
    ReplayStation scheduled(diffusion),copied(diffusion);
    Laboratory w(staged),h(staged),a(staged),d(staged);
    check(w.operate(index(wheel),' ') && h.operate(index(heat),' '));
    check(a.operate(index(air),' ') && d.operate(index(diffusion),' '));
    for(unsigned step=1;step<=240;++step) {
        rotor.advance();
        thermal.tick();
        if(step%3==0)site.step();
        scheduled.advance();
        // Deliberately introduce a second writer as a cache sensitivity
        // control. Compare the live owner to the single writer above.
        ReplayStation sibling(copied);
        sibling.advance();
        copied=std::move(sibling);
        w.advance();h.advance();a.advance();d.advance();
        auto r=w.inspect(index(wheel));
        check(std::abs(r.values[2]+r.values[3]+r.values[4]-1500.)<1e-8);
        auto s=d.inspect(index(diffusion));
        check(s.values==scheduled.sample() && s.running==(step<240));
        if(step==240)check(s.values[0]>0 && s.values[1]>0 && std::abs(s.values[4])<1e-8);
        if(step<=4 || step%40==0) {
            check(payload(w,wheel)==rotor.checkpoint());
            check(payload(h,heat)==thermal.saveState());
            check(payload(a,air)==site.checkpoint());
            check(payload(d,diffusion)==scheduled.checkpoint());
        }
    }
    auto live=scheduled.sample(),cold=copied.sample();
    std::cout<<"Air event solver, mix owners and owner crossings at 240 ticks\n"
             <<"Single writer "<<live[0]<<" "<<live[1]<<"\n"
             <<"Copied writer "<<cold[0]<<" "<<cold[1]<<"\n";
    check(std::abs(live[3]-cold[3])<1e-8 && std::abs(live[5]-cold[5])<1e-12);
    // The schedule helper cannot clock a paused owner or touch a due tick.
    thermal.paused=true;
    auto frozen=thermal.saveState();
    check(thermal.consumeIdleTick() && frozen==thermal.saveState());
    thermal.paused=false;
    thermal.ticks=2;
    auto due=thermal.saveState();
    check(!thermal.consumeIdleTick() && due==thermal.saveState());
}
void faultedTick(Trial t,unsigned warm) {
    const auto i=index(t);
    auto setup=[&](Laboratory &lab){
        check(lab.operate(i,' '));
        for(unsigned n=0;n<warm;++n)lab.advance();
    };
    Laboratory clean(staged);
    setup(clean);
    faults::arm();
    clean.advance();
    auto count=faults::stop();
    check(count>0 && !clean.inspect(i).failed);
    for(std::size_t at:{std::size_t(0),count/2,count-1}) {
        Laboratory lab(staged);
        setup(lab);
        auto prior=lab.inspect(i);
        auto bytes=payload(lab,t);
        auto other=index(Trial::pendulum);
        check(lab.operate(other,' '));
        faults::arm(at);
        lab.advance();
        auto calls=faults::stop();
        check(calls>at && lab.inspect(other).steps==1);
        auto after=lab.inspect(i);
        check(after.failed && !after.running && prior.steps==after.steps && prior.values==after.values);
        check(!lab.operate(i,' ') && lab.operate(other,0));
        check(payload(lab,t)==bytes);
        Laboratory loaded(staged);
        load(loaded,saveLab(lab));
        check(same(loaded.inspect(i),after));
        check(loaded.operate(i,0) && loaded.empty());
    }
}
void recipeRefusals() {
    auto i=index(Trial::clock);
    Laboratory lab(staged),reference(reviewed);
    check(lab.operate(i,' ') && reference.operate(i,' '));
    for(int j=0;j<12;++j){lab.advance();reference.advance();}
    auto accepted=saveLab(lab);
    // First deny growth of the accepted event vector, then deny the
    // reconstruction itself. The prior recipe and reading stay available.
    for(unsigned j=0;j<2;++j) {
        faults::arm(0);
        bool ok=lab.operate(i,'V');
        auto calls=faults::stop();
        check(!ok && calls && saveLab(lab)==accepted && same(lab.inspect(i),reference.inspect(i)));
    }
    for(int j=0;j<512;++j)check(lab.operate(i,'V') && reference.operate(i,'V'));
    auto full=saveLab(lab);
    check(!lab.operate(i,'V') && saveLab(lab)==full && saveLab(reference)==full);
    Laboratory loaded(staged);
    load(loaded,full);
    for(int j=0;j<16;++j){lab.advance();reference.advance();loaded.advance();}
    check(same(lab.inspect(i),reference.inspect(i)) && same(lab.inspect(i),loaded.inspect(i)));
    check(saveLab(lab)==saveLab(reference) && saveLab(lab)==saveLab(loaded));

    // Reject an otherwise valid command with an unmet physical precondition,
    // then compare scheduler diagnostics again after reconstruction.
    i=index(Trial::diffusion);
    Laboratory pulse(staged),uninterrupted(staged);
    check(pulse.operate(i,' ') && uninterrupted.operate(i,' '));
    auto before=saveLab(pulse);
    check(!pulse.operate(i,'F') && before==saveLab(pulse));
    for(int n=0;n<72;++n) {
        pulse.advance();uninterrupted.advance();
        check(same(pulse.inspect(i),uninterrupted.inspect(i)));
    }
    check(pulse.operate(i,'F') && uninterrupted.operate(i,'F'));
    before=saveLab(pulse);
    check(!pulse.operate(i,'F') && before==saveLab(pulse));
    for(int n=0;n<72;++n) {
        pulse.advance();uninterrupted.advance();
        check(same(pulse.inspect(i),uninterrupted.inspect(i)));
    }
}
}
int main() try {
    catalogue();
    independentOwners();
    recipeRefusals();
    faultedTick(Trial::wheel,0);
    faultedTick(Trial::heat,2);
    faultedTick(Trial::diffusion,2);
    std::cout<<"Laboratory transactions verified across "<<stations.size()<<" stations\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
