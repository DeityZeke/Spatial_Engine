#include "allocation_meter.hpp"
#include "shared_air.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace spatial;
namespace {
using Air=SharedAir;
using Panels=std::shared_ptr<const AirPanels>;
bool adaptiveRun=false,persistentRun=false,storageRun=false;
constexpr double dt=.05,thin=1./32;
constexpr Box left{{3,0,1},{5,2.5,3}},right{{15,0,1},{17,2.5,3}};
constexpr Box world{{0,0,0},{20,4,4}};
constexpr Vec start{4.25,.75,2.25};
void check(bool ok) {if(!ok) throw std::runtime_error("Shared air benchmark failed");}
Panels chambers(bool sealed) {
    Scene s;
    auto panel=[&](Box b){gridBox(s,b,unsigned(s.items.size()+1),0);};
    for(double x:{4.,16.}) {
        for(double z:{1.,3.}) panel({{x-1,0,z-thin},{x+1,2.5,z+thin}});
        panel({{x-1,2.5-thin,1},{x+1,2.5+thin,3}});
        for(double side:{x-1,x+1}) {
            auto slab=[&](double l,double h,double a,double b) {
                panel({{side-thin,l,a},{side+thin,h,b}});
            };
            if(sealed && x==16) slab(0,2.5,1,3);
            else {
                slab(0,.5,1,3);
                slab(1.5,2.5,1,3);
                slab(.5,1.5,1,1.5);
                slab(.5,1.5,2.5,3);
            }
        }
    }
    return IndependentAir::panels(32,4,s);
}
struct Ledger {
    Air::Contents supplied{},lost{};
    void deposit(Air::Contents v) {supplied.joules+=v.joules;supplied.smoke+=v.smoke;}
};
struct Phase {
    using Clock=std::chrono::steady_clock;
    std::vector<double> times;
    size_t peak{},calls{},cells{},regions{},records{},builds{},solves{},rows{},hits{},transfers{};
    Air::Work phases;
    size_t splits{},merges{},held{};
    double errorJ{},errorG{},imbalance{},toFine{},toCoarse{},arrival{},peakG{},peakJ{};
    double maxUp{},endG{},endJ{};
    explicit Phase(int count) {times.reserve(count);}
    void step(Air &air,Ledger &book,double wind,Panels panels,Box target,std::span<const Air::Deposit> input={}) {
        auto live=allocation::peak=allocation::live;
        auto before=allocation::calls;
        auto begin=Clock::now();
        auto w=air.advance(dt,wind,panels,input);
        for(auto &s:input) book.deposit(s.amount);
        book.lost.joules+=w.exported.joules;
        book.lost.smoke+=w.exported.smoke;
        auto total=air.inventory(),inside=air.inventory(target);
        errorJ=std::max(errorJ,std::abs(total.joules+book.lost.joules-book.supplied.joules));
        errorG=std::max(errorG,std::abs(total.smoke+book.lost.smoke-book.supplied.smoke));
        check(errorJ<1e-6 && errorG<1e-10);
        maxUp=std::max(maxUp,air.flux({7.25,1,2.25},1));
        double elapsed=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        for(int i=0;i<Air::Work::phases;++i) phases.us[i]+=w.us[i];
        phases.summaries+=w.summaries;phases.decisions+=w.decisions;phases.reused+=w.reused;
        phases.direct+=w.direct;phases.ordered+=w.ordered;
        phases.created+=w.created;phases.retired+=w.retired;
        phases.rebinds+=w.rebinds;phases.layouts+=w.layouts;
        phases.localChanges+=w.localChanges;
        phases.single=w.single;phases.partial=w.partial;phases.dense=w.dense;
        phases.slotCapacity=w.slotCapacity;
        splits+=w.splits;merges+=w.merges;held+=w.held;
        peak=std::max(peak,allocation::peak-live);
        calls+=allocation::calls-before;
        cells=std::max(cells,w.cells);regions=std::max(regions,w.regions);
        records=std::max(records,air.records());
        builds+=w.operators;solves+=w.solves;rows+=w.rows;hits+=w.hits;transfers+=w.transfers;
        imbalance=std::max(imbalance,w.imbalance);
        toFine+=w.toFine.smoke;toCoarse+=w.toCoarse.smoke;
        times.push_back(elapsed);
        if(inside.smoke>peakG) {peakG=inside.smoke;arrival=times.size()*dt;}
        peakJ=std::max(peakJ,inside.joules);
        endG=inside.smoke;endJ=inside.joules;
    }
    void report(const Air &a,const Ledger &book,const char *fixture,const char *phase,const char *mode,size_t base) {
        auto bytes=allocation::live-base-times.capacity()*sizeof(double);
        auto total=a.inventory();
        std::sort(times.begin(),times.end());
        size_t n=times.size();
        std::cout<<fixture<<','<<phase<<','<<mode<<','<<n<<','<<std::accumulate(times.begin(),times.end(),0.)/n
            <<','<<times[(n-1)/2]<<','<<times[(95*n-1)/100]<<','<<times[(99*n-1)/100]<<','<<times.back()
            <<','<<bytes<<','<<peak<<','<<calls<<','<<cells<<','<<regions<<','<<records<<','<<a.records()
            <<','<<builds<<','<<solves<<','<<rows<<','<<hits<<','<<transfers<<','<<imbalance<<','<<errorJ<<','<<errorG
            <<','<<total.joules<<','<<book.lost.joules<<','<<total.smoke<<','<<book.lost.smoke<<','<<toCoarse
            <<','<<toFine<<','<<peakG<<','<<arrival<<','<<peakJ<<','<<endG<<','<<endJ<<','<<maxUp;
        if(adaptiveRun) {
            auto p=a.profile();
            std::cout<<','<<splits<<','<<merges<<','<<held<<','<<p.fineRecords<<','<<p.peakSmoke
                <<','<<p.centreX<<','<<p.sigmaX<<','<<p.positiveJ<<','<<p.negativeJ;
        }
        if(persistentRun) {
            std::cout<<','<<phases.summaries<<','<<phases.decisions<<','<<phases.reused
                <<','<<phases.direct<<','<<phases.ordered
                <<','<<phases.created<<','<<phases.retired<<','<<phases.rebinds<<','<<phases.layouts;
            for(auto us:phases.us) std::cout<<','<<us/n;
        }
        if(storageRun) std::cout<<','<<phases.localChanges<<','<<phases.single<<','<<phases.partial
            <<','<<phases.dense<<','<<phases.slotCapacity;
        std::cout<<'\n';
    }
};
void seed(Air &a,Ledger &ledger,Vec p,Air::Contents v) {
    Air::Deposit s[]={{p,v}};
    a.advance(dt,0,{},s);
    ledger.deposit(v);
}
void journey(double pitch,const char *mode,bool limited=false,bool adaptive=false,bool persistent=false,bool compact=false) {
    constexpr Box a{{62,0,0},{66,4,4}},b{{446,0,0},{450,4,4}};
    size_t base=allocation::live;
    Air f(512,4,{{0,0,0},{512,4,4}},
          adaptive?std::vector<Box>{}:std::vector<Box>{a,b},
          {pitch,std::max(1.,pitch),.05,.005,false,false,limited,adaptive,0,persistent,persistentRun,compact});
    Ledger book;
    seed(f,book,{64.25,.75,2.25},{1,0});
    for(bool reverse:{false,true}) {
        Phase m(10240);
        for(int i=0;i<10240;++i) m.step(f,book,reverse?-.75:.75,{},reverse?a:b);
        check(!m.cells && !m.solves && m.peakG>0);
        m.report(f,book,"journey",reverse?"back":"out",mode,base);
    }
}
std::vector<Box> detail(Air::Policy p) {
    if(p.adaptive) return {};
    return {{{2,0,0},{6,4,4}},{{14,0,0},{18,4,4}}};
}
void smoke(const char *mode,Air::Policy p,bool sealed=false) {
    auto panels=chambers(sealed);
    auto base=allocation::live;
    Air f(32,4,world,detail(p),p);
    Ledger book;
    seed(f,book,start,{1,0});
    for(bool reverse:{false,true}) {
        Phase m(320);
        for(int i=0;i<320;++i) m.step(f,book,reverse?-.75:.75,panels,reverse?left:right);
        if(!reverse) check(sealed?m.peakG==0:m.endG>.001);
        m.report(f,book,"rooms",reverse?"back":"out",mode,base);
        if(sealed) return;
        if(reverse) break;
        // Replay just the mass inside the second enclosure. With no
        // temperature departure, removing other tracer leaves flow unchanged.
        std::vector<Air::Deposit> selected;
        for(double x=15.25;x<17;x+=.5) for(double y=.25;y<2.5;y+=.5)
            for(double z=1.25;z<3;z+=.5) {
                Vec pos{x,y,z};
                auto v=f.at(pos);
                if(f.pitch(pos)==1) {v.smoke/=8;v.joules/=8;}
                selected.push_back({pos,v});
            }
        auto branchBase=allocation::live;
        Air tag(32,4,world,detail(p),p);
        Ledger tagged;
        for(auto &s:selected) tagged.deposit(s.amount);
        tag.advance(dt,0,{},selected);
        Phase back(440);
        for(int i=0;i<440;++i) back.step(tag,tagged,-.75,panels,left);
        check(back.peakG>0);
        back.report(tag,tagged,"rooms","tagged",mode,branchBase);
    }
}
void heated(const char *mode,Air::Policy p) {
    size_t base=allocation::live;
    Air f(32,4,world,detail(p),p);
    Ledger book;
    Air::Deposit s[]={{start,{.00013125,630}}};
    for(int cycle=0;cycle<2;++cycle) {
        Phase m(600);
        for(int i=0;i<600;++i)
            m.step(f,book,i<320?.75:-.75,{},right,std::span(s).first(i<100?1:0));
        m.report(f,book,"plume",cycle?"second":"first",mode,base);
    }
}
void pairRun(const char *mode,Air::Policy p) {
    size_t base=allocation::live;
    Air f(512,4,{{0,0,0},{512,4,4}},{},p);
    Ledger book;
    Air::Deposit s[]={{{64.25,.75,2.25},{.00013125,630}},{{448.25,.75,2.25},{.00013125,630}}};
    Box target{{446,0,0},{450,4,4}};
    for(int cycle=0;cycle<3;++cycle) {
        int steps=cycle==2?2400:600;
        Phase m(steps);
        for(int i=0;i<steps;++i)
            m.step(f,book,0,{},target,std::span(s).first(cycle<2 && i<100?2:0));
        check(m.regions==2 && !f.operatorAt({256,1,1}));
        m.report(f,book,"pair",cycle==2?"cool":cycle?"second":"first",mode,base);
    }
}
void localEdit(const char *mode,Air::Policy p) {
    std::vector<Air::Deposit> sources;
    for(int x=0;x<32;++x) for(int z=0;z<32;++z)
        sources.push_back({{.25+16*x,.25,.25+16*z},{1e-4,0}});
    size_t base=allocation::live;
    Air f(512,4,{{0,0,0},{512,4,512}},{},p);
    Ledger book;
    f.advance(dt,0,{},sources);
    for(auto &s:sources) book.deposit(s.amount);
    auto one=std::span(sources).first(1);
    f.advance(dt,0,{},one);
    book.deposit(one[0].amount);
    Phase m(600);
    for(int i=0;i<600;++i) m.step(f,book,0,{},{{0,0,0},{1,1,1}},one);
    check(!m.cells && f.records()==1024 && (!p.persistent || m.phases.summaries==(p.adaptive?600u:0u)));
    m.report(f,book,"isolated","edit",mode,base);
}
void maintenance() {
    Air::Policy fine{.5,1},base;
    base.adaptive=true;
    fine.timings=base.timings=true;
    for(std::string_view name:{"fine","fine_direct","fine_compact","rebuild","persistent","compact"}) {
        if(!storageRun && name!="fine" && name!="rebuild" && name!="persistent") continue;
        auto p=name.starts_with("fine")?fine:base;
        p.persistent=name!="fine" && name!="rebuild";
        p.compact=name.ends_with("compact");
        localEdit(name.data(),p);
        pairRun(name.data(),p);
        heated(name.data(),p);
        p.limited=true;
        smoke(name.data(),p);
        journey(p.pitch,name.data(),true,p.adaptive,p.persistent,p.compact);
    }
}
void compare() {
    Air::Policy fine{.5,1},coarse,adaptive;
    adaptive.adaptive=true;
    auto hold=adaptive;
    hold.hold=20;
    heated("fine",fine);
    heated("mixed",coarse);
    heated("adaptive",adaptive);
    heated("hold",hold);
    for(auto p:{fine,adaptive,hold}) pairRun(!p.adaptive?"fine":p.hold?"hold":"adaptive",p);
    fine.limited=coarse.limited=adaptive.limited=true;
    smoke("extended",{.5,1,.05,.005,true});
    smoke("fine",fine);
    smoke("mixed",coarse);
    smoke("adaptive",adaptive);
    smoke("sealed",adaptive,true);
    journey(.5,"fine",true);
    journey(1,"mixed",true);
    journey(1,"adaptive",true,true);
}
}
int main(int argc,char **argv) try {
    adaptiveRun=argc==2 && std::string_view(argv[1])=="--adaptive";
    storageRun=argc==2 && std::string_view(argv[1])=="--storage";
    persistentRun=storageRun || (argc==2 && std::string_view(argv[1])=="--persistent");
    adaptiveRun|=persistentRun;
    check(argc==1 || adaptiveRun);
    std::cout<<std::setprecision(10)<<"case,phase,mode,ticks,mean_us,median_us,p95_us,p99_us,max_us,live_B,"
        "peak_extra_B,calls,max_cells,max_regions,max_records,end_records,builds,solves,rows,hits,transfers,"
        "imbalance_m3s,error_J,error_g,stored_J,export_J,stored_g,export_g,to_coarse_g,to_fine_g,"
        "peak_target_g,peak_s,peak_target_J,end_target_g,end_target_J,peak_exterior_up_m3s";
    if(adaptiveRun) {
        std::cout<<",splits,merges,held,end_fine,peak_g_m3,centre_x_m,sigma_x_m,positive_J,negative_J";
        if(persistentRun) std::cout<<",summaries,decisions,reused,direct,ordered,created,retired,rebinds,layouts,support_us,summary_us,"
            "decision_us,remap_us,projection_us,transfer_us,publication_us";
        if(storageRun) std::cout<<",local_changes,end_single,end_partial,end_dense,slot_capacity";
        std::cout<<'\n';
        if(persistentRun) maintenance();
        else compare();
        return 0;
    }
    std::cout<<'\n';
    smoke("extended",{.5,1,.05,.005,true});
    smoke("local",{.5,1});
    smoke("mixed",{});
    Air::Policy limited;
    limited.limited=true;
    smoke("limited",limited);
    smoke("sealed",{},true);
    heated("extended",{.5,1,.05,.005,true});
    heated("local",{.5,1});
    heated("mixed",{});
    heated("mixed_fresh",{1,1,.05,0,false,true});
    journey(.5,"fine");journey(1,"one");journey(2,"two");
    journey(.5,"fine_limited",true);journey(1,"one_limited",true);journey(2,"two_limited",true);
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
