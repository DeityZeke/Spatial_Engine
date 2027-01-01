// Compare regional publication over loopback using an identical physical script.
// Every step waits for both application copies, except during the reader hold.
#include "session_net.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace clearing;
using namespace clearing::shared;
using Clock=std::chrono::steady_clock;

void check(bool ok,const char *reason) {
    if(!ok)throw std::runtime_error(reason);
}

struct Reader {
    Remote remote;
    Client client;
    Terrain &land;
    Walker pose{};
    Id sequence{};
    Reader(Listener &server,Terrain &t):remote(server.port(),t),client(remote.channel()),land(t) {}
    void read() {
        if(client.channel()->closed)throw std::runtime_error(client.channel()->error());
        client.apply(land,pose);
    }
};
}

int main() try {
    using clearing::shared::Action;
    enum Site { river,oak,plot };
    Options options;
    // Commands always publish urgently. Occasional heartbeats remain in the wire totals.
    options.publicationHz=1;
    Terrain one,two,control;
    for(auto *t:{&one,&two,&control})populate(*t,options.seed);
    Walker aim{};
    control.paused=true;
    control.visit(aim,7);
    control.pump(12000.);
    control.excavate(aim);
    check(control.liquid() && control.removed().size()==1,"direct river fixture failed");

    Host host(options);
    Listener server(host,0,true);
    auto wait=[&](auto ready) {
        auto end=Clock::now()+std::chrono::seconds(30);
        while(!ready()) {
            check(Clock::now()<end,"application barrier timed out");
            if(!host.error().empty())throw std::runtime_error(host.error());
            server.service(1);
        }
    };
    Reader a(server,one);
    wait([&]{a.read();return bool(a.client.frame);});
    Reader b(server,two);
    wait([&]{a.read();b.read();return b.client.frame && a.client.frame->population==2;});
    check(a.client.frame->admin && !b.client.frame->admin,"wrong host permissions");
    auto issue=[&](Reader &r,Action action,bool hold=false) {
        check(r.client.act(action,r.land,r.pose),"command not enqueued");
        ++r.sequence;
        Id issued{};
        wait([&]{
            a.read();
            if(!hold)b.read();
            auto &ack=r.client.result;
            if(!ack || ack->sequence!=r.sequence)return false;
            if(ack->action!=action || ack->result!=Verdict::accepted)
                throw std::runtime_error(std::string(name(action))+" rejected, "+name(ack->result));
            if(!issued)issued=r.client.frame->stamp.serial;
            return a.client.frame->stamp.serial>=issued && (hold || b.client.frame->stamp.serial>=issued);
        });
    };
    issue(a,Action::pause);
    check(one.paused && two.paused,"pause did not propagate");
    issue(a,Action::water);
    issue(b,Action::water);
    issue(a,Action::pour);
    issue(a,Action::cut);
    auto verify=[&](const Terrain &t) {
        check(t.liquid() && std::ranges::equal(t.removed(),control.removed()) &&
              t.liquid()->checkpoint(t.world())==control.liquid()->checkpoint(control.world()),
              "river replica differs from the direct simulation");
    };
    auto verifyOak=[&](const Terrain &t) {
        auto same=[](const LeafCloud &x,const LeafCloud &y) {
            return x.tree==y.tree && x.group==y.group && x.count==y.count && x.p==y.p &&
                   x.resting==y.resting && (x.resting?x.normal==y.normal:x.velocity==y.velocity);
        };
        check(std::ranges::is_permutation(t.timber.foliage.clouds(),
              control.timber.foliage.clouds(),same),"oak clouds differ from direct simulation");
    };
    verify(one);verify(two);

    const Id start=a.client.frame->physical;
    Id steps{};
    std::cout<<"phase,step,frames_out,bytes_out,frames_in,bytes_in,encodes,baseline_hits,"
                 "ticks,step_us,capture_us,barrier_us,river_a,river_b,clouds_a,clouds_b,river_checksum,"
                 "session_bytes_out\n"
             <<std::fixed<<std::setprecision(2);
    auto run=[&](const char *phase,unsigned count,Site left,Site right,bool hold=false) {
        for(unsigned i=0;i<count;++i) {
            auto stats=server.stats();
            auto metrics=host.metrics();
            auto encoded=server.encodes(),reused=server.baselines();
            auto begin=Clock::now();
            issue(a,Action::step,hold);
            auto us=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
            auto done=server.stats();
            auto after=host.metrics();
            ++steps;
            check(a.client.frame->physical==start+steps &&
                  (hold || b.client.frame->physical==start+steps),"unexpected physical clock");
            // Neither control stepping nor checkpoint comparison enters the measured interval.
            control.advance(true);
            if(left==river)verify(one);
            if(right==river && !hold)verify(two);
            if(left==oak)verifyOak(one);
            if(right==oak)verifyOak(two);
            std::cout<<phase<<','<<steps<<','<<done.framesOut-stats.framesOut<<','
                     <<done.bytesOut-stats.bytesOut<<','<<done.framesIn-stats.framesIn<<','
                     <<done.bytesIn-stats.bytesIn<<','<<server.encodes()-encoded<<','
                     <<server.baselines()-reused<<','<<after.ticks-metrics.ticks<<','
                     <<after.stepUs-metrics.stepUs<<','<<after.captureUs-metrics.captureUs<<','
                     <<us<<','<<bool(one.liquid())<<','<<bool(two.liquid())<<','
                     <<one.timber.foliage.clouds().size()<<','<<two.timber.foliage.clouds().size()<<','
                     <<records::checksum(control.liquid()->checkpoint(control.world()))<<','
                     <<done.bytesOut<<'\n';
        }
    };
    run("river_pair",48,river,river);
    issue(b,Action::plot);
    run("river_split",48,river,plot);
    issue(a,Action::plot);
    run("river_away",48,plot,plot);
    issue(a,Action::water);
    issue(b,Action::water);
    verify(one);verify(two);
    Id held=b.client.frame->physical;
    run("river_hold",16,river,river,true);
    check(b.client.frame->physical==held,"held reader advanced");
    wait([&]{a.read();b.read();return b.client.frame->physical==start+steps;});
    verify(two);
    issue(a,Action::oak);
    issue(b,Action::oak);
    issue(a,Action::shake);
    check(control.timber.shed(control,control.stand()->focus[forest::oak]),"direct oak fixture failed");
    auto leaves=one.timber.foliage.released();
    check(leaves && leaves==two.timber.foliage.released(),"oak replicas disagree");
    run("oak_pair",48,oak,oak);
    issue(b,Action::water);
    verify(two);
    run("oak_river",48,oak,river);
    verify(two);
    issue(a,Action::plot);
    issue(b,Action::plot);
    run("both_away",48,plot,plot);
    issue(a,Action::oak);
    issue(b,Action::water);
    check(one.timber.foliage.released()==leaves,"missing oak edit on return");
    verifyOak(one);
    verify(two);
    issue(a,Action::water);
    verify(one);
    check(!server.rejected() && !host.metrics().rejected,"unexpected peer rejection");
    std::cerr<<"Validated "<<steps<<" steps. Total server bytes through final return "
             <<server.stats().bytesOut<<'\n';
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
