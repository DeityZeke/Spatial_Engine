// P2 moving view experiment. Both paths stop at the same conservative
// instance bounds. No model tracing, terrain depth, shadows or GPU timing.
#include "forest.hpp"
#include "regions.hpp"
#include "visibility.hpp"
#include <bit>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace clearing::forest;
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
void check(bool ok,std::source_location here=std::source_location::current()){
    if(!ok)throw std::runtime_error("Riverlands visibility mismatch on line "+std::to_string(here.line()));
}
constexpr int widthPx=1920,heightPx=1080,bin=32,across=widthPx/bin;
constexpr int side=250;
struct View {
    Vec eye,f,r,u;
    View(Vec p,double yaw,double tilt):eye(p) {
        f={std::sin(yaw)*std::cos(tilt),std::sin(tilt),std::cos(yaw)*std::cos(tilt)};
        r={std::cos(yaw),0,-std::sin(yaw)};
        u=cross(r,f);
    }
    Vec ray(int x,int y) const {
        auto v=f*974.+r*(x+.5-widthPx*.5)+u*(y+.5-heightPx*.5);
        return v*(1./length(v));
    }
    // Reuse R5's slightly wider frustum for the hierarchy pass only.
    bool possible(Box b,double range) const {
        preview::Instance m{};
        float pos[3],forward[3];
        for(int a=0;a<3;a++) {
            if(b.lo[a]>eye[a]+range || b.hi[a]<eye[a]-range)return false;
            pos[a]=float(eye[a]);forward[a]=float(f[a]);
            m.centre[a]=float(.5*(b.lo[a]+b.hi[a]));m.extent[a]=float(.5*(b.hi[a]-b.lo[a]));
        }
        return preview::inView(m,pos,forward);
    }
};
struct Ray {
    int screen;
    Vec d;
    bool crosses(Vec p,Box b,double start,double end) const {
        for(int a=0;a<3;a++){
            if(d[a]==0) {
                if(p[a]<b.lo[a] || p[a]>b.hi[a])return false;
                continue;
            }
            auto lo=(b.lo[a]-p[a])/d[a],hi=(b.hi[a]-p[a])/d[a];
            start=std::max(start,std::min(lo,hi));end=std::min(end,std::max(lo,hi));
            if(start>end)return false;
        }
        return true;
    }
};
using Pairs=std::vector<std::pair<unsigned,unsigned>>;
struct World {
    std::vector<uint32_t> packet;
    unsigned first;
    std::vector<RegionEntry> trees;
    RegionIndex regions;
    explicit World(const Stand &stand):packet(stand.publish()),first(stand.instanceWord(0)){
        check(stand.regional);
        trees.reserve(stand.trees.size());
        for(auto &t:stand.trees) {
            auto &m=library().report[t.species];
            // A geometric bound on the static, fitted stand. The directory
            // also covers undergrowth queries and mutable grade margins.
            double r=t.scale*std::sqrt(m.radius2);
            trees.push_back({{t.p-Vec{r,12*t.scale,r},t.p+Vec{r,(m.top-12)*t.scale,r}},unsigned(trees.size())});
        }
    }
    // Numerical counterpart of groveRay's horizontal DDA with its packed
    // height rejection. Compare every crossing, including tile overlaps.
    size_t columns(const View &v,const std::vector<Ray> &rays,double range,Pairs &pairs) const {
        size_t refs=0;
        for(unsigned i=0;i<rays.size();i++){
            auto &ray=rays[i];
            double dx=ray.d.x,dz=ray.d.z,ox=v.eye.x+2000,oz=v.eye.z+2000;
            int x=int(ox/16),z=int(oz/16);
            double tx=dx?(16*(x+(dx>0))-ox)/dx:1e10,tz=dz?(16*(z+(dz>0))-oz)/dz:1e10;
            double sx=dx?16/std::abs(dx):1e10,sz=dz?16/std::abs(dz):1e10;
            for(double t=0;t<range && x>=0 && x<side && z>=0 && z<side;){
                auto end=std::min({tx,tz,range});
                unsigned k=1+4*(x+side*z);
                auto y=v.eye.y+ray.d.y*t,y1=v.eye.y+ray.d.y*end;
                if(std::max(y,y1)>=std::bit_cast<float>(packet[k+2]) &&
                   std::min(y,y1)<=std::bit_cast<float>(packet[k+3])) {
                    refs+=packet[k+1];
                    for(unsigned j=0;j<packet[k+1];++j) {
                        auto id=(packet[packet[k]+j]-first)/8;
                        if(ray.crosses(v.eye,trees[id].support,t,end))pairs.emplace_back(i,id);
                    }
                }
                t=end;
                if(tx<=end){x+=dx>0?1:-1;tx+=sx;}
                if(tz<=end){z+=dz>0?1:-1;tz+=sz;}
            }
        }
        return refs;
    }
};
struct Raster {
    std::vector<std::vector<unsigned>> lists;
    Raster():lists(across*((heightPx+bin-1)/bin)){}
    size_t build(const World &w,const View &v,double range){
        size_t count=0;
        for(auto &l:lists)l.clear();
        w.regions.visit([&](Box b){return v.possible(b,range);},[&](unsigned id){
            auto b=w.trees[id].support;
            if(!v.possible(b,range))return;
            int x0=across,y0=heightPx/bin+1,x1=-1,y1=-1;
            for(int i=0;i<8;++i){
                Vec d=Vec{i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z}-v.eye;
                auto z=dot(d,v.f);
                // Unbounded projection through the eye. Do not drop a
                // nearby tree just because some vertices are behind us.
                if(z<=.001){x0=y0=0;x1=across-1;y1=heightPx/bin;break;}
                double x=widthPx*.5+974*dot(d,v.r)/z,y=heightPx*.5+974*dot(d,v.u)/z;
                x0=std::min(x0,int(std::floor((x-.01)/bin)));x1=std::max(x1,int(std::floor((x+.01)/bin)));
                y0=std::min(y0,int(std::floor((y-.01)/bin)));y1=std::max(y1,int(std::floor((y+.01)/bin)));
            }
            for(int y=std::max(0,y0);y<=std::min(y1,heightPx/bin);++y)
                for(int x=std::max(0,x0);x<=std::min(x1,across-1);++x){
                    lists[x+across*y].push_back(id);++count;
                }
        });
        return count;
    }
    size_t test(const World &w,const View &v,const std::vector<Ray> &rays,double range,Pairs &pairs) const {
        size_t refs=0;
        for(unsigned i=0;i<rays.size();++i){
            auto &list=lists[rays[i].screen];
            refs+=list.size();
            for(auto id:list)if(rays[i].crosses(v.eye,w.trees[id].support,0,range))pairs.emplace_back(i,id);
        }
        return refs;
    }
};

struct Totals {
    size_t frames{},rays{},worldTests{},binTests{},hits{},newHits{},entries{},peak{};
    double columnsMs{},projectMs{},testMs{};
    std::vector<bool> prior;
};
void sample(Totals &a,const World &w,Raster &r,const View &v,double reach){
    std::vector<Ray> rays;
    for(int y=7;y<heightPx;y+=16)
        for(int x=7;x<widthPx;x+=16)rays.push_back({x/bin+across*(y/bin),v.ray(x,y)});
    Pairs direct,tiled;
    direct.reserve(rays.size());tiled.reserve(rays.size());
    auto baseline=[&]{
        auto start=Clock::now();
        a.worldTests+=w.columns(v,rays,reach,direct);
        a.columnsMs+=ms(start);
    };
    auto project=[&]{
        auto start=Clock::now();
        auto entries=r.build(w,v,reach);
        a.projectMs+=ms(start);
        a.entries+=entries;
        a.peak=std::max(a.peak,entries);
        start=Clock::now();
        a.binTests+=r.test(w,v,rays,reach,tiled);
        a.testMs+=ms(start);
    };
    if(a.frames%2){project();baseline();}
    else {baseline();project();}
    std::sort(direct.begin(),direct.end());
    direct.erase(std::unique(direct.begin(),direct.end()),direct.end());
    std::sort(tiled.begin(),tiled.end());
    check(direct==tiled);
    // Check coverage of one changing ray per pose without either index.
    unsigned probe=unsigned((a.frames*997+4140)%rays.size());
    Pairs oracle;
    for(auto &e:w.trees)
        if(rays[probe].crosses(v.eye,e.support,0,reach))oracle.emplace_back(probe,e.id);
    auto iter=std::lower_bound(tiled.begin(),tiled.end(),std::pair{probe,0u});
    check(std::equal(iter,std::lower_bound(iter,tiled.end(),std::pair{probe+1,0u}),oracle.begin(),oracle.end()));
    std::vector<bool> current(w.trees.size());
    for(auto [ray,id]:tiled) {
        if(a.frames && !a.prior[id] && !current[id])a.newHits++;
        current[id]=true;
    }
    a.prior.swap(current);
    a.hits+=tiled.size();a.rays+=rays.size();
    ++a.frames;
}
}
int main(int argc,char **argv)try{
    std::ifstream file(argc>1?argv[1]:"benchmarks/results/p2/grid.csv");
    std::string line;
    if(!std::getline(file,line))throw std::runtime_error("Expected archived P2 frames CSV");
    Geology g(4000,384,Geology::defaultSeed,3701,true,Geology::Layout::riverlands);
    formations::Landscape map(g,true,true,formations::Landscape::Recipe::wild);
    Stand stand(map,g);
    World world(stand);
    auto start=Clock::now();
    world.regions=RegionIndex(world.trees,32);
    std::cerr<<world.trees.size()<<" instances, region index "<<ms(start)<<" ms, "<<world.regions.bytes()<<" B\n";
    Raster raster;
    std::map<std::pair<std::string,int>,Totals> stats;
    while(std::getline(file,line)){
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        std::string scene;
        unsigned frame;
        Vec p;
        double yaw,tilt;
        if(!(row>>scene>>frame>>p.x>>p.y>>p.z>>yaw>>tilt))throw std::runtime_error("Invalid P2 camera");
        if(scene!="flight" && !scene.ends_with("_turn"))continue;
        check(std::abs(p.x)<2000 && std::abs(p.z)<2000 && std::isfinite(p.y) &&
              std::isfinite(yaw) && std::abs(tilt)<1.57);
        View view(p,yaw,tilt);
        for(int range:{32,570}) {
            auto &a=stats[{scene,range}];
            check(a.frames==frame);
            sample(a,world,raster,view,range);
        }
    }
    check(stats.size()==12);
    size_t allocated=raster.lists.capacity()*sizeof(raster.lists.front());
    for(auto &list:raster.lists)allocated+=sizeof(unsigned)*list.capacity();
    std::cerr<<"Bin capacities "<<allocated<<" B, support payload "<<sizeof(RegionEntry)*world.trees.size()<<" B\n";
    // Force an eye-plane crossing and immediate reversal on an occupied
    // support. Results must be complete for both views, regardless of history.
    Totals reversal;
    auto id=stand.focus.at(oak);
    check(id>=0);
    auto b=world.trees.at(id).support;
    for(auto yaw:{.35,.35+std::acos(-1.)}){
        sample(reversal,world,raster,View((b.lo+b.hi)*.5,yaw,0),32);
        check(reversal.prior[id]);
    }
    check(reversal.newHits>0);
    std::cout<<"scene,reach_m,frames,rays,world_tests,tiled_tests,matched_pairs,new_ids,entries,peak_entries,world_ms,project_ms,tiled_test_ms\n";
    for(auto &[key,a]:stats){
        auto &[scene,range]=key;
        check(a.frames==(scene=="flight"?128:40));
        std::cout<<scene<<','<<range<<','<<a.frames<<','<<a.rays<<','<<a.worldTests<<','<<a.binTests<<','<<a.hits
                 <<','<<a.newHits<<','<<a.entries<<','<<a.peak<<','<<a.columnsMs<<','<<a.projectMs<<','<<a.testMs<<'\n';
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
