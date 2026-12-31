#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("terrain geometry at line "+std::to_string(where.line()));
}

// Independent reference. Sample the recipe directly, compose triangle
// barycentrics and bisect a descending line, without a cache or the DDA.
double height(const Geology &g,double x,double z) {
    double a=std::floor(x-.5)+.5,b=std::floor(z-.5)+.5;
    double u=x-a,v=z-b;
    auto at=[&](double i,double j){return float(g.relief(i,j));};
    return at(a,b)*(1.-std::max(u,v))+at(a+1,b+1)*std::min(u,v)+
           std::abs(u-v)*(u>=v?at(a+1,b):at(a,b+1));
}

void exercise(unsigned seed) {
    Terrain t;
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    auto &g=t.world();
    unsigned samples=0,rays=0;
    double old=0,error=0,distance=0;
    Vec low{};
    using Clock=std::chrono::steady_clock;
    double elapsed=0;
    for(auto base:{Vec{981,0,1955},Vec{-1035,0,-665},Vec{-1720,0,-500},Vec{-74,0,-197}}) {
        Vec eye{base.x,height(g,base.x,base.z)+4,base.z};
        auto pages=t.prepare(eye);
        t.projectCorners(pages);
        for(int n=0;n<128;++n) {
            double x=base.x-9+n*.147,z=base.z-8+((n*35)%127)*.13;
            int i=int(std::floor(x)),k=int(std::floor(z));
            double h=height(g,x,z);
            auto flat=g.surface(i,k);
            if(flat!=std::floor(g.relief(i+.5,k+.5)+.5))continue;
            if(h>flat+.18 && base.x==981)low={x,h,z};
            old=std::max(old,std::abs(flat-h));
            error=std::max(error,std::abs(t.supportHeight(x,z)-h));
            check(error<1.e-7);
            check(Geology::solid(t.materialAt({x,h-.00001,z})));
            check(t.materialAt({x,h+.00001,z})==Rock::air);
            ++samples;
            Walker w{{x,h+3.,z},.51*n,-1.34};
            auto d=w.forward();
            double a=0,b=7;
            for(int k=0;k<38;++k) {
                double mid=(a+b)*.5;
                auto p=w.eye+d*mid;
                if(p.y>height(g,p.x,p.z))a=mid;else b=mid;
            }
            auto p=w.eye+d*b;
            int j=int(std::floor(p.x)),l=int(std::floor(p.z));
            if(g.surface(j,l)!=std::floor(g.relief(j+.5,l+.5)+.5))continue;
            t.exact=false;
            auto start=Clock::now();
            auto pick=t.target(w);
            elapsed+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            t.exact=true;
            auto other=t.target(w,Terrain::Picking::provider);
            check(pick && other && other->cell==pick->cell && other->kind==pick->kind);
            check(std::abs(other->metres-pick->metres)<1.e-8);
            distance=std::max(distance,std::abs(b-pick->metres));
            check(distance<1.e-6 && pick->cell==Terrain::Cell{j,g.surface(j,l)-1,l});
            ++rays;
        }
    }
    check(rays>400 && old>.4 && low.x);
    // A valid WQ9 camera just above a flat cell may now be embedded.
    auto plane=t.skin(low.x,low.z);
    Walker w{{low.x,plane.top+.09,low.z},.1,-1.3},loaded;
    auto data=t.checkpoint(w);
    bool rejected=false;
    try {(void)Terrain::restore(data,loaded);}catch(const std::invalid_argument &){rejected=true;}
    check(rejected);
    check(data.at(3)=='B' && (data.at(9)&32));
    data.at(9)&=~32u;
    data.resize(data.size()-4);
    records::Writer previous{std::move(data)};
    records::seal(previous);
    auto upgraded=Terrain::restore(previous.data,loaded);
    check(std::abs(loaded.eye.y-low.y-.09)<1.e-7);
    w.eye=low+Vec{0,3,0};
    w.pitch=-1.47;
    auto hit=t.target(w);
    check(hit.has_value());
    auto p=w.eye+w.forward()*hit->metres;
    t.excavate(w);
    check(g.inventory().volume==1 && t.materialAt(p-Vec{0,.1,0})==Rock::air);
    check(std::abs(t.supportHeight(p.x,p.z)-p.y+1)<1.e-6);
    auto saved=t.checkpoint(w);
    auto copy=Terrain::restore(saved,loaded);
    check(copy.checkpoint(loaded)==saved && copy.world().inventory().volume==1.);
    check(std::abs(copy.supportHeight(p.x,p.z)-p.y+1)<1.e-6);
    copy.replace(loaded);
    check(!copy.world().count() && std::abs(copy.supportHeight(p.x,p.z)-p.y)<1.e-6);
    copy.follow=true;
    loaded.eye=low+Vec{0,2.4,0};
    for(int j=0;j<80;++j) {
        auto before=loaded.eye;
        copy.move(loaded,1,0,0,.12);
        check(length(loaded.eye-before)<.36 && loaded.eye.z>before.z);
        check(loaded.eye.y>height(copy.world(),loaded.eye.x,loaded.eye.z));
    }
    check(metreSite(g,-210,-16) && t.supportHeight(-210.66,-15.4)==g.surface(-211,-16));
    auto east=t.supportHeight(1500.7,1740.9);
    t.uplands->publish([](auto,auto){});
    t.uplands->retire();
    check(!t.uplands->live() && t.supportHeight(1500.7,1740.9)==east);
    std::cout<<seed<<','<<samples<<','<<rays<<','<<old<<','<<error<<','<<distance<<','<<elapsed/rays<<'\n';
}
}
int main() {
    std::cout<<"seed,points,rays,max_old_offset_m,max_support_error_m,max_hit_error_m,pick_us\n";
    for(auto seed:{3701u,7793u,9013u})exercise(seed);
}
