#include "strata_cell.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
constexpr double inf=std::numeric_limits<double>::infinity();

void check(bool pass,std::source_location at=std::source_location::current()) {
    if(!pass)throw std::runtime_error("strata band at "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1.e-10,
          std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<=tolerance,at);
}

// Heights and bed interfaces expressed in fractions of the probe width.
template<class Surface> Strata layout(Vec o,double h,Surface surface) {
    Strata::Layout l;
    l.bottom=o.y-2*h;
    l.x={o.x,o.x+h};
    l.z={o.z,o.z+h};
    l.beds={{l.bottom,Rock::shale},{o.y+.25*h,Rock::sandstone},{o.y+.75*h,Rock::granite}};
    for(int z:{0,1})for(int x:{0,1}) {
        auto y=o.y+h*surface(double(x),double(z));
        l.nodes.push_back({y,y,y,Rock::shale,Rock::shale});
    }
    return Strata(l);
}

Strata::Ledger probe(const Strata &s,Box b,double lower,double upper) {
    auto result=StrataCell::deriveBand(s,b,lower,upper).value();
    constexpr double eps=1.e-11;
    for(auto &piece:result.pieces) {
        auto [a,c,d]=piece.top;
        check(piece.volume()>0 && cross(c-a,d-a).y>0);
        for(auto p:{a,c,d}) {
            double y=piece.floorAt(p.z);
            check(p.x>=b.lo.x-eps && p.x<=b.hi.x+eps && p.z>=b.lo.z-eps && p.z<=b.hi.z+eps);
            check(y>=b.lo.y-eps && y<=p.y && p.y<=b.hi.y+eps);
            check(y-p.z>=lower-eps && p.y-p.z<=upper+eps);
        }
        auto mid=(a+c+d)*(1./3.);
        if(mid.y-piece.floorAt(mid.z)>eps) {
            mid.y=(mid.y+piece.floorAt(mid.z))*.5;
            check(s.sample(mid)==piece.rock);
        }
    }
    return result.ledger;
}

// In a buried unit cube, the width along Z at Y=y above the ramp
// y-z=a is clamp(y-a,0,1). Integrate that width across each bed.
double integral(double y,double a) {
    if(a==-inf)return y;
    auto square=[](double t){return t>0?t*t:0.;};
    return .5*(square(y-a)-square(y-a-1));
}
void buried(Vec o,double h) {
    auto s=layout(o,h,[](double,double){return 1.;});
    Box b{o,o+Vec{h,h,h}};
    double unit=h*h*h,base=o.y-o.z;
    auto before=s.checkpoint();
    for(double lower:{-inf,-1.,-.75,-.25,0.,.25,.75,1.})
        for(double upper:{-1.,-.5,-.25,0.,.25,.5,1.,inf})if(upper>=lower) {
            auto bins=probe(s,b,base+lower*h,base+upper*h);
            auto above=[&](double y){return integral(y,lower)-integral(y,upper);};
            double lo=0.;
            for(auto &bed:s.layout().beds) {
                double hi=bed.rock==Rock::shale?.25:bed.rock==Rock::sandstone?.75:1.;
                double v=above(hi)-above(lo);
                auto got=bins[unsigned(bed.rock)];
                near(got.volume/unit,v);
                if(!v)check(got.volume==0.);
                else {
                    auto expected=Geology::inventory(bed.rock,v*unit);
                    near(got.mass/expected.mass,1.);
                    near(got.capacity/expected.capacity,1.);
                }
                lo=hi;
            }
        }
    check(before==s.checkpoint());
}

void crossing(Vec o,double h) {
    Box b{o,o+Vec{h,h,h}};
    double unit=h*h*h,base=o.y-o.z;
    // For x >= y >= z the allowed area at fixed y is (1-y)y.
    auto rise=layout(o,h,[](double x,double){return x;});
    auto bins=probe(rise,b,base,inf);
    auto f=[](double y){return y*y*(.5-y/3);};
    near(bins[unsigned(Rock::shale)].volume/unit,f(.25));
    near(bins[unsigned(Rock::sandstone)].volume/unit,f(.75)-f(.25));
    near(bins[unsigned(Rock::granite)].volume/unit,f(1)-f(.75));

    // Coincident terrain and tool planes have zero occupied intersection
    // from above. The complementary query must retain all three layers.
    auto parallel=layout(o,h,[](double,double z){return z;});
    Box crop{o+Vec{.13*h,0,.17*h},o+Vec{.93*h,.83*h,.89*h}};
    for(auto q:{b,crop}) {
        check(StrataCell::deriveBand(parallel,q,base,inf)->pieces.empty());
        auto all=StrataCell::derive(parallel,q).value().ledger;
        auto kept=probe(parallel,q,-inf,base);
        for(size_t i=0;i<all.size();++i)near(kept[i].volume/unit,all[i].volume/unit);
    }
}

void numerical() {
    // Independent midpoint integration of vertical lengths for an
    // oblique surface meeting both ramps inside a three-bed cube.
    constexpr Vec o{-106.,-4.5,629.};
    constexpr double h=.5,base=o.y-o.z;
    auto height=[](double u,double v){return 1.25*u-.75*v+.125;};
    auto s=layout(o,h,height);
    Box b{o,o+Vec{h,h,h}};
    for(auto [lo,hi]:{std::pair{-.375,.125},std::pair{.0625,.375},std::pair{-.5,-.375}}) {
        auto bins=probe(s,b,base+h*lo,base+h*hi);
        constexpr int n=512;
        std::array<double,3> sums{};
        constexpr double levels[]{0.,.25,.75,1.};
        for(int i=0;i<n;++i)for(int j=0;j<n;++j) {
            double u=(i+.5)/n,v=(j+.5)/n;
            for(int k=0;k<3;++k) {
                auto top=std::min({height(u,v),v+hi,levels[k+1]});
                sums[k]+=std::max(0.,top-std::max(v+lo,levels[k]));
            }
        }
        for(int k=0;k<3;++k)
            near(bins[unsigned(s.layout().beds[k].rock)].volume/(h*h*h),sums[k]/(n*n),2.e-6);
    }

    // Intersections of nonbinary bed heights with a ramp must leave
    // nonnegative corner depths, even after adding the world offset.
    auto l=s.layout();
    l.beds[1].base=o.y+.333*h;
    l.beds[2].base=o.y+.734*h;
    Strata shifted(l);
    auto all=StrataCell::derive(shifted,b).value().ledger;
    for(int k=-16;k<=16;++k) {
        double cut=base+h*k/16;
        auto left=probe(shifted,b,-inf,cut),right=probe(shifted,b,cut,inf);
        for(size_t j=0;j<all.size();++j)near(left[j].volume+right[j].volume,all[j].volume,1.e-13);
    }
}

void limits() {
    auto s=layout({},1.,[](double,double){return 1.;});
    Box b{{0,0,0},{1,1,1}};
    check(!StrataCell::deriveBand(s,b,1.,0.));
    check(!StrataCell::deriveBand(s,b,std::numeric_limits<double>::quiet_NaN(),inf));
    check(!StrataCell::deriveBand(s,b,-inf,-inf));
    check(!StrataCell::deriveBand(s,{{-.5,0,0},b.hi},0.,0.));
    auto l=s.layout();
    l.dipZ=.125;
    check(!StrataCell::deriveBand(Strata(l),b,0.,inf));
    l.dipZ=0;
    l.beds.clear();
    l.x=l.z={0,.5,1};
    l.nodes.assign(9,{1,1,1,Rock::shale,Rock::shale});
    l.nodes[4].soffit=2;
    l.nodes[4].crest=3;
    check(!StrataCell::deriveBand(Strata(l),b,0.,inf));
}
}

int main() {
    for(double h=.5;h>=1./128;h*=.5)for(Vec o:{Vec{},Vec{-106.,-4.5,629.},Vec{74.,5.,-829.}}) {
        buried(o,h);
        crossing(o,h);
    }
    numerical();
    limits();
}
