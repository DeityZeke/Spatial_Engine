#include "shape_profiles.hpp"
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace profiles;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("profile check at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-10,at);
}
void rejects(auto f) {
    try {f();}
    catch(const std::invalid_argument &) {return;}
    check(false);
}

// Uniform linear height along a symmetric slope, triangular distribution
// on a single raised corner. Both integrate the same symmetric bend term.
double expected(unsigned mask,bool reverse,unsigned n,double bend) {
    auto h=[&](unsigned i){return (mask>>i)&1;};
    double volume=0;
    for(unsigned apex:{reverse?0u:1u,reverse?3u:2u}) {
        unsigned sum=h(apex)+h(reverse?1:0)+h(reverse?2:3);
        volume+=sum/6.;
        if(sum==1 || sum==2)volume+=bend*(1.-1./(n*n))/12.;
    }
    return volume;
}
void specimen(unsigned mask,bool reverse,unsigned n,double bend,double side) {
    Profile p(mask,reverse,n,bend),inverse(15-mask,reverse,n,-bend);
    spatial::Scene scene;
    double area=0,volume=0;
    p.surface([&](Triangle t) {
        auto face=Triangle{t.a*side,t.b*side,t.c*side};
        double projected=.5*cross(face.b-face.a,face.c-face.a).y;
        check(projected>0);
        area+=projected;
        volume+=projected*(face.a.y+face.b.y+face.c.y)/3;
        scene.items.push_back({unsigned(scene.items.size()),face,0});
    });
    near(area/(side*side),1.);
    near(volume/(side*side*side),expected(mask,reverse,n,bend));
    for(unsigned j=0;j<9;++j)for(unsigned i=0;i<9;++i) {
        double x=(i+.38)/9,z=(j+.29)/9;
        double h=p.height(x,z);
        near(h+inverse.height(x,z),1.);
        auto r=scene.first({x*side,2*side,z*side},{0,-1,0},3*side);
        check(r.complete && r.closestKnown);
        near(2.-r.closestKnown->metres/side,h);
    }
}
void shapes() {
    for(unsigned m=0;m<16;++m) {
        auto id=native(m);
        if(m==0 || m==6 || m==9) {check(!id); continue;}
        check(bool(id));
        // For one high corner the diagonal runs through it. For one
        // low, it runs through the other two corners beside that low.
        bool reverse=m==2 || m==4 || m==7 || m==14;
        Profile p(m,reverse);
        for(unsigned z=0;z<=8;++z)for(unsigned x=0;x<=8;++x)
            near(p.height(x/8.,z/8.),id->height(x/8.,z/8.));
    }
    Native shallow{7,false,false,false};
    Corners h{0,.5,0,.5};
    for(unsigned i=0;i<=32;++i)near(linear(h,true,i/32.,.3),shallow.height(i/32.,.3));
    // Opposite highs alone do not determine the centre or material.
    near(Profile(9,false).height(.5,.5),1.);
    near(Profile(9,true).height(.5,.5),0.);
    near(mean({1,0,0,1},false),2./3.);
    near(mean({1,0,0,1},true),1./3.);
}
// A connected extruded cliff with a genuine vertical face. Compare
// exact 22.5°/67.5° changes against a half rise and its reciprocal.
void cliff(double k) {
    spatial::Scene scene;
    Vec a{};
    unsigned id=0;
    for(Vec delta:std::array<Vec,9>{{{1,0,0},{1,k,0},{1,1,0},{k,1,0},{0,1,0},
                                      {k,1,0},{1,1,0},{1,k,0},{1,0,0}}}) {
        Vec b=a+delta,d{0,0,1};
        scene.items.push_back({id++,Triangle{a,a+d,b},0});
        scene.items.push_back({id++,Triangle{b,a+d,b+d},0});
        a=b;
    }
    // Horizontal contact on the vertical face, then a downward probe
    // inside the first steep run and an upward probe inside its mirror.
    auto probe=[&](Vec o,Vec d,double expected) {
        auto r=scene.first(o,d,10.);
        check(r.complete && r.closestKnown);
        near(r.closestKnown->metres,expected);
    };
    probe({0,2.5+k,.25},{1,0,0},3.+k);
    probe({3.+k*.5,8,.25},{0,-1,0},8.-1.5-k);
    probe({3.+k*1.5,0,.25},{0,1,0},3.5+k);
    near(a.x,6.+2.*k);
    near(a.y,5.+2.*k);
}
void seams() {
    for(unsigned left=0;left<16;++left)for(unsigned right=0;right<16;++right) {
        bool match=(left&10)==((right&5)<<1);
        check(Profile(left,true,4,.8).joinsEast(Profile(right,false,4,.8))==match);
    }
    Profile west(8,false,4,1.);
    check(!west.joinsEast(Profile(4,true,2,1.)));
    check(!west.joinsEast(Profile(4,true,4,-1.)));
    check(Profile(8,false).joinsEast(Profile(4,false,8,0.)));
    // The same curved edge on the fine side must be subdivided, never
    // re-bent independently at the midpoints.
    for(unsigned i=0;i<=64;++i) {
        double z=i/64.;
        constexpr std::array<double,5> edge{0,.4375,.75,.9375,1};
        int j=std::min(3,int(4*z));
        near(west.height(1.,z),std::lerp(edge[j],edge[j+1],4*z-j));
    }
}
}
int main() {
    rejects([]{Profile(16,false);});
    rejects([]{Profile(258,false);});
    rejects([]{Profile(0,true,0);});
    rejects([]{Profile(1,true,17);});
    rejects([]{Profile(1,true,257);});
    rejects([]{Profile(1,true,2,1.01);});
    rejects([]{Profile(1,true,2,std::numeric_limits<double>::quiet_NaN());});
    rejects([]{native(16);});
    shapes();
    cliff(.5);
    cliff(std::sqrt(2.)-1.);
    seams();
    for(unsigned m=0;m<16;++m)for(bool reverse:{false,true})
        for(unsigned segments:{1,2,3,4,8})for(double b:{-1.,-.5,0.,.5,1.})
            for(double side:{1./128.,.125,1.,4.})specimen(m,reverse,segments,b,side);
    std::cout<<"Profile checks passed\n";
}
