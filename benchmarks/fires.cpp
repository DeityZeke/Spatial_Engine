#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace spatial;
using Clock=std::chrono::steady_clock;
namespace {
constexpr int width=72, height=6, steps=400;
bool sparse=false,profile=false,multi=false,packed=false;
constexpr double fuel=18e6;
constexpr Combustion model{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))};
struct Grid {int cols,rows;};
constexpr Grid grids[]={{0,0},{1,1},{5,2},{5,4},{10,5},{10,10},{12,12}};
void require(bool ok) {
    if(!ok) throw std::runtime_error("Fire benchmark invariant failed");
}
double elapsed(Clock::time_point t) {
    return std::chrono::duration<double,std::milli>(Clock::now()-t).count();
}
void edit() {
    std::cout<<"side,mode,repeat,pages,leaves,refine_ms,step_ms,emit_ms,contribution_ms,rebuilt_pages,kept_pages,rebuilt_faces,kept_faces,built_rows,kept_rows,tracked_B\n";
    // Inhibited burners request source detail but cannot disturb uniform
    // gas. Wind keeps pressure rows populated even for distant pages.
    for(int side:{2,4,8,11}) {
        AirField base(12*side,4,AirField::Resolution::multiscale);
        base.wind=.5;
        auto inhibited=model;
        inhibited.cutoff=.3;inhibited.full=.4;
        for(int z=0;z<side;++z) for(int x=0;x<side;++x)
            base.fires.push_back({{5.25+12*x,1.25,5.25+12*z},inhibited,fuel,true});
        base.step();
        require(base.generated.joules==0 && base.maintenance.builtRows==base.cells.size());
        base.fires.push_back({{6.25,1.25,6.25},inhibited,fuel,true});
        save::Bytes reference;
        for(int repeat=0;repeat<=15;++repeat) for(int j=0;j<2;++j) {
            auto a=base;
            a.incremental=bool(j^(repeat&1));
            a.maintenance={};
            a.maintenance.profile=true;
            AirField::Timings cost;
            auto start=Clock::now();
            a.step(false,&cost);
            double duration=elapsed(start);
            auto m=a.maintenance;
            require(!a.generated.joules && a.cells.size()==base.cells.size()+7 && !cost.residency);
            require(m.builtRows+m.keptRows==a.cells.size() && m.rebuiltFaces+m.keptFaces==a.links.size());
            if(a.incremental) require(m.rebuiltPages==5 && m.keptRows && m.keptFaces);
            else require(!m.keptPages && !m.keptRows && !m.keptFaces);
            if(reference.empty()) reference=a.save();
            else require(reference==a.save());
            if(!repeat) continue;
            std::cout<<side<<','<<(a.incremental?"local":"packed")<<','<<repeat<<','<<a.pages.size()<<','
                <<a.cells.size()<<','<<cost.refine<<','<<duration<<','<<m.faceMs<<','<<m.contributionMs<<','<<m.rebuiltPages<<','<<m.keptPages<<','
                <<m.rebuiltFaces<<','<<m.keptFaces<<','<<m.builtRows<<','<<m.keptRows<<','<<a.bytes()<<std::endl;
        }
    }
}
// Directly matched inputs across a shared grid, two independent grids
// and (at selected endpoints) a fixed half-metre grid.
template<class Field>
void population(Field &a,std::string_view method,std::string_view source,Grid grid,int spacing,int repeat,bool breakdown=false) {
    constexpr bool split=std::is_same_v<Field,IndependentAir>;
    constexpr bool fixed=std::is_same_v<Field,AirField>;
    auto &burners=[&]() -> std::vector<Burner> & {
        if constexpr(split) return a.burners();
        else return a.fires;
    }();
    auto position=[&](int x,int z) {
        return Vec{(width-(grid.cols-1)*spacing)/2+.25+x*spacing,.25,
                   (width-(grid.rows-1)*spacing)/2+.25+z*spacing};
    };
    auto fire=source=="legacy"?Burner{{},model,fuel,true}:
              FuelCharge{}.burner({},1,source=="wood"?.00125:1./3600);
    int count=grid.cols*grid.rows;
    for(int z=0;z<grid.rows;++z) for(int x=0;x<grid.cols;++x) {
        fire.position=position(x,z);
        burners.push_back(fire);
    }
    std::array<double,steps> times;
    std::array<IndependentAir::Profile,100> lateCost{};
    double total=0,late=0;
    Gas worst{},out{},prod{};
    size_t cells=0,tracers=0,bytes=0,peak=0,half=0;
    int missed=0;
    for(int i=0;i<steps;++i) {
        auto t=Clock::now();
        if constexpr(split) {
            auto sample=breakdown && i>=steps-100?&lateCost[i-(steps-100)]:nullptr;
            a.step(IndependentAir::series(),sample);
        }
        else if constexpr(fixed) a.step(true);
        else a.step();
        times[i]=elapsed(t);
        total+=times[i];
        if(i>=steps-100) late+=times[i];
        missed+=times[i]>50;
        if constexpr(fixed) {out=a.exported;prod=a.generated;}
        else {out=a.exports();prod=a.production();}
        auto r=a.residual();
        worst.air=std::max(worst.air,std::abs(r.air));
        worst.oxygen=std::max(worst.oxygen,std::abs(r.oxygen));
        worst.smoke=std::max(worst.smoke,std::abs(r.smoke));
        worst.joules=std::max(worst.joules,std::abs(r.joules));
        double used=0;
        for(auto &b:burners) used+=fire.fuel-b.fuel;
        require(std::abs(used-prod.joules)<1e-4 && std::abs(r.joules)<1e-4 &&
                std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-7);
        if(i%10 && i+1!=steps) continue;
        if constexpr(split) {
            auto s=a.stats();
            cells=s.air.cells;half=s.air.levels[0];tracers=s.smoke.cells;
            bytes=s.air.bytes+s.smoke.bytes+s.mapBytes-s.sharedBytes;
        } else if constexpr(fixed) {
            cells=half=a.cells.size();tracers=a.smoke.size();bytes=a.bytes();
        } else {
            auto s=a.stats();cells=tracers=s.cells;half=s.levels[0];bytes=s.bytes;
        }
        peak=std::max(peak,bytes);
    }
    if(source!="legacy") {
        auto u=FuelCharge{}.use(prod.joules);
        require(std::abs(u.sootKg*1000-prod.smoke)<1e-6 &&
                std::abs(u.oxygenKg+FuelCharge::oxygenKgPerM3*prod.oxygen)<1e-6);
    }
    if(breakdown) {
        // Rank complete steps before grouping. Report uninstrumented work
        // such as object destruction separately from solver stages.
        std::array<int,100> order;
        for(int i=0;i<100;++i) order[i]=i;
        auto ms=[&](int i){return times[steps-100+i];};
        std::sort(order.begin(),order.end(),[&](int i,int j){return ms(i)<ms(j);});
        for(int begin:{0,90}) {
            auto n=begin?10:90;
            IndependentAir::Profile sum{};
            double totalMs=0;
            for(int j=begin;j<begin+n;++j) {
                auto p=lateCost[order[j]];
                totalMs+=ms(order[j]);
                sum.air+=p.air;sum.adapt+=p.adapt;sum.mapping+=p.mapping;
                sum.transfer+=p.transfer;sum.publication+=p.publication;
                sum.builtRanges+=p.builtRanges;sum.reusedRanges+=p.reusedRanges;
            }
            double other=totalMs-sum.air-sum.adapt-sum.mapping-sum.transfer-sum.publication;
            std::cout<<source<<','<<count<<','<<spacing<<','<<n<<','<<totalMs/n<<','<<sum.air/n<<','
                     <<sum.adapt/n<<','<<sum.mapping/n<<','<<sum.transfer/n<<','<<sum.publication/n
                     <<','<<other/n<<','<<sum.builtRanges<<','<<sum.reusedRanges<<','<<missed<<','
                     <<a.inventory().joules<<','<<a.inventory().smoke<<std::endl;
        }
        return;
    }
    std::sort(times.begin(),times.end());
    double temp=0,tracer=0,oxygen=AirField::oxygen,gap=0;
    int pairs=0,warm=0;
    for(auto &b:burners) {
        auto r=a.at(b.position);
        temp+=r.degrees;tracer+=r.smoke;oxygen=std::min(oxygen,r.oxygen);
    }
    auto between=[&](Vec p) {
        p.y=1.25;
        auto x=a.at(p).degrees;
        gap+=x;warm+=x>=AirField::ambient+5;++pairs;
    };
    for(int z=0;z<grid.rows;++z) for(int x=0;x<grid.cols;++x) {
        auto p=position(x,z);
        if(x+1<grid.cols) between(p+Vec{spacing*.5,0,0});
        if(z+1<grid.rows) between(p+Vec{0,0,spacing*.5});
    }
    if(!repeat) return;
    auto g=a.inventory();
    std::cout<<method<<','<<source<<','<<repeat<<','<<count<<','<<spacing<<','<<total/steps<<','
             <<late/100<<','<<times[395]<<','<<times.back()<<','<<missed<<','<<cells<<','<<half<<','
             <<tracers<<','<<bytes<<','<<peak<<','<<prod.joules<<','<<g.joules<<','<<out.joules<<','
             <<g.smoke<<','<<out.smoke<<','<<temp/std::max(1,count)<<','<<oxygen<<','
             <<tracer/std::max(1,count)<<','<<gap/std::max(1,pairs)<<','<<warm<<','<<pairs<<','
             <<worst.joules<<','<<worst.air<<','<<worst.oxygen<<','<<worst.smoke<<std::endl;
}
void compare(std::string_view method,std::string_view source) {
    require(source=="legacy" || source=="wood" || source=="small");
    require(method=="series" || method=="coupled" || method=="fine");
    std::cout<<std::setprecision(13)
        <<"method,source,repeat,fires,spacing_m,mean_ms,last_100_ms,p99_ms,max_ms,over50,air_cells,air_half,tracer_cells,bytes,peak_sampled_bytes,generated_J,stored_J,export_J,stored_tracer,export_tracer,mean_C,min_oxygen,mean_tracer,gap_C,warm,pairs,max_J_error,max_air_error,max_oxygen_error,max_tracer_error\n";
    IndependentAir warm(width,height);
    population(warm,"series",source,{1,1},6,0);
    for(int i=1;i<=(method=="series"?3:1);++i) for(int d:{6,1}) for(auto grid:grids) {
        if(d==1 && grid.cols<=1) continue;
        if(method=="fine") {
            if(grid.cols!=12) continue;
            AirField a(width,height,AirField::Resolution::fine);
            population(a,method,source,grid,d,i);
        } else if(method=="coupled") {
            CondensedAir a(width,height);
            population(a,method,source,grid,d,i);
        } else {
            IndependentAir a(width,height);
            population(a,method,source,grid,d,i);
        }
    }
}
void run(Grid grid,int spacing,int repeat,std::ostream *maps) {
    auto start=Clock::now();
    AirField a(width,height,multi?AirField::Resolution::multiscale:sparse?AirField::Resolution::sparse:AirField::Resolution::adaptive);
    a.incremental=!packed;
    int count=grid.cols*grid.rows;
    // Use the same quarter-metre phase for every burner, centred within
    // half a fine cell. Only the distance between neighbouring fires varies.
    auto position=[&](int x,int z) {
        return Vec{(width-(grid.cols-1)*spacing)/2+.25+x*spacing,.25,
                   (width-(grid.rows-1)*spacing)/2+.25+z*spacing};
    };
    a.fires.reserve(count);
    for(int z=0;z<grid.rows;++z) for(int x=0;x<grid.cols;++x)
        a.fires.push_back({position(x,z),model,fuel,true});
    double setup=elapsed(start);
    AirField::Timings cost;
    Gas drift{};
    std::vector<double> times;
    double total=0,late=0,power=0,regrid=0;
    size_t peakBytes=a.bytes(),peakLeaves=0;
    int missed=0,changes=0;
    for(int i=0;i<steps;++i) {
        auto before=a.generated.joules;
        auto builds=a.graphBuilds;
        auto t=Clock::now();
        a.step(false,profile?&cost:nullptr);
        double ms=elapsed(t);
        times.push_back(ms);
        total+=ms;
        missed+=ms>1000*AirField::dt;
        if(i>=steps-100) late+=ms;
        if(builds!=a.graphBuilds) {regrid+=ms; ++changes;}
        peakBytes=std::max(peakBytes,a.bytes());
        peakLeaves=std::max(peakLeaves,a.cells.size());
        power=(a.generated.joules-before)/AirField::dt;
        // Independent fuel accounting and full balances outside the timer.
        auto r=a.residual();
        double used=0;
        for(auto &f:a.fires) used+=fuel-f.fuel;
        require(std::abs(used-a.generated.joules)<1e-4 && std::abs(r.joules)<1e-4 &&
                std::abs(r.air)<1e-6 && std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-7);
        drift.air=std::max(drift.air,std::abs(r.air));
        drift.oxygen=std::max(drift.oxygen,std::abs(r.oxygen));
        drift.smoke=std::max(drift.smoke,std::abs(r.smoke));
        drift.joules=std::max(drift.joules,std::abs(r.joules));
    }
    std::sort(times.begin(),times.end());
    double source=0,hottest=AirField::ambient,minO2=AirField::oxygen,smoke=0;
    for(auto &f:a.fires) {
        auto r=a.at(f.position);
        source+=r.degrees;
        hottest=std::max(hottest,r.degrees);
        minO2=std::min(minO2,r.oxygen);
        smoke+=r.smoke;
    }
    // Sample once halfway along every horizontal or vertical grid edge.
    // Both pitches land on fine cell centres. Use the same heights in both runs.
    int pairs=0,warm=0;
    double gap=0,floor=0,high=0;
    auto midpoint=[&](Vec p) {
        floor+=a.at(p).degrees;
        p.y=1.25;
        auto t=a.at(p).degrees;
        gap+=t;
        warm+=t>=AirField::ambient+5;
        p.y=3.25;
        high+=a.at(p).degrees;
        ++pairs;
    };
    for(int z=0;z<grid.rows;++z) for(int x=0;x<grid.cols;++x) {
        auto p=position(x,z);
        if(x+1<grid.cols) midpoint(p+Vec{spacing*.5,0,0});
        if(z+1<grid.rows) midpoint(p+Vec{0,0,spacing*.5});
    }
    require(pairs==2*count-grid.cols-grid.rows);
    if(!repeat) return;
    std::cout<<repeat<<','<<count<<','<<grid.cols<<','<<grid.rows<<','<<spacing<<','<<setup<<','
        <<total/steps<<','<<times[199]<<','<<times[379]<<','<<times[395]<<','<<times.back()<<','
        <<late/100<<','<<missed<<','<<changes<<','<<(changes?regrid/changes:0)<<','
        <<a.cells.size()<<','<<peakLeaves<<','<<a.links.size()<<','<<a.smoke.size()<<','
        <<a.work.sleeping<<','<<a.bytes()<<','<<peakBytes<<','<<power*.001<<','<<a.generated.joules<<','
        <<(count?source/count:0)<<','<<hottest<<','<<minO2*100<<','<<(count?smoke/count:0)<<','
        <<pairs<<','<<(pairs?floor/pairs:0)<<','<<(pairs?gap/pairs:0)<<','<<(pairs?high/pairs:0)<<','
        <<warm<<','<<a.inventory().smoke<<','<<a.exported.smoke<<','<<drift.air<<','<<drift.oxygen<<','
        <<drift.smoke<<','<<drift.joules;
    if(sparse) std::cout<<','<<a.pages.size()<<','<<a.blocks.size()<<','<<a.heat.all().records<<','
        <<a.heat.nodes()<<','<<a.pageChanges<<','<<a.work.skippedFaces<<','<<a.peakScratch<<','
        <<a.refinements<<','<<a.merges;
    if(multi) {
        auto m=a.maintenance;
        std::cout<<','<<a.coarseCells()<<','<<a.coarsened<<','<<a.expanded
            <<','<<m.rebuiltPages<<','<<m.keptPages<<','<<m.rebuiltFaces<<','<<m.keptFaces
            <<','<<m.builtRows<<','<<m.keptRows;
    }
    if(profile) std::cout<<','<<cost.schedule/steps<<','<<cost.residency/steps<<','<<cost.refine/steps
        <<','<<cost.pressure/steps<<','<<cost.exchange/steps<<','<<cost.summary/steps;
    std::cout<<std::endl;
    if(maps && count>1 && repeat==1) {
        for(double y:{.25,1.25,3.25}) {
            *maps<<count<<' '<<spacing<<' '<<y;
            for(int z=0;z<2*width;++z) for(int x=0;x<2*width;++x)
                *maps<<' '<<a.at({.25+.5*x,y,.25+.5*z}).degrees;
            *maps<<'\n';
        }
        require(bool(*maps));
    }
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--series-cost") {
        std::cout<<std::setprecision(13)
            <<"source,fires,spacing_m,rank_group_size,mean_ms,air_ms,smoke_adapt_ms,map_ms,transfer_ms,publish_ms,other_ms,built_ranges,reused_ranges,run_over50,stored_J,stored_tracer\n";
        for(auto source:{"legacy","wood","small"}) for(int d:{6,1}) {
            IndependentAir a(width,height);
            population(a,"series",source,{12,12},d,1,true);
        }
        return 0;
    }
    if(argc==4 && std::string_view(argv[1])=="--compare") {compare(argv[2],argv[3]);return 0;}
    if(argc==2 && std::string_view(argv[1])=="--edit") {edit();return 0;}
    if(argc>1 && std::string_view(argv[1])=="--packed") {packed=multi=sparse=true;--argc;++argv;}
    else if(argc>1 && std::string_view(argv[1])=="--multi") {multi=sparse=true;--argc;++argv;}
    else if(argc>1 && std::string_view(argv[1])=="--sparse") {sparse=true;--argc;++argv;}
    profile=argc==2 && std::string_view(argv[1])=="--profile";
    if(profile) --argc;
    if(argc>2) {std::cerr<<"Usage: fire_bench [--sparse | --multi | --packed | --edit] [slice-output.txt | --spacing | --profile]\n";return 1;}
    bool sweep=argc==2 && std::string_view(argv[1])=="--spacing";
    std::ofstream slices;
    if(argc==2 && !sweep) {slices.open(argv[1]);require(bool(slices));}
    std::cout<<std::setprecision(10)
        <<"repeat,fires,cols,rows,spacing_m,setup_ms,mean_ms,p50_ms,p95_ms,p99_ms,max_ms,"
          "last_100_mean_ms,steps_over_50ms,regrids,regrid_mean_ms,leaves,peak_leaves,faces,tracers,"
          "sleeping,tracked_B,peak_tracked_B,final_kW,generated_J,source_mean_C,source_max_C,"
          "source_min_O2_pct,source_mean_smoke,pairs,gap_025_C,gap_125_C,gap_325_C,warm_gaps_125,"
          "stored_smoke,exported_smoke,max_air_error,max_O2_error,max_smoke_error,max_J_error";
    if(sparse) std::cout<<",pages,blocks,heat_records,summary_nodes,page_edits,skipped_faces,peak_solver_scratch_B,splits,merges";
    if(multi) std::cout<<",cells_2m,merges_2m,splits_2m,rebuilt_pages,kept_pages,rebuilt_faces,kept_faces,built_rows,kept_rows";
    if(profile) std::cout<<",schedule_ms,residency_ms,refine_ms,pressure_ms,exchange_ms,summary_ms";
    std::cout<<std::endl;
    run({1,1},6,0,nullptr);
    if(profile) {
        run({1,1},6,1,nullptr);
        run({12,12},1,1,nullptr);
        run({12,12},6,1,nullptr);
        return 0;
    }
    if(sweep) {
        for(int i=1;i<=3;++i) for(int d:{5,4,3,2}) run({10,10},d,i,nullptr);
        return 0;
    }
    for(int i=1;i<=3;++i) for(int d:{6,1}) for(auto grid:grids) {
        if(d==1 && grid.cols<=1) continue;
        run(grid,d,i,argc==2?&slices:nullptr);
    }
    if(argc==2) {slices.close();require(bool(slices));}
}
