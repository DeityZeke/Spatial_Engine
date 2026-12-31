#include "terrain.hpp"
#include "forest.hpp"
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
    check(wet(-1543,1884)); // western marsh
    for(int z=1370;z<=1640;z+=10)for(int x=-108;x<=118;x+=10)check(wet(x,z));
    for(int j=0;j<map.n;++j)
        check(std::abs(map.height(0,j)-g.relief(map.x0,map.z0+map.pitch*j))<.032);
    for(int k=0;k<Riverlands::count;++k) {
        auto p=plan.labels[k];
        check(plan.at(p.x,p.z).area==k);
    }
    Walker w;
    forest::Stand stand(map,g);
    auto packet=stand.publish();
    std::array<int,Riverlands::count> stems{};
    // Sample land area independently of the two candidate lattices.
    // A woody stem count excludes sedges, undergrowth and scree.
    enum Habitat {eastGrass,outerGrass,riverside,wetland,woods,other};
    auto habitat=[](Vec v,Riverlands::Sample p) {
        if(p.area==Riverlands::prairie) {
            if(p.bank()<60.)return riverside;
            return Uplands::contains(v)?eastGrass:outerGrass;
        }
        if(p.area==Riverlands::marsh)return wetland;
        if(p.area==Riverlands::wetWood)return woods;
        return other;
    };
    std::array<int,other+1> area{},trunks{};
    for(int z=-1990;z<2000;z+=20)for(int x=-1990;x<2000;x+=20) {
        auto p=plan.at(x,z);
        if(p.bank()>0)++area[habitat({double(x),0.,double(z)},p)];
    }
    std::array<int,80*80> copses{};
    size_t total=0;
    for(auto &tree:stand.trees) {
        if(tree.species>=forest::reed)continue;
        auto p=plan.at(tree.p.x,tree.p.z);
        check(p.bank()>0);
        auto h=habitat(tree.p,p);
        ++trunks[h];
        if(h==wetland)check(p.bank()>30.);
        if(h==eastGrass || h==outerGrass)
            ++copses.at(int((tree.p.x+2000)/50)+80*int((tree.p.z+2000)/50));
        ++stems[p.area];++total;
    }
    std::cout<<total<<" trees, "<<packet.size()*4<<" bytes, counts";
    for(int n:stems)std::cout<<" "<<n;
    std::cout<<std::endl;
    check(stems[Riverlands::oldGrowth]>200 && stems[Riverlands::valley]>200 && !stems[Riverlands::lake]);
    std::cout<<"east grass, outer grass, banks, marsh, wet woodland (count @ stems/ha)";
    auto density=[&](Habitat h){check(area[h]>0);return 25.*trunks[h]/area[h];};
    for(auto h:{eastGrass,outerGrass,riverside,wetland,woods})
        std::cout<<" "<<trunks[h]<<"@"<<density(h);
    std::cout<<std::endl;
    for(auto h:{eastGrass,outerGrass}) {
        check(trunks[h]>0 && density(h)<2.);
        check(density(riverside)>2.*density(h));
    }
    check(*std::max_element(copses.begin(),copses.end())>=4);
    check(std::count(copses.begin(),copses.end(),1)>0);
    check(density(wetland)<2. && density(woods)>10.);
    for(int k=0;k<=forest::reed;++k) {
        int index=stand.focus[k];
        check(index>=0 && stand.trees.at(index).species==k);
        check(t.materialAt(stand.viewpoint[k])==spatial::Rock::air);
        if(k<forest::reed)for(bool crown:{false,true}) {
            t.visitScenic(w,stand.inspect(forest::Species(k),crown),.5);
            check(t.materialAt(w.eye)==spatial::Rock::air);
        }
    }
    // Check every tree centre is discoverable via the grid consumed by the shader.
    for(size_t i=0;i<stand.trees.size();++i) {
        auto &tree=stand.trees[i];
        int cell=int((tree.p.x+2000)/16)+250*int((tree.p.z+2000)/16);
        auto first=packet.at(1+4*cell),n=packet.at(2+4*cell);
        check(first+n<=packet.size());
        auto refs=std::span(packet).subspan(first,n);
        check(std::find(refs.begin(),refs.end(),1+250*250*4+i*8)!=refs.end());
    }
    check(t.visitGallery(w));
    auto save=t.checkpoint(w);
    Walker restored;
    auto next=Terrain::restore(save,restored);
    check(next.world().riverlands() && next.checkpoint(restored)==save);
    check(forest::Stand(next.uplands->land(),next.world()).publish()==packet);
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
