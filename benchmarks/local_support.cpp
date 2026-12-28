#include "local_support.hpp"
#include "regions.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <source_location>
#include <string_view>

namespace {
using namespace spatial;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr Vec gravity{0,-9.81,0};
constexpr double dt=1./60;
constexpr std::array<BallPlane,5> bin{{{{0,1,0},0},{{1,0,0},0},{{-1,0,0},-10},
                                       {{0,0,1},0},{{0,0,-1},-10}}};
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) {
        std::fprintf(stderr,"Local support audit failed at line %u\n",line.line());
        throw std::runtime_error("support benchmark failure");
    }
}
Body3 ball(DomainId id,Vec p) {
    return {id,1,Solid::ball,{.5,0,0},6/std::numbers::pi,{p}};
}
std::vector<Body3> lattice(bool falling) {
    std::vector<Body3> bodies;
    for(unsigned k=0;k<10;++k) for(unsigned x=0;x<10;++x) for(unsigned z=0;z<10;++z)
        bodies.push_back(ball(bodies.size()+1,{x+.5,falling?.625+k*1.08:k+.5,z+.5}));
    return bodies;
}
double energy(std::span<const Body3> bodies) {
    double e=0;
    for(auto &b:bodies) e+=b.kinetic()-dot(gravity,b.pose.origin)*b.mass();
    return e;
}
struct Times {
    std::vector<double> sorted;
    double total{},first{};
    void add(double elapsed) {
        if(sorted.empty()) first=elapsed;
        sorted.push_back(elapsed);
        total+=elapsed;
    }
    double mean() const {return total/sorted.size();}
    double percentile(unsigned p) const {return sorted[(sorted.size()*p-1)/100];}
    void finish() {std::sort(sorted.begin(),sorted.end());}
};
void drop(unsigned hz,unsigned repeat) {
    // Each level falls under g until it strikes the already stationary
    // stack below. Perfectly inelastic endpoints give a closed-form path.
    // Compare the original synchronized 10 x 10 x 10 benchmark at 3 rates.
    double h=1./hz,budget=10*100*9.81*(.125+4.5*.08);
    auto pile=lattice(true);
    double loss=0,defect=0,penetration=0,path=0,settled=0,react=0;
    double before=energy(pile);
    Times times;
    BallRest rest;
    for(unsigned k=1;k<=hz;++k) {
        auto start=Clock::now();
        auto q=settleBalls(pile,h,gravity,bin,&rest);
        times.add(us(start));
        loss+=q.lossJ;
        defect+=q.integrationJ;
        react+=q.wallImpulse.y;
        double t=k*h;
        for(size_t i=0;i<pile.size();++i) {
            double level=i/100;
            double y=pile[i].pose.origin.y;
            double target=level+.5+std::max(0.,.125+.08*level+.5*gravity.y*t*t);
            double support=i<100?.5:pile[i-100].pose.origin.y+1;
            penetration=std::max(penetration,support-y);
            path=std::max(path,std::abs(y-target));
            check(std::abs(pile[i].pose.origin.x-(i%100/10+.5))<1e-9);
            check(std::abs(pile[i].pose.origin.z-(i%10+.5))<1e-9);
            if(k==hz) check(std::abs(y-(level+.5))<1e-8 && pile[i].velocity==Vec{});
        }
        if(!settled && q.reused) settled=(k-1)*h;
    }
    times.finish();
    double closure=std::abs(before-energy(pile)-loss-defect);
    check(closure<1e-5 && std::abs(react-9810)<1e-5 && std::abs(loss+defect-budget)<1e-5);
    check(settled>0 && settled<1 && penetration<1e-8 && path<2.1*h);
    if(repeat) std::printf("%u,%u,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        hz,repeat,pile.size(),times.total,times.mean(),times.percentile(50),times.percentile(95),
        times.percentile(100),settled,path,penetration,loss,defect,closure,std::abs(react-9810));
}
struct Run {
    const char *trial;
    unsigned count,edits,repeat;
    double setup{},idle{},placement{},read{},pos{},speed{},reaction{},loss{},defect{};
    size_t bytes{},initial{},changed{},staged{},shared{};
    Times times{};
    LocalStep first{};
    void compare(const Body3 &body,const Body3 &ref) {
        pos=std::max(pos,length(body.pose.origin-ref.pose.origin));
        speed=std::max(speed,length(body.velocity-ref.velocity));
        check(body.id==ref.id && std::abs(body.time-ref.time)<1e-10);
    }
    void tick(LocalStep q,double elapsed) {
        if(times.sorted.empty()) first=q;
        times.add(elapsed);
        loss+=q.lossJ;
        defect+=q.integrationJ;
        staged+=q.refitted;
        shared+=q.reused;
    }
    void out(double available) {
        times.finish();
        if(pos>=1e-7 || speed>=1e-7 || reaction>=1e-6 || std::abs(available-loss-defect)>=1e-5)
            std::fprintf(stderr,"%s count %u edits %u delta position %g speed %g reaction %g energy %g\n",
                         trial,count,edits,pos,speed,reaction,available-loss-defect);
        check(pos<1e-7 && speed<1e-7 && reaction<1e-6 && std::abs(available-loss-defect)<1e-5);
        if(repeat) std::printf("%s,%u,%u,%u,%zu,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
            "%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            trial,count,edits,repeat,bytes,initial,times.sorted.size(),setup,idle,placement,read,times.mean(),
            times.first,times.percentile(50),times.percentile(95),times.percentile(100),
            first.seeds,first.active,first.moved,first.dormant,first.edges,first.visits,first.candidates,
            first.islands,first.largest,first.passes,first.iterations,changed,staged,shared,loss,defect,pos,speed,reaction);
    }
};
std::shared_ptr<const Obstacles> solid(Box box) {
    Scene scene;
    scene.items.push_back({1,alignedBox(box),0});
    return std::make_shared<const Obstacles>(scene);
}
template<class Step> double idleMean(Step step) {
    double total=0;
    for(int i=0;i<10;++i) {
        auto start=Clock::now();
        auto sleeping=step();
        total+=us(start);
        check(sleeping);
    }
    return total/10;
}
// Direct plane controls for the historical touching lattice. Keep the
// plane provider cost separate from the localized placed-geometry path.
void packed(unsigned repeat) {
    auto start=Clock::now();
    std::array<Domain,5> walls{{
        {1001,0,{},solid({{-2,-1,-2},{12,0,12}})},
        {1002,0,{},solid({{-1,-2,-2},{0,12,12}})},
        {1003,0,{},solid({{10,-2,-2},{11,12,12}})},
        {1004,0,{},solid({{-2,-2,-1},{12,12,0}})},
        {1005,0,{},solid({{-2,-2,10},{12,12,11}})}}};
    auto fixed=Domains::paged(1,walls);
    Journal log;
    LocalSupport host(lattice(false));
    auto step=[&](std::span<const DomainId> removed={}) {return host.step(dt,gravity,fixed,log,removed);};
    Run local{"packed_local",1000,1,repeat};
    local.initial=step().edges;
    local.setup=us(start);
    local.idle=idleMean([&]{return !step().active;});
    local.bytes=host.bytes();
    Run eager{"packed_eager",1000,1,repeat},retained{"packed_retained",1000,1,repeat};
    auto prepare=[](Run &r,BallRest *cache) {
        auto start=Clock::now();
        auto b=lattice(false);
        settleBalls(b,dt,gravity,bin,cache);
        r.setup=us(start);
        r.idle=idleMean([&]{return settleBalls(b,dt,gravity,bin,cache).reused==bool(cache);});
        r.bytes=b.capacity()*sizeof(Body3);
        return b;
    };
    BallRest cache;
    auto whole=prepare(retained,&cache),ref=prepare(eager,nullptr);
    auto control=[](Run &r,std::vector<Body3> &b,BallRest *cache,unsigned i) {
        auto start=Clock::now();
        if(i==0) b.erase(b.begin()+55);
        auto q=settleBalls(b,dt,gravity,bin,cache);
        double elapsed=us(start);
        LocalStep values{};
        values.active=q.reused?0:b.size();
        values.candidates=q.candidates;
        values.islands=q.islands;
        values.iterations=q.iterations;
        values.largest=q.largestIsland;
        values.lossJ=q.lossJ;
        values.integrationJ=q.integrationJ;
        r.tick(values,elapsed);
        return q;
    };
    for(unsigned i=0;i<60;++i) {
        constexpr DomainId removed=56;
        start=Clock::now();
        auto q=step({&removed,i?0u:1u});
        local.tick(q,us(start));
        auto e=control(eager,ref,nullptr,i);
        auto w=control(retained,whole,&cache,i);
        local.reaction=std::max(local.reaction,length(q.wallImpulse-e.wallImpulse));
        retained.reaction=std::max(retained.reaction,length(w.wallImpulse-e.wallImpulse));
        start=Clock::now();
        auto sample=host.bodies();
        local.read+=us(start);
        check(ref.size()==999 && sample.size()==ref.size() && whole.size()==ref.size());
        for(size_t j=0;j<ref.size();++j) {
            local.compare(sample[j],ref[j]);
            retained.compare(whole[j],ref[j]);
            if(i==0 && ref[j].velocity!=Vec{}) ++eager.first.moved;
            unsigned col=(ref[j].id-1)%100,level=(ref[j].id-1)/100;
            if(i==59) check(std::abs(ref[j].pose.origin.y-(level+.5-(col==55)))<1e-8);
        }
    }
    check(local.first.moved==9 && eager.first.moved==9);
    retained.first.moved=eager.first.moved;
    for(auto r:{&local,&eager,&retained}) r->out(9*9.81);
}
// Identical stacks on independent tiles. Only the geometry and its journal
// reach the host. The reference needs just one eager solve per distinct
// history because translated columns experience identical vertical motion.
void towers(unsigned columns,unsigned burst,unsigned repeat) {
    constexpr unsigned levels=10;
    Run local{"tiles",columns*levels,burst,repeat};
    auto start=Clock::now();
    auto tile=solid({{-1.5,-.25,-1.5},{1.5,0,1.5}});
    std::vector<Body3> b;
    std::vector<Domain> plates;
    for(unsigned i=0;i<columns;++i) {
        double x=4.*i;
        plates.push_back({100000+i,0,{{x,0,0}},tile});
        for(unsigned k=0;k<levels;++k) b.push_back(ball(b.size()+1,{x,k+.5,0}));
    }
    auto world=Domains::paged(1,plates);
    Journal history;
    LocalSupport host(std::move(b));
    auto solve=[&]{return host.step(dt,gravity,world,history);};
    local.initial=solve().edges;
    local.setup=us(start);
    local.idle=idleMean([&]{return !solve().active;});
    local.bytes=host.bytes();
    start=Clock::now();
    std::vector<Change> delta;
    std::vector<Domain> moved;
    for(unsigned i=0;i<burst;++i) {
        auto plate=plates[i*(columns/burst)];
        auto old=plate.local;
        plate.local.origin.y=-1;
        delta.push_back({plate.id,Channel::pose,Support{*tile->bounds(),old},Support{*tile->bounds(),plate.local}});
        moved.push_back(plate);
    }
    auto next=world->updated(1,moved);
    history=history.stage(1,100,std::move(delta));
    world=std::move(next);
    local.placement=us(start);
    std::vector<Body3> falling,still;
    for(unsigned k=0;k<levels;++k) still.push_back(ball(k+1,{0,k+.5,0}));
    falling=still;
    constexpr BallPlane high{{0,1,0},0},low{{0,1,0},-1};
    for(int tick=0;tick<60;++tick) {
        start=Clock::now();
        auto q=solve();
        local.tick(q,us(start));
        auto a=settleBalls(falling,dt,gravity,{&low,1});
        auto h=settleBalls(still,dt,gravity,{&high,1});
        Vec expected=a.wallImpulse*burst+h.wallImpulse*(columns-burst);
        local.reaction=std::max(local.reaction,length(q.wallImpulse-expected));
        if(tick==0 || tick==29 || tick==59) {
            start=Clock::now();
            auto bodies=host.bodies();
            local.read+=us(start);
            check(bodies.size()==columns*levels);
            for(unsigned i=0;i<columns;++i) {
                bool lower=i%(columns/burst)==0;
                auto &ref=lower?falling:still;
                for(unsigned k=0;k<levels;++k) {
                    auto target=ref[k];
                    target.id+=i*levels;
                    target.pose.origin.x=4.*i;
                    target.time+=11*dt;
                    local.compare(bodies[i*levels+k],target);
                }
                auto receipt=host.reactionImpulse(i*levels+1);
                auto target=(lower?a:h).wallImpulse;
                check(length(receipt-target)<1e-7);
                if(!tick && length(receipt-h.wallImpulse)>1e-7) ++local.changed;
            }
        }
        if(!tick) {
            if(q.active!=burst*levels || q.moved!=q.active || local.changed!=burst)
                std::fprintf(stderr,"columns %u burst %u active %zu moved %zu changed %zu\n",
                    columns,burst,q.active,q.moved,local.changed);
            check(q.active==burst*levels && q.moved==q.active && local.changed==burst);
        }
        if(tick==59) check(q.dormant==levels*columns);
    }
    local.out(burst*levels*9.81);
}
// Same trace through a field of translated unit boxes, one per placement.
// The four supports that move rise before the swept probe reaches them.
// Centers, IDs and exact hit sets are independent of the search method.
enum class Index {scan,region,median,paged};
void query(Index method,unsigned n,bool scatter,unsigned repeat) {
    auto shape=solid({{-.5,-.5,-.5},{.5,.5,.5}});
    std::vector<Domain> parts;
    std::vector<RegionEntry> records;
    // Keep each array in ID order. 271 is coprime to the tested counts.
    auto slot=[&](unsigned x){return scatter?x*271%n:x;};
    parts.resize(n);
    records.resize(n);
    auto place=[&](unsigned x,double y) {
        unsigned i=slot(x);
        double m=4.*x;
        parts[i]={i+1,0,{{m,y,0}},shape};
        records[i]={{{m-.5,y-.5,-.5},{m+.5,y+.5,.5}},i+1};
    };
    for(unsigned x=0;x<n;++x) place(x,0);
    std::shared_ptr<const Domains> world;
    RegionIndex index;
    auto start=Clock::now();
    if(method==Index::region) index=RegionIndex(records,8);
    if(method==Index::median) world=std::make_shared<const Domains>(1,parts);
    if(method==Index::paged) world=Domains::paged(1,parts);
    double setup=us(start);
    size_t bytes=world?world->obstacles().storageBytes():index.bytes()+records.capacity()*sizeof(RegionEntry);
    Times reads,writes,totals;
    size_t hits=0,refitted=0,reused=0;
    for(unsigned t=0;t<96;++t) {
        double m=4.*t;
        Box probe{{m-2,-.5,-.5},{m+2,.5,.5}};
        auto whole=Clock::now();
        if(t%24==0) {
            place(t,4);
            if(method==Index::region) index=RegionIndex(records,8);
            if(method==Index::median) world=std::make_shared<const Domains>(world->revision()+1,parts);
            if(method==Index::paged) {
                DomainWork work;
                world=world->updated(world->revision(),{&parts[slot(t)],1},{},&work);
                refitted+=work.rebuilt;
                reused+=work.reused;
            }
            writes.add(us(whole));
        }
        start=Clock::now();
        std::vector<DomainId> seen;
        if(world) {
            auto found=world->candidates(probe,n);
            check(found.has_value());
            for(auto &r:*found) seen.push_back(r.domain);
        } else if(method==Index::region) {
            index.visit([&](Box support){return overlaps(support,probe);},[&](unsigned id){
                if(overlaps(records[id-1].support,probe)) seen.push_back(id);
            });
        } else {
            for(auto &entry:records) if(overlaps(entry.support,probe)) seen.push_back(entry.id);
        }
        auto duration=us(start);
        totals.add(us(whole));
        reads.add(duration);
        check(t%24 ? seen.size()==1 && seen.front()==slot(t)+1 : seen.empty());
        hits+=seen.size();
    }
    totals.finish();
    reads.finish();
    writes.finish();
    check(hits==92);
    constexpr const char *names[]={"scan","region","median","paged"};
    if(repeat) std::printf("%s,%s,%u,%u,%zu,%zu,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        names[unsigned(method)],scatter?"permuted":"nearby",n,repeat,bytes,hits,refitted,reused,setup,
        reads.mean(),reads.percentile(95),reads.percentile(100),writes.mean(),writes.percentile(100),
        totals.mean(),totals.percentile(95),totals.percentile(100));
}
}
int main(int argc,char **argv) try {
    if(argc==2 && std::string_view(argv[1])=="--query") {
        std::puts("method,ids,count,repeat,index_B,hits,rebuilt_leaves,reused_records,setup_us,query_us,query_p95_us,"
                  "query_max_us,edit_us,edit_max_us,tick_us,tick_p95_us,tick_max_us");
        for(unsigned r=0;r<=3;++r) for(unsigned n:{100u,1000u,10000u}) for(bool shuffled:{false,true})
            for(auto mode:{Index::scan,Index::region,Index::median,Index::paged}) query(mode,n,shuffled,r);
    } else if(argc==2 && std::string_view(argv[1])=="--drop") {
        std::puts("hz,repeat,bodies,total_us,mean_us,p50_us,p95_us,max_us,rest_s,max_path_m,penetration_m,endpoint_J,implicit_J,closure_J,momentum_error_Ns");
        for(unsigned r=0;r<=3;++r) for(unsigned hz:{60u,120u,240u}) drop(hz,r);
    } else if(argc==1) {
        std::puts("trial,bodies,edits,repeat,bytes,initial_edges,ticks,setup_us,idle_us,edit_us,reads_us,mean_us,first_us,p50_us,p95_us,max_us,"
            "first_seeds,first_active,first_moved,first_dormant,first_edges,first_visits,first_candidates,"
            "first_islands,first_largest,first_passes,first_iterations,changed_bases,refitted,reused,endpoint_J,implicit_J,position_error_m,speed_error_m_s,reaction_error_Ns");
        for(unsigned r=0;r<=3;++r) {
            packed(r);
            for(unsigned n:{10u,100u,1000u}) towers(n,1,r);
            for(unsigned burst:{10u,100u,1000u}) towers(1000,burst,r);
        }
    } else return 2;
    return 0;
} catch(const std::exception &e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
