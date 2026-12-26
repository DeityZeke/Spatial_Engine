#include "air_field.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <source_location>
using namespace spatial;
using Field=AirField;
static void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Air field invariant failed at line "+std::to_string(line.line()));
}
static Box plate(int x,int y,int z,int d) {
    Vec p{double(x),double(y),double(z)},n{double(d==0),double(d==1),double(d==2)};
    return {p-n*(1./32),p+Vec{1,1,1}-n*(31./32)};
}
static Field trial(int stage,Field::Resolution mode=Field::Resolution::adaptive) {
    Field a(6,6,mode);
    a.fires.push_back({{3.25,.25,3.25},{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))},18e6,true});
    std::vector<std::optional<Box>> walls;
    for(int i=2;i<4;++i) for(int y=0;y<2;++y) {
        if(stage && !(stage>=4 && y==0 && i==3)) walls.push_back(plate(2,y,i,0));
        if(stage>=2) {
            if(!(stage==5 && y==0 && i==3)) walls.push_back(plate(4,y,i,0));
            walls.push_back(plate(i,y,2,2));
            walls.push_back(plate(i,y,4,2));
        }
        if(stage>=3 && !(stage>=6 && i==3 && y==1)) walls.push_back(plate(i,2,2+y,1));
    }
    if(stage>=6) for(int y=2;y<4;++y) for(int x:{3,4}) {
        walls.push_back(plate(x,y,3,0));
        walls.push_back(plate(3,y,x,2));
    }
    if(stage==7) walls.push_back(plate(3,4,3,1));
    a.layout(walls);
    return a;
}
static double lift(const Field &a) {return a.flow(1,{{3,3,3},{4,3.01,4}});}
static void report(const Field &a) {
    auto b=a.residual();
    auto p=a.at(a.fires[0].position);
    std::cout<<"  "<<a.cells.size()<<" cells "<<a.links.size()<<" faces "<<a.smoke.size()<<" tracer "
        <<a.bytes()<<" B "<<p.degrees<<" C O2 "<<p.oxygen<<" smoke "<<p.smoke
        <<" out "<<a.exported.smoke<<" lift "<<lift(a)<<" residual "<<b.air<<" "<<b.joules<<" "<<b.smoke<<std::endl;
    check(std::abs(b.air)<1e-7 && std::abs(b.oxygen)<1e-7 && std::abs(b.smoke)<1e-7 && std::abs(b.joules)<1e-4);
}
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point t) {return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
static void run(Field &a,int steps) {for(int i=0;i<steps;++i) a.step();}
static double crossflow(const Field &a) {return a.flow(0,{{2,0,3},{2.01,1,4}});}
static void bench() {
    std::cout<<"stage,width_m,sites,mode,ticks,mean_ms,p95_ms,p99_ms,adapt_tick_ms,leaves,tracers,faces,tracked_B,splits,merges,source_C,source_O2,local_C_rmse,local_smoke_rmse,up_m3s,smoke_out,residual_J,residual_air,residual_O2,residual_smoke\n";
    for(int stage:{0,3,6}) for(int width:{6,12}) for(int sites:{1,4}) {
        if((width==6 && sites!=1)||(width==12 && stage!=3)) continue;
        std::vector<FieldReading> ref;
        for(auto mode:{Field::Resolution::fine,Field::Resolution::adaptive,Field::Resolution::coarse}) {
            Field a(width,6,mode);
            auto sample=trial(stage);
            std::vector<std::optional<Box>> layout;
            for(int i=0;i<sites;++i) {
                Vec offset{double(i%2*6),0,double(i/2*6)};
                auto f=sample.fires[0];f.position=f.position+offset;a.fires.push_back(f);
                for(auto &s:sample.sheets) layout.push_back(Box{s.shape->lo+offset,s.shape->hi+offset});
            }
            a.layout(layout);
            std::vector<double> times;
            double total=0,adapt=0;
            for(int i=0;i<400;++i) {
                auto start=Clock::now();
                a.step();
                double t=ms(start);
                times.push_back(t);
                if(i%10==0) adapt+=t;
                total+=t;
            }
            std::sort(times.begin(),times.end());
            double err=0,smoke=0;
            int n=0;
            for(int x=2;x<10;++x) for(int y=0;y<10;++y) for(int z=2;z<10;++z) {
                auto p=a.at({.5*x+.25,.5*y+.25,.5*z+.25});
                if(mode==Field::Resolution::fine) ref.push_back(p);
                err+=std::pow(p.degrees-ref.at(n).degrees,2);
                smoke+=std::pow(p.smoke-ref.at(n).smoke,2);
                ++n;
            }
            auto p=a.at(a.fires[0].position);
            auto b=a.residual();
            std::cout<<stage<<','<<width<<','<<sites<<','<<(mode==Field::Resolution::fine?"fine":
                mode==Field::Resolution::coarse?"coarse":"adaptive")<<",400,"<<total/400<<','<<times[379]<<','
                <<times[395]<<','<<adapt/40<<','<<a.cells.size()<<','<<a.smoke.size()<<','<<a.links.size()<<','
                <<a.bytes()<<','<<a.refinements<<','<<a.merges<<','<<p.degrees<<','<<p.oxygen<<','
                <<std::sqrt(err/n)<<','<<std::sqrt(smoke/n)<<','<<lift(a)<<','<<a.exported.smoke<<','
                <<b.joules<<','<<b.air<<','<<b.oxygen<<','<<b.smoke<<std::endl;
        }
    }
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    throw std::runtime_error("Invalid field accepted");
}
static void balanced(const Field &a) {
    auto b=a.residual();
    check(std::abs(b.air)<1e-7 && std::abs(b.oxygen)<1e-7 &&
          std::abs(b.smoke)<1e-7 && std::abs(b.joules)<1e-4);
}
static void sheetMaterials() {
    using Spec=Field::SheetMaterial;
    constexpr std::array stock{Spec{2600,800,2.5},Spec{8960,385,400},Spec{50,1400,.04}};
    Field a;
    auto before=a.save();
    reject([&]{a.issueSheets(std::array{stock[0],Spec{600,1400,0}});});
    check(a.save()==before);
    a.issueSheets(stock);
    reject([&]{a.issueSheets(stock);});
    std::array<std::optional<Box>,3> layout;
    for(int i=0;i<3;++i) {
        layout[i]=plate(3,0,i+1,0);
        auto f=trial(0).fires.front();
        f.position.z=i+1.25;
        a.fires.push_back(f);
    }
    a.layout(layout);
    a.step(); // One source next to each + face. All panels are still cold.
    a.step();
    for(int i=0;i<3;++i) {
        // One incident 0.25 m² tile, with a half-skin and film in series.
        double rise=21000*Field::dt/(.125*Field::capacity);
        double q=rise*.25*Field::dt/(1./8+1./(256*stock[i].conductivity));
        auto &m=a.sheets[i].owner;
        check(std::abs(m.budget().stored-q)<1e-9);
        check(std::abs(m.solid().body.field().regions[2].value.capacity-
                       stock[i].density*stock[i].specificHeat/128)<1e-9);
    }
    auto saved=a.save();
    reject([&]{Field::load(saved);});
    reject([&]{Field::load(saved,std::span(stock).first(2));});
    auto resumed=Field::load(saved,stock);
    run(a,100);
    run(resumed,100);
    check(a.save()==resumed.save());
    balanced(a);
}
static void shutters() {
    for(auto mode:{Field::Resolution::adaptive,Field::Resolution::fine}) {
        Field f(6,6,mode);
        std::array<std::optional<Box>,1> layout{plate(3,0,3,0)};
        auto flame=trial(0).fires.front();
        f.fires.push_back(flame);
        for(int offset:{8,-8,17,-48,63,64,0}) {
            f.layout(layout,std::array{offset});
            auto checkArea=[&](const Field &field) {
                auto &s=field.sheets.front();
                double open=std::abs(offset)/64.;
                check(s.opening()==open && s.travel==offset);
                double skin[2]{},through=0;
                for(auto patch:s.contacts) skin[patch.positive]+=patch.area;
                for(auto &l:field.links) if(l.b>=0 && !l.axis) {
                    auto &a=field.cells[l.a],&b=field.cells[l.b];
                    auto p=(a.size<=b.size?a:b).centre;
                    if(a.centre.x<3 && b.centre.x>3 && p.y<1 && p.z>=3 && p.z<4)
                        through+=l.area;
                }
                check(through==open && skin[0]==1-open && skin[1]==1-open);
            };
            checkArea(f);
            auto stored=f.sheets[0].owner.budget().stored;
            f.step();
            checkArea(f);
            if(offset==8) {
                f.step();
                // 1/8 m shutter travel uncovers a quarter of the hot tile.
                double rise=21000*Field::dt/(.125*Field::capacity);
                auto q=rise*.1875*Field::dt/(1./8+1./(256*Field::timber.conductivity));
                check(std::abs(f.sheets[0].owner.budget().stored-q)<1e-9);
            }
            if(offset==64) check(f.sheets[0].owner.budget().stored==stored);
            balanced(f);
            auto back=Field::load(f.save());
            checkArea(back);
            check(back.save()==f.save());
        }
        auto old=f.save();
        reject([&]{f.layout(layout,std::array{65});});
        reject([&]{f.layout(layout,std::array{-65});});
        reject([&]{f.layout(layout,std::array{1,2});});
        layout[0].reset();
        reject([&]{f.layout(layout,std::array{8});});
        check(f.save()==old);
    }
}
static void front(bool csv) {
    using R=Field::Resolution;
    if(csv) std::cout<<"case,mode,ticks,mean_ms,p95_ms,p99_ms,leaves,tracers,tracked_B,merges,sleeping,skipped_faces,first_export_0.001_s,export,peak_export_error,stored_smoke,stored_heat_J,residual_J,residual_air,residual_O2,residual_smoke\n";
    auto measure=[&](const char *name,const char *mode,Field &a,int ticks,bool exhaustive,
                     double &arrival,double &error,std::vector<double> *curve) {
        std::vector<double> times;
        double total=0;
        for(int i=0;i<ticks;++i) {
            auto t=Clock::now();
            a.step(exhaustive);
            double elapsed=ms(t);
            total+=elapsed;
            times.push_back(elapsed);
            balanced(a);
            if(a.exported.smoke>=.001 && arrival<0) arrival=a.ticks*Field::dt;
            if(curve) {
                if(a.resolution==R::fine) curve->push_back(a.exported.smoke);
                else error=std::max(error,std::abs(a.exported.smoke-curve->at(i)));
            }
        }
        if(!csv) return;
        auto b=a.residual(),v=a.inventory();
        std::sort(times.begin(),times.end());
        std::cout<<name<<','<<mode<<','<<a.ticks<<','<<total/ticks<<','<<times[95*ticks/100-1]<<','
            <<times[99*ticks/100-1]<<','<<a.cells.size()<<','<<a.smoke.size()<<','<<a.bytes()<<','
            <<a.merges<<','<<a.work.sleeping<<','<<a.work.skippedFaces<<','<<arrival<<','<<a.exported.smoke
            <<','<<error<<','<<v.smoke<<','<<v.joules<<','<<b.joules<<','<<b.air<<','<<b.oxygen<<','<<b.smoke<<std::endl;
    };
    for(int k:{0,1,2,3}) {
        if(!csv && k!=0) continue;
        std::vector<double> curve;
        double arrival[4]{-1,-1,-1,-1},error[4]{};
        int i=0;
        for(auto mode:{R::fine,R::reactive,R::adaptive,R::multiscale}) {
            auto a=trial(k==1?6:k==3?3:0,mode);
            if(k==2) a.wind=.6;
            measure(k==0?"open":k==1?"shaft":k==2?"wind":"sealed",
                i==0?"fine":i==1?"reactive":i==2?"adaptive":"multiscale",a,400,false,arrival[i],error[i],&curve);
            if(!k && i==3) {
                check(std::abs(arrival[i]-arrival[0])<.5 && error[i]<.001 &&
                      std::abs(a.exported.smoke-curve.back())<.03*curve.back());
            }
            if(!k && i==2) {
                if(!csv) std::cout<<"Arrival "<<arrival[0]<<" "<<arrival[1]<<" "<<arrival[2]
                    <<" peak errors "<<error[1]<<" "<<error[2]<<std::endl;
                check(arrival[0]>0 && std::abs(arrival[2]-arrival[0])<.5 &&
                      std::abs(arrival[1]-arrival[0])>std::abs(arrival[2]-arrival[0]));
                check(error[2]<error[1] && error[2]<.001 &&
                      std::abs(a.exported.smoke-curve.back())<.03*curve.back());
                auto bytes=a.bytes();
                a.fires[0].on=false;
                for(int n:{200,1000,1200,1200,2400}) {
                    double unused=0;
                    measure("cool","adaptive",a,n,false,arrival[i],unused,nullptr);
                    if(!csv && a.cells.size()==216) break;
                }
                check(a.merges && a.cells.size()==216 && a.bytes()<bytes && a.inventory().smoke>0);
                auto b=Field::load(a.save());
                a.fires[0].on=b.fires[0].on=true;
                a.step(); b.step(true);
                check(a.cells.size()>216 && a.save()==b.save());
            }
            if(k==3) check(!a.exported.smoke);
            ++i;
        }
    }
    if(csv) for(bool full:{true,false}) {
        Field a(12,6);
        double arrival=-1,error=0;
        measure("quiet12",full?"exhaustive":"scheduled",a,400,full,arrival,error,nullptr);
    }
}
static void scheduler() {
    Field a(12,6);
    check(a.smoke.size()==18);
    std::vector<std::optional<Box>> walls{plate(9,1,8,2),plate(3,0,2,0)};
    a.layout(walls);
    auto b=a;
    auto compare=[&] {
        a.step();
        b.step(true);
        check(a.save()==b.save());
    };
    compare();
    std::cout<<"Idle "<<a.work.sleeping<<" "<<a.work.idleSheets<<std::endl;
    check(a.work.sleeping==a.cells.size() && a.work.idleSheets==2 && a.work.largeTracers==18);
    auto f=trial(0).fires[0];
    f.position={.25,.25,.25};
    a.fires.push_back(f);
    b.fires.push_back(f);
    compare();
    check(a.work.skippedFaces && a.work.prepared && a.at(f.position).degrees>Field::ambient);
    for(int i=0;i<30;++i) compare();
    std::swap(walls[0],walls[1]);
    auto builds=a.graphBuilds;
    a.layout(walls); b.layout(walls);
    b=Field::load(b.save());
    check(a.graphBuilds==builds && a.editedFaces==8);
    compare();
    a.wind=b.wind=.6;
    compare();
    check(!a.work.sleeping && !a.work.skippedFaces);
}
static void sparseCases() {
    using R=Field::Resolution;
    Field world(512,512,R::sparse);
    world.wind=.5;
    world.step();
    check(world.blocks.empty() && world.cells.empty() && world.smoke.empty() && !world.heat.nodes());
    check(world.inventory().air==512.*512*512 && world.at({511,511,511}).degrees==Field::ambient);
    check(world.flow(0,{{5,1,1},{5.1,3,3}})==2 && world.pages.empty());
    auto f=trial(0).fires.front();
    f.on=false;
    world.fires.push_back(f);
    world.step();
    check(!world.heat.nodes() && world.cells.empty());
    world.fires.clear(); f.on=true;
    f.position={20.25,.25,20.25};
    world.fires.push_back(f);
    world.step();
    auto total=world.heat.all();
    check(total.total==1050 && total.records==1 && total.covered==.125 && world.heat.nodes()==1);
    auto corner=world.thermal({{20,0,20},{20.25,.5,20.5}});
    check(corner.value.total==525 && corner.value.covered==.0625 && corner.clipped==1);
    check(world.thermal({{0,0,0},{19,512,512}}).value.empty());
    check(world.at({20.75,.25,20.25}).degrees==Field::ambient);
    auto revision=world.heat.revision();
    auto prior=world.bytes();
    for(int i=0;i<64;++i) world.at({400,0,400});
    check(world.bytes()==prior && world.heat.revision()==revision);
    world.fires[0].position={488.25,.25,488.25};
    world.step();
    check(world.at(f.position).degrees>Field::ambient && world.at(world.fires[0].position).degrees>Field::ambient);
    world.fires[0].on=false;
    world.step();
    check(world.generated.joules==2100 && world.heat.all().records>2);
    world.fires[0].on=true;
    world.wind=-.5;
    world.step();
    std::cout<<"Distant fires "<<world.generated.joules<<" J, "<<world.blocks.size()<<" blocks"<<std::endl;
    check(world.generated.joules==3150 && world.blocks.size()<50000);
    for(auto &cell:world.cells) check(cell.centre.x<100 || cell.centre.x>400);
    balanced(world);
    auto data=world.save();
    check(data.size()>save::maxBytes);
    auto name=std::filesystem::temp_directory_path()/("air-"+std::to_string(Clock::now().time_since_epoch().count())+".bin");
    save::publish(name,data,nullptr,save::Budget::largeField);
    auto restored=Field::load(save::read(name,save::Budget::largeField));
    std::filesystem::remove(name);
    check(restored.save()==data && restored.heat.all()==world.heat.all());
    world.step();restored.step();
    check(restored.save()==world.save());
    Field clear(512,6,R::sparse);
    std::array<std::optional<Box>,1> panel{plate(200,0,240,0)};
    clear.layout(panel);
    clear.step();
    check(!clear.cells.empty() && clear.heat.all().empty() && clear.smoke.empty());
    panel[0].reset();
    clear.layout(panel);
    clear.step();
    check(clear.cells.empty() && !clear.heat.nodes() && clear.links.empty());
    // Exercise changing interfaces while part of the patch remains implicit.
    Field growing(36,6,R::sparse), reference(36,6);
    f.position={4.25,.25,4.25};
    growing.fires.push_back(f); reference.fires.push_back(f);
    for(int n=0;n<30;++n) {
        if(n==1 || n==12 || n==20) {
            panel[0]=n==1?std::optional<Box>(plate(5,0,4,0)):n==12?
                std::optional<Box>(plate(4,1,4,1)):std::nullopt;
            growing.layout(panel);
            reference.layout(panel);
        }
        growing.wind=reference.wind=n<10?.6:n<20?-.5:0;
        growing.step(); reference.step(true);
        if(n==0) check(growing.blocks.size()<reference.blocks.size()/2);
        for(auto &cell:reference.cells) {
            auto a=reference.read(cell),b=growing.at(cell.centre);
            check(std::abs(a.density-b.density)<1e-10 && std::abs(a.degrees-b.degrees)<1e-7 &&
                  std::abs(a.smoke-b.smoke)<1e-9 && std::abs(a.oxygen-b.oxygen)<1e-10);
        }
        balanced(growing);
    }
    // Compare an evolving patch with the exhaustive dense reference. The
    // sparse operator must not export across an artificial page boundary.
    for(int stage:{0,1,2,3,4,5,6,7}) for(auto resolution:{R::sparse,R::multiscale}) {
        auto sparse=trial(stage,resolution);
        bool approximate=resolution==R::multiscale && !stage;
        auto dense=trial(stage);
        for(int i=0;i<400;++i) {
            if(stage==5) sparse.wind=dense.wind=i<200?.6:-.6;
            sparse.step(); dense.step(true);
            balanced(sparse);
            check(std::abs(sparse.exported.smoke-dense.exported.smoke)<(approximate?.001:1e-9));
        }
        double worst=0;
        for(auto &cell:dense.cells) {
            auto p=dense.read(cell),q=sparse.at(cell.centre);
            worst=std::max(worst,std::abs(p.degrees-q.degrees));
            check(std::abs(p.smoke-q.smoke)<(approximate?.0001:1e-8) && std::abs(p.oxygen-q.oxygen)<(approximate?.00001:1e-9));
        }
        check(worst<(approximate?.1:1e-6) && std::abs(lift(dense)-lift(sparse))<(approximate?.001:1e-8));
        auto q=sparse.thermal({{0,0,0},{6,6,6}});
        double joules=0;
        for(auto &c:sparse.cells) joules+=c.gas.joules;
        check(std::abs(q.value.total-joules)<1e-6 && q.cached==1 && !q.clipped);
        auto copy=Field::load(sparse.save());
        copy.step(true);sparse.step();
        check(sparse.save()==copy.save());
    }
}
static void multiscaleCases() {
    using R=Field::Resolution;
    Field a(36,6,R::multiscale),control(36,6,R::sparse);
    auto f=trial(0).fires.front();
    f.position={18.25,.25,18.25};
    a.fires.push_back(f);
    control.fires.push_back(f);
    check(Field::load(a.save()).cells.empty());
    for(int tick=0;tick<90;++tick) {
        a.step();control.step();
        balanced(a);
        check(std::abs(a.inventory().joules-a.heat.all().total)<1e-6);
        auto p=a.at(f.position),q=control.at(f.position);
        check(std::abs(p.degrees-q.degrees)<.1 && std::abs(p.oxygen-q.oxygen)<1e-5 &&
              std::abs(a.exported.smoke-control.exported.smoke)<.001);
    }
    check(a.coarseCells() && a.cells.size()<control.cells.size());
    // Sum actual face areas on both sides of every cell. The floor is
    // impermeable and deliberately has no reservoir face.
    std::vector<std::array<double,6>> area(a.cells.size());
    bool mixed=false;
    for(auto &e:a.links) {
        area[e.a][2*e.axis+(e.area>0)]+=std::abs(e.area);
        if(e.b>=0) {
            area[e.b][2*e.axis]+=e.area;
            double l=a.cells[e.a].size,r=a.cells[e.b].size;
            mixed|=std::max(l,r)==2 && l!=r;
            check(e.distance==(l+r)*.5);
        }
    }
    check(mixed);
    for(size_t i=0;i<a.cells.size();++i) for(int d=0;d<6;++d) {
        double h=a.cells[i].size;
        check(area[i][d]==(d==2 && a.cells[i].centre.y==h*.5?0:h*h));
    }
    auto data=a.save();
    auto copy=Field::load(data);
    check(copy.save()==data && copy.heat.all()==a.heat.all());
    data.pop_back();
    reject([&]{Field::load(data);});
    auto corrupt=[&](int index,unsigned value) {
        auto invalid=a.save();
        auto write=[&](int at,unsigned v) {
            for(int i=0;i<4;i++) invalid[at+i]=uint8_t(v>>(8*i));
        };
        write(index,value);
        write(4,records::checksum(records::View(invalid).subspan(8)));
        reject([&]{Field::load(invalid);});
    };
    // Header, dimensions, tick, wind, budgets, one burner, no sheets, page count.
    constexpr int page=8+12+16+64+4+76+4+4;
    corrupt(page,0xffffffffu);
    corrupt(page+4,0); // duplicate or out of order
    corrupt(16,unsigned(R::adaptive));
    for(int i=0;i<3;++i) {
        a.step(); copy.step(true);
        check(a.save()==copy.save());
    }
    auto c=std::find_if(a.cells.begin(),a.cells.end(),[](auto &c){return c.size==2;});
    check(c!=a.cells.end());
    auto p=c->centre-Vec{.75,.75,.75};
    auto wind=a;
    wind.wind=.6;
    wind.step();
    check(!wind.coarseCells());balanced(wind);
    auto panel=a;
    std::array<std::optional<Box>,1> walls{plate(int(p.x)+1,int(p.y),int(p.z),0)};
    auto prior=panel.save();
    std::array<std::optional<Box>,2> duplicate{walls[0],walls[0]};
    reject([&]{panel.layout(duplicate);});
    check(prior==panel.save());
    panel.layout(walls);
    check(!panel.coarseCells() && !panel.sheets.front().contacts.empty());
    balanced(panel);
    auto restart=Field::load(panel.save());
    panel.step();restart.step(true);
    check(panel.save()==restart.save());
    auto before=a.expanded;
    a.fires[0].position=p;
    a.step();
    check(a.expanded>before && a.at(p).degrees>Field::ambient+5);
    balanced(a);
}
static void localTopology() {
    using R=Field::Resolution;
    std::array<Gas,8> children;
    Gas ambient{1,0,Field::oxygen,0};
    children.fill(ambient*.125);
    check(Gas::join(children)==ambient);
    children.fill(ambient);
    check(Gas::join(children)==ambient*8.);
    children[3].joules=1e-21;
    check(Gas::join(children).joules==1e-21);
    auto compare=[](Field &local,Field &packed) {
        local.step();
        packed.step();
        balanced(local);
        check(local.save()==packed.save() && local.heat.all()==packed.heat.all());
        check(local.links.size()==packed.links.size());
        for(size_t j=0;j<local.links.size();++j) {
            auto &a=local.links[j],&b=packed.links[j];
            check(a.a==b.a && a.b==b.b && a.axis==b.axis && a.area==b.area &&
                  a.distance==b.distance && a.rate==b.rate);
        }
    };
    Field local(512,4,R::multiscale);
    local.wind=.5;
    auto inhibited=trial(0).fires.front();
    inhibited.model.cutoff=.30;
    inhibited.model.full=.40;
    for(double x:{5.25,17.25,29.25,509.25}) {
        inhibited.position={x,1.25,5.25};
        local.fires.push_back(inhibited);
    }
    auto packed=local;
    packed.incremental=false;
    compare(local,packed);
    auto revision=local.pages.back().topology;
    auto first=local.pages.back().first;
    auto oldStart=local.blocks[first].start;
    auto before=local.maintenance;
    inhibited.position={6.25,1.25,6.25};
    local.fires.push_back(inhibited);packed.fires=local.fires;
    compare(local,packed);
    auto m=local.maintenance;
    check(m.rebuiltPages-before.rebuiltPages==5 && m.keptPages-before.keptPages==local.pages.size()-5);
    check(m.keptRows>before.keptRows && m.keptFaces>before.keptFaces);
    check(local.pages.back().topology==revision && local.blocks[first].start==oldStart+7);
    check(!local.heat.updated() && !local.heat.nodes());
    // Retire and add pages on the low side, shifting every later offset.
    local.fires.erase(local.fires.begin());
    local.fires.pop_back();
    packed.fires=local.fires;
    compare(local,packed);
    check(local.pages.back().topology==revision && local.pages.back().first<first);
    local.fires[0].position={13.25,1.25,5.25};
    packed.fires=local.fires;
    compare(local,packed);
    check(local.pages.back().topology==revision);
    local.fires.clear();packed.fires.clear();
    compare(local,packed);
    // Exact ambient merges must not leave a numerical oxygen departure.
    check(local.cells.empty() && local.links.empty() && local.pages.empty());

    // Partial edge pages, mixed sizes, expansion, re-ignition, changing wind
    // and a restart with no derived cache. Compare every ordered interface.
    Field mixed(25,7,R::multiscale);
    auto f=trial(0).fires.front();
    f.position={1.25,.25,1.25};
    mixed.fires.push_back(f);
    auto full=mixed;full.incremental=false;
    for(int n=0;n<86;++n) {
        if(n==27) mixed.fires.front().position={22.25,.25,23.25};
        if(n==44) mixed=Field::load(mixed.save());
        if(n==52) mixed.fires.front().on=false;
        if(n==59) mixed.fires.front().on=true;
        mixed.wind=full.wind=n>=63 && n<72?-.4:0;
        full.fires=mixed.fires;
        compare(mixed,full);
    }
    check(full.coarsened && full.expanded && mixed.maintenance.keptRows);
    // A bad proposal must leave the published topology and state intact.
    auto state=mixed.save();
    auto stats=mixed.maintenance;
    auto previous=mixed.heat.revision();
    std::array<std::optional<Box>,2> collision{plate(6,1,6,0),plate(6,1,6,0)};
    reject([&]{mixed.layout(collision);});
    check(mixed.save()==state && mixed.heat.revision()==previous &&
          mixed.maintenance.rebuiltPages==stats.rebuiltPages && mixed.maintenance.builtRows==stats.builtRows);
    compare(mixed,full);
}
static void tails(bool weak) {
    using R=Field::Resolution;
    std::cout<<std::setprecision(10)
        <<"repeat,mode,ticks,mean_ms,p99_ms,max_ms,leaves,cells_2m,merges_2m,splits_2m,tracked_B,"
          "checkpoint_B,stored_J,stored_smoke,exported_smoke,max_export_difference,max_stored_J_difference,"
          "max_source_K_difference,max_source_O2_difference,max_residual_J\n";
    struct Sample {double exported,energy; FieldReading source[4];};
    for(int repeat=1;repeat<=3;++repeat) {
        std::vector<Sample> reference;
        for(auto mode:{R::sparse,R::multiscale}) {
            Field a(12,6,mode);
            auto f=trial(0).fires[0];
            // A numerical perturbation with the same heat/tracer/oxygen
            // ratios. Keep weak regions present for the full duration.
            if(weak) {
                f.model.watts*=1e-6;
                f.model.smokeRate*=1e-6;
                f.model.oxygenRate*=1e-6;
            }
            for(int x:{2,4}) for(int z:{2,4}) {
                f.position={x+.25,.25,z+.25};
                a.fires.push_back(f);
            }
            double smoke=0,energy=0,temp=0,oxygen=0,residual=0;
            for(int window=1;window<=9;++window) {
                if(window==4) for(auto &fire:a.fires) fire.on=false;
                std::vector<double> times;
                double total=0;
                for(int i=0;i<1200;++i) {
                    auto start=Clock::now();
                    a.step();
                    times.push_back(ms(start));
                    total+=times.back();
                    balanced(a);
                    residual=std::max(residual,std::abs(a.residual().joules));
                    Sample sample{a.exported.smoke,a.inventory().joules,{}};
                    for(int j=0;j<4;++j) sample.source[j]=a.at(a.fires[j].position);
                    if(mode==R::sparse) reference.push_back(sample);
                    else {
                        auto &base=reference.at(a.ticks-1);
                        smoke=std::max(smoke,std::abs(base.exported-sample.exported));
                        energy=std::max(energy,std::abs(base.energy-sample.energy));
                        for(int j=0;j<4;++j) {
                            temp=std::max(temp,std::abs(base.source[j].degrees-sample.source[j].degrees));
                            oxygen=std::max(oxygen,std::abs(base.source[j].oxygen-sample.source[j].oxygen));
                        }
                    }
                }
                if(weak && mode==R::multiscale) check(a.coarseCells()>0);
                auto data=a.save();
                auto copy=Field::load(data);
                check(copy.save()==data);
                auto oracle=a;
                oracle.step(true); copy.step();
                check(oracle.save()==copy.save());
                std::sort(times.begin(),times.end());
                auto inventory=a.inventory();
                std::cout<<repeat<<','<<(mode==R::sparse?"sparse":"multiscale")<<','<<a.ticks<<','
                    <<total/1200<<','<<times[1187]<<','<<times.back()<<','<<a.cells.size()<<','
                    <<a.coarseCells()<<','<<a.coarsened<<','<<a.expanded<<','<<a.bytes()<<','<<data.size()<<','
                    <<inventory.joules<<','<<inventory.smoke<<','<<a.exported.smoke<<','<<smoke<<','
                    <<energy<<','<<temp<<','<<oxygen<<','<<residual<<std::endl;
            }
            check(a.inventory().smoke>0 && smoke<.001 && energy<100 && temp<.1 && oxygen<1e-5);
            if(weak) {
                // Normalize by total production over the burn. Remaining
                // tracer and heat can approach zero during cooldown.
                check(smoke<.01*a.generated.smoke && energy<.01*a.generated.joules);
                check(temp<.002 && oxygen<1e-6);
            }
            if(mode==R::multiscale) check(a.coarsened && (weak || a.expanded));
        }
    }
}
static void sparseBench(bool multi=false,bool incremental=true) {
    using R=Field::Resolution;
    auto mode=multi?R::multiscale:R::sparse;
    std::cout<<"width_m,height_m,fires,ticks,mean_ms,p50_ms,p95_ms,p99_ms,max_ms,over50,leaves,blocks,pages,heat_records,tracers,nodes,faces,skipped_faces,splits,merges,tracked_B,solver_scratch_B,stored_J,stored_smoke,exported_smoke,residual_J\n";
    auto measure=[incremental](Field &a,int n) {
        a.incremental=incremental;
        std::vector<double> t;
        int slow=0;
        double sum=0;
        for(int j=0;j<n;++j) {
            auto start=Clock::now();
            a.step();
            double step=ms(start);
            slow+=step>50; sum+=step; t.push_back(step);
            balanced(a);
        }
        std::sort(t.begin(),t.end());
        std::cout<<a.width<<','<<a.height<<','<<a.fires.size()<<','<<a.ticks<<','<<sum/n<<','
            <<t[n/2-1]<<','<<t[int(std::ceil(.95*n))-1]<<','<<t[int(std::ceil(.99*n))-1]<<','<<t.back()<<','
            <<slow<<','<<a.cells.size()<<','<<a.blocks.size()<<','<<a.pages.size()<<','<<a.heat.all().records<<','
            <<a.smoke.size()<<','<<a.heat.nodes()<<','<<a.links.size()<<','<<a.work.skippedFaces<<','
            <<a.refinements<<','<<a.merges<<','<<a.bytes()<<','<<a.peakScratch<<','<<a.inventory().joules<<','
            <<a.inventory().smoke<<','<<a.exported.smoke<<','<<a.residual().joules<<std::endl;
    };
    for(int w:{72,128,256,512}) {
        Field a(w,6,mode);
        auto f=trial(0).fires[0];
        f.position={w*.5+.25,.25,w*.5+.25};
        a.fires.push_back(f);
        measure(a,20);
    }
    Field pair(512,6,mode);
    auto f=trial(0).fires[0];
    for(int x:{64,448}) {
        f.position={x+.25,.25,256.25};
        pair.fires.push_back(f);
    }
    measure(pair,100);
    for(auto &c:pair.cells) check(c.centre.x<200 || c.centre.x>312);
    Field large(512,512,mode);
    measure(large,400);
    large.fires.push_back(f);
    measure(large,20);
    auto active=trial(0,mode);
    measure(active,400);
    measure(active,3200);
    active.fires[0].on=false;
    for(int i=0;i<6;++i) measure(active,1200);
    check(active.merges && active.inventory().smoke>0);
}
// Replay the same oxygen-limited fire with and without removing two
// panels. The charge and surrounding geometry otherwise stay identical.
static void fuelRoom(bool reportCsv) {
    FuelCharge wood;
    auto a=trial(7);
    auto origin=a.fires[0].position;
    auto eye=Vec{2.75,1.75,3.25};
    a.fires[0]=wood.burner(origin,1,.00125);
    std::vector<std::optional<Box>> walls;
    for(auto &s:a.sheets) walls.push_back(s.shape);
    check(walls.back()==plate(3,4,3,1));
    walls.push_back(plate(2,0,3,0));
    a.layout(walls);
    if(reportCsv) std::cout<<std::setprecision(12)
        <<"case,seconds,source_C,source_oxygen,eye_transmission_1m,fire_fraction,shaft_m3_s,soot_stored_g,soot_out_g,fuel_used_kg,max_balance_J,max_export_check_J\n";
    auto advance=[&](Field &field,const char *name,int until) {
        double total=field.exported.joules,worst=0,error=0;
        double power=0;
        while(field.ticks<unsigned(until*20)) {
            auto before=field.generated.joules;
            BoundaryHeat q;
            field.step(false,nullptr,&q);
            total+=q.total();
            power=(field.generated.joules-before)/(field.fires[0].model.watts*Field::dt);
            auto residual=field.residual();
            worst=std::max(worst,std::abs(residual.joules));
            error=std::max(error,std::abs(total-field.exported.joules));
            check(worst<1e-4 && error<1e-5 && std::abs(residual.air)<1e-7 &&
                  std::abs(residual.smoke)<1e-7 && std::abs(residual.oxygen)<1e-7);
            if(field.ticks%600) continue;
            auto source=field.at(origin);
            auto use=wood.use(field.generated.joules);
            check(std::abs(use.sootKg*1000-field.generated.smoke)<1e-9 &&
                  std::abs(use.oxygenKg+field.generated.oxygen*FuelCharge::oxygenKgPerM3)<1e-9 &&
                  std::abs(wood.use(field.fires[0].fuel).fuelKg+use.fuelKg-1)<1e-9);
            if(reportCsv) std::cout<<name<<','<<field.ticks/20<<','<<source.degrees<<','<<source.oxygen<<','
                <<FuelCharge::transmission(field.at(eye).smoke,1)<<','<<power<<','<<lift(field)<<','
                <<field.inventory().smoke<<','<<field.exported.smoke<<','<<use.fuelKg<<','<<worst<<','<<error<<'\n';
        }
        return power;
    };
    auto reduced=advance(a,"closed",360);
    check(reduced<.9 && a.exported.smoke==0);
    auto control=Field::load(a.save());
    walls.back().reset();
    walls[walls.size()-2].reset();
    auto before=a.inventory();
    a.layout(walls);
    check(a.inventory()==before);
    auto restored=advance(a,"opened",420);
    auto limited=advance(control,"unchanged",420);
    check(limited<reduced && restored>.99 && a.at(origin).oxygen>control.at(origin).oxygen &&
          a.at(eye).smoke<control.at(eye).smoke && a.exported.smoke>0 &&
          control.exported.smoke==0 && lift(a)>0);
}
int main(int argc,char**argv) {
    if(argc==2) {
        if(std::string_view(argv[1])=="--sparse") sparseBench();
        else if(std::string_view(argv[1])=="--multi") sparseBench(true);
        else if(std::string_view(argv[1])=="--packed") sparseBench(true,false);
        else if(std::string_view(argv[1])=="--tails") tails(false);
        else if(std::string_view(argv[1])=="--weak") tails(true);
        else if(std::string_view(argv[1])=="--front") front(true);
        else if(std::string_view(argv[1])=="--fuel-room") fuelRoom(true);
        else bench();
        return 0;
    }
    sheetMaterials();
    shutters();
    // The wide fire trial expands horizontal extent within a fixed volume budget.
    reject([]{Field tooWide(Field::maxWidth+1,2);});
    reject([]{Field tooTall(2,Field::maxHeight+1);});
    reject([]{Field tooLarge(Field::maxWidth,7);});
    Field wide(Field::maxWidth,6);
    wide.step();
    check(wide.work.sleeping==Field::maxBlocks && wide.smoke.size()==18*18*2);
    Field many(12,2);
    auto source=trial(0).fires.front();
    for(int z=0;z<12;++z) for(int x=0;x<12;++x) {
        source.position={x+.25,.25,z+.25};
        many.fires.push_back(source);
    }
    many.step();
    check(many.generated.joules==144*21000*Field::dt);
    auto resume=Field::load(many.save());
    many.step(); resume.step(true);
    check(many.save()==resume.save());
    auto state=many.save();
    many.fires.push_back(source);
    reject([&]{many.step();});
    reject([&]{many.save();});
    many.fires.pop_back();
    check(many.save()==state);
    fuelRoom(false);
    sparseCases();
    multiscaleCases();
    localTopology();
    scheduler();
    front(false);
    double heat[8]{},tracer[8]{},up[8]{};
    for(int i=0;i<=7;++i) {
        auto a=trial(i);
        run(a,400);
        report(a);
        auto bytes=a.save();
        auto restored=Field::load(bytes);
        check(restored.save()==bytes);
        auto p=a.at(a.fires[0].position);
        heat[i]=p.degrees; tracer[i]=p.smoke; up[i]=lift(a);
        if(i==0) check(a.refinements && a.cells.size()<1728 && a.at({3.25,2.75,3.25}).degrees>20);
        if(i==3) {
            check(a.exported.smoke==0 && a.at({4.25,1.25,3.25}).smoke==0 && a.inventory().joules>0);
            double walls=0;
            for(auto &wall:a.sheets) walls+=wall.owner.budget().stored;
            check(walls>100 && a.smoke.size()<a.cells.size());
        }
        restored.step();a.step();
        check(a.save()==restored.save());
    }
    check(heat[3]>heat[2] && heat[2]>heat[0] && tracer[3]>tracer[0]);
    check(up[6]>.2 && std::abs(up[7])<up[6]*.1);
    auto a=trial(5);
    a.wind=.6;
    run(a,200);
    std::cout<<"Wind "<<crossflow(a);
    check(crossflow(a)>.15);
    a.wind=-.6;
    run(a,200);
    std::cout<<" reverse "<<crossflow(a)<<std::endl;
    check(crossflow(a)<-.15);
    auto sealed=trial(3);
    run(sealed,6000);
    report(sealed);
    auto p=sealed.fires.front().position;
    check(sealed.at(p).oxygen<.18 && !sealed.exported.smoke);
    // Heat can conduct all the way through a sealed timber sheet while
    // tracer remains trapped. No direct exchange through the thin wall.
    auto back=sealed.at({4.25,1.25,3.25});
    std::cout<<"Cold side air "<<back.degrees<<std::endl;
    check(back.degrees>Field::ambient && back.smoke==0);
    auto before=sealed.inventory();
    std::vector<std::optional<Box>> free(sealed.sheets.size());
    sealed.layout(free);
    check(sealed.inventory().joules==before.joules && sealed.inventory().oxygen==before.oxygen);
    run(sealed,1000);
    report(sealed);
    check(sealed.at(p).oxygen>.19 && sealed.exported.smoke>0);
    auto old=sealed.save();
    free[0]=free[1]=plate(2,1,3,0);
    reject([&]{sealed.layout(free);});
    free[0]->lo.x+=.001;
    reject([&]{sealed.layout(free);});
    check(old==sealed.save());
    auto quiet=trial(1);
    quiet.fires.clear();
    quiet.step();
    check(quiet.cells.size()>216);
    quiet.layout(std::vector<std::optional<Box>>(quiet.sheets.size()));
    run(quiet,10);
    check(quiet.merges && quiet.cells.size()==216 && !quiet.residual().joules);
    // Uniform wind through one coarse/fine interface must split into
    // four equal patches. Injecting a zero-power ignition requests detail
    // without changing any inventory.
    Field mixed;
    mixed.fires.push_back({{3.25,1.25,3.25},{.145,.18,21000,.065,.0012},0,true});
    mixed.fires[0].fuel=1;
    mixed.fires[0].model.full=.4;
    mixed.fires[0].model.cutoff=.3;
    mixed.wind=.5;
    mixed.step();
    int pieces=0;
    for(auto link:mixed.links) if(link.b>=0 && link.axis==0 &&
        mixed.cells[link.a].size==1 && mixed.cells[link.b].size==.5) {
        check(link.area==.25 && std::abs(link.rate-.125)<1e-10);
        ++pieces;
    }
    check(pieces==4);
    for(auto &cell:mixed.cells) {
        auto r=mixed.read(cell);
        check(std::abs(r.density-1)<1e-10 && std::abs(r.oxygen-Field::oxygen)<1e-10);
    }
    auto none=trial(0);
    none.fires[0].position.x=-1;
    reject([&]{none.step();});
    check(none.ticks==0 && none.cells.size()==216);
}
