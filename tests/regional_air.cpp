#include "regional_air.hpp"
#include <chrono>
#include <iostream>
#include <map>
#include <source_location>
using namespace spatial;
using A=AirField;
using R=A::Resolution;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Regional air invariant at "+std::to_string(line.line()));
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Burner burner(Vec p) {
    return {p,{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))},18e6,true};
}
void parity() {
    for(int w:{6,25,36}) {
        A a(w,w==25?7:6,R::multiscale);
        RegionalAir b(w,a.height);
        check(b.save()==a.save());
        a.fires.push_back(burner({1.25,.25,1.25}));
        for(int n=0;n<90;++n) {
            if(n==27) a.fires[0].position={w-2.75,.25,w-2.75};
            if(n==44) b=RegionalAir::load(b.save());
            if(n==52) a.fires.front().on=false;
            if(n==59) a.fires.front().on=true;
            a.wind=b.wind=n>=63 && n<72?-.4:0;
            b.fires=a.fires;
            a.step();b.step();
            auto x=a.save(),y=b.save();
            if(x!=y) {
                size_t j=8;
                while(j<std::min(x.size(),y.size()) && x[j]==y[j]) ++j;
                std::cerr<<"width "<<w<<" tick "<<n<<" sizes "<<x.size()<<" "<<y.size()<<" byte "<<j<<std::endl;
            }
            check(x==y);
            check(b.thermal()==a.heat.all());
            Box query{{.75,0,.5},{w-.5,4.5,w-1.25}};
            check(b.thermal(query).value==a.thermal(query).value);
        }
    }
}
void coarseEdit() {
    A a(24,6,R::multiscale);
    a.fires.push_back(burner({12.25,.25,12.25}));
    for(int i=0;i<41;++i) a.step();
    auto b=RegionalAir::load(a.save());
    auto held=b;
    auto saved=held.save();
    auto it=std::find_if(a.pages.begin(),a.pages.end(),[](auto &p){return p.coarse && p.heated;});
    check(it!=a.pages.end());
    auto pos=a.cells[a.blocks[it->first].start].centre;
    auto before=b.at(pos);
    Box q{pos-Vec{.5,.5,.5},pos+Vec{2.75,1,2.75}};
    q.hi.x=std::min(24.,q.hi.x);q.hi.z=std::min(24.,q.hi.z);
    auto heat=a.thermal(q).value;
    check(b.refine(pos) && b.work.resized==1);
    check(b.cellCount()==held.cellCount()+7*(it->count+1));
    auto after=b.at(pos);
    check(after.degrees==before.degrees && after.oxygen==before.oxygen &&
          after.smoke==before.smoke && after.density==before.density);
    check(held.save()==saved && held.thermal(q).value==heat);
    check(std::abs(b.thermal().total-held.thermal().total)<1e-8);
    auto control=A::load(b.save());
    check(b.thermal(q).value==control.thermal(q).value);
    for(int i=0;i<11;++i) {
        control.step();b.step();
        check(b.save()==control.save());
    }
    check(held.save()==saved && held.thermal(q).value==heat);
}
void storeCases() {
    using Store=PageStore<std::vector<int>>;
    Store store;
    std::map<unsigned,Store::Value> model;
    unsigned seed=17;
    for(unsigned pass=0;pass<100;++pass) {
        std::map<unsigned,Store::Value> batch;
        for(int i=0;i<33;++i) {
            seed=seed*1664525u+1013904223u;
            unsigned key=seed>>23;
            if(i==0) key=pass%2?0:UINT32_MAX;
            batch[key]=(seed&4)?std::make_shared<const std::vector<int>>(pass,int(seed)):nullptr;
        }
        auto old=store;
        std::vector<Store::Edit> edits;
        for(auto &[k,v]:batch) edits.push_back({k,v});
        store.publish(edits);
        for(auto &[k,v]:model) check(old.find(k)==v);
        for(auto &[k,v]:batch) {
            if(v) model[k]=v;
            else model.erase(k);
        }
        check(store.size()==model.size());
        auto pos=model.begin();
        store.each([&](unsigned k,const auto &v) {
            check(pos!=model.end() && pos->first==k && &v==pos->second.get());
            ++pos;
        });
        check(pos==model.end());
    }
    auto count=store.size();
    Store::Edit duplicate[]={{3,{}},{3,{}}},reverse[]={{7,{}},{5,{}}};
    reject([&]{store.publish(duplicate);}); reject([&]{store.publish(reverse);});
    check(store.size()==count);
    std::vector<Store::Edit> clear;
    for(auto &[k,v]:model) clear.push_back({k,{}});
    std::weak_ptr<const std::vector<int>> retained=model.begin()->second;
    model.clear();
    {auto old=store;store.publish(clear);check(!retained.expired() && old.size()==count);}
    check(retained.expired() && !store.size() && !store.indexBytes());
}
A fixture(int side) {
    A base(12*side,4,R::multiscale);
    base.wind=.5;
    for(int z=0;z<side;++z) for(int x=0;x<side;++x) {
        auto b=burner({5.25+12*x,1.25,5.25+12*z});
        b.model.cutoff=.3;b.model.full=.4;
        base.fires.push_back(b);
    }
    base.step();
    return base;
}
constexpr Vec target{6.25,1.25,6.25};
void locality() {
    auto control=fixture(4);
    auto initial=RegionalAir::load(control.save());
    auto before=initial.save();
    auto next=initial;
    Vec far{41,1,41},other{9,1,5};
    check(next.refine(target) && !next.refine(target));
    check(next.work.resized==1 && next.work.interfaces==5 && next.work.rows==334 && next.work.faces==1116);
    check(next.identity(far)==initial.identity(far) && next.identity(far).graph);
    check(next.identity(target).shape!=initial.identity(target).shape);
    Vec later{7.25,3.25,7.25};
    check(initial.address(later)==next.address(later) && next.address(later)==RegionalAir::Address{129,6,6,6,2});
    check(initial.address(target)->edge==2 && next.address(target)->edge==1);
    check(!next.address({1,1,1}));
    check(RegionalAir::load(next.save()).address(later)==next.address(later));
    check(next.identity(other).graph!=initial.identity(other).graph &&
          next.identity(other).gas==initial.identity(other).gas);
    check(initial.save()==before && next.cellCount()==initial.cellCount()+7);
    check(A::load(next.save()).save()==next.save());
    auto state=next.save();
    reject([&]{next.refine({-1,1,1});});
    reject([&]{next.refine({1,1,1});});
    check(next.save()==state && !next.identity({1,1,1}).shape);
    auto b=control.fires[0];b.position=target;
    control.fires.push_back(b);next.fires=control.fires;
    next.step();control.step();
    check(next.save()==control.save() && next.identity(far)==initial.identity(far));
    next.fires.clear();next.step();
    check(!next.pageCount() && !next.cellCount() && !next.thermal().records && initial.save()==before);
    auto corrupt=before;corrupt.back()^=1;
    reject([&]{RegionalAir::load(corrupt);});
    reject([&]{RegionalAir::load(A().save());});
    std::array<std::optional<Box>,1> stock{};
    control.layout(stock);
    reject([&]{RegionalAir::load(control.save());});
    RegionalAir wide(512,512);
    for(int z=0;z<12;++z) for(int x=0;x<12;++x)
        wide.fires.push_back(burner({22.25+40*x,250.25,22.25+40*z}));
    wide.step();
    auto held=wide.save();
    try {wide.step();check(false);} catch(const std::length_error &) {}
    check(wide.save()==held);
}
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
void measureEdit() {
    std::cout<<"side,repeat,pages,leaves,resized,graph_pages,faces,rows,prepare_ms,regional_step_ms,r8e_refine_ms,r8e_step_ms,regional_B,r8e_B\n";
    for(int side:{2,4,8,11}) {
        auto packed=fixture(side);
        auto b=packed.fires[0];b.position=target;
        packed.fires.push_back(b);
        auto base=RegionalAir::load(packed.save());
        for(int rep=0;rep<=15;++rep) {
            auto a=packed;
            auto regional=base;
            auto explicitEdit=base;
            A::Timings timing;
            auto start=Clock::now();
            check(explicitEdit.refine(target));
            double prepare=ms(start);
            double oldMs=0,newMs=0;
            for(int j=0;j<2;++j) {
                start=Clock::now();
                if(j^(rep&1)) {regional.step();newMs=ms(start);}
                else {a.step(false,&timing);oldMs=ms(start);}
            }
            explicitEdit.step();
            auto data=a.save();
            check(regional.save()==data && explicitEdit.save()==data);
            auto m=regional.work;
            check(m.resized==1 && m.interfaces==5 && m.faces==1116 && m.rows==334);
            if(rep) std::cout<<side<<','<<rep<<','<<regional.pageCount()<<','<<regional.cellCount()<<','
                <<m.resized<<','<<m.interfaces<<','<<m.faces<<','<<m.rows<<','<<prepare<<','<<newMs<<','
                <<timing.refine<<','<<oldMs<<','<<regional.bytes()<<','<<a.bytes()<<std::endl;
        }
    }
}
void measureFire(int cols,int rows,int spacing,int repeat,bool distant=false) {
    int width=distant?512:72;
    A packed(width,6,R::multiscale);
    RegionalAir regional(width,6);
    for(int z=0;z<rows;++z) for(int x=0;x<cols;++x)
        packed.fires.push_back(burner({(width-(cols-1)*spacing)/2+.25+x*spacing,.25,
                                      (width-(rows-1)*spacing)/2+.25+z*spacing}));
    regional.fires=packed.fires;
    int n=distant?100:400;
    for(int pass=0;pass<2;++pass) {
        bool local=bool(pass^(repeat&1));
        std::vector<double> times;
        double sum=0;
        int slow=0;
        size_t graphs=0;
        for(int i=0;i<n;++i) {
            auto start=Clock::now();
            if(local) regional.step();
            else packed.step();
            double t=ms(start);
            times.push_back(t);sum+=t;slow+=t>50;
            if(local) graphs+=regional.work.interfaces;
            auto r=local?regional.residual():packed.residual();
            check(std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-7 && std::abs(r.joules)<1e-4);
        }
        std::sort(times.begin(),times.end());
        std::cout<<repeat<<','<<(local?"regional":"r8e")<<','<<cols*rows<<','<<spacing<<','<<n<<','
            <<sum/n<<','<<times[n*99/100-1]<<','<<times.back()<<','<<slow<<','
            <<(local?regional.pageCount():packed.pages.size())<<','<<(local?regional.cellCount():packed.cells.size())<<','
            <<(local?regional.bytes():packed.bytes())<<','<<(local?graphs:packed.maintenance.rebuiltPages)<<','
            <<(local?regional.thermal():packed.heat.all()).total<<std::endl;
    }
    check(packed.save()==regional.save() && packed.heat.all()==regional.thermal());
}
using Regional=RegionalAir;
Regional array(int cols,int rows,int spacing,bool wide=false) {
    int width=wide?512:72;
    Regional field(width,6);
    for(int z=0;z<rows;++z) for(int x=0;x<cols;++x)
        field.fires.push_back(burner({(width-(cols-1)*spacing)/2+.25+x*spacing,.25,
                                      (width-(rows-1)*spacing)/2+.25+z*spacing}));
    return field;
}
void audit(const Regional &field) {
    auto r=field.residual();
    check(std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-7 && std::abs(r.joules)<1e-4);
}
void probes() {
    std::cout<<"fires,phase,tick,pages,cells,repeat,diffusion_ms,prescribed_ms,pressure_heat_ms,coupled_ms,heat_L1_J,prepare_ms,pressure_ms,transfer_ms,publish_ms,summary_ms,step_ms\n";
    for(auto a:{array(2,1,384,true),array(10,5,6)}) {
        int n=0;
        for(auto phase:{"ignition","burn","cool"}) {
            bool off=std::string_view(phase)=="cool";
            if(off) for(auto &f:a.fires) f.on=false;
            int count=off?20:n?80:20;
            Regional::Profile t{};
            double elapsed=0;
            for(int j=0;j<count;++j) {
                Regional::Profile p;
                auto start=Clock::now();
                a.step(Regional::Policy::full,&p);
                elapsed+=ms(start);++n;
                t.preparation+=p.preparation;t.pressure+=p.pressure;
                t.transfer+=p.transfer;t.publish+=p.publish;t.summary+=p.summary;
                audit(a);
            }
            for(int rep=0;rep<5;++rep) {
                double times[4],norm[4];
                for(int i=0;i<4;++i) {
                    int k=(i+rep)%4;
                    auto start=Clock::now();
                    norm[k]=a.probe(Regional::Kernel(k));
                    times[k]=ms(start);
                    check(norm[k]>0);
                }
                check(std::abs(norm[2]-norm[3])<1e-7);
                std::cout<<a.fires.size()<<','<<phase<<','<<n<<','<<a.pageCount()<<','<<a.cellCount()<<','<<rep+1;
                for(double v:times) std::cout<<','<<v;
                std::cout<<','<<norm[3]<<','<<t.preparation/count<<','<<t.pressure/count<<','<<t.transfer/count
                    <<','<<t.publish/count<<','<<t.summary/count<<','<<elapsed/count<<std::endl;
            }
        }
    }
}
using Mode=Regional::Policy;
struct Sample {
    Gas exported,generated;
    double heat;
    std::vector<FieldReading> probes;
    explicit Sample(const Regional &a):exported(a.exports()),generated(a.production()),heat(a.thermal().total) {
        for(auto &f:a.fires) {
            auto p=f.position;
            for(auto offset:{Vec{},Vec{0,3,0},Vec{2,0,0}})
                probes.push_back(a.at(p+offset));
        }
    }
};
struct Error {
    double heat{},smoke{},temp{},o2{},density{},tracer{},generated{},exportJ{};
    void compare(const Sample &a,const Sample &b) {
        auto update=[](double &m,double v){m=std::max(m,std::abs(v));};
        update(heat,a.heat-b.heat);
        update(smoke,a.exported.smoke-b.exported.smoke);
        update(exportJ,a.exported.joules-b.exported.joules);
        update(generated,a.generated.joules-b.generated.joules);
        for(size_t i=0;i<a.probes.size();++i) {
            auto x=a.probes[i],y=b.probes[i];
            update(temp,x.degrees-y.degrees);
            update(o2,x.oxygen-y.oxygen);
            update(density,x.density-y.density);
            update(tracer,x.smoke-y.smoke);
        }
    }
};
void compareRuns(Regional base,int spacing,int n,int rep) {
    std::vector<Sample> prior;
    for(int pass=0;pass<2;++pass) {
        auto a=base;
        bool local=bool(pass^(rep&1));
        std::vector<double> times;
        int missed=0;
        double total=0,residual=0;
        size_t rows=0,solved=0,scratch=0,faces=0,transfers=0;
        Error error;
        for(int i=0;i<n;++i) {
            auto start=Clock::now();
            a.step(local?Mode::local:Mode::full);
            auto t=ms(start);
            times.push_back(t);missed+=t>50;total+=t;
            auto w=a.work;
            rows+=w.residentRows;solved+=w.pressureRows;scratch+=w.scratchRows;
            faces+=w.residentFaces;transfers+=w.transfers;
            audit(a);
            residual=std::max(residual,std::abs(a.residual().joules));
            if(!pass) prior.emplace_back(a);
            else error.compare(prior[i],Sample(a));
        }
        if(pass) check(error.temp<.1 && error.o2<1e-5 && error.heat<100 && error.smoke<.001);
        std::sort(times.begin(),times.end());
        std::cout<<rep<<','<<a.fires.size()<<','<<spacing<<','<<(local?"local":"full")<<','<<n<<','
            <<total/n<<','<<times[n*99/100-1]<<','<<times.back()<<','<<missed<<','
            <<a.pageCount()<<','<<a.cellCount()<<','<<a.bytes()<<','<<rows<<','<<solved<<','<<scratch
            <<','<<faces<<','<<transfers<<','<<a.thermal().total<<','<<a.exports().smoke<<','<<residual<<',';
        if(pass) std::cout<<error.heat<<','<<error.smoke<<','<<error.temp<<','<<error.o2<<','<<error.density<<','
                         <<error.tracer<<','<<error.generated<<','<<error.exportJ;
        else std::cout<<",,,,,,,";
        std::cout<<std::endl;
    }
}
void pressureRuns(int repeats) {
    std::cout<<"repeat,fires,spacing_m,mode,ticks,mean_ms,p99_ms,max_ms,over50,pages,leaves,tracked_B,resident_rows,solved_rows,scratch_rows,resident_faces,transfers,heat_J,smoke_export,max_residual_J,pair_heat_delta_J,pair_smoke_export_delta,pair_temp_delta_K,pair_oxygen_delta,pair_density_delta,pair_smoke_delta,pair_production_delta_J,pair_export_delta_J\n";
    for(int i=1;i<=repeats;++i) {
        compareRuns(array(2,1,384,true),384,100,i);
        compareRuns(array(1,1,6),6,400,i);
        compareRuns(array(10,5,6),6,400,i);
        compareRuns(array(12,12,1),1,400,i);
        compareRuns(array(12,12,6),6,400,i);
    }
}
void scheduling() {
    Regional low(24,6);
    low.step(Mode::local);
    check(!low.pageCount() && !low.work.scratchRows);
    auto tiny=burner({1.25,.25,1.25});
    tiny.model.watts=1e-8;
    tiny.model.oxygenRate=tiny.model.smokeRate=0;
    low.fires.push_back(tiny);
    low.step(Mode::local);
    check(low.thermal().total>0 && low.work.pressureRows);
    low.fires.clear();
    auto held=low;
    auto resumed=Regional::load(low.save());
    for(int tick=2;tick<=16;++tick) {
        low.step(Mode::local);resumed.step(Mode::local);
        audit(low);
        check(low.save()==resumed.save() && low.thermal().total>0);
        if(tick<16) check(!low.work.scratchRows && !low.work.transfers && !low.work.revisited);
        else check(low.work.revisited && low.work.transfers && low.work.pressureRows);
    }
    check(held.thermal().total==tiny.model.watts*A::dt);
    auto quiet=held;
    quiet.fires.push_back(burner(tiny.position));
    quiet.step(Mode::local);
    check(quiet.work.pressureRows && quiet.thermal().total>1000);
    auto before=quiet.save();
    for(auto k:{Regional::Kernel::diffusion,Regional::Kernel::prescribed,Regional::Kernel::pressureHeat,
                Regional::Kernel::coupled}) check(std::isfinite(quiet.probe(k)));
    check(quiet.save()==before);
    // A wind change must never inherit the local calm-air mask.
    auto full=low;
    for(double speed:{.5,-.5}) {
        low.wind=full.wind=speed;
        low.step(Mode::local);full.step();
        check(low.save()==full.save() && low.work.pressureRows==low.work.residentRows);
    }

    Regional local(33,7);
    local.fires={burner({16.25,.25,16.25})};
    full=local;
    Error err;
    bool savedWork=false;
    for(int i=0;i<80;++i) {
        if(i==33) local.fires.front().position={30.25,3.75,1.25};
        if(i==49) local.fires.front().on=false;
        if(i==65) local.fires.front().on=true;
        full.fires.front().position=local.fires.front().position;
        full.fires.front().on=local.fires.front().on;
        if(i==28) resumed=Regional::load(local.save());
        if(i>=28) {
            resumed.fires.front().position=local.fires.front().position;
            resumed.fires.front().on=local.fires.front().on;
            resumed.step(Mode::local);
        }
        local.step(Mode::local);full.step();
        audit(local);audit(full);
        if(i>=28) check(local.save()==resumed.save());
        auto w=local.work;
        check(w.pressureRows<=w.scratchRows && w.scratchRows<=w.residentRows && w.transfers<=w.residentFaces);
        savedWork|=w.pressureRows<w.scratchRows && w.transfers<w.residentFaces;
        err.compare(Sample(full),Sample(local));
    }
    check(savedWork && err.temp<.1 && err.o2<1e-5 && err.heat<100 && err.smoke<.001);
}
void longBurn() {
    std::cout<<"case,ticks,full_steps_ms,local_steps_ms,produced_J,produced_smoke,local_heat_J,local_export_smoke,"
        "max_stored_J_delta,max_export_J_delta,max_smoke_export_delta,max_temp_K_delta,max_oxygen_delta,"
        "max_density_delta,max_smoke_delta,max_residual_J,full_rows,local_rows,revisited\n";
    for(bool weak:{false,true}) {
        Regional a(12,6);
        auto f=burner({2.25,.25,2.25});
        if(weak) {
            f.model.watts*=1e-6;
            f.model.oxygenRate*=1e-6;
            f.model.smokeRate*=1e-6;
        }
        for(int x:{2,4}) for(int z:{2,4}) {
            f.position={x+.25,.25,z+.25};
            a.fires.push_back(f);
        }
        auto b=a;
        Error e;
        double residual=0;
        for(int window=1;window<=9;++window) {
            if(window==4) for(auto field:{&a,&b}) for(auto &fire:field->fires) fire.on=false;
            double at=0,bt=0;
            size_t ar=0,br=0,revisit=0;
            for(int tick=0;tick<1200;++tick) {
                auto start=Clock::now();
                a.step();at+=ms(start);
                start=Clock::now();
                b.step(Mode::local);bt+=ms(start);
                ar+=a.work.pressureRows;br+=b.work.pressureRows;revisit+=b.work.revisited;
                audit(a);audit(b);
                residual=std::max(residual,std::abs(b.residual().joules));
                e.compare(Sample(a),Sample(b));
            }
            check(e.temp<.1 && e.o2<1e-5 && e.heat<100 && e.smoke<.001);
            if(weak) check(e.temp<.002 && e.o2<1e-6 && e.heat<.01*a.production().joules &&
                           e.smoke<.01*a.production().smoke);
            auto resumed=Regional::load(b.save());
            auto continuous=b;
            for(int i=0;i<17;++i) {
                continuous.step(Mode::local);resumed.step(Mode::local);
                check(continuous.save()==resumed.save());
            }
            std::cout<<(weak?"weak":"normal")<<','<<window*1200<<','<<at<<','<<bt<<','<<a.production().joules
                <<','<<a.production().smoke<<','<<b.thermal().total<<','<<b.exports().smoke<<','<<e.heat
                <<','<<e.exportJ<<','<<e.smoke<<','<<e.temp<<','<<e.o2<<','<<e.density<<','<<e.tracer
                <<','<<residual<<','<<ar<<','<<br<<','<<revisit<<std::endl;
        }
    }
}
void reach() {
    std::cout<<"mode,ticks,window_ticks,mean_ms,p99_ms,max_ms,over50,pages,cells,tracked_B,pressure_rows,"
                 "resident_rows,exported_smoke,heat_J,residual_J,capacity_refused\n";
    for(auto mode:{Mode::full,Mode::local}) {
        auto a=array(2,1,384,true);
        int tick=0;
        while(tick<1200) {
            std::vector<double> times;
            size_t solved=0,resident=0;
            double total=0;
            int misses=0;
            bool refused=false;
            for(int i=0;i<100;++i) {
                auto start=Clock::now();
                try {a.step(mode);}
                catch(const std::length_error &ex) {
                    check(std::string_view(ex.what())=="Regional transport workspace exhausted");
                    auto saved=a.save();
                    auto retry=Regional::load(saved);
                    try {retry.step(mode);check(false);} catch(const std::length_error &) {}
                    check(retry.save()==saved);
                    refused=true;
                    break;
                }
                double t=ms(start);
                times.push_back(t);total+=t;misses+=t>50;
                solved+=a.work.pressureRows;resident+=a.work.residentRows;
                ++tick;
                audit(a);
            }
            std::sort(times.begin(),times.end());
            size_t n=times.size();
            std::cout<<(mode==Mode::local?"local":"full")<<','<<tick<<','<<n<<','
                <<(n?total/n:0)<<','<<(n?times[(n*99+99)/100-1]:0)<<','<<(n?times.back():0)<<','<<misses
                <<','<<a.pageCount()<<','<<a.cellCount()<<','<<a.bytes()<<','<<solved<<','<<resident
                <<','<<a.exports().smoke<<','<<a.thermal().total<<','<<std::abs(a.residual().joules)
                <<','<<refused<<std::endl;
            if(refused) break;
        }
    }
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--reach") reach();
    else if(argc==2 && std::string_view(argv[1])=="--cooldown") longBurn();
    else if(argc>=2 && std::string_view(argv[1])=="--pressure") pressureRuns(argc>2?1:3);
    else if(argc==2 && std::string_view(argv[1])=="--probes") probes();
    else if(argc==2 && std::string_view(argv[1])=="--edit") measureEdit();
    else if(argc==2 && std::string_view(argv[1])=="--fires") {
        std::cout<<"repeat,mode,fires,spacing_m,ticks,mean_ms,p99_ms,max_ms,over50,pages,cells,tracked_B,graph_pages,heat_J\n";
        for(int rep=1;rep<=3;++rep) {
            measureFire(1,1,6,rep);
            measureFire(10,5,6,rep);
            measureFire(12,12,1,rep);
            measureFire(12,12,6,rep);
            measureFire(2,1,384,rep,true);
        }
    } else {storeCases();locality();parity();coarseEdit();scheduling();}
}
