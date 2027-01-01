#include "sx_ray.hpp"
#include "../game/content/mvx_fixture.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

namespace {
using namespace sxray;
using Clock=std::chrono::steady_clock;
using Rays=std::vector<Ray>;
using Cells=std::vector<Cell>;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
struct Batch {
    const char *name;
    int width;
    bool aligned;
    Cells cells{};
    Rays rays{};
    std::vector<spatial::Rigid> poses{};
    Ray local(size_t i) const {return poses.empty()?rays[i]:rays[i].local(poses[i]);}
};
std::mt19937 rng(1234);
double unit() {return std::uniform_real_distribution<double>(0,1)(rng);}

Batch stove(bool axial,std::filesystem::path path=std::filesystem::path(__FILE__).parent_path().parent_path()/"examples/Cast_iron_stove.mvx") {
    using namespace clearing::mvx;

    std::ifstream f(path,std::ios::binary|std::ios::ate);
    check(f && f.tellg()==1079179);
    Bytes bytes(1079179);
    check(bool(f.seekg(0).read(reinterpret_cast<char*>(bytes.data()),bytes.size())));
    Reader reader{bytes};
    reader.header(1,497);
    Batch s{axial?"stove_axis":"stove",256,axial};
    Point low{100000,100000,100000},high{-100000,-100000,-100000};
    for(int i=0;i<497;++i) {
        auto p=reader.key();
        auto block=reader.block();
        for(int j=0;j<4096;++j)if(block[j]) {
            Point q;
            for(int k=0;k<3;++k) {
                check(p[k]>=-6251 && p[k]<=6251);
                q[k]=16*p[k]+((j>>(k*4))&15);
                low[k]=std::min(low[k],q[k]);
                high[k]=std::max(high[k],q[k]);
            }
            s.cells.push_back({q,block[j]});
        }
    }
    check(reader.pos==bytes.size() && s.cells.size()==843241);
    // Keep the original 16-cell chunk phase relative to the object.
    for(int k=0;k<3;++k) {
        low[k]=int(std::floor(low[k]/16.))*16;
        high[k]-=low[k]-1;
    }
    for(auto &c:s.cells)for(int k=0;k<3;++k)c.p[k]-=low[k];
    std::cerr<<"Stove cells "<<high[0]<<" x "<<high[1]<<" x "<<high[2]<<"\n";
    for(int i=0;i<8192;++i) {
        bool reverse=i%2;
        double x=unit()*high[0],y=unit()*high[1];
        Vec p{x,y,reverse?high[2]+4.:-4.};
        Vec d{axial?0:.25*unit()-.125,axial?0:.25*unit()-.125,reverse?-1.:1.};
        s.rays.push_back({p,d,512});
    }
    return s;
}
[[maybe_unused]] Batch tunnel() {
    Batch s{"tunnel",64,false};
    for(int x=0;x<64;++x)for(int y=0;y<64;++y)for(int z=0;z<64;++z) {
        int r=(y-32)*(y-32)+(z-32)*(z-32);
        if(r>=13*13)s.cells.push_back({{x,y,z},unsigned(r<16*16?(rng()%15<<12)|1:1)});
    }
    for(int i=0;i<8192;++i)
        s.rays.push_back({{32,32,32},{unit()-.5,unit()-.5,unit()-.5},128});
    return s;
}
[[maybe_unused]] Batch distance(bool sparse) {
    Batch s{sparse?"span":"placed",sparse?4096:128,false};
    for(int j=0;j<16;++j)for(int k=0;k<16;++k)
        s.cells.push_back({{s.width-1,8*j,8*k},1});
    for(int i=0;i<(sparse?512:4096);++i) {
        // All starts are outside. The surface and positive overlap
        // queries agree for these complete, axis-aligned boxes.
        double y=unit()*120,z=unit()*120;
        Vec p{-1,y,z};
        Vec goal{double(s.width-1),8.*(rng()%16)+unit()*1.75,8.*(rng()%16)+unit()*1.75};
        Vec d=goal-p;
        d=d*(1./length(d));
        if(!sparse) {
            // Sixteen rays per rigid pose. The local evidence stays unchanged.
            auto pose=spatial::Rigid::rotation({1,2,3},(i/16)*.017,{60,2,3});
            s.poses.push_back(pose);
            p=pose.point(p);
            d=pose.direction(d);
        }
        s.rays.push_back({p,d,s.width+256.});
    }
    return s;
}
void same(Hit h,Hit expected) {
    check(h.value==expected.value && h.p==expected.p &&
          (!h.value || std::abs(h.entry-expected.entry)<1.e-9));
}
template<bool bundle=false,class F> void measure(int rep,const Batch &s,const std::vector<Hit> &control,const char *label,
                              size_t bytes,double prepare,F trace,size_t withScratch=0) {
    std::vector<Hit> out(s.rays.size());
    for(int batch=0;batch<2;++batch) {
        Work w;
        auto start=Clock::now();
        if constexpr(bundle) {
            for(size_t i=0;i<out.size();i+=16)trace(i,std::span<Hit,16>(out.data()+i,16),w);
        } else for(size_t i=0;i<out.size();++i)out[i]=trace(i,w);
        double us=elapsed(start);
        int hits=0;
        for(size_t i=0;i<out.size();++i) {
            same(out[i],control[i]);
            hits+=out[i].value!=0;
        }
        if(!batch)continue;
        std::cout<<s.name<<','<<label<<','<<rep<<','<<s.cells.size()<<','<<out.size()<<','
                 <<hits<<','<<bytes<<','<<withScratch<<','<<prepare<<','<<us<<','<<us*1000/out.size()<<','
                 <<w.coarse<<','<<w.fine<<','<<w.masks<<','<<w.exact<<','<<w.rejected<<'\n';
    }
}
void pass(int rep,const Batch &s,const std::vector<Hit> &expected,bool boxes,bool bundle) {
    if(boxes) {
        spatial::Scene scene;
        for(auto [p,v]:s.cells) {
            Vec a=vec(p);
            scene.items.push_back({unsigned(scene.items.size()+1),spatial::Box{a,a+Vec{1,1,1}},v});
        }
        auto convert=[&](spatial::Result q) {
            check(q.complete);
            if(!q.closestKnown)return Hit{};
            auto h=*q.closestKnown;
            auto c=s.cells.at(h.id-1);
            return Hit{c.p,c.value,h.metres};
        };
        measure(rep,s,expected,"scene",sizeof(scene)+scene.items.capacity()*sizeof(spatial::Item),0,
                [&](size_t i,Work &){
                    auto r=s.local(i);
                    return convert(scene.first(r.p,r.d,r.end));
                });
        auto start=Clock::now();
        spatial::ObstacleField indexed;
        auto geometry=std::make_shared<spatial::Obstacles>(scene);
        indexed.add(geometry);
        indexed.indexPlacements();
        auto us=elapsed(start);
        auto bytes=sizeof(indexed)+indexed.storageBytes()+sizeof(*geometry)+geometry->storageBytes();
        measure(rep,s,expected,"bounds",bytes,us,[&](size_t i,Work &){
            auto r=s.local(i);
            return convert(indexed.first(r.p,r.d,r.end));
        });
    }
    constexpr const char *names[]={"direct","dda","hdda","prefix","footprint","axis","paged","line","mvx16","packed","axial","tight"};
    std::array modes{direct,dda,hdda,prefix,footprint,axis,paged,line,mvx16,packed,axial,tight};
    if(rep%2)std::reverse(modes.begin(),modes.end());
    for(auto mode:modes) {
        if(!s.aligned && alignedOnly(mode))continue;
        if(s.width>256 && (mode==direct || mode==paged || mode==line || mode==mvx16))continue;
        auto start=Clock::now();
        Grid g(s.width,s.cells,mode);
        auto us=elapsed(start);
        measure(rep,s,expected,names[mode],g.counted(),us,[&](size_t i,Work &w){
            return g.trace(s.local(i),w);
        },g.highWater());
        if(bundle && mode==packed) {
            measure<true>(rep,s,expected,"packet",g.counted(),us,[&](size_t i,std::span<Hit,16> out,Work &w){
                g.packet(std::span<const Ray,16>(s.rays.data()+i,16),out,w);
            },g.highWater());
        }
    }
}
[[maybe_unused]] void run(const Batch &s,bool boxes=false,bool bundle=false) {
    std::vector<Hit> expected;
    {
        Grid control(s.width,s.cells,dda);
        Work w;
        for(size_t i=0;i<s.rays.size();++i)expected.push_back(control.trace(s.local(i),w));
    }
    for(int rep=0;rep<7;++rep)pass(rep,s,expected,boxes,bundle);
}
} // namespace

#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkRays(const std::filesystem::path &path) {
    rng.seed(1234);
    auto model=stove(true,path);
    Grid directGrid(model.width,model.cells,dda);
    Grid packedGrid(model.width,model.cells,packed);
    Work directWork{},singleWork{},packetWork{};
    unsigned hits=0;
    for(int y=0;y<240;y+=4)for(int x=0;x<220;x+=4) {
        std::array<Ray,16> rays;
        std::array<Hit,16> group;
        for(int i=0;i<16;++i)rays[i]={{x+(i&3)+.375,y+(i>>2)+.625,-1.},{0,0,1},258};
        packedGrid.packet(rays,group,packetWork);
        for(int i=0;i<16;++i) {
            auto truth=directGrid.trace(rays[i],directWork);
            same(group[i],truth);
            same(packedGrid.trace(rays[i],singleWork),truth);
            hits+=truth.value!=0;
        }
    }
    check(hits>0);
    return "Stove    "+std::to_string(model.cells.size())+" authored cells\n52800 rays    "+
        std::to_string(hits)+" hits\nPacked single and packet hits agree with DDA.";
}
}
#else
int main() {
    std::cout<<"scenario,method,rep,cells,rays,hits,counted_B,pre_release_B,build_us,batch_us,ns_ray,"
                "coarse_visits,cell_steps,masks,exact_candidates,shape_rejects\n";
    run(distance(true),true);
    run(distance(false),true);
    run(tunnel());
    run(stove(false));
    auto coherent=stove(true);
    run(coherent);
    coherent.name="stove_tile";
    coherent.rays.clear();
    for(double dz:{-1.,1.})for(int y=0;y<240;y+=4)for(int x=0;x<220;x+=4)
        for(int i=0;i<16;++i)
            coherent.rays.push_back({{x+(i&3)+.375,y+(i>>2)+.625,dz>0?-1.:257.},{0,0,dz},258});
    run(coherent,false,true);
}
#endif
