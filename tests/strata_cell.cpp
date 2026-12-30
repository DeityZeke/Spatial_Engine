#include "strata_cell.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
void check(bool pass,std::source_location at=std::source_location::current()) {
    if(!pass)throw std::runtime_error("cell clip at "+std::to_string(at.line()));
}
void near(double a,double b,double scale=1.,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9*scale,at);
}
StrataCell derive(const Strata &s,Box box) {
    auto cell=StrataCell::derive(s,box).value();
    auto size=box.hi-box.lo;
    double unit=size.x*size.y*size.z;
    check(cell.storageBytes()>=sizeof(cell)+cell.pieces.size()*sizeof(StrataCell::Piece));
    for(auto &[t,bottom,rock,sloped]:cell.pieces) {
        check(!sloped);
        for(auto v:{t.a,t.b,t.c}) {
            check(v.x>=box.lo.x && v.x<=box.hi.x && v.z>=box.lo.z && v.z<=box.hi.z);
            check(v.y>=bottom && bottom>=box.lo.y && v.y<=box.hi.y);
        }
        check(cross(t.b-t.a,t.c-t.a).y>0.);
        Vec p=(t.a+t.b+t.c)*(1./3.);
        p.y=(p.y+bottom)*.5;
        check(s.sample(p)==rock);
    }
    check(Strata::total(cell.ledger).volume<=unit*(1.+1.e-9));
    return cell;
}
void split(const Strata &s,Box box) {
    auto parent=derive(s,box);
    Strata::Ledger sum{};
    auto half=(box.hi-box.lo)*.5;
    for(unsigned child=0;child<8;++child) {
        Vec low=box.lo+Vec{child&1?half.x:0.,child&2?half.y:0.,child&4?half.z:0.};
        auto cell=derive(s,{low,low+half});
        for(unsigned i=1;i<sum.size();++i)sum[i].volume+=cell.ledger[i].volume;
    }
    for(unsigned i=1;i<sum.size();++i)
        near(sum[i].volume,parent.ledger[i].volume,8*half.x*half.y*half.z);
}

void masks() {
    // In each triangular half, one high corner leaves a similar triangle
    // of area fraction (1-y)^2 at height y. Two leave the complement
    // of y^2. Integrating from y to 1 gives the volume above a bed.
    auto above=[](unsigned highs,double y) {
        double u=1.-y;
        if(highs==1)return u*u*u/3.;
        if(highs==2)return u-(1.-y*y*y)/3.;
        return highs?u:0.;
    };
    constexpr Vec o{-86.5,-5.25,641.};
    for(double side=.5;side>=1./128;side*=.5)for(unsigned mask=0;mask<16;++mask) {
        Strata::Layout l;
        l.x={o.x,o.x+side};l.z={o.z,o.z+side};l.bottom=-8;
        l.beds={{-8,Rock::shale},{o.y+.25*side,Rock::sandstone},{o.y+.75*side,Rock::shale}};
        for(unsigned i=0;i<4;++i) {
            double h=o.y+side*((mask>>i)&1);
            l.nodes.push_back({h,h,h,Rock::shale,Rock::shale});
        }
        Strata source(l);
        Box box{o,o+Vec{side,side,side}};
        auto v=derive(source,box);
        check(v.pieces.empty()==(mask==0));
        auto expected=[&](double y) {
            auto common=(mask&1)+(mask>>3);
            return .5*(above(common+((mask>>1)&1),y)+above(common+((mask>>2)&1),y));
        };
        double sand=expected(.25)-expected(.75),unit=side*side*side;
        auto sandstone=v.ledger[unsigned(Rock::sandstone)];
        auto full=Geology::inventory(Rock::sandstone,unit);
        near(sandstone.volume,sand*unit,unit);
        near(sandstone.mass,sand*full.mass,full.mass);
        near(sandstone.capacity,sand*full.capacity,full.capacity);
        near(sandstone.energy,sand*full.energy,full.energy);
        near(v.ledger[unsigned(Rock::shale)].volume,(expected(0.)-sand)*unit,unit);
        split(source,box);
    }
}

void plane() {
    // Mixed slope across several irregular station intervals. Integrate
    // the positive part of h-y twice, analytically, over each footprint.
    Strata::Layout l;
    l.x={-1,-.33,.125,1};l.z={-1,-.15,.3,1};l.bottom=-4;
    l.beds={{-4,Rock::granite},{0,Rock::shale},{.0625,Rock::limestone}};
    constexpr double dx=1.75,dz=-.625;
    for(double z:l.z)for(double x:l.x) {
        double h=dx*x+dz*z;
        l.nodes.push_back({h,h,h,Rock::granite,Rock::granite});
    }
    Strata s(l);
    for(double side:{.5,.25,.125,1./128})for(int i=-5;i<=5;++i) {
        Vec p{side*(i/7.-.5),-.5*side,-.375*side};
        Box b{p,p+Vec{side,side,side}};
        auto v=derive(s,b);
        auto integral=[&](double y) {
            y=std::clamp(y,b.lo.y,b.hi.y);
            auto f=[&](double x,double z) {
                double d=std::max(0.,dx*x+dz*z-y);
                return d*d*d/(6*dx*dz);
            };
            return f(b.hi.x,b.hi.z)-f(b.lo.x,b.hi.z)-f(b.hi.x,b.lo.z)+f(b.lo.x,b.lo.z);
        };
        double unit=side*side*side;
        near(v.ledger[unsigned(Rock::granite)].volume,integral(b.lo.y)-integral(0),unit);
        near(v.ledger[unsigned(Rock::shale)].volume,integral(0)-integral(.0625),unit);
        near(v.ledger[unsigned(Rock::limestone)].volume,integral(.0625)-integral(b.hi.y),unit);
        split(s,b);
    }
}

void folded() {
    for(bool lower:{false,true}) {
        Strata::Layout l;
        l.x=l.z={-1.,-.25,.25,1.};l.bottom=-2;
        l.joinedFloor=true;l.openZ=1;l.lowerEnvelope=lower;
        l.beds={{-2,Rock::clay},{.5,Rock::sandstone}};
        for(size_t row=0;row<l.z.size();++row)for(double x:l.x) {
            double h=.5+(lower?-.5:.5)*std::abs(x);
            l.folds.push_back({unsigned(l.nodes.size()),x});
            l.nodes.push_back({h,h,h,Rock::clay,Rock::clay});
        }
        Strata s(l);
        Box box{{-.5,0,-.5},{.5,1,.5}};
        auto before=s.checkpoint();
        near(Strata::total(derive(s,box).ledger).volume,lower?.375:.625);
        split(s,box);
        check(before==s.checkpoint());
        check(s.dig(s.revision(),5,Strata::floor,.25));
        auto current=Strata::restore(l,s.checkpoint());
        split(current,box);
        auto all=derive(current,{{-1,-2,-1},{1,1,1}});
        auto original=Strata(l).retained();
        for(unsigned i=1;i<original.size();++i)
            near(all.ledger[i].volume+current.stock()[i].volume,original[i].volume);
    }
}

void limits() {
    Strata::Layout l;
    l.x=l.z={-2,-1,0,1,2};l.bottom=-1;
    l.nodes.assign(25,{0,0,0,Rock::sandstone,Rock::granite});
    l.nodes[13]={0,1,2,Rock::sandstone,Rock::granite};
    Strata s(l);
    Box edge{{-1,-1,-1},{0,0,0}};
    near(derive(s,edge).ledger[unsigned(Rock::sandstone)].volume,1.);
    check(derive(s,{{-1,0,-1},{0,1,0}}).pieces.empty());
    auto bad=[&](Box b){check(!StrataCell::derive(s,b));};
    bad({edge.lo,{.1,0,0}});
    bad({{-3,-1,-1},edge.hi});
    bad({{-1,-2,-1},edge.hi});
    bad({edge.lo,edge.lo});
    bad({edge.hi,edge.lo});
    bad({edge.lo,{0,std::numeric_limits<double>::infinity(),0}});
    bad({edge.lo,{0,0,std::numeric_limits<double>::quiet_NaN()}});
    l.beds={{-1,Rock::clay}};l.dipX=.1;
    check(!StrataCell::derive(Strata(l),edge));
}
}

int main() {
    masks();
    plane();
    folded();
    limits();
}
