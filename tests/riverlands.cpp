#include "terrain.hpp"
#include "riverlands.hpp"
#include "save_file.hpp"
#include <iostream>
#include <source_location>
using namespace clearing;
using spatial::Riverlands;
using spatial::Geology;

namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Riverlands check on line "+std::to_string(line.line()));
}
void trial(unsigned seed) {
    Riverlands plan{seed};
    Terrain t;
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    auto &g=t.world();
    Geology prior(4000,384,3701,seed,true);
    check(g.riverlands() && !prior.riverlands());
    auto &east=*t.uplands;
    auto &map=east.land();
    std::cout<<"seed "<<seed<<" pass "<<east.crown->i0<<","<<east.crown->j0<<std::endl;
    check(g.sample(prior.column(425,-600),0)==spatial::Rock::unknown);
    for(auto p:{Vec{-255.5,0,1269.5},Vec{-211.5,0,-16.5},Vec{-880.5,0,18.5},Vec{.5,0,36.5},
                Vec{292.5,0,266.5},Vec{-92.5,0,644.5}}) {
        int x=int(std::floor(p.x)),z=int(std::floor(p.z));
        auto a=g.column(x,z),b=prior.column(x,z);
        check(a.elevation==b.elevation);
        for(int y=-64;y<=90;++y)check(g.sample(a,y)==prior.sample(b,y));
    }
    // Follow each complete route through the actual accepted terrain.
    auto wet=[&](double x,double z) {
        if(Uplands::contains({x,0,z})) {
            if(east.top(x,z)>=plan.stage(z))return false;
        } else {
            int i=int(std::floor(x)),j=int(std::floor(z));
            auto c=g.column(i,j);
            check(c.elevation==g.relief(i+.5,j+.5));
            if(c.elevation>=plan.stage(z) || c.top>=plan.stage(z))return false;
        }
        return true;
    };
    for(int z=-1330;z<2000;++z) {
        if(!wet(plan.course(z),z)){std::cerr<<"main blocked "<<z<<std::endl;check(false);}
        check(plan.stage(z)>=plan.stage(z+1));
    }
    for(unsigned i=0;i<std::size(plan.branches);++i) {
        auto b=plan.branches[i];
        for(int n=0;n<=2000;++n) {
            double f=n/2000.,z=plan.branchZ(i,f);
            double x=std::lerp(b.headX,plan.course(b.joinZ),f);
            if(!wet(x,z)){std::cerr<<"tributary "<<i<<" blocked "<<x<<","<<z<<std::endl;check(false);}
            if(n)check(z>plan.branchZ(i,(n-1)/2000.));
        }
    }
    for(int z=1370;z<=1640;z+=10)for(int x=-108;x<=118;x+=10)check(wet(x,z));
    for(int j=0;j<map.n;++j)
        check(std::abs(map.height(0,j)-g.relief(map.x0,map.z0+map.pitch*j))<.032);
    for(int k=0;k<Riverlands::count;++k) {
        auto p=plan.labels[k];
        check(plan.at(p.x,p.z).area==k);
    }
    Walker w;
    check(t.visitGallery(w));
    auto save=t.checkpoint(w);
    Walker restored;
    auto next=Terrain::restore(save,restored);
    check(next.world().riverlands() && next.checkpoint(restored)==save);
    auto ref=prior.checkpoint();
    check(Geology::restore(ref).checkpoint()==ref);
}
}
int main(int argc,char **argv) {
    try {
        for(unsigned seed:{3701u,1u,7793u,9187u})trial(seed);
        for(int i=1;i<argc;++i) {
            Walker w;
            auto original=spatial::save::read(argv[i]);
            auto old=Terrain::restore(original,w);
            check(!old.world().riverlands() && old.checkpoint(w)==original);
            std::cout<<"preserved "<<argv[i]<<"\n";
        }
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
