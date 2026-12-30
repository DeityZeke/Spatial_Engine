#include "space_query.hpp"
#include <bit>
#include <source_location>
#include <string>

namespace {
using namespace spatial;
constexpr Box unit{{},{1,1,1}};
void check(bool pass,std::source_location at=std::source_location::current()) {
    if(!pass)throw std::runtime_error("space poly at "+std::to_string(at.line()));
}
void near(double a,double b,double scale=1.,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-10*scale,at);
}
void closed(const ConvexSpace &solid) {
    Vec sum{};
    for(const auto &face:solid.faces) {
        check(face.vertices.size()>=3 && face.area()>0);
        near(length(face.normal),1.);
        auto c=face.centre();
        check(solid.contains(c));
        Vec a=face.vertices.back();
        for(auto b:face.vertices) {
            check(solid.contains(b));
            check(dot(face.normal,cross(a-c,b-c))>0);
            a=b;
        }
        sum=sum+face.normal*face.area();
    }
    near(length(sum),0);
}

void corners() {
    auto a=ConvexSpace::box(unit);
    check(a.bounds()==unit && a.faces.size()==6 && a.contains(unit.hi));
    closed(a);
    near(a.volume(),1.);
    check(a.clip({0,1,0},unit.hi) && a.faces.size()==6);
    check(a.clip({2,2,2},{1,0,0}) && a.faces.size()==4);
    check(a.clip({1,1,1},{0,1,0}) && a.faces.size()==4);
    near(a.volume(),1./6.);
    check(!a.contains(unit.hi) && a.contains({.5,.25,.25}));
    closed(a);
    auto cap=a.faces.back();
    near(cap.area(),std::sqrt(3.)/2.);
    near(length(cap.centre()-unit.hi*(1./3.)),0.);
    near(cap.below(.5),.75*cap.area());
    check(!a.clip({-1,-1,-1},{0,0,1}));
    check(a.faces.empty() && !a.contains({}) && a.volume()==0.);
    check(!a.clip({1,0,0},unit.hi));
    check(ConvexSpace::box({{},{1,0,1}}).faces.empty());
    auto b=ConvexSpace::box(unit);
    try{b.clip({},{});check(false);}catch(const std::invalid_argument &){}
    try{b.clip({1,0,0},{0,NAN,0});check(false);}catch(const std::invalid_argument &){}
    try{ConvexSpace::box({unit.hi,{}});check(false);}catch(const std::invalid_argument &){}
    try{ConvexSpace::box({{},{1,INFINITY,1}});check(false);}catch(const std::invalid_argument &){}
    near(b.volume(),1.);
}

void openings() {
    const Vec n{0,-1,1};
    auto a=ConvexSpace::box(unit),b=a;
    check(a.clip(n,{}) && b.clip(n*(-1.),{}));
    check(b.clip({1,1,0},{1,0,0}));
    closed(a);
    closed(b);
    const auto &left=a.faces.back();
    auto opening=left.overlap(b.faces[b.faces.size()-2]);
    near(opening.area(),std::sqrt(2.)*.5);
    near(length(opening.centre()-unit.hi*(1./3.)),0.);
    check(opening.normal==left.normal);
    check(left.overlap(left).vertices.empty());
    auto right=[](double low,double x=1.) {
        return ConvexSpace::box({{x,low,0},{2,2,1}}).faces[0];
    };
    auto f=ConvexSpace::box(unit).faces[1];
    check(f.overlap(right(1.)).vertices.empty()); // line
    auto corner=ConvexSpace::box({{1,1,1},{2,2,2}}).faces[0];
    check(f.overlap(corner).vertices.empty()); // point
    check(f.overlap(right(1.1)).vertices.empty());
    check(f.overlap(right(0.,1.+1.e-8)).vertices.empty());
    near(f.overlap(right(1.-1.e-6)).area(),1.e-6);
    auto top=ConvexSpace::box(unit).faces[3];
    near(top.below(1.),0.);
    near(top.below(1.+1.e-8),1.);
    near(top.below(-INFINITY),0.);
    near(top.below(INFINITY),1.);
}

void repeated() {
    // Trim all eight corners to inscribe an octahedron. Bisecting through
    // the centre in any direction halves the volume by symmetry.
    Vec base{-106,-4.5625,629.25};
    double h=1./128.;
    Vec centre=base+unit.hi*(.5*h);
    auto oct=ConvexSpace::box({base,base+unit.hi*h});
    for(int mask=0;mask<8;++mask) {
        Vec n{mask&1?1.:-1.,mask&2?1.:-1.,mask&4?1.:-1.};
        check(oct.clip(n,centre+Vec{.5*h*n.x,0,0}));
        closed(oct);
    }
    check(oct.faces.size()==8);
    near(oct.volume()/(h*h*h),1./6.);
    for(Vec n:{Vec{0,1,0},Vec{1,-1,0},Vec{.2,1,-.381},Vec{1,1,1}}) {
        auto a=oct,b=oct;
        check(a.clip(n,centre) && b.clip(n*(-1.),centre));
        closed(a);
        closed(b);
        near(a.volume()/(h*h*h),1./12.);
        near(b.volume()/(h*h*h),1./12.);
        auto opening=a.faces.back().overlap(b.faces.back());
        near(opening.area(),a.faces.back().area(),h*h);
        near(length(opening.centre()-centre),0.,h);
    }
}

// Independent oracle. A simplex ax+by+cz <= t in the positive octant
// has volume t^3/(6abc). Inclusion-exclusion subtracts the parts outside
// the unit cube. Its derivative with respect to plane distance is area.
void sections() {
    for(double h:{1.,1./128.,pitch}) {
        Vec origin{-106,-4.5625,629.25};
        auto cube=ConvexSpace::box({origin,origin+unit.hi*h});
        for(Vec n:{Vec{1,1,1},Vec{1,.5,.25},Vec{1,1.75,.375}})for(double t=.125;t<n.x+n.y+n.z;t+=.125) {
            auto a=cube,b=cube;
            Vec through=origin+Vec{t*h,0,0};
            check(a.clip(n,through) && b.clip(n*(-1.),through));
            closed(a);
            closed(b);
            double v=0,area=0;
            for(unsigned i=0;i<8;++i) {
                double d=std::max(0.,t-(i&1?n.x:0)-(i&2?n.y:0)-(i&4?n.z:0));
                double sign=std::popcount(i)%2?-1.:1.;
                v+=sign*d*d*d;
                area+=sign*d*d;
            }
            near(a.volume()/(h*h*h),v/(6*n.x*n.y*n.z));
            near((a.volume()+b.volume())/(h*h*h),1.);
            auto cap=a.faces.back().overlap(b.faces.back());
            near(cap.area()/(h*h),area*length(n)/(2*n.x*n.y*n.z));
        }
    }
}
} // namespace

int main() {
    corners();
    openings();
    repeated();
    sections();
}
