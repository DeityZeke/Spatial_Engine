#include "../benchmarks/pick_comparison.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using Map=Uplands::Map;
constexpr double halfPi=std::numbers::pi/2;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("seam_replay.cpp "+std::to_string(loc.line()));
}

// Probe both sides of zero and the exact dividing face in engine ticks.
// The same physical face is the positive cell's minimum and is excluded
// from the negative cell, even with one or both parcels in stock.
void signedFaces(Terrain &t,Walker home) {
    constexpr int z=188;
    int y=std::min(t.world().surface(-1,z),t.world().surface(0,z))-1;
    auto original=t.world().sample(0,y,z);
    check(Geology::solid(original));
    int top[2]={t.world().surface(-1,z),t.world().surface(0,z)};
    check(std::abs(top[0]-top[1])<6);
    auto inspect=[&](const Terrain &site,int removed){
        for(double x:{-spatial::pitch,-.000001,0.,.000001,spatial::pitch}) {
            Vec p{x,y+.5,z+.5};
            for(int i=0;i<2;++i) {
                spatial::Cell first=(i-1)*1024;
                spatial::GridBox box{{first,y*1024,z*1024},{first+1024,(y+1)*1024,(z+1)*1024}};
                auto tick=spatial::index(x);
                bool owns=i==(x<0?0:1);
                check((tick>=first && tick<first+1024)==owns);
                check(box.bounds().contains(p)==owns);
                if(owns)check((site.materialAt(p)==Rock::air)==(i<removed));
            }
        }
    };
    inspect(t,0);
    for(int i=0;i<2;++i) {
        Walker w{{i-.5,top[i]+2.,z+.5},0,-halfPi};
        for(int k=top[i]-1;k>=y;--k){
            auto hit=t.target(w);
            check(hit && hit->cell==Terrain::Cell{i-1,k,z});
            t.excavate(w);
        }
        inspect(t,i+1);
        auto bytes=t.checkpoint(home);
        t=Terrain::restore(bytes,home);
        check(t.checkpoint(home)==bytes);
        inspect(t,i+1);
    }
    for(int i=1;i>=0;--i){
        Walker w{{i-.5,top[i]+2.,z+.5},0,-halfPi};
        for(int k=y;k<top[i];++k)t.replace(w);
        inspect(t,i);
    }
    check(t.world().sample(0,y,z)==original && t.world().count()==0);
}

// Discrete occupancy probing and bisection rather than the sheet's
// triangle walk. Reject fixtures that start in solid or straddle a void.
void compare(const Terrain &t,Walker w,int expectedRegion) {
    auto at=[&](double distance){return t.materialAt(w.eye+w.forward()*distance);};
    double hi=0;
    while(hi<=14. && at(hi)==Rock::air)hi+=1./256;
    check(hi>0 && hi<=14. && Geology::solid(at(hi)));
    double lo=hi-1./256;
    for(int j=0;j<32;++j){
        double mid=(lo+hi)/2;
        (at(mid)==Rock::air?lo:hi)=mid;
    }
    auto normal=t.target(w);
    check(survey_check::samePick(normal,t.target(w,Terrain::Picking::provider)));
    check(normal && normal->region==expectedRegion && normal->kind==at(hi));
    check(std::abs(normal->metres-hi)<1.e-7);
}
void border(Terrain &t,Walker home,int edge,int sign) {
    // Select a quiet boundary with agreement within 1 m at the join.
    int x=edge-(sign==1),z=Map::z0+55;
    t.uplands->admit(t.world());
    for(;z<Map::z0+Map::edge-16;++z){
        double y=t.world().surface(x,z);
        if(std::abs(y-t.uplands->top(edge+.001*sign,z+.5))<1. &&
           std::abs(y-t.uplands->top(edge+2.*sign,z+.5))<1.)break;
    }
    check(z<Map::z0+Map::edge-16);
    int y=t.world().surface(x,z);
    Terrain::Cell cell{x,y-1,z};
    Walker in{{edge-.10*sign,y+2.,z+.5},sign*halfPi,-1.42};
    Walker out{{edge+.10*sign,y+2.,z+.5},-sign*halfPi,-1.42};
    Walker down{{x+.5,y+2.,z+.5},0,-halfPi};
    auto probe=[&]{compare(t,in,2);compare(t,out,-1);};
    probe();
    t.prepare(in.eye);
    probe();
    check(t.resident(cell)==t.world().sample(x,y-1,z));
    auto unchanged=t.checkpoint(home);
    t.excavate(in);t.excavate(out);t.replace(in);
    check(t.checkpoint(home)==unchanged);
    t.excavate(down);
    check(t.resident(cell)==Rock::unknown && t.world().count()==1);
    probe();
    t.prepare(in.eye);
    check(t.resident(cell)==Rock::air);
    t.prepare(in.eye+Vec{-sign*256.,0,0});
    check(t.resident(cell)==Rock::unknown);
    probe();
    auto bytes=t.checkpoint(home);
    t=Terrain::restore(bytes,home);
    check(t.checkpoint(home)==bytes);
    t.prepare(in.eye);
    probe();
    t.replace(down);
    check(!t.world().count());
    probe();
    std::cout<<" seam "<<edge<<" z "<<z;
}
void replay(const char *name,save::Bytes bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    std::cout<<name<<" bytes "<<bytes.size();
    signedFaces(t,w);
    border(t,w,Map::x0,1);
    border(t,w,Map::x0+Map::edge,-1);
    std::cout<<" signed and crossing casts passed\n";
}
}
int main(int argc,char **argv){
    check(argc==1 || argc==3);
    Terrain t;
    t.populate(true,true,3701,true,Map::Recipe::wild);
    Walker home;
    t.visitScenic(home,t.uplands->land().landmark(0));
    check(!t.torch);
    t.visit(home,4);
    check(t.torch==1);
    replay("fresh",t.checkpoint(home));
    if(argc==3) {
        replay("grid",save::read(argv[1]));
        replay("mesh",save::read(argv[2]));
    }
}
