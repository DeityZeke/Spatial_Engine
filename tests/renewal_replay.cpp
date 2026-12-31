// STEP-01..07. Air work and publication along the surveyed Crown route.
#include "../benchmarks/allocation_meter.hpp"
#include "terrain.hpp"
#include "village.hpp"
#include "shelter_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Air=CombustionAir;
using E=Air::Execution;
using C=Air::Coverage;
using R=SharedAir::Resolution;
using Solver=ThermalFlow::Solver;
using Clock=std::chrono::steady_clock;
constexpr double rate=hearth_fixture::rate;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("renewal replay at "+std::to_string(p.line()));
}
void near(double a,double b,double eps=1e-8,std::source_location p=std::source_location::current()){
    if(std::abs(a-b)>eps)std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(std::abs(a-b)<=eps,p);
}
double micros(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
struct Budget {
    double joules{},grams{},oxygen{};
    void add(const Air::Work &w) {
        joules+=w.used.releasedJ-w.used.dryingJ-w.used.materialJ-w.used.radiantJ-w.air.exported.joules;
        grams+=w.used.sootKg*1000-w.air.exported.smoke;
        oxygen+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
    }
    void audit(const Air &a) const {
        auto q=a.air().inventory();
        near(q.joules,joules,1e-5);near(q.smoke,grams);near(a.deficit(),oxygen);
    }
};
void parity(const Air &a,const Air &b) {
    check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
    check(a.air().records()==b.air().records() && a.oxygenRecords()==b.oxygenRecords());
    check(a.sources().size()==b.sources().size());
    for(size_t k=0;k<a.sources().size();++k)
        check(a.sources()[k].burner.fuel==b.sources()[k].burner.fuel);
}
struct End {
    SharedAir::Contents gas;
    double oxygen;
    size_t records;
    bool operator==(const End &) const=default;
};
End route(double length,E mode,int minutes) {
    auto base=allocation::live;
    constexpr Box world{{},{512,4,80}};
    Air a(512,4,world,R::fine,true,mode);
    auto stop=[&](int m,int i){return Vec{24.25+.5*std::round(2*length*i/19),.25,12.25+m%59};};
    auto pilot=a.light(stop(0,0),1,1e-8);
    auto fire=a.light({24.25,.25,4.25},1,1.e-5);
    Budget budget;
    for(int m=0;m<minutes;++m){
        double elapsed=0,worst=0;
        size_t gas=0,oxygen=0,processed=0;
        for(int k=0;k<1200;++k){
            if(!(k%60))a.relocate(pilot,stop(m,k/60));
            a.enable(fire,k<60 || k>=1140);
            auto begin=Clock::now();
            auto w=a.advance(0);
            double us=micros(begin);
            elapsed+=us;worst=std::max(worst,us);
            gas+=w.air.gasPublished;oxygen+=w.oxygenPublished;processed+=w.air.gasDonors;
            budget.add(w);
        }
        budget.audit(a);
        if(m==0 || m==minutes-1) {
            auto c=a.census({{22,0,2},{27,4,7}});
            std::cout<<"route mode minute hot cold unprojected oxygen retained payload donors writes O2writes mean max "
                     <<int(mode)<<' '<<m+1<<' '<<c.hot<<' '<<a.air().records()-c.hot<<' '<<c.unprojectedGas
                     <<' '<<a.oxygenRecords()<<' '<<allocation::live-base<<' '<<c.recordBytes<<' '
                     <<processed/1200.<<' '<<gas/1200.<<' '<<oxygen/1200.<<' '<<elapsed/1200<<' '<<worst<<std::endl;
        }
    }
    return {a.air().inventory(),a.deficit(),a.air().records()};
}

namespace sf=shelter_fixture;
void publication(bool mesh){
    constexpr std::array methods{E::scan,E::selective,E::shared};
    struct Time {
        double us{},bind{},copy{},publish{};
        size_t staged{},written{},replay{};
        void add(double elapsed,const Air::Work &w) {
            us+=elapsed;
            bind+=w.air.bindingUs+w.bindingUs;copy+=w.films.copyUs;
            publish+=w.air.us[SharedAir::Work::publication]+w.oxygenPublishUs;
            staged+=w.air.gasStaged;written+=w.air.gasPublished;
            replay+=w.sharedFaces;
        }
    };
    std::vector<sf::Trial> runs;
    for(auto e:methods) {
        auto &u=runs.emplace_back(sf::Variant::candidate,sf::Layout::cabin,mesh);
        u.air=Air(128,4,sf::bounds,R::fine,true,e);
        u.hearth=u.air.light(hearth_fixture::source,1,rate);
        for(int i=0;i<256;++i){
            u.air.light({32.25+i%64,.25,16.25+i/64},1e-7,rate);
            u.initialFuel+=1e-7;
        }
    }
    for(int phase=0;phase<2;++phase){
        std::array<Time,3> timings{};
        for(int k=0;k<160;++k){
            for(unsigned j=0;j<3;++j) {
                auto i=(j+k)%3;
                auto &u=runs[i];
                auto start=Clock::now();
                auto w=u.tick({"vent",1,sf::Structure::vent,true});
                timings[i].add(micros(start),w);
                u.audit(w);
            }
            for(int i=1;i<3;++i) {
                parity(runs[0].air,runs[i].air);
                check(runs[0].lining.stored()==runs[i].lining.stored());
            }
        }
        for(unsigned j=0;j<3;++j){
            auto &s=timings[j];
            std::cout<<"publication phase mode records gas staged written replay total bind copy publish "
                     <<phase<<' '<<int(methods[j])<<' '<<runs[j].air.air().records()<<' '
                     <<s.staged/160.<<' '<<s.written/160.<<' '<<s.replay<<' '
                     <<s.us/160<<' '<<s.bind/160<<' '<<s.copy/160<<' '<<s.publish/160<<std::endl;
        }
        check(timings[2].replay && timings[2].written<timings[0].written);
    }
}

void renewal(){
    auto make=[](E e){
        Air a(128,4,{{},{128,4,128}},R::fine,true,e);
        for(int i=0;i<24;++i)a.light({4.25+16*(i%6),.25,4.25+16*(i/6)},5e-6,rate);
        return a;
    };
    std::array histories{make(E::interval),make(E::distributedInterval),make(E::indexed)};
    struct Timing {double worst{},delta{};size_t peak{},holds{},invalid{};};
    std::array<Timing,3> times{};
    std::array<Budget,3> book{};
    for(int k=0;k<100;++k){
        for(int j=0;j<3;++j){
            auto i=(k+j)%3;
            auto &a=histories[i];
            if(k==42)a.light({4.25,.25,4.25},1,rate);
            auto start=Clock::now();
            auto w=a.advance(0);
            auto &s=times[i];
            if(k>=2) {
                s.worst=std::max(s.worst,micros(start));
                s.peak=std::max(s.peak,w.air.renewals);
                s.holds+=w.air.holds;s.invalid+=w.air.invalidated;
            }
            book[i].add(w);book[i].audit(a);
            check(w.air.oldest<=8);
        }
        if(k>=42)for(int i=0;i<2;++i)for(int n=0;n<24;++n)for(double y:{.25,.75,1.25}){
            Vec p{4.25+16*(n%6),y,4.25+16*(n/6)};
            double d=histories[i].air().at(p).joules-histories[2].air().at(p).joules;
            times[i].delta=std::max(times[i].delta,std::abs(d)/150);
        }
    }
    for(auto &s:times)
        std::cout<<"renew peak holds invalid peak us max K "<<s.peak<<' '<<s.holds<<' '<<s.invalid<<' '
                 <<s.worst<<' '<<s.delta<<std::endl;
    check(times[0].peak==24 && times[1].peak<times[0].peak && times[1].invalid && times[1].holds);
}

void repair(bool mesh,Vec anchor) {
    Village village(mesh?Style::mesh:Style::grid,Village::playable,Village::Start::idle);
    for(auto &lot:village.lots)lot.origin=lot.origin+anchor;
    auto setup=[&](E e) {
        Air a(80,4,{{},{80,4,64}},R::fine,true,e);
        for(auto &lot:village.lots)a.light(lot.origin-anchor+Vec{4.25,.25,4.25},5e-6,rate);
        a.light({8.25,.25,4.25},5e-6,rate);
        return a;
    };
    auto a=setup(E::incremental),b=setup(E::indexed);
    Vec bridge{6.25,.25,4.25};
    size_t appended=0;
    for(int k=0;k<64;++k){
        if(k==24)for(auto p:{&a,&b})p->light(bridge,5e-6,rate);
        double wind=k<40?0:k<52?.5:-.5;
        auto x=a.advance(wind),y=b.advance(wind);
        parity(a,b);
        check(x.air.exported==y.air.exported && x.exportedDeficit==y.exportedDeficit);
        for(double i=2.25;i<10;i+=.5)for(double j=.25;j<3;j+=.5){
            Vec p{i,j,4.25};
            check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
        }
        if(k==24)appended=x.appended;
        if(k==25){
            std::cout<<"route append adjacent local global tiles local global boxes held "
                     <<appended<<' '<<x.adjacentRows<<' '<<y.adjacentRows<<' '<<x.routeTiles<<' '
                     <<y.routeTiles<<' '<<x.retainedBoxes<<std::endl;
            check(appended && appended==x.adjacentRows && x.retainedBoxes==19 && x.routeTiles<y.routeTiles);
        }
    }
}

void deferred(){
    constexpr Box box{{},{8,4,8}};
    Air a(8,4,box),eager(8,4,box,R::fine,false,E::distributedIncremental,8,8192,Solver::separable);
    constexpr Vec p{4.25,.25,4.25};
    for(auto q:{&a,&eager})q->light(p,5e-6,rate);
    auto compare=[](const Air &u,const Air &v){
        parity(u,v);
        for(double x=.25;x<8;x+=.5)for(double y=.25;y<4;y+=.5)for(double z=.25;z<8;z+=.5){
            Vec pos{x,y,z};
            check(u.air().at(pos)==v.air().at(pos) && u.oxygen(pos)==v.oxygen(pos));
        }
    };
    // Sparse experiments have no archive format. Compare their live observations.
    auto make=[&](C c){return Air(8,4,box,R::fine,false,E::equivalent,8,8192,Solver::separable,c);};
    auto sparse=make(C::sparse),control=make(C::sparseEager);
    for(auto q:{&sparse,&control})q->light(p,5e-6,rate);
    for(int i=0;i<4;++i) {
        auto w=sparse.advance(0);control.advance(0);
        if(i==3)check(w.air.deferredTiles && w.air.sparseRows);
    }
    for(auto q:{&sparse,&control})q->light(p,1,rate);
    compare(sparse,control);
    auto settled=sparse.advance(0);
    control.advance(0);compare(sparse,control);
    check(settled.air.invalidated && settled.air.settledTiles);
    std::cout<<"sparse settled "<<settled.air.settledTiles<<std::endl;
    for(int k=0;k<10000;++k) {
        auto w=a.advance(0);
        eager.advance(0);parity(a,eager);
        if(!w.air.deferredTiles || w.air.oldest<2)continue;
        auto prior=a;
        for(auto q:{&a,&eager})q->light(p,1,rate);
        auto bytes=a.checkpoint(Air::History::pressure);
        compare(a,eager);
        auto restored=Air::restore(bytes);
        compare(restored,eager);
        check(a.checkpoint(Air::History::pressure)==bytes && prior.sources().size()==1);
        auto next=a.advance(0);eager.advance(0);restored.advance(0);
        std::cout<<"hold tick deferred settled bytes invalid "<<k+1<<' '<<w.air.deferredTiles<<' '
                 <<next.air.settledTiles<<' '<<bytes.size()<<' '<<next.air.invalidated<<std::endl;
        check(next.air.settledTiles && next.air.invalidated && next.used.airJ>0);
        compare(a,eager);compare(restored,eager);
        return;
    }
    check(false);
}
void compareProbe(const Air &a,const Air &b,Vec p) {
    check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
    for(int d=0;d<3;++d) {
        auto f=p+Vec{d==0?.25:0,d==1?.25:0,d==2?.25:0};
        check(a.air().flux(f,d)==b.air().flux(f,d));
    }
}
void cluster(){
    auto make=[](E e) {
        return Air(128,6,{{},{128,6,128}},R::fine,false,e,8,ThermalFlow::maxRegionTiles,Solver::separable);
    };
    auto a=make(E::equivalent),b=make(E::predicted);
    Budget book;
    for(int phase=0;phase<2;++phase) {
        auto point=[&](int i){
            return phase?Vec{96.25+2*(i%12),.25,4.25+2*(i/12)}
                        :Vec{4.25+7*(i%12),.25,4.25+7*(i/12)};
        };
        for(auto q:{&a,&b})for(int i=0;i<144;++i) {
            if(!phase)q->light(point(i),1,rate);
            else {q->relocate(i,point(i));q->enable(i,true);}
        }
        double peak[2]{};
        for(int k=0;k<6;++k) {
            if(k==2)for(auto q:{&a,&b})q->enable(0,false);
            std::array<Air::Work,2> work;
            for(int j=0;j<2;++j){
                int i=(k+j)%2;
                auto begin=Clock::now();
                work[i]=(i?b:a).advance(0);
                peak[i]=std::max(peak[i],micros(begin));
            }
            auto &w=work[0].air,&v=work[1].air;
            book.add(work[0]);book.audit(a);parity(a,b);
            check(w.solves+w.skippedSolves==v.solves && w.cells==v.cells);
            for(int i=0;i<144;++i)compareProbe(a,b,point(i));
            if(k==1 || k==3) {
                std::cout<<"cluster phase step regions shared independent direct fallbacks "<<phase<<' '<<k+1<<' '
                         <<w.regions<<' '<<w.solves<<' '<<v.solves<<' '<<w.directSolves<<' '<<w.fallbacks<<std::endl;
                check(a.air().sameRegion(point(0),point(143))==bool(phase));
                if(!phase)check(v.solves==144 && w.solves==size_t(k==1?1:2));
            }
        }
        std::cout<<"cluster peak us "<<peak[0]<<' '<<peak[1]<<std::endl;
    }
}
void shelter(bool mesh) {
    using enum sf::Variant;
    using enum sf::Layout;
    sf::Trial a(candidate,mixed,mesh),b(candidate,cabin,mesh),c(candidate,remote),
              d(reference,mixed,mesh),e(global,mixed,mesh);
    std::array<sf::Trial *,5> runs{&a,&b,&c,&d,&e};
    std::array<double,5> cost{},worstEdit{};
    std::array<size_t,5> fallbacks{},holds{},shared{};
    double delta=0;
    int tick=0;
    for(auto phase:sf::script)for(int i=0;i<phase.ticks;++i,++tick) {
        std::array<Air::Work,5> work;
        for(int j=0;j<5;++j){
            int n=(j+tick)%5;
            auto &run=*runs[n];
            bool changed=phase.shape!=run.current;
            auto begin=Clock::now();
            auto &w=work[n];
            w=run.tick(phase);
            double us=micros(begin);
            cost[n]+=us;
            if(changed && n!=2)worstEdit[n]=std::max(worstEdit[n],us);
            fallbacks[n]+=w.air.fallbacks;holds[n]+=w.air.holds;shared[n]+=w.air.sharedProjections;
            run.audit(w);
        }
        auto &x=work[0].air,&y=work[2].air;
        check(x.holds==y.holds && x.sharedProjections==y.sharedProjections && x.deferredTiles==y.deferredTiles);
        check(a.lining.stored()==b.lining.stored());
        for(double h:{0.,.5,1.,1.5,2.,2.5}){
            Vec p=hearth_fixture::source+Vec{0,h,0};
            compareProbe(a.air,b.air,p);
            delta=std::max(delta,std::abs(a.air.air().at(p).joules-d.air.air().at(p).joules)/150);
        }
        for(int n=0;n<6;++n)for(double h:{0.,.5,1.})compareProbe(a.air,c.air,sf::site(n)+Vec{0,h,0});
    }
    for(int n=0;n<5;++n)
        std::cout<<"shelter variant ticks mean edit us fallbacks holds shared "<<n<<' '<<tick<<' '
                 <<cost[n]/tick<<' '<<worstEdit[n]<<' '<<fallbacks[n]<<' '<<holds[n]<<' '<<shared[n]<<std::endl;
    std::cout<<"shelter peak K delta "<<delta<<std::endl;
    check(holds[0]>holds[4] && shared[0]>shared[4]);
}
void suite(bool mesh,double span,Vec anchor){
    check(route(span,E::scan,1)==route(span,E::local,1));
    publication(mesh);renewal();repair(mesh,anchor);deferred();cluster();shelter(mesh);
}
void trial(bool mesh,const save::Bytes &bytes,bool hour){
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.uplands && t.uplands->fork() && t.uplands->crown);
    auto &c=*t.uplands->crown;
    auto p=c.point(c.pass);
    auto &f=*t.uplands->fork();
    auto span=std::hypot(f.centerX(0)-p.x,f.z0-p.z);
    check(span>100 && span<450);
    std::cout<<(mesh?"mesh":"grid")<<" span "<<span<<std::endl;
    if(hour) {
        auto full=route(span,E::scan,60);
        check(full==route(span,E::local,60));
    }else suite(mesh,span,{f.centerX(f.gate),f.bottom(f.gate),double(f.z0+f.pitch*f.gate)});
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    std::cout<<std::setprecision(9);
    bool hour=argc>1 && std::string_view(argv[1])=="--hour";
    if(hour){--argc;++argv;}
    check(argc==1 || argc==3);
    if(argc==1){
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        auto bytes=t.checkpoint(w);
        trial(false,bytes,hour);
        trial(true,bytes,hour);
    }else{
        trial(false,save::read(argv[1]),hour);
        trial(true,save::read(argv[2]),hour);
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
