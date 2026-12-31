#include "terrain.hpp"
#include <iostream>
#include <source_location>
using namespace clearing;
namespace {
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("hollow replay "+std::to_string(p.line()));
}
void run(const char *label,const char *file=nullptr,Uplands::Recipe recipe=Uplands::Recipe::incised) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,recipe);
    t.visitEast(w,13);
    auto &u=*t.uplands;
    check(u.atHollow(w.eye));
    t.paused=true;
    Walker other{};
    Terrain copy;
    if(file) {
        copy=Terrain::restore(save::read(file),other);
        // Before P the clients can spend a different number of frames dry.
        auto ticks=copy.uplands->fork()->state().ticks;
        check(ticks>=960*60 && ticks<960*60+36000);
        for(auto i=960*60u;i<ticks;++i)t.advance(true);
    }
    u.hollow->feeding=true;
    for(int i=0;i<960*60;++i)t.advance(true);
    auto data=file?save::read(file):t.checkpoint(w);
    if(!file)copy=Terrain::restore(data,other);
    check(data==copy.checkpoint(other) && copy.paused && copy.world().organic());
    check(copy.uplands->atHollow(other.eye));
    check(copy.uplands->profile()==recipe);
    check(u.hollow->wetCount()==copy.uplands->hollow->wetCount());
    check(u.hollow->checkpoint()==copy.uplands->hollow->checkpoint());
    auto &v=*copy.uplands;
    auto initial=u.stock().volume;
    for(auto a:{&u,&v}) {
        a->trench(false,w.eye,{});
        check(a->stock().volume==initial+80.);
        auto accepted=a->checkpoint();
        a->trench(false,w.eye,{});
        check(accepted==a->checkpoint());
        a->trench(true,Uplands::Basin::point(a->hollow->trench.front()),{});
        check(accepted==a->checkpoint());
    }
    check(u.checkpoint()==v.checkpoint());
    v.publish([](unsigned,auto){});
    copy.visitWest(other,7);
    v.retire();check(!v.live());
    for(int i=0;i<120*60+3;++i){t.advance(true);copy.advance(true);}
    check(!v.live() && u.checkpoint()==v.checkpoint());
    auto resume=Terrain::restore(copy.checkpoint(other),other);
    resume.visitEast(other,13);
    auto &r=*resume.uplands;
    check(u.checkpoint()==r.checkpoint());
    // A sparse projection must clear stale levels even after all owners retire.
    std::array<uint32_t,Uplands::hollowWords> surface{};
    auto project=[&] {
        r.publish([&](unsigned offset,auto data){
            for(unsigned i=0;i<data.size();++i)
                if(offset+i>=Uplands::hollowStart)surface[offset+i-Uplands::hollowStart]=data[i];
        });
        for(unsigned i=0;i<surface.size();++i)
            check(std::bit_cast<float>(surface[i])==float(r.hollow->stage(i)));
    };
    project();
    u.trench(true,w.eye,{});r.trench(true,other.eye,{});
    check(r.stock().volume==initial && u.checkpoint()==r.checkpoint());
    for(int i=0;i<120*60;++i){t.advance(true);resume.advance(true);}
    check(u.checkpoint()==r.checkpoint());
    std::cout<<label<<" water checkpoints matched, save bytes "<<data.size()<<" reserve m3 "<<r.hollow->reserve()<<"\n";
    project();r.hollow->recover();project();
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    run("SRVA",nullptr,Uplands::Recipe::authored);
    run("SRVB");
    if(argc==3){run("grid",argv[1]);run("mesh",argv[2]);}
}
