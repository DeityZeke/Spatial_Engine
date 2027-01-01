#include "basin_view.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace clearing;
using Clock=std::chrono::steady_clock;
using Recipe=formations::BasinSite::Recipe;
struct Sweep {
    double sum=0,square=0,max=0,slope=0,last=0;
    size_t count=0;
    void sample(double x,double z,const Strata &s,bool ordered=false) {
        double reference=formations::basin_detail::relief(x,z,false).ground;
        double h=s.column(x-96,z+672)->ground;
        double e=h-reference;
        sum+=e;
        square+=e*e;
        max=std::max(max,std::abs(e));
        if(count && ordered)slope+=std::abs(e-last);
        last=e;
        ++count;
    }
    void write(const char *name) const {
        std::cout<<name<<','<<count<<','<<sum/count<<','<<std::sqrt(square/count)<<','<<max<<','<<slope<<'\n';
    }
};
template<class F> double timeUs(F fn) {
    std::array<double,7> repeats;
    for(auto &u:repeats) {
        auto a=Clock::now();
        fn();
        u=std::chrono::duration<double,std::micro>(Clock::now()-a).count();
    }
    std::sort(repeats.begin(),repeats.end());
    return repeats[3];
}
void printProfiles(const Strata &s,std::string_view version) {
    // Follow the unsampled authoring lines, including points between
    // chart rows. Count artificial variation in the signed residual.
    for(bool branch:{false,true})for(int side:{-1,0,1}) {
        Sweep run;
        for(int j=(branch?-848:-1024);j<=(branch?-496:-608);++j) {
            double z=j/32.;
            double x=formations::basin_detail::eastMesa.fracture(z,branch)+side*(branch?2.61:1.94);
            run.sample(x,z,s,true);
        }
        std::cout<<version<<','<<(branch?"branch_":"main_");
        run.write(side<0?"west":side==0?"base":"east");
    }
    Sweep box,outer;
    for(int j=-34*16;j<=-14*16;++j)for(int i=17*16;i<=44*16;++i) {
        double x=i/16.,z=j/16.;
        box.sample(x,z,s);
        auto &m=formations::basin_detail::eastMesa;
        if(std::abs(x-m.fracture(z))>3 && std::abs(x-m.fracture(z,true))>4)
            outer.sample(x,z,s);
    }
    std::cout<<version<<',';
    box.write("rectangle");
    std::cout<<version<<',';
    outer.write("outside_bands");
}
void costs(Recipe recipe) {
    Terrain t(true,true,recipe);
    Walker w;
    t.visit(w,43);
    auto &s=t.basin()->regions[0];
    auto before=s.checkpoint();
    auto size=s.storageBytes()+t.basin()->regions[1].storageBytes();
    auto publish=[&]{
        unsigned bytes=0;
        packBasin(t,[&](unsigned,auto v){bytes+=unsigned(v.size_bytes());});
        t.dirtyBasin={};t.fullBasin=false;
        return bytes;
    };
    double build=timeUs([&]{
        formations::BasinSite fresh(t.world(),recipe);
        records::valid(fresh.regions[0].checkpoint()==before);
    });
    auto pack=timeUs([&]{t.fullBasin=true;records::valid(publish()>0);});
    auto clean=t.basinWords;
    auto retained=Strata::total(t.basin()->retained(0));
    std::array<double,31> cut,upload,undo;
    double stock=0;
    auto sample=[](auto f){
        auto a=Clock::now();f();
        return std::chrono::duration<double,std::micro>(Clock::now()-a).count();
    };
    for(unsigned i=0;i<cut.size();++i) {
        cut[i]=sample([&]{t.excavate(w);});
        stock=Strata::total(s.stock()).volume;
        records::valid(stock>0.);
        upload[i]=sample([&]{records::valid(publish()==324);});
        undo[i]=sample([&]{t.replace(w);});
        records::valid(publish()==324 && t.basinWords==clean);
    }
    auto median=[](auto &a){std::sort(a.begin(),a.end());return a[a.size()/2];};
    t.excavate(w);
    auto bytes=t.checkpoint(w);
    auto restore=timeUs([&]{
        Walker point;
        auto replay=Terrain::restore(bytes,point);
        records::valid(replay.checkpoint(point)==bytes);
    });
    std::cout<<unsigned(recipe)<<','<<size<<','<<clean.size()*4<<','<<retained.volume<<','<<build<<','<<pack
             <<','<<median(cut)<<','<<median(upload)<<','<<median(undo)<<','<<stock<<','<<bytes.size()<<','<<restore<<'\n';
}
}
int main(int argc,char **argv) {
    bool timing=argc==2 && std::string_view(argv[1])=="--cost";
    std::cout<<std::setprecision(12)<<(timing?
        "recipe,providers_B,projection_B,retained_A_m3,build_check_us,pack_us,pick_cut_us,repack_us,undo_us,cut_m3,save_B,restore_check_us\n":
        "recipe,track,samples,mean_error_m,rms_m,max_error_m,error_variation_m\n");
    if(timing) {
        for(auto recipe:{Recipe::vault,Recipe::fitted})costs(recipe);
        return 0;
    }
    Geology g;
    formations::BasinSite old(g,Recipe::vault),fitted(g,Recipe::fitted);
    printProfiles(old.regions[0],"original");
    // Isolate each change on precisely the same footprint and knot IDs.
    auto positions=fitted.regions[0].layout();
    auto splits=old.regions[0].layout();
    splits.warp=positions.warp;
    auto &w=splits.warp;
    for(size_t i=0;i<w.positions.size();++i)w.positions[i]=splits.x[w.x+i%w.width];
    printProfiles(Strata(std::move(splits)),"diagonals");
    positions.warp.reverse=false;
    positions.warp.diagonals.clear();
    printProfiles(Strata(std::move(positions)),"positions");
    printProfiles(fitted.regions[0],"fitted");
}
