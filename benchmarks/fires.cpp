#include "air_field.hpp"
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
