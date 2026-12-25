#include "condensed_air.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace spatial;
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
static void require(bool ok) {if(!ok) throw std::runtime_error("History benchmark failed");}
static Vec site(int period,int side=0) {
    return {64.25+384*side,.25,96.25+16*(period%20)};
}
static void checkLedgers(Gas &worst,Gas r) {
    worst.air=std::max(worst.air,std::abs(r.air));
    worst.joules=std::max(worst.joules,std::abs(r.joules));
    worst.oxygen=std::max(worst.oxygen,std::abs(r.oxygen));
    worst.smoke=std::max(worst.smoke,std::abs(r.smoke));
    require(std::abs(r.joules)<.01 && std::abs(r.smoke)<1e-6 && std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6);
}
static std::vector<Burner> pairOfFires() {
    Burner b{{},{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))},90e6,true};
    return {b,b};
}
static void place(std::vector<Burner> &fires,int period) {
    for(int i=0;i<2;++i) {
        fires[i].position=period<0?Vec{64.25+384*i,.25,256.25}:site(period,i);
        fires[i].on=true;
    }
}
static fs::path path(const fs::path &dir,bool move,int minute) {
    return dir/((move?"move":"still")+std::to_string(minute)+".cha");
}
static void run(const fs::path &dir,bool move) {
    CondensedAir a(512,6);
    a.fires=pairOfFires();
    fs::create_directories(dir);
    std::cout<<std::setprecision(12)<<"minute,site,cells,half,unit,coarser,faces,bytes,mean_ms,p99_ms,max_ms,over50,generated_J,stored_J,export_J,air_delta,oxygen_delta,smoke,export_smoke,max_residual_J,max_residual_air,max_residual_oxygen,max_residual_smoke,source_C,origin_C,incoming_C,incoming_smoke\n";
    for(int minute=1;minute<=(move?63:60);++minute) {
        int period=move?(minute-1)/3:-1;
        if(minute%3==1) place(a.fires,period);
        auto incoming=a.at(a.fires[0].position);
        std::vector<double> times;
        times.reserve(1200);
        double total=0;
        Gas worst{};
        int slow=0;
        for(int tick=1;tick<=1200;++tick) {
            if(move && minute%3==0 && minute<63 && tick==1200)
                for(auto &f:a.fires) f.on=false;
            auto t=Clock::now();
            a.step();
            double ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
            times.push_back(ms);total+=ms;slow+=ms>50;
            checkLedgers(worst,a.residual());
        }
        auto s=a.stats();auto g=a.inventory();
        auto data=a.save();
        std::ofstream file(path(dir,move,minute),std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()),data.size());
        file.close();require(bool(file));
        std::sort(times.begin(),times.end());
        std::cout<<minute<<','<<period<<','<<s.cells<<','<<s.levels[0]<<','<<s.levels[1]<<','
                 <<s.cells-s.levels[0]-s.levels[1]<<','<<s.faces<<','<<s.bytes<<','<<total/1200<<','
                 <<times[1187]<<','<<times.back()<<','<<slow<<','<<a.production().joules<<','<<g.joules<<','
                 <<a.exports().joules<<','<<g.air<<','<<g.oxygen<<','<<g.smoke<<','<<a.exports().smoke<<','
                 <<worst.joules<<','<<worst.air<<','<<worst.oxygen<<','<<worst.smoke<<','
                 <<a.at(a.fires[0].position).degrees<<','<<a.at(move?site(0):a.fires[0].position).degrees
                 <<','<<incoming.degrees<<','<<incoming.smoke<<std::endl;
    }
}
static save::Bytes checkpoint(const fs::path &dir,bool move,int minute) {
    return save::read(path(dir,move,minute),save::Budget::largeField);
}
// Replay whole minutes including scheduled moves and shutdowns. Also works
// with CHA1 files emitted by the pre-patch R8h solver.
static void verify(const fs::path &dir,bool move,int minute) {
    auto a=CondensedAir::load(checkpoint(dir,move,minute));
    if(move && minute%3==0) place(a.fires,minute/3);
    int changed=0;
    size_t faces=0,kept=0;
    auto start=Clock::now();
    for(int i=0;i<1200;++i) {
        if(move && minute%3==2 && minute<62 && i==1199)
            for(auto &f:a.fires) f.on=false;
        a.step();
        auto b=a.maintenance();
        changed+=b.patches!=0;
        faces+=b.faces;kept+=b.retainedFaces;
    }
    double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count()/1200;
    require(a.save()==checkpoint(dir,move,minute+1));
    std::cout<<(move?"move":"still")<<','<<minute+1<<','<<changed<<','<<faces<<','<<kept<<','
             <<a.stats().bytes<<','<<ms<<std::endl;
}
struct Census {
    size_t cells{},fine{},unit{},held{},source{},release{},front{},limited{},alone[4]{},needed[4]{},joint{},structural{};
    void add(const CondensedAir::Retention &r) {
        ++cells;fine+=r.level==0;unit+=r.level==1;
        held+=r.blocked;source+=r.source;
        release+=r.hysteresis;front+=r.front;limited+=r.oneLevel;
        structural+=r.structural;
        joint+=r.blocked && !r.source && !r.sufficient && !r.structural;
        for(int i=0;i<4;++i) {
            alone[i]+=(r.sufficient>>i)&1;
            needed[i]+=(r.necessary>>i)&1;
        }
    }
    void print(bool move,int minute,int siteIndex,FieldReading probe) const {
        std::cout<<(move?"move":"still")<<','<<minute<<','<<siteIndex<<','<<cells<<','<<fine<<','<<unit
                 <<','<<held<<','<<source<<','<<release<<','<<front<<','<<limited;
        for(auto v:alone) std::cout<<','<<v;
        for(auto v:needed) std::cout<<','<<v;
        std::cout<<','<<joint<<','<<structural<<','<<probe.degrees<<','<<probe.smoke<<'\n';
    }
};
static void report(const fs::path &dir,bool move,int minute) {
    auto a=CondensedAir::load(checkpoint(dir,move,minute));
    Census total,sites[20]{};
    for(auto &r:a.retention()) {
        total.add(r);
        Vec p=r.lo+r.span*.5;
        // Half-open 16 x 16 m footprints around both burners at each
        // stop. Count cells by centre, never duplicate a coarse cell.
        if(move && ((p.x>=56 && p.x<72) || (p.x>=440 && p.x<456)) && p.z>=88 && p.z<408)
            sites[int((p.z-88)/16)].add(r);
    }
    total.print(move,minute,-1,a.at(a.fires[0].position));
    if(move) for(int i=0;i<20 && i*3<minute;++i) sites[i].print(move,minute,i,a.at(site(i)));
}
static void probe(const fs::path &dir,int minute) {
    auto snapshot=CondensedAir::load(checkpoint(dir,true,minute));
    snapshot.step();
    auto extra=snapshot.fires[0];
    extra.on=true;
    extra.position={16.25,.25,16.25};
    Vec far=site((minute-1)/3,1),adjacent=far+Vec{-1,0,0};
    auto face=snapshot.interfaceBetween(far,adjacent);
    require(face!=nullptr);
    auto original=snapshot.save();
    std::vector<double> times[2];
    CondensedAir::Build b;
    for(int trial=0;trial<11;++trial) {
        save::Bytes expected;
        for(int k=0;k<2;++k) {
            bool local=(k+trial)%2;
            auto a=snapshot;
            a.fires.push_back(extra);
            auto t=Clock::now();
            a.step(local);
            double ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
            times[local].push_back(ms);
            if(local) {
                b=a.maintenance();
                require(b.retained && b.retained<b.patches && b.retainedFaces && b.retainedFaces<b.faces);
                require(snapshot.topologyAt(far)==a.topologyAt(far) && face==a.interfaceBetween(far,adjacent));
            } else require(!a.maintenance().retained && !a.maintenance().retainedFaces);
            if(!k) expected=a.save();
            else require(expected==a.save());
        }
    }
    require(original==snapshot.save());
    for(auto &v:times) std::sort(v.begin(),v.end());
    std::cout<<minute<<','<<b.patches<<','<<b.retained<<','<<b.faces<<','<<b.retainedFaces
             <<','<<times[0][5]<<','<<times[1][5]<<std::endl;
}
static void overlap(const fs::path &dir,int minute) {
    auto off=CondensedAir::load(checkpoint(dir,true,minute));
    auto both=off;
    place(both.fires,minute/3);
    CondensedAir fresh(512,6);
    fresh.fires=both.fires;
    auto p=fresh.fires.front().position;
    for(int i=0;i<=100;++i) {
        if(i==0 || i==1 || i==100) {
            std::cout<<minute<<','<<i;
            for(auto field:{&off,&fresh,&both}) {
                auto r=field->at(p);
                std::cout<<','<<r.degrees<<','<<r.smoke<<','<<field->inventory().joules;
            }
            std::cout<<std::endl;
        }
        if(i==100) break;
        for(auto field:{&off,&fresh,&both}) {
            field->step();
            auto r=field->residual();
            require(std::abs(r.joules)<.01 && std::abs(r.smoke)<1e-6 &&
                    std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6);
        }
        if(i==0) {
            require(both.at(p).smoke>fresh.at(p).smoke && both.at(p).degrees>fresh.at(p).degrees);
            // Different partitions can also change boundary export.
            auto total=[](const CondensedAir &a){return a.inventory().joules+a.exports().joules;};
            require(std::abs(total(both)-total(off)-total(fresh))<.01);
        }
    }
}
static void profile(const fs::path &dir,bool move,int minute) {
    auto start=CondensedAir::load(checkpoint(dir,move,minute));
    if(move && minute%3==0) place(start.fires,minute/3);
    save::Bytes expected;
    for(bool reuse:{false,true}) {
        auto a=start;
        CondensedAir::Profile sum;
        int changes=0;
        auto begin=Clock::now();
        for(int i=0;i<100;++i) {
            CondensedAir::Profile p;
            a.step(reuse,&p);
            changes+=a.maintenance().patches!=0;
            sum.scratch+=p.scratch;sum.adapt+=p.adapt;sum.graph+=p.graph;
            sum.remap+=p.remap;sum.solve+=p.solve;sum.publish+=p.publish;
        }
        double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        if(reuse) require(a.save()==expected);
        else expected=a.save();
        std::cout<<(move?"move":"still")<<','<<minute<<','<<reuse<<','<<changes<<','<<a.stats().bytes
                 <<','<<sum.scratch/100<<','<<sum.adapt/100<<','<<sum.graph/100<<','<<sum.remap/100
                 <<','<<sum.solve/100<<','<<sum.publish/100<<','<<elapsed/100<<std::endl;
    }
}
// Same initial fuel, schedule and domain as the coupled history driver.
// Compare against the corresponding coupled checkpoints outside the timer.
static void independent(const fs::path &dir,bool move) {
    IndependentAir a(512,6);
    a.burners()=pairOfFires();
    std::cout<<"minute,air_cells,air_half,air_records,air_bytes,smoke_cells,smoke_half,smoke_records,smoke_bytes,map_bytes,air_finer,smoke_finer,internal,divided,limited,mean_ms,p99_ms,max_ms,over50,air_ms,smoke_adapt_ms,map_ms,smoke_transfer_ms,smoke_publish_ms,stored_J,export_J,air_delta,oxygen_delta,smoke,export_smoke,max_residual_J,max_residual_air,max_residual_oxygen,max_residual_smoke,source_C,source_smoke,origin_C,origin_smoke,max_probe_K,max_probe_oxygen,max_probe_density,max_probe_smoke,export_diff_J,export_diff_smoke,generated_J,generated_smoke\n";
    for(int minute=1;minute<=(move?63:60);++minute) {
        if(minute%3==1) place(a.burners(),move?(minute-1)/3:-1);
        IndependentAir::Profile totals{};
        double total=0;
        int slow=0;
        Gas worst{};
        std::array<double,1200> times;
        for(int tick=1;tick<=1200;++tick) {
            if(move && minute%3==0 && minute<63 && tick==1200)
                for(auto &b:a.burners()) b.on=false;
            IndependentAir::Profile p;
            auto t=Clock::now();
            a.step(&p);
            double ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
            times[tick-1]=ms;total+=ms;slow+=ms>50;
            totals.air+=p.air;totals.adapt+=p.adapt;totals.mapping+=p.mapping;
            totals.transfer+=p.transfer;totals.publication+=p.publication;totals.limited+=p.limited;
            checkLedgers(worst,a.residual());
        }
        auto ref=CondensedAir::load(checkpoint(dir,move,minute));
        require(ref.production()==a.production());
        double temp=0,oxygen=0,density=0,smoke=0;
        for(int k=0;k<20;++k) for(int side=0;side<2;++side)
            for(auto d:{Vec{},Vec{0,3,0},Vec{0,5,0},Vec{2,0,0},Vec{4,0,0},Vec{8,0,0}}) {
                Vec p=site(k,side)+d;
                auto u=a.at(p),v=ref.at(p);
                temp=std::max(temp,std::abs(u.degrees-v.degrees));
                oxygen=std::max(oxygen,std::abs(u.oxygen-v.oxygen));
                density=std::max(density,std::abs(u.density-v.density));
                smoke=std::max(smoke,std::abs(u.smoke-v.smoke));
            }
        std::sort(times.begin(),times.end());
        auto s=a.stats();auto g=a.inventory();
        auto source=a.at(a.burners()[0].position),origin=a.at(move?site(0):a.burners()[0].position);
        std::cout<<minute;
        for(auto &channel:{s.air,s.smoke})
            std::cout<<','<<channel.cells<<','<<channel.levels[0]<<','<<channel.records<<','<<channel.bytes;
        std::cout<<','<<s.mapBytes<<','<<s.airFiner<<','<<s.smokeFiner<<','<<s.internal<<','<<s.divided<<','
                 <<totals.limited<<','<<total/1200<<','<<times[1187]<<','<<times.back()<<','<<slow<<','
                 <<totals.air/1200<<','<<totals.adapt/1200<<','<<totals.mapping/1200<<','
                 <<totals.transfer/1200<<','<<totals.publication/1200<<','<<g.joules<<','<<a.exports().joules<<','
                 <<g.air<<','<<g.oxygen<<','<<g.smoke<<','<<a.exports().smoke<<','<<worst.joules<<','
                 <<worst.air<<','<<worst.oxygen<<','<<worst.smoke<<','<<source.degrees<<','<<source.smoke<<','
                 <<origin.degrees<<','<<origin.smoke<<','<<temp<<','<<oxygen<<','<<density<<','<<smoke<<','
                 <<a.exports().joules-ref.exports().joules<<','<<a.exports().smoke-ref.exports().smoke<<','
                 <<a.production().joules<<','<<a.production().smoke<<std::endl;
    }
}
static void splitReplay(const fs::path &dir,IndependentAir::Policy policy) {
    // Both continuations inherit the exact same minute-60 history.
    auto ref=CondensedAir::load(checkpoint(dir,true,60));
    place(ref.fires,20);
    auto a=IndependentAir::separate(ref);
    auto restart=a;
    std::cout<<"tick,site,air_edge,smoke_edge,air_cells,smoke_cells,ref_cells,smoke,ref_smoke,temperature,ref_temperature,smoke_export_diff,heat_export_diff,air_bytes,smoke_bytes,map_bytes\n";
    for(int tick=0;tick<=1200;++tick) {
        if(tick==0 || tick==1 || tick==11 || tick==51 || tick==100 || tick==400 || tick==1200) {
            auto stats=a.stats();
            auto coupled=ref.stats();
            for(int i=0;i<20;++i) {
                Vec p=site(i);
                auto u=a.at(p),v=ref.at(p);
                auto s=a.support(p);
                std::cout<<tick<<','<<i<<','<<s.air<<','<<s.smoke<<','<<stats.air.cells<<','
                         <<stats.smoke.cells<<','<<coupled.cells<<','<<u.smoke<<','<<v.smoke<<','
                         <<u.degrees<<','<<v.degrees<<','<<a.exports().smoke-ref.exports().smoke<<','
                         <<a.exports().joules-ref.exports().joules<<','<<stats.air.bytes<<','
                         <<stats.smoke.bytes<<','<<stats.mapBytes<<'\n';
            }
        }
        if(tick==1200) break;
        if(tick==23) restart=IndependentAir::load(a.save());
        ref.step();a.step(policy);
        auto r=a.residual();
        require(std::abs(r.joules)<.01 && std::abs(r.smoke)<1e-6 &&
                std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && a.production()==ref.production());
        if(tick>=23 && tick<123) restart.step(policy);
        if(tick==122) require(restart.save()==a.save());
    }
    require(ref.save()==checkpoint(dir,true,61));
}
// Arrival and export error at tick resolution. Neither long-run timer includes sampling.
static void arrival() {
    CondensedAir ref(512,6);
    ref.fires=pairOfFires();place(ref.fires,-1);
    auto a=IndependentAir::separate(ref);
    struct Reading {
        int arrival{},control{};
        double diff{},peak{},controlPeak{};
        void sample(int tick,double x,double y,double level) {
            if(!arrival && x>=level) arrival=tick;
            if(!control && y>=level) control=tick;
            diff=std::max(diff,std::abs(x-y));
            peak=std::max(peak,x);controlPeak=std::max(controlPeak,y);
        }
    };
    Reading r[9];
    Vec offsets[]={{},{0,3,0},{0,5,0},{2,0,0},{4,0,0},{8,0,0},{16,0,0},{32,0,0}};
    for(int tick=1;tick<=1200;++tick) {
        ref.step();a.step();
        for(int i=0;i<8;++i) {
            Vec p=ref.fires[0].position+offsets[i];
            r[i].sample(tick,a.at(p).smoke,ref.at(p).smoke,1e-6);
        }
        r[8].sample(tick,a.exports().smoke,ref.exports().smoke,.001);
    }
    std::cout<<"probe,arrival,control_arrival,peak_diff,peak,control_peak\n";
    for(int i=0;i<9;++i) std::cout<<i<<','<<r[i].arrival<<','<<r[i].control<<','<<r[i].diff<<','
                                  <<r[i].peak<<','<<r[i].controlPeak<<'\n';
}
// Alternate order between repetitions. Exclude conversion and restore,
// include the first split and all transfer-plan construction.
static void pairs(const fs::path &dir) {
    std::cout<<"run,after_minute,rep,independent,mean_ms,air_cells,smoke_cells,bytes,export_J,export_smoke\n";
    for(int minute:{-59,59,60}) {
        bool move=minute>0;
        auto original=CondensedAir::load(checkpoint(dir,move,std::abs(minute)));
        if(minute==60) place(original.fires,20);
        save::Bytes expected[2];
        for(int rep=0;rep<4;++rep) {
            auto sample=[&](auto field,bool split) {
                auto begin=Clock::now();
                for(int i=0;i<100;++i) field.step();
                double ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count()/100;
                auto s=field.stats();
                size_t cells,tracer,bytes;
                if constexpr(std::is_same_v<decltype(field),IndependentAir>) {
                    cells=s.air.cells;tracer=s.smoke.cells;
                    bytes=s.air.bytes+s.smoke.bytes+s.mapBytes;
                } else {cells=s.cells;tracer=0;bytes=s.bytes;}
                if(!rep) expected[split]=field.save();
                else require(field.save()==expected[split]);
                std::cout<<(move?"move":"still")<<','<<std::abs(minute)<<','<<rep<<','<<split<<','
                         <<ms<<','<<cells<<','<<tracer<<','<<bytes<<','<<field.exports().joules<<','
                         <<field.exports().smoke<<std::endl;
            };
            for(int i=0;i<2;++i) {
                if((rep+i)%2) sample(IndependentAir::separate(original),true);
                else sample(original,false);
            }
        }
    }
}
// Same initial state and numerical policy. Only topology sharing and
// projection storage vary. Alternate execution order between repeats.
static void mapping(const fs::path &dir) {
    using I=IndependentAir;
    std::cout<<"run,minute,rep,mode,mean_ms,p99_ms,peak_ms,air_ms,adapt_ms,map_ms,transfer_ms,publish_ms,"
             <<"air_cells,smoke_cells,shared_patches,shared_bytes,map_bytes,total_bytes,built_ranges,reused_ranges,limited\n";
    for(int minute:{-59,59,60}) {
        auto original=CondensedAir::load(checkpoint(dir,minute>0,std::abs(minute)));
        if(minute==60) place(original.fires,20);
        auto initial=I::separate(original);
        save::Bytes expected;
        for(int rep=0;rep<4;++rep) for(int i=0;i<4;++i) {
            int mode=(i+rep)%4;
            auto a=initial;
            auto p=I::plume();
            p.shareTopology=mode!=0;
            p.mapping=mode==3?I::Mapping::local:mode==2?I::Mapping::direct:I::Mapping::cached;
            std::array<double,100> times;
            I::Profile sum;
            Gas worst{};
            double total=0;
            for(auto &ms:times) {
                I::Profile phase;
                auto start=Clock::now();
                a.step(p,&phase);
                ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                total+=ms;
                sum.air+=phase.air;sum.adapt+=phase.adapt;sum.mapping+=phase.mapping;
                sum.transfer+=phase.transfer;sum.publication+=phase.publication;
                sum.builtRanges+=phase.builtRanges;sum.reusedRanges+=phase.reusedRanges;
                sum.limited+=phase.limited;
                checkLedgers(worst,a.residual());
            }
            if(expected.empty()) expected=a.save();
            else require(a.save()==expected);
            auto s=a.stats();
            std::sort(times.begin(),times.end());
            const char *names[]={"cached","shared","direct","local"};
            std::cout<<(minute<0?"still":"move")<<','<<std::abs(minute)<<','<<rep<<','<<names[mode]<<','
                     <<total/100<<','<<times[98]<<','<<times[99]<<','<<sum.air/100<<','<<sum.adapt/100<<','
                     <<sum.mapping/100<<','<<sum.transfer/100<<','<<sum.publication/100<<','<<s.air.cells
                     <<','<<s.smoke.cells<<','<<s.sharedPatches<<','<<s.sharedBytes<<','<<s.mapBytes<<','
                     <<s.air.bytes+s.smoke.bytes+s.mapBytes-s.sharedBytes<<','<<sum.builtRanges<<','
                     <<sum.reusedRanges<<','<<sum.limited<<std::endl;
        }
    }
}
int main(int argc,char **argv) {
    require(argc>=2);
    std::string_view mode=argv[1];
    std::cout<<std::setprecision(14);
    if(mode=="mapping" && argc==3) mapping(argv[2]);
    else if(mode=="smoke-return" && argc==3) splitReplay(argv[2],{});
    else if(mode=="plume-return" && argc==3) splitReplay(argv[2],IndependentAir::plume());
    else if(mode=="smoke-arrival" && argc==2) arrival();
    else if(mode=="smoke-pairs" && argc==3) pairs(argv[2]);
    else if((mode=="smoke-move" || mode=="smoke-still") && argc==3) {
        independent(argv[2],mode=="smoke-move");
    } else if(mode=="report" && argc==3) {
        std::cout<<"run,minute,site,cells,half,unit,held,source,hysteresis,front,one_level,heat_alone,oxygen_alone,smoke_alone,density_alone,heat_needed,oxygen_needed,smoke_needed,density_needed,joint,structural,probe_C,probe_smoke\n";
        for(bool move:{false,true}) for(int i=1;i<=(move?63:60);++i)
            if(i<=6 || i%3==0) report(argv[2],move,i);
    } else if(mode=="profile" && argc==3) {
        std::cout<<"run,after_minute,reuse,changes,bytes,scratch_ms,adapt_ms,graph_ms,remap_ms,solve_ms,publish_ms,mean_ms\n";
        for(int i:{1,59}) profile(argv[2],false,i);
        for(int i=1;i<=60;++i)
            if(i%3==0 || i==17 || i==32 || i==59) profile(argv[2],true,i);
    } else if(mode=="probe" && argc==3) {
        std::cout<<"minute,patches,retained,faces,retained_faces,fresh_ms,reuse_ms\n";
        for(int i:{2,17,32,59}) probe(argv[2],i);
    } else if(mode=="overlap" && argc==3) {
        std::cout<<"minute,tick,off_C,off_smoke,off_J,fresh_C,fresh_smoke,fresh_J,both_C,both_smoke,both_J\n";
        for(int i:{3,60}) overlap(argv[2],i);
    } else if(argc==5 && (mode=="verify" || mode=="report")) {
        std::string_view runName=argv[3];
        require(runName=="move" || runName=="still");
        (mode=="verify"?verify:report)(argv[2],runName=="move",std::stoi(argv[4]));
    } else {
        require(argc==3 && (mode=="move" || mode=="still"));
        run(argv[2],mode=="move");
    }
}
