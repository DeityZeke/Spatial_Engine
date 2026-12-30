#include "basin_view.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <source_location>

namespace {
using namespace clearing;
using Map=Uplands::Map;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("eastern survey at "+std::to_string(at.line()));
}
void near(double a,double b,double tol=1.e-8,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<tol,at);
}
using Packet=std::vector<uint32_t>;
size_t publish(Uplands &u,Packet &data) {
    size_t bytes=0;
    u.publish([&](unsigned pos,auto words) {
        check(pos+words.size()<=data.size());
        std::copy(words.begin(),words.end(),data.begin()+pos);
        bytes+=words.size_bytes();
    });
    return bytes;
}
void survey() {
    Terrain t;
    Walker w;
    t.visit(w,1);
    auto old=t.checkpoint(w);
    auto prior=Terrain::restore(old,w);
    check(!prior.uplands && prior.checkpoint(w)==old);
    t.populate();
    auto &u=*t.uplands;
    Packet gpu(Uplands::words);
    check(publish(u,gpu)==gpu.size()*4 && publish(u,gpu)==0);
    // The packed packet is a derived, independent cross-check at
    // asymmetric barycentric points in every cell on both sides of seams.
    for(int j=0;j<Map::n-1;++j)for(int i=0;i<Map::n-1;++i) {
        auto h=[&](int k) {return int16_t(gpu.at(4+j*Map::n+i+k))/16.;};
        for(int branch=0;branch<2;++branch) {
            Vec p{Map::x0+4.*i+(branch?1.:3.),.25*h(0)+.5*h(branch?Map::n:1)+.25*h(Map::n+1),
                  Map::z0+4.*j+(branch?3.:1.)};
            check(t.materialAt(p)==Rock::air);
            check(t.materialAt(p-Vec{0,.001,0})==u.land().rock(i,j));
            check(t.materialAt(p-Vec{0,4.01,0})==Rock::granite);
            if(i%32==0 || j%32==0)
                near(u.first(p+Vec{0,3,0},{0,-1,0},14).value(),3.);
        }
    }
    for(unsigned i=0;i<Uplands::poses;++i) {
        t.visitEast(w,i);
        check(t.materialAt(w.eye)==Rock::air);
        t.prepare(w.eye);
        t.follow=true;
        for(int n=0;n<600;++n)t.move(w,1.,0.,0.,.10);
        check(t.materialAt(w.eye)==Rock::air);
    }
    // Grade a shared tile corner. The whole footprint integrates to
    // six x 8 m² x 0.25 m / 3. Bedrock remains at its original height.
    double x=1216,z=1536,h=u.top(x,z);
    w={{x,h+3,z},0.,-1.47};
    t.follow=false;
    auto hit=t.target(w);
    check(hit && hit->region==2);
    auto original=u.checkpoint();
    t.excavate(w);
    check(u.count()==1 && u.stock().volume==4 && u.stock().mass>0);
    near(u.stock().energy,u.stock().capacity*12);
    near(u.top(x,z),h-.25);
    check(t.materialAt({x,h-.1,z})==Rock::air);
    check(t.materialAt({x,h-4.01,z})==Rock::granite);
    check(publish(u,gpu)==4);
    t.visitEast(w,1);
    t.excavate(w);
    check(publish(u,gpu)==100); // 21 changed vertices, four hydraulic words
    t.advance();
    check(publish(u,gpu)==16);
    auto snapshot=t.checkpoint(w);
    auto loaded=Terrain::restore(snapshot,w);
    check(loaded.checkpoint(w)==snapshot);
    {
        auto camera=w;
        t.toggleSection(camera);
        auto section=t.checkpoint(camera);
        auto resumed=Terrain::restore(section,camera);
        check(resumed.section && resumed.checkpoint(camera)==section);
        resumed.toggleSection(camera);
        check(resumed.checkpoint(camera)==snapshot);
        t.toggleSection(camera);
    }
    Packet again(gpu.size());
    publish(*loaded.uplands,again);
    check(again==gpu);
    loaded.visitEast(w,5);
    loaded.replace(w);
    near(loaded.uplands->top(x,z),h);
    check(!loaded.uplands->count() && loaded.uplands->stock().mass==0);
    auto broken=snapshot;
    broken[32]^=1;
    try {Terrain::restore(broken,w);check(false);}catch(const std::invalid_argument &) {}
    check(u.checkpoint()!=original);
}
void coexistence() {
    Terrain base,east;
    Walker w;
    east.populate();
    east.visitEast(w,1);
    east.excavate(w);
    for(auto t:{&base,&east}) {
        t->visit(w,14);
        t->pump(19000);
        t->earthworks(w,reach::Plan::channel);
        t->visit(w,18);
        t->excavate(w);
        t->visitChamber(w);
        t->charge(5000);
        t->excavate(w);
        check(t->flood() && t->windField() && t->liquid());
    }
    for(int n=0;n<120;++n) {
        if(n==60) {
            east.paused=true;
            auto saved=east.checkpoint(w);
            east=Terrain::restore(saved,w);
            east.advance();
            check(east.paused && east.checkpoint(w)==saved && east.chamberView(w.eye));
            east.paused=false;
        }
        base.advance();
        east.advance();
    }
    check(east.uplands->water().state().forward>0 && east.flood()->state().forward>0);
    check(base.flood()->checkpoint()==east.flood()->checkpoint());
    check(base.liquid()->checkpoint(base.world())==east.liquid()->checkpoint(east.world()));
    check(base.windField()->checkpoint(base.world())==east.windField()->checkpoint(east.world()));
}
void profile() {
    std::cout<<"sample,operation,us,published_B,tracked_B,save_B\n";
    for(int i=0;i<=9;++i) {
        Terrain t;
        Packet packet(Uplands::words);
        Walker w;
        save::Bytes record;
        auto time=[&](const char *label,auto op) {
            auto start=Clock::now();
            size_t bytes=op();
            auto us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            if(i)std::cout<<i<<','<<label<<','<<us<<','<<bytes<<','
                          <<t.uplands->storageBytes()<<','<<record.size()<<'\n';
        };
        time("plan_and_water",[&]{t.populate();t.visitEast(w,1);return 0;});
        time("pack_copy",[&]{return publish(*t.uplands,packet);});
        time("cut_copy",[&]{t.excavate(w);return publish(*t.uplands,packet);});
        time("resident_300",[&]{
            size_t bytes=0;
            for(int k=0;k<300;++k) {t.advance();bytes+=publish(*t.uplands,packet);}
            return bytes;
        });
        time("retire",[&]{t.uplands->retire();return 0;});
        check(!t.uplands->live());
        time("retired_300",[&]{
            size_t bytes=0;
            for(int k=0;k<300;++k) {t.advance();bytes+=publish(*t.uplands,packet);}
            return bytes;
        });
        time("readmit",[&]{t.visitEast(w,1);return publish(*t.uplands,packet);});
        time("save",[&]{record=t.checkpoint(w);return 0;});
        time("restart_copy",[&]{t=Terrain::restore(record,w);return publish(*t.uplands,packet);});
        check(record==t.checkpoint(w) && t.uplands->water().state().forward>0);
    }
}
void run(std::string_view name,bool remote,const char *file=nullptr) {
    Terrain ref;
    ref.populate();
    Walker w,view;
    ref.visitEast(w,1);
    auto t=file?Terrain::restore(save::read(file),view):Terrain{};
    if(file) {
        check(t.uplands && t.paused && t.tarns(view.eye));
        auto ticks=t.uplands->water().state().ticks;
        check(ticks>=1 && ticks<36000);
        for(uint64_t i=1;i<ticks;++i)ref.advance();
    }
    ref.paused=true;
    ref.excavate(w);ref.excavate(w);ref.advance(true);
    auto initial=ref.checkpoint(w);
    if(!file)t=Terrain::restore(initial,view);
    check(t.checkpoint(view)==initial);
    auto pond=ref.uplands->water().state().pools[2];
    auto inspect=[&](const char *phase) {
        auto snapshot=t.checkpoint(view);
        check(ref.checkpoint(w)==snapshot);
        auto &l=t.uplands->water();
        auto &s=l.state();
        near(pond.kg,s.pools[2].kg);near(pond.joules,s.pools[2].joules);
        double kg=s.reserve.kg,J=s.reserve.joules;
        for(auto &p:s.pools){kg+=p.kg;J+=p.joules;}
        near(kg,l.supplyKg,.0001);near(J,l.initialJ,1.);
        near(l.soilKg(),s.cuts*129600.);
        near(l.sill(),96.-.5*s.cuts);
        std::cout<<name<<','<<phase<<','<<s.ticks<<','<<snapshot.size()<<','<<s.cuts<<','<<l.soilKg()
                 <<','<<l.sill()<<','<<l.discharge()<<','<<s.forward<<','<<s.reverse<<','<<s.displaced
                 <<','<<s.pools[0].kg<<','<<s.pools[1].kg<<','<<s.pools[2].kg<<','<<s.reserve.kg<<'\n';
    };
    inspect("paused");
    t.paused=ref.paused=false;
    Packet gpu(Uplands::words);
    auto step=[&](unsigned count) {
        if(remote) {
            publish(*t.uplands,gpu);
            t.visit(view,0);
            t.uplands->retire();
            check(!t.uplands->live() && t.materialAt({1088,92,1144})==Rock::unknown);
            check(!t.uplands->outlet(false,view.eye,{}));
        }
        for(unsigned n=0;n<count;++n){t.advance();ref.advance();}
        if(remote) {
            // Advancing the retained model must not require a chart.
            check(publish(*t.uplands,gpu)<=16);
            auto saved=t.checkpoint(view);
            t=Terrain::restore(saved,view);
            check(t.checkpoint(view)==saved);
            t.visitEast(view,1);
        }
    };
    for(int i=0;i<2;++i){t.excavate(view);ref.excavate(w);}
    step(300);
    inspect("lowered");
    check(t.uplands->water().state().forward>0);
    for(auto *a:{&ref,&t})check(a->uplands->pump(1,2000000));
    step(600);
    check(t.uplands->water().state().reverse>0);
    inspect("reverse");
    for(int i=0;i<4;++i) {
        t.replace(view);ref.replace(w);
        step(120);
        inspect("return");
    }
    check(!t.uplands->water().state().cuts);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--profile") {profile();return 0;}
    check(argc==1 || argc==3);
    survey();
    coexistence();
    std::cout<<std::setprecision(14)<<"source,phase,ticks,save_B,cuts,soil_kg,sill_m,rate_m3_s,forward_kg,reverse_kg,displaced_kg,west_kg,east_kg,pond_kg,reserve_kg\n";
    run("resident",false);
    run("restart",true);
    if(argc==3) {
        run("grid",true,argv[1]);
        run("mesh",true,argv[2]);
    }
}
