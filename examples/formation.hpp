#pragma once
#include "ridge.hpp"
#include "red_basin.hpp"
#include "shape_inspector.hpp"
#include <compare>
#include <numbers>

namespace formations {
using spatial::Rock;
using spatial::Strata;
using spatial::Vec;

// The controls compare separate, reproducible specimens. A new sampling
// choice never resamples or reinterprets an edited specimen.
struct Recipe {
    enum Family : unsigned { fin, dunes, grass, mesa, arete, sample, quilt, terraces };
    Family family=fin;
    RidgeMode mode=RidgeMode::aligned;
    unsigned seed=0,angle=2,shift=1,tilt=1;
    ShapeSpec shape{};
    auto operator<=>(const Recipe &) const=default;
    bool inspector() const {return family>=sample && family<=terraces;}
    unsigned width() const {return family==sample?1:family==quilt?3:11;}
    bool valid() const {
        if(inspector())return mode==RidgeMode::refined && !seed && !angle && !shift && tilt<4 &&
                             shape.valid() && (family!=terraces || shape.mask==9);
        return shape==ShapeSpec{} && family<=arete && (unsigned(mode)<=unsigned(RidgeMode::aligned) ||
               ((family==mesa || family==arete) && mode==RidgeMode::compound)) &&
               seed<3 && tilt<4 && angle<=7 && shift<4 &&
               (family==fin || (mode!=RidgeMode::aligned && !angle && !shift));
    }
    double radians() const {return (angle==7?-3.:double(angle))*std::numbers::pi/12.;}
    double offset() const {return .25*shift;}
    Vec normal() const {return {std::cos(radians()),0,-std::sin(radians())};}
    Vec along() const {return {std::sin(radians()),0,std::cos(radians())};}
    Vec toFeature(Vec p) const {return {dot(p,normal())-offset(),p.y,dot(p,along())};}
    Vec fromFeature(Vec p) const {return normal()*(p.x+offset())+Vec{0,p.y,0}+along()*p.z;}
    Vec toChart(Vec p) const {return inspector()?shape.local(p):mode==RidgeMode::aligned?toFeature(p):p;}
    Vec direction(Vec d) const {
        if(inspector())return shape.local(d);
        return mode==RidgeMode::aligned?Vec{dot(d,normal()),d.y,dot(d,along())}:d;
    }
    Vec worldDip() const {
        constexpr Vec slopes[]{{},{.125,0,.0625},{-.1875,0,.0625},{0,0,-.25}};
        return slopes[tilt];
    }
};

inline basin_detail::Knob::Slopes mesaSlopes(Recipe key,double x,double z) {
    using namespace basin_detail;
    double s=key.seed,a=x+.13*s*z;
    auto front=Knob{7,-6+s,3.1,7.4,-.32}.slopes(a,z);
    auto back=Knob{-13+s,4,2.8,6.2,.29}.slopes(a,z);
    return {std::max(front.wall,back.wall),
            std::max({Mesa{-2,1,11,10,10.5,.1*s}.top(a,z),
                      Mesa{11,10,6.5,8,7,-.25}.top(a,z),
                      front.skirt,back.skirt,.35+.24*std::cos(.46*a+.17*z)})};
}

// Two inclined faces meet in a winding alpine crest. The lower face
// bounds solid rock. The flanks ease out together into a rolling apron.
inline basin_detail::Knob::Slopes areteSlopes(Recipe key,double x,double z) {
    using basin_detail::ease;
    double s=key.seed;
    double u=x-.12-.25*z-2.15*std::sin(.25*z+s);
    double apron=.7+.44*std::sin(.34*x+.1*z)+.31*std::cos(.29*z-.3*x);
    double crest=10.8+.98*std::sin(z*.44+s)+.35*std::sin(.83*z-.5*s)
        -2.2*std::exp(-.13*(z-5.)*(z-5.));
    double end=1.-ease(12.,23.,std::abs(z));
    auto ramp=[&](double distance) {
        // Extend each plane through the crest so clipping can recover
        // the meeting line even when it runs between chart stations.
        double d=std::max(-1.,distance);
        return std::lerp(apron,crest-d,end*(1.-ease(5.,10.,d)));
    };
    return {ramp(1.18*u),ramp(-.86*u)};
}

inline double rollingLand(Recipe key,double x,double z) {
    using namespace basin_detail;
    double s=key.seed;
    if(key.family==Recipe::dunes) {
        double a=x+.22*z,b=z-1.3*std::sin(.27*x+s);
        double h=.45+.24*std::sin(a*.5+.9*b);
        for(int j=-2;j<=2;++j)for(int i=-2;i<=2;++i) {
            double u=a-i*18.-(j%2)*8.+1.4*std::sin(3.*j+s);
            double v=b-j*11.5-2.6*std::cos(3.*i+2.*s);
            h+=dune(u,v,13.+s,11.+s,2.85+.75*std::cos(i+5.*j+s));
        }
        return h;
    }
    if(key.family==Recipe::grass) {
        double creek=x-4.*std::sin(.21*z+s);
        return 2.1+1.35*std::sin(.19*x+.11*z+s)+1.1*std::cos(.29*z-.12*x)
              +.62*std::sin(.38*x-.18*z+2.*s)-2.6*std::exp(-.072*creek*creek);
    }
    if(key.family==Recipe::arete) {
        auto [a,b]=areteSlopes(key,x,z);
        return std::min(a,b);
    }
    auto [wall,skirt]=mesaSlopes(key,x,z);
    return std::max(wall,skirt);
}

inline std::array<Strata::Layout,2> tiles(Recipe key) {
    using spatial::records::valid;
    valid(key.valid());
    Strata::Layout l;
    if(key.inspector())l=shape_detail::build(key.shape,key.width());
    else if(key.family==Recipe::fin)l=ridge(key.mode,key.radians(),key.offset(),key.seed);
    else {
        l.bottom=-8;
        int n=key.mode==RidgeMode::coarse?24:72;
        for(int i=-n;i<=n;++i)l.x.push_back(24.*i/n);
        l.z=l.x;
        std::vector<double> difference;
        l.lowerEnvelope=key.family==Recipe::arete && key.mode==RidgeMode::compound;
        auto snap=[](double y){return std::round(y*1024.)/1024.;};
        for(double z:l.z)for(double x:l.x) {
            double y;
            if(key.mode==RidgeMode::compound) {
                auto [wall,skirt]=l.lowerEnvelope?areteSlopes(key,x,z):mesaSlopes(key,x,z);
                difference.push_back(snap(wall)-snap(skirt));
                y=snap(l.lowerEnvelope?std::min(wall,skirt):std::max(wall,skirt));
            } else y=snap(rollingLand(key,x,z));
            l.nodes.push_back({y,y,y,Rock::soil,Rock::soil,1,1});
        }
        // Only endpoints of crossing edges can change an interpolated
        // height. Select once before dividing into owners at the seam.
        if(!difference.empty()) {
            unsigned nx=unsigned(l.x.size());
            for(unsigned i=0;i<difference.size();++i) {
                auto crosses=[&](unsigned j){return difference[i]*difference[j]<0.;};
                bool left=i%nx!=0,right=i%nx!=nx-1;
                if((left && crosses(i-1)) || (right && crosses(i+1)) ||
                   (i>=nx && (crosses(i-nx) || (left && crosses(i-nx-1)))) ||
                   (i+nx<difference.size() && (crosses(i+nx) || (right && crosses(i+nx+1)))))
                    l.folds.push_back({i,difference[i]});
            }
        }
    }
    if(!key.inspector())l.beds={{-8,Rock::granite},{-5.5,Rock::shale},{-4.75,Rock::limestone},
            {-3.5,Rock::clay},{-2.5,Rock::gravel}};
    if(key.family==Recipe::dunes)l.beds.push_back({-2.,Rock::sand});
    else if(key.family==Recipe::grass)l.beds.push_back({-2.,Rock::soil});
    else if(!key.inspector()) {
        l.beds.insert(l.beds.end(),{{-2.,Rock::sandstone},{.8,Rock::shale},{1.08,Rock::sandstone},
            {2.45,Rock::limestone},{3.1,Rock::sandstone},{4.85,Rock::shale},{5.,Rock::sandstone},
            {6.65,Rock::limestone},{7.25,Rock::sandstone},{9.,Rock::clay}});
    }
    // Hold the bed planes fixed in the world when the chart rotates.
    auto d=key.direction(key.worldDip());
    l.dipX=d.x;l.dipZ=d.z;
    if(key.mode==RidgeMode::aligned)
        for(size_t i=1;i<l.beds.size();++i)l.beds[i].base+=key.offset()*d.x;
    size_t middle=std::lower_bound(l.z.begin(),l.z.end(),0.)-l.z.begin();
    valid(middle && middle+1<l.z.size() && l.z[middle]==0.);
    std::array<Strata::Layout,2> halves;
    for(unsigned j:{0,1}) {
        auto &part=halves[j];
        part.owner=0x474c0001+j;
        part.openZ=j?1:2;
        part.joinedFloor=true;
        part.x=l.x;part.bottom=l.bottom;part.beds=l.beds;
        part.dipX=l.dipX;part.dipZ=l.dipZ;
        size_t start=j?middle:0,end=j?l.z.size():middle+1;
        part.z.assign(l.z.begin()+start,l.z.begin()+end);
        part.nodes.assign(l.nodes.begin()+start*l.x.size(),l.nodes.begin()+end*l.x.size());
        for(auto f:l.folds)if(f.knot>=start*l.x.size() && f.knot<end*l.x.size())
            part.folds.push_back({unsigned(f.knot-start*l.x.size()),f.delta});
        part.lowerEnvelope=l.lowerEnvelope && !part.folds.empty();
    }
    return halves;
}
} // namespace formations
