#include "landscape.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>
#include <string>
#include <string_view>

// Same accounting scope as mechanical_scale.cpp. Process-local and
// single-threaded. Includes ordinary new/new[] requests and vector slack.
namespace heap {
struct alignas(std::max_align_t) Header {size_t bytes;};
size_t live{},peak{},calls{};
void *allocate(size_t n) {
    if(n>SIZE_MAX-sizeof(Header))throw std::bad_alloc();
    auto p=static_cast<Header *>(std::malloc(sizeof(Header)+n));
    if(!p)throw std::bad_alloc();
    p->bytes=n;
    ++calls;
    live+=n;
    peak=std::max(peak,live);
    return p+1;
}
void release(void *p) {
    if(!p)return;
    auto h=static_cast<Header *>(p)-1;
    live-=h->bytes;
    std::free(h);
}
}
void *operator new(size_t n){return heap::allocate(n);}
void *operator new[](size_t n){return heap::allocate(n);}
void operator delete(void *p) noexcept {heap::release(p);}
void operator delete[](void *p) noexcept {heap::release(p);}
void operator delete(void *p,size_t) noexcept {heap::release(p);}
void operator delete[](void *p,size_t) noexcept {heap::release(p);}

namespace {
using namespace spatial;
using L=formations::Landscape;
using P=formations::LandscapePlan;
constexpr int across=L::across;
using Clock=std::chrono::steady_clock;
struct Occupancy {
    int pairs{},flattened{},steep{};
    double low=1e6,high=-1e6,sum{};
    std::array<int,11> rock{};
};
void coverage(const L &land) {
    std::array<Occupancy,std::size(L::regionNames)> districts;
    for(int j=0;j<L::n-1;++j)for(int i=0;i<L::n-1;++i) {
        auto &d=districts.at(land.station(i,j).province);
        ++d.pairs;
        ++d.rock.at(unsigned(land.rock(i,j)));
        auto a=land.height(i,j),b=land.height(i+1,j);
        auto c=land.height(i,j+1),e=land.height(i+1,j+1);
        double y=(2.*(a+e)+b+c)/6.;
        d.low=std::min({d.low,a,b,c,e});
        d.high=std::max({d.high,a,b,c,e});
        d.sum+=y;
        for(double v:{b,c}) {
            double rise=std::hypot(v-a,e-v);
            d.flattened+=rise<=L::pitch*.2;
            d.steep+=rise>=L::pitch;
        }
    }
    std::cout<<"province,area_m2,stations_min_m,stations_max_m,mean_m,triangles,grade_le20pct,grade_ge100pct";
    for(int i=1;i<=8;++i)std::cout<<','<<Geology::name(Rock(i))<<"_m2";
    std::cout<<'\n';
    for(size_t p=0;p<districts.size();++p) {
        auto &d=districts[p];
        std::cout<<L::regionNames[p]<<','<<d.pairs*16<<','<<d.low<<','<<d.high<<','<<d.sum/d.pairs
                 <<','<<d.pairs*2<<','<<d.flattened<<','<<d.steep;
        for(int i=1;i<=8;++i)std::cout<<','<<16*d.rock[i];
        std::cout<<'\n';
    }
}
void omissions(const Geology &g,const P &plan,const L &land) {
    std::cout<<"id,form,x,z,changed_vertices,max_change_m,affected_tiles\n";
    constexpr double width=L::tile*L::pitch;
    for(auto &f:plan.features()) {
        P reduced(g.seed(),P::accepted,100,f.address);
        double r=f.rx+f.rz,delta=0.;
        unsigned differences=0,affected=0;
        for(int z=0;z<across;++z)for(int x=0;x<across;++x) {
            double dx=f.x-L::x0-width*x,dz=f.z-L::z0-width*z;
            if(dx< -r || dx>width+r || dz< -r || dz>width+r)continue;
            auto tile=reduced.generate(g,x,z);
            auto before=differences;
            for(int j=0;j<L::tile+(z==across-1);++j)for(int i=0;i<L::tile+(x==across-1);++i) {
                auto k=tile[j*(L::tile+1)+i];
                auto full=land.station(x*L::tile+i,z*L::tile+j);
                if(k.elevation!=full.elevation) {
                    ++differences;
                    delta=std::max(delta,std::abs(k.elevation-full.elevation)/16.);
                }
            }
            affected+=before!=differences;
        }
        std::cout<<f.address<<','<<P::names[f.form]<<','<<f.x<<','<<f.z<<','<<differences<<','<<delta<<','<<affected<<'\n';
    }
}

unsigned long long digest(const P::Tile &tile) {
    unsigned long long sum=0;
    for(auto k:tile)sum=33*sum+std::uint16_t(k.elevation)+65536u*unsigned(k.cover)+1048576u*unsigned(k.province);
    return sum;
}
struct Sample {size_t bytes;unsigned long long value;};

template<class F>
void timed(std::string_view variant,int n,F work) {
    auto control=work();
    for(int rep=0;rep<7;++rep) {
        auto begin=heap::live,calls=heap::calls;
        heap::peak=begin;
        auto start=Clock::now();
        auto s=work();
        auto us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        auto peak=heap::peak-begin,ncalls=heap::calls-calls;
        if(s.value!=control.value || s.bytes!=control.bytes || heap::live!=begin)
            throw std::runtime_error("unstable landscape benchmark");
        std::cout<<variant<<','<<n<<','<<rep+1<<','<<us<<','<<ncalls<<','<<peak<<','<<s.bytes<<','<<s.value<<'\n';
    }
}
void timing(const Geology &g,const P &plan) {
    std::cout<<"path,tiles,pass,us,requests,peak_B,output_B,check\n";
    timed("plan",0,[&]{
        P p(g.seed());
        return Sample{p.storageBytes(),p.features().size()};
    });
    for(int n:{1,4,16,64,144})for(bool cull:{false,true})
        timed(cull?"local":"all",n,[&]{
            unsigned long long sum=0;
            for(int i=0;i<n;++i) {
                int k=(i*37+67)%(across*across);
                sum=sum*31+digest(plan.generate(g,k%across,k/across,cull));
            }
            return Sample{sizeof(P::Tile),sum};
        });
    timed("resident",144,[&]{
        L s(g);
        unsigned long long sum=0;
        for(int i=0;i<L::n;++i)sum=33*sum+std::uint16_t(s.station(i,i).elevation);
        return Sample{s.storageBytes(),sum};
    });
    for(auto percent:{0u,25u,50u,100u}) {
        timed("density_"+std::to_string(percent),144,[&]{
            P trial(g.seed(),P::accepted,percent);
            L land(g,trial);
            return Sample{land.storageBytes(),trial.features().size()};
        });
    }
    timed("rough",144,[&]{
        L land(g,P(g.seed(),P::Profile::rough));
        return Sample{land.storageBytes(),std::uint16_t(land.station(81,99).elevation)};
    });
}
} // namespace
int main(int argc,char **argv) {
    Geology g;
    P plan(g.seed());
    std::cout<<std::setprecision(10);
    if(argc==1)timing(g,plan);
    else if(argc==2 && std::string_view(argv[1])=="--area")coverage(L(g));
    else if(argc==2 && std::string_view(argv[1])=="--rough")coverage(L(g,P(g.seed(),P::Profile::rough)));
    else if(argc==2 && std::string_view(argv[1])=="--placements")omissions(g,plan,L(g));
    else throw std::invalid_argument("landscape_bench [--area | --rough | --placements]");
}
