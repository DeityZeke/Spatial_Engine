#include "chamber.hpp"
#include "reachable.hpp"
#include <random>
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace formations;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("reachable capacity at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-11,at);
}

SpaceRegion air(Box box) {
    return {box,{3,2,1},SpaceStatus::known,{ConvexSpace::box(box)},{}};
}

// A single rising or descending corner. The horizontal slice is a
// right triangle, so height to volume is genuinely cubic.
void corners() {
    for(bool tipAtTop:{false,true}) {
        auto box=air({{0,0,0},{1,1,1}});
        auto &space=box.free.front();
        auto rock=space;
        Vec normal{1,tipAtTop?1.:-1.,1},onPlane{0,tipAtTop?1.:0.,0};
        check(space.clip(normal,onPlane) && rock.clip(normal*(-1),onPlane));
        box.solids.push_back({rock,1});
        auto curve=CapacityCurve::make({&box,1}).value();
        check(curve.bottom()==0 && curve.top()==1);
        near(curve.capacity(),1./6);
        near(curve.level(-1),0);
        near(curve.level(2.),1);
        double previous=0;
        for(int i=0;i<=256;++i) {
            double y=i/256.,leg=tipAtTop?1-y:y;
            double expected=(tipAtTop?1-leg*leg*leg:leg*leg*leg)/6;
            double v=curve.capacity(y);
            near(v,expected);
            check(v>=previous);
            near(v,box.capacity(y).value());
            near(curve.area(y),i==256?0.:leg*leg/2);
            check(std::abs(curve.level(v)-y)<2.e-10);
            previous=v;
        }
    }
}

void detour() {
    // Three rows, with paths at 0.375 and 0.875. At the lower sill
    // both sides are still separate. The first wet detour joins them.
    std::vector<SpaceRegion> parts;
    for(int x=0;x<3;++x)for(int z=0;z<3;++z) {
        Vec p{double(x),0,double(z)};
        auto r=air({p,p+Vec{1,1,1}});
        if(x==1) {
            Vec h{0,z==0?.375:.875,0};
            r.free[0]=ConvexSpace::box({p+h,r.region.hi});
            r.solids.push_back({ConvexSpace::box({p,p+h+Vec{1,0,1}}),1});
        }
        parts.push_back(std::move(r));
    }
    Vec seed{.5,.125,2.5};
    for(int order=0;order<2;++order) {
        check(!CapacityCurve::make(parts));
        for(double y:{.25,.375,.5,.875,1.}) {
            double v=y*3;
            if(y>.375)v+=3*y+y-.375+2*std::max(0.,y-.875);
            near(reachableCapacity(parts,seed,y).value(),v);
        }
        std::reverse(parts.begin(),parts.end());
    }
    check(!reachableCapacity(parts,seed,.125));
    check(!reachableCapacity(parts,{1.5,.25,1.5},1));
    check(!reachableCapacity(parts,{4,.25,1.5},1));
    ++parts.front().stamp.edits;
    check(!reachableCapacity(parts,seed,1));
    parts.front().status=SpaceStatus::unavailable;
    check(!reachableCapacity(parts,seed,1));
}

void oblique() {
    // Compare the retained integral with direct geometric clips near
    // Red Basin. Normalize each error by the free part's own volume.
    std::mt19937 random(2);
    auto sample=[&]{return random()/2147483648.-1.;};
    Vec lo{-106,-8,630};
    for(double size:{.5,.0625,Outcrop::fine})for(int i=0;i<1000;++i) {
        auto r=air({lo,lo+Vec{size,size,size}});
        auto &part=r.free.front();
        auto other=part;
        Vec plane{sample(),sample(),sample()};
        Vec p=lo+Vec{.5+.3*sample(),.5+.3*sample(),.5+.3*sample()}*size;
        check(part.clip(plane,p) && other.clip(plane*(-1.),p));
        r.solids.push_back({other,1});
        auto curve=CapacityCurve::make({&r,1}).value();
        double last=0;
        for(int j=1;j<20;++j) {
            double y=std::lerp(curve.bottom(),curve.top(),j/20.);
            double v=curve.capacity(y);
            check(v>=last && std::abs(v-r.capacity(y).value())<=1.e-9*curve.capacity());
            check(std::abs(y-curve.level(v))<1.e-10);
            last=v;
        }
    }
}

void partitions() {
    Box whole{{-3,-1,-5},{1,1,0}};
    std::vector<SpaceRegion> parts;
    for(int x=-3;x<1;++x)for(int z=-5;z<0;++z)for(int y=-1;y<1;++y) {
        Vec p{double(x),double(y),double(z)};
        parts.push_back(air({p,p+Vec{1,1,1}}));
    }
    auto reference=air(whole);
    auto one=CapacityCurve::make({&reference,1}).value();
    auto many=CapacityCurve::make(parts).value();
    check(one.storageBytes()==many.storageBytes());
    for(int i=0;i<=320;++i) {
        double y=i/160.-1.;
        check(one.capacity(y)==many.capacity(y));
        near(many.level(one.capacity(y)),y);
    }
    // Two floor heights with a rising area at a shelf.
    parts.resize(2);
    parts[0]=air({{0,0,0},{1,2,1}});
    parts[1]=air({{1,1,0},{2,2,1}});
    auto shelf=CapacityCurve::make(parts).value();
    near(shelf.area(.5),1.);
    near(shelf.area(1.),2.);
    near(shelf.capacity(1.25),1.5);
    near(shelf.level(1.5),1.25);
    ++parts[1].stamp.geometry;
    check(!CapacityCurve::make(parts));
    parts[1].status=SpaceStatus::unavailable;
    check(!CapacityCurve::make(parts));
}

void fineWeb() {
    BasinSite site(Geology{});
    double d=Outcrop::fine;
    Vec p{-107,-9.75,631},width{.5,.5,.5};
    Vec q=p+Vec{.5+d,0,0};
    for(auto lo:{p,q})check(site.carve(site.generation(),{lo,lo+width}));
    Box tool{p+Vec{.5,.25,.25},p+Vec{.5+d,.25+d,.25+d}};
    for(int phase=0;phase<5;++phase) {
        if(phase==1 || phase==2)check(site.carve(site.generation(),tool,SIZE_MAX,phase==1));
        if(phase>2)check(site.mend(site.generation()));
        int halves=std::min(phase,4-phase);
        auto whole=site.space({p,q+width});
        auto input=std::span{&whole,1};
        // One full dry component above the sill cannot be retained
        // as one common-level basin for inventories below it.
        check(!CapacityCurve::make(input));
        near(*whole.capacity(),.25+halves*d*d*d/2);
        Vec seed=p+Vec{.25,.125,.25};
        for(double h:{0.,d*.5,d,.25}) {
            double wet=.25*std::min(.5,.25+h),v=wet;
            double u=std::min(d,h);
            if(halves && h>0)v+=wet+(halves==1?d*u*u*.5:d*d*u);
            near(reachableCapacity(input,seed,tool.lo.y+h).value(),v);
        }
    }
}

void survey() {
    BasinSite site(Geology{});
    using C=Chamber;
    check(C::prepare(site));
    auto lower=C::tool;
    lower.lo.y-=.75;
    lower.hi.y-=.75;
    auto left=C::wall,right=left;
    left.hi.x=right.lo.x=-106.25;
    for(int state=0;state<4;++state) {
        if(state)check(site.carve(site.generation(),state==3?lower:C::tool,SIZE_MAX,state==1));
        auto src=std::array{site.space(C::room),site.space(right)};
        auto dst=std::array{site.space(C::shaft),site.space(left)};
        auto a=CapacityCurve::make(src);
        auto b=CapacityCurve::make(dst);
        check(a && b);
        for(int i=0;i<=512;++i) {
            double d=i/256.,y=C::room.lo.y+d;
            auto h=std::clamp(d-1.,0.,.5);
            double upper=state==0?0.:state==1?.125*h*h:.125*h;
            double extra=state==3?.125*std::clamp(d-.25,0.,.5):0.;
            near(a->capacity(y),4*d+upper+extra);
            near(b->capacity(y),.25*d+upper+extra);
            near(a->level(4*d+upper+extra),y);
            near(b->level(.25*d+upper+extra),y);
        }
        if(state!=3) {
            check(a->level(4)==C::sill);
            check(b->level(.25)==C::sill);
        }
        auto all=std::array{site.space(C::room),site.space(C::wall),site.space(C::shaft)};
        for(double d:{.25,.5,1.,1.125,1.5,2.}) {
            double y=C::room.lo.y+d;
            double expected=a->capacity(y);
            if(state && d>(state==3?.25:1.))expected+=b->capacity(y);
            near(reachableCapacity(all,C::inside,y).value(),expected);
        }
    }
}
}
int main(){corners();detour();oblique();partitions();fineWeb();survey();}
