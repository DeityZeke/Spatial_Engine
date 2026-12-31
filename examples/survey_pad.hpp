#pragma once
#include "terrain.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>

// Bounded survey adapter shared by the headless mechanical fixtures.
namespace survey_pad {
using namespace clearing;
inline void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok)throw std::runtime_error(std::string(l.file_name())+" line "+std::to_string(l.line()));
}
inline void near(double a,double b,double eps=1e-8,std::source_location l=std::source_location::current()) {
    if(std::abs(a-b)<=eps)return;
    std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(false,l);
}
struct Pad {
    Vec origin;
    Style style;
    Scene floor;
    // Fit a plane to a complete, occupied 4 by 3 m row under four free
    // metres. Require the authoritative survey and client picks to agree.
    Pad(const Terrain &t,Style kind):style(kind) {
        constexpr int x=-310,z=1230;
        int y=t.world().surface(x,z);
        origin={x,double(y),z};
        double total=0;
        for(auto &f:t.world().fragments(x,y-1,z,4,5,3)) {
            (style==Style::grid?gridBox:meshBox)(floor,f.support,unsigned(floor.items.size()+1),0);
            total+=volume(f.support);
        }
        near(total,12);
        for(int i=0;i<4;++i)for(int k=0;k<3;++k) {
            Vec p=origin+Vec{i+.5,0,k+.5};
            check(Geology::solid(t.materialAt(p-Vec{0,.5,0})));
            for(int j=0;j<4;++j)check(t.materialAt(p+Vec{0,.5+j,0})==Rock::air);
            auto hit=t.target(Walker{p+Vec{0,2,0},0,-1.48},Terrain::Picking::provider);
            check(hit && hit->cell==Terrain::Cell{x+i,y-1,z+k});
            verify(p);
        }
    }
    void verify(Vec point) const {
        auto ray=floor.first(point+Vec{0,.5,0},{0,-1,0},1);
        check(ray.complete && ray.closestKnown);
        near(ray.closestKnown->metres,.5,1e-7);
    }
};
inline void run(int argc,char **argv,auto experiment) {
    std::cout<<std::setprecision(10)<<std::unitbuf;
    check(argc==1 || argc==3);
    auto test=[&](const char *label,Style style,const save::Bytes &bytes) {
        Walker w{};
        auto t=Terrain::restore(bytes,w);
        check(t.checkpoint(w)==bytes && t.world().regionSeed()==3701);
        auto begin=std::chrono::steady_clock::now();
        Pad pad(t,style);
        std::cout<<label<<" ground "<<pad.origin.y<<'\n';
        experiment(pad);
        auto end=std::chrono::steady_clock::now();
        check(t.checkpoint(w)==bytes);
        std::cout<<"verified ms "<<std::chrono::duration<double,std::milli>(end-begin).count()<<'\n';
    };
    if(argc==1) {
        Terrain t;
        Walker w{};
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visitEast(w,6);
        test("generated",Style::grid,t.checkpoint(w));
    } else {
        test("grid",Style::grid,save::read(argv[1]));
        test("mesh",Style::mesh,save::read(argv[2]));
    }
}
}
