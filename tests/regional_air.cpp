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
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--edit") measureEdit();
    else if(argc==2 && std::string_view(argv[1])=="--fires") {
        std::cout<<"repeat,mode,fires,spacing_m,ticks,mean_ms,p99_ms,max_ms,over50,pages,cells,tracked_B,graph_pages,heat_J\n";
        for(int rep=1;rep<=3;++rep) {
            measureFire(1,1,6,rep);
            measureFire(10,5,6,rep);
            measureFire(12,12,1,rep);
            measureFire(12,12,6,rep);
            measureFire(2,1,384,rep,true);
        }
    } else {storeCases();locality();parity();coarseEdit();}
}
