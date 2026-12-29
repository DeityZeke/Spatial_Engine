#pragma once
#include "strata.hpp"
#include <initializer_list>

namespace formations {
namespace causeway_detail {
using spatial::Rock;
using spatial::Strata;
inline double ease(double a,double b,double x) {
    double t=std::clamp((x-a)/(b-a),0.,1.);
    return t*t*(3-2*t);
}
inline double square(double x) {return x*x;}

// One fault rises to a narrow, leaning spine. Two slanting breaks cut the
// ledges on its exposed side. The other side runs out in a long apron.
inline double fault(double x,double z) {
    double u=-x-14.8+.18*z+.76*std::sin(.38*z);
    double h=18.7-.36*std::abs(z-4.7)-.61*std::max(0.,z-7.5);
    h-=2.4*std::max(0.,1.-std::abs(z+2.-.41*u)/2.2);
    h-=2.1*std::max(0.,1.-std::abs(z-10.1+.66*u)/1.7);
    h-=u>0 ? 1.07*u : -1.57*u;
    double fold=u+.32*std::sin(.92*z);
    h-=2.25*ease(2.,2.6,-fold)+2.6*ease(5.2,5.9,-fold);
    return std::max(0.,h)*ease(-27.,-15.,z);
}

// Cross-sections of the jointed flank. Each stump has a dominant pair
// of faces, chamfered corners and a crown broken along an inclined plane.
inline double pillars(double x,double z) {
    if(x<5.3 || x>21 || z< -20 || z>5)return 0;
    struct Joint {double x,z,r,top,lean;};
    constexpr Joint columns[]{
        { 8.1,-17.4,1.28, 4.3, .17},{10.3,-17.0,1.23, 5.9,-.33},{12.3,-17.2,1.1, 5.4, .23},
        { 7.3,-15.5,1.06, 6.3,-.28},{ 9.1,-15.2,1.26, 8.6, .12},{11.7,-14.8,1.61,10.8,-.19},
        { 6.9,-13.3,1.19, 7.8, .27},{ 9.6,-12.8,1.45,11.7, .12},{13.1,-12.0,1.86,13.9, .16},
        { 7.9,-11.5,1.12, 9.9,-.19},{10.9,-10.4,1.67,14.6,-.26},{14.2, -9.0,1.71,16.5,-.28},
        { 7.4, -9.3,1.44,11.4, .21},{ 9.5, -8.3,1.26,12.0,-.14},{12.6, -7.2,1.51,15.0, .33},
        { 9.9, -5.7,1.85,11.9,-.29},{15.3, -5.4,2.12,12.8, .22},{11.6, -2.3,2.32, 9.3, .17},
        {15.8,-12.7,1.63,10.1,-.19},{17.6,-10.1,1.82,11.0,-.23},{18.6, -6.1,1.67, 8.7, .16}
    };
    double h=0;
    for(auto c:columns) {
        double u=x-c.x+c.lean*(z-c.z),v=z-c.z;
        double radius=std::max({std::abs(u),std::abs(.57*u+.93*v),std::abs(.61*u-.84*v)})/c.r;
        if(radius>=1.36)continue;
        double top=c.top+c.lean*u-.17*v-.48*ease(.59,.92,radius);
        h=std::max(h,top*(1-ease(.85,1.36,radius)));
    }
    // A common broken plinth prevents hairline chasms between joints.
    return std::max(h,11.-1.23*std::abs(x-13.)-.79*std::abs(z+8.4));
}

// The dry bed passes through a sandstone bridge and a longer limestone
// chamber. A separate height for the soffit leaves room for a walkable
// channel below the crest. The rear vault has an open eye in its roof.
inline Strata::Knot sculpt(double x,double z,double oldHeight) {
    double river=.63*std::sin(.21*z)+.29*std::sin(.41*z-.3);
    double bank=std::abs(x-river);
    double bed=-9.42+.14*std::sin(.27*z)+.16*std::cos(.16*x-.24*z);
    double grit=.055*std::sin(2.2*x+.6*z)*std::sin(2.8*z-.26*x);
    double ripple=.14*std::sin(.79*z+.42*x)+.24*std::sin(.67*x-.29*z);
    double h=.33*ease(.7,2.,bank)+.48*ease(1.6,4.,bank)+grit;
    h+=ease(1.7,6.,bank)*(.37+ripple);

    // The front half has tall broken side piers, the back is offset to
    // the east. A sloping seam runs around both rather than horizontal
    // terracing on every hillside.
    bool front=z<0;
    double centre=front ? -.32+.28*std::sin(.73*z) : .49+.49*std::sin(.48*z);
    double width=front ? 5.24+.32*std::cos(.63*z) : 4.38+.4*std::cos(.54*z);
    double a=(x-centre)/width,d=std::abs(a);
    double tongue=.52*std::sin(.87*x)+.35*std::sin(1.4*x+.2);
    double reach=front ? std::min(z+10.15-.17*x+tongue,-3.85-z-.16*x-.37*tongue)
                      : std::min(z-4.05+.22*x+tongue,16.45-z+.13*x+.55*tongue);
    double span=ease(-4.7,-.45,reach)*(1-ease(1.18,2.87,d));
    double joint=d+.035*std::sin(1.67*z+.41*x);
    double ledge=.85*ease(.37,.58,d)+1.56*ease(.59,.73,joint)+
                 1.41*ease(.76,.94,d)+1.53*ease(.98,1.34,joint);
    h+=span*(ledge*(front?1.:.77)+.19*ripple);

    double spine=fault(x,z);
    double joints=pillars(x,z);
    double dune=5.4*std::max(0.,1-square((x-14.-.2*z)/12.)-square((z-9.)/18.));
    double apron=3.6*std::max(0.,1-square((x+11.)/11.)-square((z+14.)/12.));
    // A detached block, weathered smooth on the prevailing side, and
    // smaller partially buried stones in the gravel at its foot.
    auto block=[&](double cx,double cz,double rx,double rz,double height) {
        double u=(x-cx+.26*(z-cz))/rx,v=(z-cz)/rz;
        return height*std::sqrt(std::max(0.,1-square(u)-square(v)));
    };
    double talus=std::max({block(-5.9,-15.2,2.14,2.58,3.75),block(-3.84,-15.9,.87,1.07,1.72),
                           block(-4.68,-17.7,.74,.71,1.05),block(3.35,-13.8,.85,1.39,1.31),
                           block(3.1,.76,.84,1.56,1.46),block(-2.62,2.56,.65,.92,1.09)});
    double mantle=std::max(dune,apron);
    h=std::max({h,spine,joints,talus,mantle});

    // Contact rings close the slot on both sides. Separate tapers for
    // the gap and cap let a narrow eave end before the pier ends.
    double spring=(front?8.35:6.42)-(front?2.55:1.84)*square(a)+ripple;
    double gap=std::max(0.,spring-h)*(1-ease(.86,1.04,d))*ease(-2.8,-1.75,reach);
    double eye=std::hypot((x-1.11+.18*(z-11.))/2.2,(z-11.)/2.72);
    double opening=front?1.:ease(.76,1.06,eye);
    double lid=ease(0.,1.24,reach)*(1-ease(1.2,1.94,d))*opening;
    double cover=(front?2.75:4.2)+.62*std::sin(.84*x+.36*z)+.22*std::cos(1.8*x-.78*z);
    double bulk=lid*std::max(.75,cover+1.57*ease(.31,.99,d));
    double blend=1-ease(22.,32.,std::max(std::abs(x),std::abs(z)));
    double floor=std::lerp(oldHeight,bed+h,blend);
    auto snap=[](double y){return std::round(1024*y)/1024;};
    if(blend>0)floor=snap(floor);
    double soffit=floor+snap(gap),crest=soffit+snap(bulk);
    Rock host=Rock::gravel;
    unsigned group=1;
    if(joints>0 && joints==h) {host=Rock::granite;group=0;}
    else if(spine>0 && spine==h) {
        double seam=h-.21*z+.46*std::sin(.55*z+.2*x);
        host=seam>13.8?Rock::limestone:seam>10.6?Rock::shale:Rock::sandstone;
        group=2;
    } else if(talus>0 && talus==h) {host=Rock::limestone;group=3;}
    else if(span>.15 && d>.45) {
        host=joint>.64 && joint<.79?Rock::shale:front?Rock::sandstone:Rock::limestone;
        group=4;
    } else if(mantle>.35 && mantle==h) host=Rock::soil;
    else if(bank<1.5+.15*std::cos(z) || bank>22) host=Rock::sand;
    return {floor,soffit,crest,host,front?Rock::sandstone:Rock::limestone,group,5};
}
} // namespace causeway_detail

// One authored 64 m window of the dry lake. Extra stations fall on the
// course edges, broken pillar crowns and banks of the walking route.
inline spatial::Strata::Layout causeway(const spatial::Geology &g) {
    auto stations=[](double origin,std::initializer_list<double> details) {
        std::vector<double> result;
        for(int k=-32;k<=32;k++)result.push_back(origin+k);
        for(double k:details)result.push_back(origin+k);
        std::sort(result.begin(),result.end());
        return result;
    };
    spatial::Strata::Layout layout;
    layout.x=stations(-96,{-16.5,-14.5,-13.25,-11.5,-10.5,-7.5,-6.5,-5.5,-5.25,
        -4.75,-4.5,-4.25,-3.75,-3.5,-3.25,-2.5,-1.5,-.5,.5,1.5,2.5,3.5,3.75,4.25,4.5,
        4.75,5.25,5.5,6.5,7.5,8.5,9.5,10.5,11.5,12.5,13.5,14.5,15.5,17.5});
    layout.z=stations(576,{-18.5,-17.5,-16.5,-15.5,-14.5,-13.5,-12.5,-11.5,-10.5,
        -10.25,-9.75,-9.5,-9.25,-8.75,-8.5,-7.5,-6.5,-5.5,-4.5,-3.5,-2.5,-1.5,
        .5,1.5,2.5,3.5,4.5,5.5,6.5,8.5,9.5,10.5,11.5,12.5,13.5,15.5,16.5,17.5});
    layout.bottom=-12;
    layout.nodes.reserve(layout.x.size()*layout.z.size());
    // Match the surrounding unedited dry-lake deposits. Excavations in
    // adjacent GEO1 cells must not change the causeway's authored layout.
    const spatial::Geology lake(g.extent(),g.depth(),g.seed());
    for(double z:layout.z)for(double x:layout.x) {
        double relief=0;
        double distance=std::max(std::abs(x+96),std::abs(z-576));
        if(distance>22) {
            for(double dx:{-.5,.5})for(double dz:{-.5,.5})relief+=.25*g.relief(x+dx,z+dz);
        }
        auto knot=causeway_detail::sculpt(x+96,z-576,relief);
        if(distance>25+1.3*std::sin(.41*z)+1.5*std::sin(.35*x)) {
            auto column=lake.column(int(std::floor(x)),int(std::floor(z)));
            auto deposit=lake.sample(column,column.top-1);
            if(spatial::Geology::solid(deposit))knot.base=deposit;
        }
        layout.nodes.push_back(knot);
    }
    // Keep the edge of a tapering roof at full clearance. Beyond that
    // last incident triangle an open column needs only its bed elevation.
    auto row=layout.x.size();
    auto cap=[&](size_t i){auto &n=layout.nodes[i];return n.crest>n.soffit;};
    for(size_t i=row+1;i+row+1<layout.nodes.size();++i) {
        auto &n=layout.nodes[i];
        if(n.soffit==n.crest && n.ground<n.soffit &&
           !cap(i-1) && !cap(i+1) && !cap(i-row) && !cap(i+row) &&
           !cap(i-row-1) && !cap(i+row+1))
            n.soffit=n.crest=n.ground;
    }
    return layout;
}
} // namespace formations
