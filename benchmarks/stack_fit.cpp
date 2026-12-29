#include "red_basin.hpp"
#include "shape_profiles.hpp"
#include "stack_fit.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace stack_fit;
using spatial::Rock;
using namespace formations::basin_detail;
using Clock=std::chrono::steady_clock;

double timeUs(auto run) {
    std::array<double,7> times;
    for(auto &t:times) {
        auto begin=Clock::now();
        run();
        t=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
    }
    std::sort(times.begin(),times.end());
    return times[times.size()/2];
}

// Same translating and rotating authors as the GEO2f fit control.
// Every projection starts from the accepted Strata pieces, even when
// the generator itself supplied two planes at a knot.
constexpr double width=24.;
enum Method {snapped,fixed,compound};
struct Author {
    bool tower;
    double c,s;
    Author(bool t,int degrees):tower(t) {
        c=std::cos(degrees*std::numbers::pi/180.);
        s=std::sin(degrees*std::numbers::pi/180.);
    }
    Knob::Slopes operator()(double u,double v) const {
        u-=12.125;v-=11.875;
        double x=u*c-v*s,z=u*s+v*c;
        if(tower)return Knob{0,0,3.1,7.4,-.32}.slopes(x,z);
        double h=dune(x,z,9.,9.,1.25);
        return {h,h};
    }
    Strata chart(unsigned n,Method m) const {
        double pitch=width/n,step=m==snapped?pitch:spatial::pitch;
        Strata::Layout l;
        for(unsigned k=0;k<=n;++k)l.x.push_back(k*pitch);
        l.z=l.x;
        l.bottom=-1.;l.beds={{-1.,Rock::sandstone}};
        l.openZ=1;l.joinedFloor=true;
        for(double z:l.z)for(double x:l.x) {
            auto [a,b]=(*this)(x,z);
            a=std::round(a/step)*step;
            b=std::round(b/step)*step;
            if(m==compound && a!=b)l.folds.push_back({unsigned(l.nodes.size()),a-b});
            double h=std::max(a,b);
            l.nodes.push_back({h,h,h,Rock::sandstone,Rock::sandstone});
        }
        return Strata(std::move(l));
    }
};

// Reproduce the native single-cube eligibility test at snapped stations.
// Fixed profiles and compound folds are never assigned native codes.
unsigned rejections(const Strata &s,const Store &stack,unsigned n) {
    unsigned count=0;
    auto &nodes=s.layout().nodes;
    for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
        unsigned k=j*(n+1)+i;
        std::array h{nodes[k].ground,nodes[k+1].ground,nodes[k+n+1].ground,nodes[k+n+2].ground};
        auto [lo,hi]=std::minmax_element(h.begin(),h.end());
        unsigned mask=0;
        for(unsigned bit=0;bit<4;++bit)if(h[bit]>*lo)mask|=1<<bit;
        bool rejected=*hi>*lo+width/n || (mask && !profiles::native(mask));
        if(rejected)++count;
        // These two fixtures need extra bands exactly where templates
        // fail. A future single-band saddle would be a separate class.
        valid(rejected==(stack.columns[j*n+i].count>1));
    }
    return count;
}

void run(bool tower,int degrees,unsigned n) {
    Author author(tower,degrees);
    unsigned rejected=0;
    for(Method method:{snapped,fixed,compound}) {
        if(method==compound && !tower)continue;
        auto chart=author.chart(n,method);
        double pitch=width/n;
        auto materialize=[&]{
            Store s(pitch);
            s.columns.reserve(n*n);
            for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i)project(chart,s,i,j);
            return s;
        };
        auto s=materialize();
        if(method==snapped)rejected=rejections(chart,s,n);
        double inventory=s.inventory();
        double volume=Strata::total(chart.retained()).volume-width*width;
        valid(std::abs(inventory-volume)<1.e-7);
        unsigned full=0,multi=0,deepest=0;
        double seam=0;
        for(unsigned k=0;k<n*n;++k) {
            auto c=s.columns[k];
            full+=c.full;
            multi+=c.count>=2;
            if(c.count>s.columns[deepest].count)deepest=k;
            auto edge=[&](unsigned neighbour,double x,double z) {
                seam=std::max(seam,std::abs(s.height(k,x,z)-s.height(neighbour,x,z)));
            };
            for(double t:{0.,.25,.5,.75,1.}) {
                if(k%n)edge(k-1,k%n*pitch,(k/n+t)*pitch);
                if(k>=n)edge(k-n,(k%n+t)*pitch,k/n*pitch);
            }
            // Include every edge breakpoint on either side of a join.
            // A fold or a cap can introduce one between samples.
            unsigned i=k%n,j=k/n;
            for(unsigned r=0;r<c.count;++r)for(auto f:s.layer(c,r))
                for(auto p:{f.a,f.b,f.c}) {
                    if(i && p.x==i*pitch)edge(k-1,p.x,p.z);
                    if(j && p.z==j*pitch)edge(k-n,p.x,p.z);
                    if(i+1<n && p.x==(i+1)*pitch)edge(k+1,p.x,p.z);
                    if(j+1<n && p.z==(j+1)*pitch)edge(k+n,p.x,p.z);
                }
        }
        valid(seam<1.e-8);
        Store one(pitch);
        project(chart,one,deepest%n,deepest/n);
        double generate=timeUs([&]{
            auto trial=author.chart(n,method);
            valid(trial.layout().nodes.size()==chart.layout().nodes.size());
        });
        double build=timeUs([&]{
            auto trial=materialize();
            valid(trial.pieces.size()==s.pieces.size() && trial.ends.size()==s.ends.size());
        });
        double local=timeUs([&]{
            for(unsigned i=0;i<100;++i) {
                Store trial(pitch);
                project(chart,trial,deepest%n,deepest/n);
                valid(trial.pieces.size()==one.pieces.size());
            }
        })/100.;
        double integrate=timeUs([&]{valid(s.inventory()==inventory);});
        constexpr unsigned count=257;
        auto probes=[&](auto sample){
            for(unsigned j=0;j<count;++j)for(unsigned i=0;i<count;++i)
                sample((i+.5)*width/count,(j+.5)*width/count);
        };
        auto height=[&](double x,double z){return s.height(unsigned(z/pitch)*n+unsigned(x/pitch),x,z);};
        auto direct=[&](double x,double z){return chart.column(x,z).value().ground;};
        double peak=0,squared=0,total=0,delta=0;
        probes([&](double x,double z) {
            auto [a,b]=author(x,z);
            double h=height(x,z),e=std::abs(h-std::max(a,b));
            delta=std::max(delta,std::abs(h-direct(x,z)));
            peak=std::max(peak,e);
            squared+=e*e;
            total+=h;
        });
        valid(delta<1.e-8);
        auto query=[&](auto sample){return timeUs([&]{
            double sum=0.;
            probes([&](double x,double z){sum+=sample(x,z);});
            valid(std::abs(sum-total)<1.e-6);
        });};
        std::cout<<(tower?"tower":"dune")<<','<<degrees<<','<<pitch<<','
                 <<(method==snapped?"snapped":method==fixed?"fixed":"compound")<<','
                 <<n*n<<','<<rejected<<','<<full<<','<<multi<<','<<s.ends.size()-1<<','
                 <<one.columns[0].count<<','<<s.pieces.size()<<','<<s.bytes()<<','<<one.bytes()<<','
                 <<volume<<','<<inventory-volume<<','<<delta<<','<<seam<<','<<std::sqrt(squared)/count<<','
                 <<peak<<','<<generate<<','<<build<<','<<local<<','<<integrate<<','
                 <<query(direct)<<','<<query(height)<<'\n';
    }
}
}

int main() {
    std::cout<<std::setprecision(11)
             <<"source,degrees,pitch_m,fit,footprints,native_rejected,full_cells,multi_columns,"
             <<"partial_cells,max_layers,pieces,stack_B,one_B,accepted_m3,stack_delta_m3,"
             <<"stack_max_m,seam_max_m,rms_m,max_m,chart_us,stack_us,one_us,inventory_us,"
             <<"chart_queries_us,stack_queries_us\n";
    for(bool tower:{false,true})for(int degrees:{0,30,45})for(unsigned n:{24,48,96})
        run(tower,degrees,n);
}
