#include "timber_contact.hpp"
#include "harvest_view.hpp"
#include <chrono>
#include <iostream>
#include <source_location>
using namespace clearing;
namespace {
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Timber contact check line "+std::to_string(where.line()));
}
constexpr unsigned seed=3701;
using Id=Harvest::Id;
Id fell(Terrain &t,unsigned index,unsigned side=0) {
    for(unsigned j=0;j<4;++j)check(t.chop(index,side));
    return Harvest::id(seed,t.stand()->trees.at(index));
}
Harvest::Log settle(Terrain &t,Id id,bool contacts=true) {
    for(int i=0;i<1200;++i) {
        t.timber.tick(t,contacts);
        auto &log=t.timber.logs().at(id);
        if(log.settled)return log;
    }
    check(false);
    return {};
}
}
int main() {
    Terrain t;
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    auto stand=t.stand();
    Walker camera;
    t.visitWest(camera,6);
    constexpr unsigned source=6432,support=6182;
    auto &pine=stand->trees.at(source);
    auto &other=stand->trees.at(support);
    check(pine.species==forest::pine && other.species==forest::pine);

    // Independent brute-force oracle for the candidate directory. Bounds
    // are deliberately vertical columns to survive eastern grade changes.
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    std::vector<unsigned> local;
    Vec radius{20,20,20};
    Box area{pine.p-radius,pine.p+radius};
    t.timber.nearbyStems(*stand,area,local);
    auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::sort(local.begin(),local.end());
    std::vector<unsigned> expected;
    for(unsigned i=0;i<stand->trees.size();++i) {
        auto &tree=stand->trees[i];
        if(tree.species>=forest::reed)continue;
        double r=16*std::sqrt(2.)*tree.scale;
        if(std::abs(tree.p.x-pine.p.x)<=20+r && std::abs(tree.p.z-pine.p.z)<=20+r)
            expected.push_back(i);
    }
    check(local==expected && local.size()<60 && std::binary_search(local.begin(),local.end(),support));
    std::cout<<"seed "<<seed<<" directory_ms "<<ms<<" nearby "<<local.size()<<std::endl;
    auto initial=t.timber;
    auto key=Harvest::id(seed,pine);
    auto peer=Harvest::id(seed,other);

    // Warm the shared specimen tables before either run. Include the solver,
    // moving candidate query, sweep and acceptance in the timing.
    auto run=[&](bool contacts) {
        constexpr int repeats=32;
        unsigned ticks=0;
        auto begin=Clock::now();
        for(int repeat=0;repeat<repeats;++repeat) {
            t.timber=initial;
            check(fell(t,source)==key);
            int limit=1200;
            while(!t.timber.logs().at(key).settled && --limit) {
                t.timber.tick(t,contacts);
                ++ticks;
            }
            check(limit>0);
        }
        auto us=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        auto log=t.timber.logs().at(key);
        std::cout<<(contacts?"timber":"control")<<" ticks "<<ticks/repeats<<" us_per_tick "<<us/ticks
                 <<" us_per_fall "<<us/repeats<<" radians "<<log.angle<<std::endl;
        return log;
    };
    fell(t,source);
    settle(t,key);
    auto solo=run(false);
    auto first=run(true);
    check(!solo.held && first.held && !first.onLog && first.bearing==peer);
    check(first.angle>.4 && first.angle<solo.angle-.4 && !first.omega && !first.dropSpeed);
    auto receipt=t.timber.stock();
    auto idle=t.timber.logRevision();
    for(int i=0;i<60;++i)t.timber.tick(t);
    check(idle==t.timber.logRevision() && t.timber.stock()==receipt);

    // Re-resolve the bearing from the restored poses, without a new credit.
    auto replay=[&](bool onLog) {
        auto bytes=t.checkpoint(camera);
        Walker loaded;
        auto copy=Terrain::restore(bytes,loaded);
        check(copy.checkpoint(loaded)==bytes);
        copy.timber.tick(copy);
        auto &log=copy.timber.logs().at(key);
        check(log.held && log.onLog==onLog && log.bearing==peer);
        check(copy.checkpoint(loaded)==bytes);
    };
    replay(false);
    for(int i=0;i<3;++i) {
        check(t.chop(support,1));
        t.timber.tick(t);
        check(t.timber.logs().at(key).angle==first.angle && t.timber.logs().at(key).held);
    }
    check(t.chop(support,1));
    t.timber.tick(t);
    auto resumed=t.timber.logs().at(key);
    check(!resumed.held && !resumed.settled && resumed.angle>first.angle);
    check(resumed.cells==first.cells && resumed.volume==first.volume);
    check(resumed.released && resumed.omega>0 && resumed.omega<.1);
    std::cout<<"resumed "<<resumed.angle<<" rad "<<resumed.omega<<" rad_per_s"<<std::endl;
    {
        auto released=t.checkpoint(camera);
        Walker loaded;
        auto copy=Terrain::restore(released,loaded);
        check(copy.checkpoint(loaded)==released && copy.timber.logs().at(key).released);
        for(int i=0;i<12;++i) {
            t.timber.tick(t);
            copy.timber.tick(copy);
        }
        check(copy.checkpoint(loaded)==t.checkpoint(camera));
    }

    // Reverse the order. The same two stems now interact with the lower
    // log resting on the terrain. Removing its bearing section must wake
    // the upper stem without a camera or a change to terrain grades.
    t.timber=initial;
    check(fell(t,support,1)==peer);
    auto down=settle(t,peer);
    check(!down.held);
    check(fell(t,source)==key);
    auto prop=settle(t,key);
    check(prop.held && prop.onLog && prop.bearing==peer && prop.angle>first.angle);
    replay(true);
    // Crossed crowns can hide a valid target from the assisted view.
    Walker grip;
    t.visitScenic(grip,HarvestTool::approach(t,other),.65);
    auto aim=HarvestTool::pick(t,*stand,grip);
    check(aim && aim->onLog && aim->index==support);
    for(auto &[id,log]:t.timber.logs())
        for(unsigned j=0;j<10;++j)
            check(!t.timber.occupied(id,log,grip.eye+grip.forward()*(.1*j)));
    unsigned cuts=0;
    while(t.timber.logs().at(key).held && cuts<3) {
        check(t.timber.gather(peer));
        t.timber.tick(t);
        ++cuts;
        if(cuts<3 && t.timber.logs().at(key).held)settle(t,peer);
    }
    check(!t.timber.logs().at(key).held && t.timber.logs().at(key).cells==first.cells);
    std::cout<<"on_log "<<prop.angle<<" support_recuts "<<cuts<<std::endl;
}
