#include "red_basin.hpp"
#include "shape_profiles.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace profiles;
using spatial::records::valid;
using Clock=std::chrono::steady_clock;
template<class F> double timeUs(F run) {
    std::array<double,13> repeats;
    for(double &t:repeats) {
        auto start=Clock::now();
        run();
        t=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    }
    std::sort(repeats.begin(),repeats.end());
    return repeats[repeats.size()/2];
}

void bends() {
    std::cout<<"bend,segments,descriptor_B,faces,triangle_B,occupied_fraction,peak_error\n";
    for(double b:{-1.,1.})for(unsigned n:{1,2,4,8,16}) {
        Profile slope(10,false,n,b);
        unsigned faces=0;
        double volume=0,error=0;
        slope.surface([&](Triangle f){
            ++faces;
            volume+=cross(f.b-f.a,f.c-f.a).y*(f.a.y+f.b.y+f.c.y)/6.;
        });
        for(int i=0;i<=256;++i) {
            double x=i/256.;
            error=std::max(error,std::abs(slope.height(x,.25)-x-b*x*(1.-x)));
        }
        std::cout<<b<<','<<n<<','<<sizeof(slope)<<','<<faces<<','<<faces*sizeof(Triangle)
                 <<','<<volume<<','<<error<<'\n';
    }
}

// 24 m square. Translate and rotate the author, keeping grid axes fixed.
constexpr double width=24;
struct Author {
    bool tower;
    double c,s;
    Author(bool t,int degrees):tower(t) {
        c=std::cos(degrees*std::numbers::pi/180.);
        s=std::sin(degrees*std::numbers::pi/180.);
    }
    double operator()(double u,double v) const {
        using namespace formations::basin_detail;
        u-=12.125;v-=11.875;
        double x=u*c-v*s,z=u*s+v*c;
        if(tower)return Knob{0,0,3.1,7.4,-.32}.buttress(x,z);
        return dune(x,z,9.,9.,1.25);
    }
    double estimate(unsigned n) const {
        double d=width/n,sum=0;
        for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i)
            sum+=(*this)((i+.5)*d,(j+.5)*d);
        return sum*d*d;
    }
};

enum Method {templates,compact,fixed,adaptive};
constexpr const char *names[]{"templates","compact","fixed","adaptive"};
struct Fit {
    struct Column { uint8_t base,mask; };
    unsigned n;
    double pitch;
    std::vector<Column> codes;
    std::vector<uint8_t> lowPrecision;
    std::vector<uint16_t> shared;
    std::vector<uint8_t> flip;
    unsigned rejected{},tilted{};
    size_t scratch{};

    Corners heights(unsigned i,unsigned j) const {
        auto k=j*(n+1)+i;
        if(!lowPrecision.empty())
            return {lowPrecision[k]/16.,lowPrecision[k+1]/16.,
                    lowPrecision[k+n+1]/16.,lowPrecision[k+n+2]/16.};
        return {shared[k]*spatial::pitch,shared[k+1]*spatial::pitch,
                shared[k+n+1]*spatial::pitch,shared[k+n+2]*spatial::pitch};
    }
    Fit(Author source,unsigned cells,Method method):n(cells),pitch(width/n) {
        // One shared station grid controls both sides of every edge.
        if(method==compact) {
            lowPrecision.resize((n+1)*(n+1));
            for(unsigned j=0;j<=n;++j)for(unsigned i=0;i<=n;++i) {
                double level=std::round(16.*source(i*pitch,j*pitch));
                valid(level>=0. && level<=255.);
                lowPrecision[j*(n+1)+i]=uint8_t(level);
            }
            return;
        }
        shared.resize((n+1)*(n+1));
        for(unsigned j=0;j<=n;++j)for(unsigned i=0;i<=n;++i) {
            double h=source(i*pitch,j*pitch);
            valid(h>=0. && h<64.);
            shared[j*(n+1)+i]=uint16_t(std::round(h/(method==templates?pitch:spatial::pitch)));
        }
        if(method==fixed)return;
        if(method==adaptive) {
            flip.resize(n*n);
            for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
                auto h=heights(i,j);
                double centre=source((i+.5)*pitch,(j+.5)*pitch);
                flip[j*n+i]=std::abs(.5*(h[1]+h[2])-centre)<std::abs(.5*(h[0]+h[3])-centre);
            }
            return;
        }
        // One cube over a full column. Reject multi-level changes and
        // unsupported saddles rather than snapping either edge a second time.
        codes.resize(n*n);
        for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
            unsigned k=j*(n+1)+i;
            std::array h{shared[k],shared[k+1],shared[k+n+1],shared[k+n+2]};
            auto [lo,hi]=std::minmax_element(h.begin(),h.end());
            valid(*hi<256);
            unsigned mask=0;
            for(unsigned bit=0;bit<4;++bit)if(h[bit]>*lo)mask|=1<<bit;
            if(*hi>*lo+1 || (mask && !native(mask))) {++rejected;continue;}
            tilted+=mask!=0;
            codes[j*n+i]={uint8_t(*lo),uint8_t(mask)};
        }
        scratch=shared.capacity()*sizeof(uint16_t);
        std::vector<uint16_t>().swap(shared);
    }
    size_t bytes() const {
        return sizeof(*this)+codes.capacity()*sizeof(Column)+lowPrecision.capacity()
                +shared.capacity()*sizeof(uint16_t)+flip.capacity();
    }
    double local(unsigned i,unsigned j,double x,double z) const {
        auto k=j*n+i;
        if(codes.empty())return linear(heights(i,j),!flip.empty() && flip[k],x,z);
        auto [base,mask]=codes[k];
        return pitch*(base+(mask?native(mask)->height(x,z):0.));
    }
    double height(double u,double v) const {
        double x=u/pitch,z=v/pitch;
        unsigned i=unsigned(x),j=unsigned(z);
        return local(i,j,x-i,z-j);
    }
    double volume() const {
        double sum=0;
        for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
            auto k=j*n+i;
            if(codes.empty())sum+=mean(heights(i,j),!flip.empty() && flip[k]);
            else {
                auto [base,mask]=codes[k];
                double h=base;
                if(mask) {
                    auto shape=native(mask)->shape;
                    h+=shape==2?.5:shape==3?1./3.:5./6.;
                }
                sum+=pitch*h;
            }
        }
        return sum*pitch*pitch;
    }
    void verify() const {
        // The tensor square split into a fan at its centre exactly
        // integrates either diagonal. Check boundary and middle contacts.
        double sum=0;
        for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
            for(double t:{0.,.5,1.}) {
                if(i+1<n)valid(local(i,j,1.,t)==local(i+1,j,0.,t));
                if(j+1<n)valid(local(i,j,t,1.)==local(i,j+1,t,0.));
            }
            sum+=(2*local(i,j,.5,.5)+local(i,j,0,0)+local(i,j,1,0)+
                  local(i,j,0,1)+local(i,j,1,1))/6.;
        }
        valid(std::abs(volume()-sum*pitch*pitch)<1.e-8);
    }
};

void run(bool tower,int degrees) {
    Author source(tower,degrees);
    double reference=source.estimate(1024),delta=std::abs(reference-source.estimate(512));
    for(unsigned cells:{24,48,96})for(Method method:{templates,compact,fixed,adaptive}) {
        Fit fit(source,cells,method);
        // Include generation, validation of input range, quantization,
        // diagonal selection and destruction. Oracle checks are separate.
        double build=timeUs([&]{
            Fit trial(source,cells,method);
            valid(trial.bytes()==fit.bytes() && trial.rejected==fit.rejected && trial.tilted==fit.tilted);
        });
        std::cout<<(tower?"tower":"dune")<<','<<degrees<<','<<fit.pitch<<','<<names[method]<<','
                 <<fit.n*fit.n<<','<<fit.rejected<<','<<fit.tilted<<','<<fit.bytes()<<','
                 <<fit.scratch<<','<<build<<','<<reference<<','<<delta;
        if(fit.rejected) {std::cout<<",,,,,,\n";continue;}
        fit.verify();
        double peak=0,squared=0,total=0;
        constexpr int count=257;
        auto probes=[&](auto sample) {
            for(int j=0;j<count;++j)for(int i=0;i<count;++i)
                sample((i+.5)*width/count,(j+.5)*width/count);
        };
        probes([&](double u,double v) {
            double h=fit.height(u,v),e=std::abs(h-source(u,v));
            peak=std::max(peak,e);
            squared+=e*e;
            total+=h;
        });
        double query=timeUs([&]{
            double sum=0;
            probes([&](double u,double v){sum+=fit.height(u,v);});
            valid(std::abs(sum-total)<1.e-6);
        });
        double volume=fit.volume();
        double integrate=timeUs([&]{valid(std::abs(fit.volume()-volume)<1.e-9);});
        std::cout<<','<<volume<<','<<volume-reference<<','<<std::sqrt(squared)/count
                 <<','<<peak<<','<<query<<','<<integrate<<'\n';
    }
}
}

int main(int argc,char **argv) {
    std::cout<<std::setprecision(11);
    if(argc==2 && std::string_view(argv[1])=="--bends") {bends();return 0;}
    std::cout<<"source,degrees,pitch_m,fit,footprints,rejected,native_slopes,retained_B,scratch_B,build_us,"
               "reference_m3,reference_change_m3,fitted_m3,volume_error_m3,rms_m,max_m,queries_us,volume_us\n";
    for(bool tower:{false,true})for(int angle:{0,30,45})run(tower,angle);
}
