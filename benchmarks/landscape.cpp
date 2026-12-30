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

// Comparison against the archived WQ2 accepted profile. Province
// counts by themselves do not measure the size of a transition zone.
void regional(const Geology &g) {
    L old(g,false),land(g);
    std::cout<<"region,stations,relief_changed,cover_changed,max_height_delta_m,grade_le20pct_m2\n";
    for(int p=0;p<int(std::size(L::regionNames));++p) {
        int stations=0,relief=0,cover=0,low=0;
        double delta=0;
        for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i) {
            auto &s=land.station(i,j);
            if(int(s.province)!=p)continue;
            ++stations;
            auto &before=old.station(i,j);
            relief+=s.elevation!=before.elevation;
            cover+=s.cover!=before.cover;
            delta=std::max(delta,std::abs(s.elevation-before.elevation)/16.);
            if(i==L::n-1 || j==L::n-1)continue;
            for(double h:{land.height(i+1,j),land.height(i,j+1)})
                low+=8*(std::hypot(h-land.height(i,j),land.height(i+1,j+1)-h)<=.20*L::pitch);
        }
        std::cout<<L::regionNames[p]<<','<<stations<<','<<relief<<','<<cover<<','<<delta<<','<<low<<'\n';
    }
}
void transects(const Geology &g) {
    L land(g);
    std::cout<<"profile,x,z,height_m,material\n";
    for(auto [z,x0,x1]:{std::array{1640,1440,1720},std::array{716,1000,1280},
                       std::array{1468,1020,1348},std::array{824,1024,1248}}) {
        for(int x=x0;x<=x1;x+=4) {
            int i=(x-L::x0)/4,j=(z-L::z0)/4;
            std::cout<<land.regionName(x,z)<<','<<x<<','<<z<<','<<land.height(i,j)<<','<<Geology::name(land.rock(i,j))<<'\n';
        }
    }
}
void shelves(const Geology &g) {
    L land(g);
    std::cout<<"stage_m,full_m2,below_m2,touched_m2\n";
    for(int step=0;step<=26;++step) {
        double stage=87.75+.125*step;
        double area=0.;
        unsigned full=0,touched=0;
        for(int z=1324;z<1616;z+=4)for(int x=1000;x<1360;x+=4) {
            int i=(x-L::x0)/4,j=(z-L::z0)/4;
            for(double mid:{land.height(i+1,j),land.height(i,j+1)}) {
                std::array<double,3> y{land.height(i,j),mid,land.height(i+1,j+1)};
                std::sort(y.begin(),y.end());
                if(stage<=y[0])continue;
                touched+=8;
                if(stage>y[2]) {area+=8.;full+=8;continue;}
                // Similar triangles at the high or low corner. Take
                // the complement when two endpoints lie below stage.
                if(stage<=y[1]) {
                    double h=stage-y[0];
                    area+=8.*h*h/((y[1]-y[0])*(y[2]-y[0]));
                } else {
                    double h=y[2]-stage;
                    area+=8.-8.*h*h/((y[2]-y[1])*(y[2]-y[0]));
                }
            }
        }
        std::cout<<stage<<','<<full<<','<<area<<','<<touched<<'\n';
    }
}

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
    L ground(g);
    std::vector<std::uint32_t> cache(L::count);
    timed("cache_write",144,[&]{
        for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i)cache[j*L::n+i]=ground.cacheWord(i,j);
        return Sample{cache.size()*4,cache.front()};
    });
    timed("cache_read",144,[&]{
        auto s=L::readmit(cache);
        unsigned long long sum=0;
        for(int i=0;i<L::n;++i)sum=33*sum+std::uint16_t(s.station(i,i).elevation);
        return Sample{s.storageBytes(),sum};
    });
    timed("prior",144,[&]{
        L s(g,false);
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
    else if(argc==2 && std::string_view(argv[1])=="--regions")regional(g);
    else if(argc==2 && std::string_view(argv[1])=="--profiles")transects(g);
    else if(argc==2 && std::string_view(argv[1])=="--shelves")shelves(g);
    else throw std::invalid_argument("landscape_bench [--area | --rough | --placements | --regions | --profiles | --shelves]");
}
