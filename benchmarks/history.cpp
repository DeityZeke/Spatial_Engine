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
static void place(CondensedAir &a,int period) {
    for(int i=0;i<2;++i) {
        a.fires[i].position=period<0?Vec{64.25+384*i,.25,256.25}:site(period,i);
        a.fires[i].on=true;
    }
}
static fs::path path(const fs::path &dir,bool move,int minute) {
    return dir/((move?"move":"still")+std::to_string(minute)+".cha");
}
static void run(const fs::path &dir,bool move) {
    CondensedAir a(512,6);
    Burner b{{},{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))},90e6,true};
    a.fires={b,b};
    fs::create_directories(dir);
    std::cout<<std::setprecision(12)<<"minute,site,cells,half,unit,coarser,faces,bytes,mean_ms,p99_ms,max_ms,over50,generated_J,stored_J,export_J,air_delta,oxygen_delta,smoke,export_smoke,max_residual_J,max_residual_air,max_residual_oxygen,max_residual_smoke,source_C,origin_C,incoming_C,incoming_smoke\n";
    for(int minute=1;minute<=(move?63:60);++minute) {
        int period=move?(minute-1)/3:-1;
        if(minute%3==1) place(a,period);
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
            auto r=a.residual();
            worst.air=std::max(worst.air,std::abs(r.air));
            worst.joules=std::max(worst.joules,std::abs(r.joules));
            worst.oxygen=std::max(worst.oxygen,std::abs(r.oxygen));
            worst.smoke=std::max(worst.smoke,std::abs(r.smoke));
            require(std::abs(r.joules)<.01 && std::abs(r.smoke)<1e-6 && std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6);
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
    if(move && minute%3==0) place(a,minute/3);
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
    place(both,minute/3);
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
    if(move && minute%3==0) place(start,minute/3);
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
int main(int argc,char **argv) {
    require(argc>=3);
    std::string_view mode=argv[1];
    std::cout<<std::setprecision(14);
    if(mode=="report" && argc==3) {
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
