#include "../examples/sculpt_draw.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
using namespace sculpt;
namespace {
struct Case {
    int count;
    bool boxes,cut;
};
void measure(Sample model,Case trial,int pass) {
    auto start=std::chrono::steady_clock::now();
    auto m=stats(model,trial.count,trial.boxes);
    double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    valid(norm(m.closure)<1e-8 && m.volume>0);
    // Untimed. Check the actual extraction against the independent
    // interpolant. Also measure departures from the authoring function
    // in field units. The latter is not a Euclidean distance bound.
    double mismatch=0,author=0;
    size_t n=0,probes=0;
    if(pass==0 && !trial.boxes) {
        auto verify=sweep(model,trial.count,false,[&](Triangle face) {
            if(n++%239)return;
            Vec p=(face.a+face.b+face.c)*(1./3);
            mismatch=std::max(mismatch,std::abs(value(model,p,trial.count)));
            author=std::max(author,std::abs(model.field(p)));
            probes++;
        });
        valid(mismatch<1e-10 && verify.volume==m.volume);
    }
    std::cout<<names[unsigned(model.form)]<<','<<(trial.boxes?"cubes":"facets")<<','<<trial.count<<','
             <<model.cut<<','<<pass<<','<<m.samples<<','<<m.cells<<','<<m.mixed<<','<<m.triangles<<','
             <<sizeof(model)<<','<<model.checkpoint().size()<<','<<m.scratch<<','<<m.triangles*sizeof(Triangle)<<','
             <<m.volume<<','<<m.volume*model.density()<<','<<m.centre().x<<','<<m.centre().y<<','<<m.centre().z<<','
             <<m.inertiaY(model.density())<<','<<norm(m.closure)<<','<<probes<<',';
    if(probes)std::cout<<mismatch;
    std::cout<<',';
    if(probes)std::cout<<author;
    std::cout<<','<<us<<'\n';
}
}
int main(int argc,char **argv) {
    if(argc==2) {
        // Optional output directory, separate from the timed sweeps.
        std::filesystem::path dir=argv[1];
        std::filesystem::create_directories(dir);
        for(auto f:forms) {
            plate::render(dir,{f},16,true);
            plate::render(dir,{f},16,false);
            plate::render(dir,{f,true},128,false);
            auto restored=Sample::read(Sample{f}.checkpoint());
            plate::render(dir,restored,128,false);
        }
        plate::dish(dir,{});
        plate::dish(dir,{true});
        return 0;
    }
    valid(argc==1);
    std::cout<<"form,mode,cells_per_m,cut,pass,samples,cells,mixed_cells,triangles,fixture_B,save_B,"
                "plane_capacity_B,expanded_triangle_B,volume_m3,mass_kg,cx_m,cy_m,cz_m,vertical_kg_m2,area_residual_m2,"
                "probes,max_abs_interpolant,max_abs_author_field,sweep_us\n"<<std::setprecision(12);
    constexpr Case cases[]{{16,true,false},{16,false,false},{64,false,false},{128,false,false},{128,false,true}};
    for(int pass=0;pass<3;pass++)for(Form f:forms)for(int i=0;i<5;i++) {
        auto trial=cases[pass==1?4-i:i];
        measure({f,trial.cut},trial,pass);
    }
}
