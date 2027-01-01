// P1k. Exercise real per-peer decoding and application. The calling thread
// services the listener and installs the client views, as in regional_session.
#include "session_net.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <set>
#include <string_view>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using Clock=std::chrono::steady_clock;

void require(bool ok,const char *what) {
    if(!ok)throw std::runtime_error(what);
}
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
struct View {
    Remote remote;
    Client client;
    Terrain &t;
    Walker w{};
    Id issued{};
    Action site=Action::plot;
    View(Listener &service,Terrain &target)
        :remote(service.port(),target),client(remote.channel()),t(target){}
    void send(Action a) {
        require(client.act(a,t,w),"cannot enqueue");
        ++issued;
        if(a==Action::plot || a==Action::water || a==Action::oak)site=a;
    }
    bool done() const {
        if(!client.frame)return false;
        if(!issued)return true;
        auto &r=client.result;
        if(!r || r->sequence!=issued)return false;
        if(r->result!=Verdict::accepted)
            throw std::runtime_error(std::string(name(r->action))+" "+name(r->result));
        return true;
    }
};

class BurstTrial {
    unsigned count;
    Terrain oracle;
    std::vector<std::unique_ptr<Terrain>> copies;
    Host host;
    Listener service;
    std::vector<std::unique_ptr<View>> readers;
    Id first{},step{};
    unsigned held{};
    double application{},slowest{};
    size_t installs{},peakQueue{};
    auto &actor(){return *readers.front();}
    void until(auto ready) {
        auto deadline=Clock::now()+std::chrono::seconds(30);
        for(;;) {
            service.service(1);
            peakQueue=std::max(peakQueue,service.stats().queuedBytes);
            require(Clock::now()<deadline,"timeout waiting for application");
            if(auto error=host.error();!error.empty())throw std::runtime_error(error);
            for(unsigned i=0;i<readers.size()-held;++i) {
                auto &v=*readers[i];
                if(v.client.channel()->closed)throw std::runtime_error(v.client.channel()->error());
                auto start=Clock::now();
                if(v.client.apply(v.t,v.w)) {
                    double us=elapsed(start);
                    ++installs;
                    application+=us;
                    slowest=std::max(slowest,us);
                }
            }
            if(ready())return;
        }
    }
    bool ready(Id target=0) {
        for(unsigned i=0;i<readers.size()-held;++i) {
            auto &r=*readers[i];
            if(!r.done() || r.client.frame->population!=readers.size() ||
               r.client.frame->physical<target)return false;
        }
        return true;
    }
    void measure(const char *phase,auto work) {
        auto stats=service.stats();
        auto startMetrics=host.metrics();
        auto encoded=service.encodes();
        application=slowest=0;
        installs=peakQueue=0;
        auto start=Clock::now();
        work();
        double barrier=elapsed(start);
        auto end=host.metrics();
        auto sent=service.stats();
        unsigned wet=0,groups=0;
        for(auto &p:readers) {
            wet+=bool(p->t.liquid());
            groups+=unsigned(p->t.timber.foliage.clouds().size());
        }
        std::cout<<count<<','<<phase<<','<<step<<','<<held<<','<<sent.bytesOut-stats.bytesOut
                 <<','<<sent.framesOut-stats.framesOut<<','<<sent.bytesIn-stats.bytesIn<<','<<peakQueue
                 <<','<<service.encodes()-encoded<<','<<end.captures-startMetrics.captures
                 <<','<<end.captureUs-startMetrics.captureUs<<','<<end.stepUs-startMetrics.stepUs
                 <<','<<barrier<<','<<installs<<','<<application<<','<<slowest<<','<<end.peakDebt
                 <<','<<wet<<','<<groups<<'\n';
    }
    void verify() {
        // The control receives no network or observer work. Only the clock
        // and physical actions are shared with the participant under test.
        auto reference=oracle.liquid()->checkpoint(oracle.world());
        auto leaves=oracle.timber.foliage.clouds();
        auto same=[](const LeafCloud &a,const LeafCloud &b) {
            return a.tree==b.tree && a.group==b.group && a.p==b.p &&
                a.resting==b.resting && a.count==b.count && a.seed==b.seed &&
                a.species==b.species && (a.resting?a.normal==b.normal:a.velocity==b.velocity);
        };
        for(unsigned i=0;i<count-held;++i) {
            auto &r=*readers[i];
            auto &t=r.t;
            auto &f=*r.client.frame;
            require(f.physical==first+step && t.paused && f.fields.litres==12000. &&
                    std::ranges::equal(t.removed(),oracle.removed()),"wrong world observation");
            require(bool(t.liquid())==(r.site==Action::water),"wrong water coverage");
            if(t.liquid())require(reference==t.liquid()->checkpoint(t.world()),"water diverged");
            if(r.site==Action::oak)
                require(std::ranges::is_permutation(leaves,t.timber.foliage.clouds(),same),"foliage diverged");
            else require(t.timber.foliage.clouds().empty(),"stale loose leaves");
        }
    }
    void visit(const char *phase,Action place,bool split=false) {
        measure(phase,[&]{
            for(unsigned i=0;i<count;++i)readers[i]->send(split && i%2?Action::oak:place);
            until([&]{return ready();});
        });
        verify();
    }
    void advance(const char *phase,unsigned n) {
        while(n--) {
            ++step;
            measure(phase,[&] {
                actor().send(Action::step);
                until([&]{return ready(first+step);});
            });
            oracle.advance(true);
            verify();
        }
    }
    void join(const char *phase) {
        measure(phase,[&]{
            for(unsigned i=1;i<count;++i)readers.push_back(std::make_unique<View>(service,*copies[i]));
            until([&]{return ready();});
        });
        std::set<Id> ids;
        for(auto &reader:readers) {
            auto &f=*reader->client.frame;
            require(ids.insert(f.self.id).second && f.admin==(reader==readers.front()),"seat identity");
        }
    }
public:
    explicit BurstTrial(unsigned n):count(n),host(Options{}),service(host,0,true) {
        populate(oracle,3701);
        for(unsigned i=0;i<count;++i) {
            copies.push_back(std::make_unique<Terrain>());
            populate(*copies.back(),3701);
        }
        readers.push_back(std::make_unique<View>(service,*copies[0]));
        until([&]{return ready();});
        actor().send(Action::pause);
        until([&]{return ready();});
        first=actor().client.frame->physical;
        require(actor().t.paused,"expected pause");
    }
    void run() {
        join("admit");
        for(auto &p:readers)p->send(Action::water);
        until([&]{return ready();});
        actor().send(Action::pour);
        until([&]{return ready();});
        actor().send(Action::cut);
        until([&] {
            return ready() && std::ranges::all_of(readers,[](auto &r){
                return r->t.liquid() && r->t.removed().size()==1;
            });
        });
        Walker w{};
        oracle.paused=true;
        oracle.visit(w,7);
        oracle.pump(12000.);
        oracle.excavate(w);
        require(oracle.liquid() && oracle.removed().size()==1,"dry control");
        verify();
        advance("gather",24);
        visit("disperse",Action::water,true);
        readers[1]->send(Action::shake);
        until([&]{
            return ready() && std::ranges::all_of(readers,[](auto &r){
                return !r->t.timber.foliage.sources().empty();
            });
        });
        require(oracle.timber.shed(oracle,oracle.stand()->focus[forest::oak]),"no oak");
        advance("split",24);
        visit("leave",Action::plot);
        advance("away",24);
        for(unsigned j=0;j<6;++j) {
            visit("return",Action::water);
            visit("retire",Action::plot);
            advance("between",1);
        }
        visit("gather_again",Action::water);
        auto frozen=readers.back()->client.frame;
        auto old=readers.back()->t.liquid()->checkpoint(readers.back()->t.world());
        held=count/4;
        advance("held",16);
        require(readers.back()->client.frame==frozen &&
                readers.back()->t.liquid()->checkpoint(readers.back()->t.world())==old,"held copy mutated");
        held=0;
        measure("catch_up",[&]{until([&]{return ready(first+step);});});
        verify();
        require(frozen->image->encodeWater(*frozen->fields.water)==old,"retained image mutated");
        for(int cycle=0;cycle<2;++cycle) {
            Id retired=0;
            for(auto &r:readers)retired=std::max(retired,r->client.frame->self.id);
            readers.resize(1);
            until([&]{return service.stats().peers==1 && host.metrics().population==1 && ready();});
            join("rejoin");
            for(unsigned i=1;i<count;++i)require(readers[i]->client.frame->self.id>retired,"reused peer ID");
            verify();
            visit("cold_river",Action::water);
        }
        // Run normal 60/20 Hz play between two exact physical boundaries.
        auto before=step;
        measure("live",[&]{
            actor().send(Action::pause);
            until([&]{return ready(first+step+90);});
            actor().send(Action::pause);
            until([&]{
                return ready() && std::ranges::all_of(readers,[](auto &r){return r->t.paused;});
            });
            auto now=actor().client.frame->physical;
            require(now>=first+step+90 && now<first+step+1800,"live clock");
            step=now-first;
        });
        for(;before<step;++before)oracle.advance(true);
        verify();
        visit("final_oak",Action::oak);
        require(!service.rejected() && !host.metrics().rejected && !service.stats().refused,"unexpected rejection");
        std::cerr<<count<<" peers passed through step "<<step<<" peak queue "<<service.stats().peakQueuedBytes
                 <<" B, total tx "<<service.stats().bytesOut<<" B, peak debt "<<host.metrics().peakDebt<<'\n';
    }
};
}
int main(int argc,char **argv) try {
    std::string_view arg=argc==2?argv[1]:"16";
    require(arg=="8" || arg=="16","usage: region_burst_bench [8|16]");
    std::cout<<"peers,phase,step,held,bytes_out,frames_out,bytes_in,queued_B,encodes,captures,capture_us,"
                "step_us,barrier_us,installs,apply_us,max_apply_us,peak_debt,wet_copies,clouds\n"
             <<std::fixed<<std::setprecision(2);
    BurstTrial(arg=="8"?8:16).run();
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
