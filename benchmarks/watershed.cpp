#include "watershed.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>
using namespace spatial;
using namespace formations;
using W=Watershed;
using Clock=std::chrono::steady_clock;
double micros(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
void plan(unsigned seed,bool organic) {
    Geology g(4000,384,3701,seed,organic);
    Landscape land(g,true,true);
    constexpr int n=400;
    std::vector<int> ids(n*n);
    auto t=Clock::now();
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        int x=i*10-1995,z=j*10-1995;
        int a=(x-land.x0)/4,b=(z-land.z0)/4;
        double h=x>=land.x0 && z>=land.z0 && a<land.n && b<land.n?
                 land.height(a,b):g.relief(x,z);
        ids[i+n*j]=int(organic?g.habitat(x,z,h).id:g.territory(x,z).id);
    }
    double ms=micros(t)/1000.;
    struct Stats {int total=0,largest=0,pieces=0;};
    std::array<Stats,16> stats{};
    for(int i=0;i<n*n;++i)if(ids[i]>=0) {
        int id=ids[i];
        std::vector<int> q{i};ids[i]=-1;
        for(size_t k=0;k<q.size();++k) {
            auto take=[&](int j){if(ids[j]==id){ids[j]=-1;q.push_back(j);}};
            int j=q[k];
            if(j%n)take(j-1);
            if(j%n<n-1)take(j+1);
            if(j>=n)take(j-n);
            if(j<n*n-n)take(j+n);
        }
        auto &s=stats.at(id);
        s.total+=int(q.size());s.largest=std::max(s.largest,int(q.size()));++s.pieces;
    }
    for(unsigned i=0;i<stats.size();++i)if(auto s=stats[i];s.total)
        std::cout<<seed<<','<<(organic?"habitat":"territory")<<','<<i<<','<<s.total*.0001<<','
                 <<s.largest*.0001<<','<<std::sqrt(s.largest*.0001)<<','<<s.pieces<<','<<ms<<'\n';
}
void measure(unsigned seed) {
    Geology g(4000,384,3701,seed,true);
    Landscape land(g,true,true);
    auto start=Clock::now();
    W base(land);
    double prep=micros(start);
    auto alternate=base;
    auto edit=Clock::now();
    for(int i:base.trench)records::valid(alternate.change(i,-4));
    double cost=micros(edit);
    auto control=base;
    edit=Clock::now();
    for(int i:base.trench)records::valid(control.change(i,-4,true));
    double full=micros(edit);
    records::valid(control.receiver()==alternate.receiver());
    int a=base.receiver(),b=alternate.receiver();
    for(bool cut:{false,true})for(bool half:{false,true}) {
        if(cut && a==b)continue;
        auto w=cut?alternate:base;
        w.feeding=true;
        for(int s=0;s<4;++s) {
            auto t=Clock::now();
            for(int i=0;i<480*60;++i)w.advance(half);
            double step=micros(t)/(480*60);
            int wet=0;
            for(int k=0;k<W::triangles;++k)wet+=w.volume(k)>0;
            auto mass=w.inventory();
            std::cout<<seed<<','<<cut<<','<<(half?20:10)<<','<<(s+1)*480<<','<<w.source<<','<<w.sinks.size()
                     <<','<<w.receiver()<<','<<w.outlets.front().level/16.<<','<<(cut?w.trench.size()*4:0)
                     <<','<<a<<','<<w.around(a)<<','<<b<<','<<w.around(b)<<','<<wet<<','<<w.reserve()
                     <<','<<mass.kg-W::supply*1000<<','<<mass.joules-W::supply*1000*W::heat
                     <<','<<prep<<','<<(cut?cost:0.)<<','<<(cut?full:0.)<<','<<step<<','<<w.storageBytes()<<','<<w.checkpoint().size()<<'\n';
        }
    }
}
int main(int argc,char **argv) {
    bool map=argc==2 && std::string_view(argv[1])=="plan";
    std::cout<<std::setprecision(10);
    if(map)std::cout<<"seed,layer,id,total_km2,largest_km2,equivalent_side_km,pieces,sampling_ms\n";
    else std::cout<<"seed,cut,hz,seconds,source,sinks,receiver,pass_m,soil_m3,A,A_m3,B,B_m3,wet,reserve_m3,"
                    "mass_error_kg,heat_error_J,prep_us,edit_us,full_us,mean_tick_us,storage_B,save_B\n";
    for(unsigned seed:{3701,7793,9187}) {
        if(map){plan(seed,false);plan(seed,true);}
        else measure(seed);
    }
}
