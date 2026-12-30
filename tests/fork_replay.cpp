#include "terrain.hpp"
#include <bit>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using F=Uplands::Fork;
using Mirror=std::vector<uint32_t>;
constexpr unsigned offset=Uplands::words;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("fork replay at "+std::to_string(at.line()));
}
size_t project(Uplands &u,Mirror &mirror) {
    size_t bytes=0;
    u.publish([&](unsigned pos,auto words){
        check(pos+words.size()<=mirror.size());
        std::copy(words.begin(),words.end(),mirror.begin()+pos);
        bytes+=words.size_bytes();
    });
    if(auto fork=u.fork()) {
        check(bool(mirror[offset]&1)==fork->state().closed);
        check(bool(mirror[offset]&2)==fork->state().branch);
        check(bool(mirror[offset]&4)==bool(fork->stored()));
        for(unsigned i=0;i<F::rows;++i) {
            auto k=offset+1+4*i;
            float level=std::bit_cast<float>(mirror[k]);
            check(level==float(fork->level(i)));
            check(std::bit_cast<float>(mirror[k+1])==float(fork->velocity(i)));
            if(level<0)check(!mirror[k+2] && !mirror[k+3]);
            if(i && level>0 && fork->level(i-1)>0 && (i!=F::gate || !fork->state().closed))
                check(mirror[k+2]==mirror[k-1]);
            if(level>0)check(std::abs(fork->capacity(i,level)*1000.-fork->contents(i).kg)<1.);
        }
    }
    return bytes;
}
void geometry(bool regional) {
    Terrain t;
    Walker w{};
    t.populate(regional);
    auto &u=*t.uplands;
    Mirror mirror(offset+(regional?Uplands::forkWords:0));
    check(project(u,mirror)==mirror.size()*4);
    for(unsigned i=0;i<u.tourLength();++i) {
        t.visitEast(w,i);
        check(t.materialAt(w.eye)==Rock::air);
    }
    if(regional) {
        for(unsigned i=0;i<Uplands::forkPoses;++i) {
            t.visitFork(w,i);
            check(t.atFork(w.eye) && t.materialAt(w.eye)==Rock::air);
            t.follow=true;
            for(unsigned k=0;k<240;++k)t.move(w,1.,0.,0.,.1);
            check(t.materialAt(w.eye)==Rock::air);
        }
        t.visitFork(w,2);
        auto flight=t.checkpoint(w);
        t.toggleSection(w);
        auto section=t.checkpoint(w);
        auto resume=Terrain::restore(section,w);
        check(resume.checkpoint(w)==section && resume.section && resume.atFork(w.eye));
        resume.toggleSection(w);
        check(resume.checkpoint(w)==flight);
        t.toggleSection(w);
    }
    // The earlier recipe retains grade authority where the new reach
    // now owns the bed. A dry edit well away from it survives either way.
    auto previous=u.checkpoint();
    u.grade({860,96,992},false);
    check((previous==u.checkpoint())==regional);
    u.grade({1216,100,1536},false);
    u.outlet(false,w.eye,{});
    auto measure=u.checkpoint();
    project(u,mirror);
    u.retire();
    check(!u.live() && u.material({860,95,992})==Rock::unknown);
    u.admit(t.world());
    check(measure==u.checkpoint() && project(u,mirror)==0);
    Uplands::Map fresh(t.world(),regional);
    for(int j=0;j<Uplands::Map::n;++j)for(int i=0;i<Uplands::Map::n;++i)
        check(fresh.station(i,j)==u.land().station(i,j));
    auto save=t.checkpoint(w);
    auto loaded=Terrain::restore(save,w);
    check(loaded.checkpoint(w)==save && bool(loaded.uplands->fork())==regional);
    Mirror replay(mirror.size());
    project(*loaded.uplands,replay);
    check(mirror==replay);
    auto broken=save;
    broken[48]^=1;
    try {Terrain::restore(broken,w);check(false);} catch(const std::invalid_argument &){}
}
void run(const char *name,const char *file=nullptr) {
    Terrain reference;
    Walker w{},view{};
    reference.populate(true);
    reference.visitFork(w,0);
    Terrain test;
    if(file) {
        test=Terrain::restore(save::read(file),view);
        check(test.atFork(view.eye) && test.paused);
        auto ticks=test.uplands->fork()->state().ticks;
        check(ticks>=1800 && ticks<36000);
        for(uint64_t i=1800;i<ticks;++i)reference.advance();
    }
    reference.paused=true;
    check(reference.uplands->fork()->release());
    // A player pauses, starts the upper feed, advances six times by
    // five seconds and saves. No additional physical ticks are inferred.
    for(unsigned i=0;i<1800;++i)reference.advance(true);
    if(!file)test=Terrain::restore(reference.checkpoint(w),view);
    Mirror mirror(offset+Uplands::forkWords);
    auto record=[&](const char *phase) {
        auto data=test.checkpoint(view);
        check(reference.checkpoint(w)==data);
        auto &q=*test.uplands->fork();
        auto &s=q.state();
        double mass=s.supply.kg+s.exit.kg+s.side.kg+q.stored();
        double heat=s.supply.joules+s.exit.joules+s.side.joules;
        for(unsigned i=0;i<F::rows;++i)heat+=q.contents(i).joules;
        check(std::abs(mass-F::supplyKg)<.0001 && std::abs(heat-F::initialJ)<1.);
        check(s.ticks==test.uplands->water().state().ticks);
        std::cout<<name<<','<<phase<<','<<s.ticks<<','<<data.size()<<','<<s.supply.kg/1000.
            <<','<<q.stored()/1000.<<','<<s.exit.kg/1000.<<','<<s.side.kg/1000.
            <<','<<s.flux<<','<<s.outflow<<','<<s.diversion<<','<<q.velocity(F::gate-1)
            <<','<<mass-F::supplyKg<<','<<heat-F::initialJ<<'\n';
    };
    record("pulse");
    auto step=[&](unsigned ticks) {
        auto &u=*test.uplands;
        project(u,mirror);
        test.visit(view,0);
        u.retire();
        check(!u.live());
        for(unsigned n=0;n<ticks;++n) {
            reference.advance(true);
            test.advance(true);
        }
        check(project(u,mirror)<=4*Uplands::forkWords && !u.live());
        auto saved=test.checkpoint(view);
        test=Terrain::restore(saved,view);
        test.advance();
        check(saved==test.checkpoint(view));
        test.visitFork(view,0);
    };
    for(auto t:{&test,&reference})t->uplands->fork()->toggleGate();
    step(600);
    record("closed");
    check(test.uplands->fork()->state().flux==0);
    for(auto t:{&test,&reference})t->uplands->fork()->toggleBranch();
    step(600);
    record("divert");
    check(test.uplands->fork()->state().side.kg>0);
    for(auto t:{&test,&reference}) {
        auto f=t->uplands->fork();
        f->toggleGate();f->toggleBranch();f->stop();
    }
    step(1200);
    record("reopen");
    check(test.uplands->fork()->state().exit.kg>0);
    for(auto t:{&test,&reference}) {
        auto f=t->uplands->fork();
        f->recover();
        check(f->release(true));
    }
    step(2400);
    record("reverse");
    check(test.uplands->fork()->state().flux<0);
    for(auto t:{&test,&reference})t->uplands->fork()->recover();
    step(30);
    record("recover");
    check(test.uplands->fork()->stored()==0);
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    geometry(false);
    geometry(true);
    std::cout<<std::setprecision(14)<<"source,phase,tick,save_B,supply_m3,transit_m3,exit_m3,side_m3,"
        "gate_m3_s,exit_m3_s,side_m3_s,speed_m_s,mass_error_kg,heat_error_J\n";
    run("restart");
    if(argc==3) {
        run("grid",argv[1]);
        run("mesh",argv[2]);
    }
}
