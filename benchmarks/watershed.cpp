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
void compareRegions(unsigned seed) {
    Geology g(4000,384,3701,seed,true);
    Landscape land(g,true,true,Landscape::Recipe::incised);
    W whole(land),split(land,W::Layout::regions);
    for(int phase=0;phase<6;++phase) {
        auto run=[&](W &w){
            if(phase==1)w.feeding=true;
            if(phase==3)for(int k:w.trench)records::valid(w.change(k,-4));
            if(phase==4)w.feeding=false;
            if(phase==5)w.recover();
            auto t=Clock::now();
            double gross=0;
            int crossings=0;
            for(int tick=0;tick<480*60;++tick){
                w.advance();
                if(tick%6==5){gross+=w.last.acrossKg;crossings+=w.last.crossings;}
            }
            double cost=micros(t)/(480*60);
            auto inv=w.inventory();
            std::cout<<seed<<','<<phase<<','<<w.partitioned()<<','<<w.wetCount()<<','<<w.resident()
                <<','<<w.last.edges<<','<<crossings<<','<<gross*.001<<','<<w.reserve()<<','<<cost<<','
                <<w.storageBytes()<<','<<w.checkpoint().size()<<','<<inv.kg-W::supply*1000<<','
                <<inv.joules-W::supply*1000*W::heat<<'\n';
        };
        run(whole);run(split);
        records::valid(whole.checkpoint()==split.checkpoint());
    }
}
int components(std::vector<int> ids,int n) {
    int groups=0;
    std::vector<int> q;
    for(int k=0;k<n*n;++k)if(ids[k]>=0) {
        int id=ids[k];ids[k]=-1;
        q.clear();q.push_back(k);++groups;
        for(size_t i=0;i<q.size();++i) {
            auto take=[&](int j){if(ids[j]==id){ids[j]=-1;q.push_back(j);}};
            int j=q[i];
            if(j%n)take(j-1);
            if(j%n<n-1)take(j+1);
            if(j>=n)take(j-n);
            if(j<n*n-n)take(j+n);
        }
    }
    return groups;
}
void compareRelief(unsigned seed) {
    Geology g(4000,384,3701,seed,true);
    using L=Landscape;
    L base(g,true,true);
    for(auto profile:{L::Recipe::authored,L::Recipe::uplift,L::Recipe::incised,L::Recipe::rugged}) {
        auto t=Clock::now();
        L l(g,true,true,profile);
        double ms=micros(t)/1000.;
        int changed=0,peaks=0;
        double high=0,low=500,drop=0,raise=0;
        for(int j=1;j<L::n-1;++j)for(int i=1;i<L::n-1;++i){
            double h=l.height(i,j),d=h-base.height(i,j);
            if(d) {
                records::valid(320+4*i<812);
                ++changed;
                drop=std::min(drop,d);raise=std::max(raise,d);
            }
            if(i<12 || i>122 || j<16 || j>367)continue;
            high=std::max(high,h);low=std::min(low,h);
            if(h>260 && h>l.height(i+1,j) && h>l.height(i-1,j) &&
               h>l.height(i,j+1) && h>l.height(i,j-1))++peaks;
        }
        constexpr int n=500;
        Biomes b;
        std::array<int,b.side*b.side> counts{};
        std::vector<int> local(n*n),major(n*n);
        for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
            int x=-1996+8*i,z=-1996+8*j;
            double h=x>=320 && z>=384 && x<320+L::edge && z<384+L::edge?
                     l.height((x-320)/4,(z-384)/4):g.relief(x,z);
            int k=(2*i+1)*b.side/(2*n)+(2*j+1)*b.side/(2*n)*b.side;
            b.elevation[k]+=h;++counts[k];
            local[i+j*n]=g.habitat(x,z,h).id;
        }
        for(size_t i=0;i<counts.size();++i)b.elevation[i]/=counts[i];
        for(int j=0;j<n;++j)for(int i=0;i<n;++i)
            major[i+j*n]=b.at(seed,-1996+8*i,-1996+8*j);
        std::cout<<seed<<','<<unsigned(profile)<<','<<ms<<','<<changed<<','<<low<<','<<high
                 <<','<<drop<<','<<raise<<','<<peaks<<','<<components(local,n)<<','<<components(major,n)<<'\n';
    }
}
int main(int argc,char **argv) {
    bool map=argc==2 && std::string_view(argv[1])=="plan";
    std::cout<<std::setprecision(10);
    if(argc==2 && std::string_view(argv[1])=="regions") {
        std::cout<<"seed,phase,partitioned,wet,allocated_regions,last_edges,transfers,gross_m3,reserve_m3,tick_us,storage_B,save_B,error_kg,error_J\n";
        for(unsigned seed:{3701,7793,9187})compareRegions(seed);
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="relief") {
        std::cout<<"seed,profile,build_ms,changed,low_m,high_m,min_change_m,max_change_m,local_highs,habitat_patches,biome_patches\n";
        for(unsigned seed:{3701,7793,9187})compareRelief(seed);
        return 0;
    }
    if(map)std::cout<<"seed,layer,id,total_km2,largest_km2,equivalent_side_km,pieces,sampling_ms\n";
    else std::cout<<"seed,cut,hz,seconds,source,sinks,receiver,pass_m,soil_m3,A,A_m3,B,B_m3,wet,reserve_m3,"
                    "mass_error_kg,heat_error_J,prep_us,edit_us,full_us,mean_tick_us,storage_B,save_B\n";
    for(unsigned seed:{3701,7793,9187}) {
        if(map){plan(seed,false);plan(seed,true);}
        else measure(seed);
    }
}
