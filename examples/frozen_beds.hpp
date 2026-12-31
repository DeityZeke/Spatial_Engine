#pragma once
#include "deposits.hpp"

namespace formations::atlas {
// IC-09 and IC-10. A jointed headwall feeds a gravel apron, then a
// narrower ridged tongue. Lenses of buried ice end before the snout.
inline Column talus(double x,double z,unsigned seed) {
    using enum Facies;
    double warp=x+6*noise(x,z,36,seed+11);
    double rock=21+60*(1-ramp(-111,-31,warp))+9*(1-ramp(-30,104,x))
               +3*noise(x,z,19,seed+9)+noise(x,z,4,seed+1);
    double axis=6*std::sin(.046*x)+3*noise(x,z,30,seed+2);
    double side=std::abs(z-axis);
    double apron=ramp(-104,-60,warp)*(1-ramp(-56,-10,warp))*(1-ramp(39,85,side));
    double toe=x+.012*sq(side)+1.4*noise(x,z,6,seed+4);
    double tongue=ramp(-77,-31,x)*(1-ramp(41,51,toe))*(1-ramp(19,40,side));
    double ribs=2.5*std::cos(.51*toe)+1.3*std::cos(.89*toe);
    double blocks=2.5*noise(x,z,2.1,seed+5)+noise(x,z,.85,seed+6);
    double mantle=4.5*ramp(-95,36,x);
    double debris=apron*(22+blocks)+tongue*(30+ribs+blocks);
    double lens=std::max(0.,std::min(.62*debris,
        tongue*(17+3*noise(x,z,14,seed+7))*(1-ramp(29,41,toe))-1.));
    Column c;
    c.raise(rock-14,shale);
    c.raise(rock-10,sandstone);
    c.raise(rock,limestone);
    c.raise(rock+mantle,silt);
    double base=c.top();
    if(lens>0) {
        c.raise(base+.28*debris,gravel);
        c.raise(c.top()+lens,ice);
    }
    c.raise(base+debris,gravel);

    // Transported angular blocks. Granite has no in-place source in
    // this section. Each block truncates the upper silt bed at its foot.
    struct Block {double x,z,r,h,lean;};
    constexpr Block group[]{{98,0,12,21,.24},{78,1,6,8,-.14},{117,-1,4,5,.35},
                            {88,23,7,11,.18},{105,-31,8,9,-.16},{66,-20,5,6,.21}};
    for(auto b:group) {
        double u=(x-b.x)/b.r,v=(z-b.z)/b.r;
        double rim=std::max({std::abs(u),std::abs(v)*1.23,.78*std::abs(u)+.88*std::abs(v)});
        if(rim>=1)continue;
        double face=std::min({1.-b.lean*u+.08*v,1.03+.36*u,3.*(1.-rim)});
        double foot=c.top()-1.75*(1.-rim);
        double top=c.top()+b.h*face*(1+.08*noise(x,z,4,seed+8));
        auto host=c.beds.back();
        c.beds.pop_back();
        c.add(host.low,foot,host.material);
        c.add(foot,top,granite);
        break;
    }
    return c;
}

namespace frozen_detail {
// Distance in a warped staggered lattice to the nearest polygon edge.
// Bisectors belong to both cells. A whole trough network is therefore
// available between sections, including the three-way junctions.
inline double edge(double x,double z,unsigned seed) {
    x+=1.8*noise(x,z,16,seed+8)+.9*std::sin(.14*z);
    z+=1.8*noise(x,z,16,seed+9);
    constexpr double spacing=22.,row=19.05255888325765;
    double first=1.e10,second=1.e10;
    int iz=int(std::round(z/row));
    for(int j=iz-1;j<=iz+1;++j) {
        double u=x-11*(j&1);
        int ix=int(std::round(u/spacing));
        for(int i=ix-1;i<=ix+1;++i) {
            double d=sq(u-i*spacing)+sq(z-j*row);
            if(d<first){second=first;first=d;}
            else if(d<second)second=d;
        }
    }
    return (second-first)/(2*spacing);
}
}

// IC-11 through IC-13. Left to right along the main section are
// polygonal ground, a sediment-capped pingo and thaw subsidence.
inline Column permafrost(double x,double z,unsigned seed) {
    using enum Facies;
    double plain=49+2*noise(x,z,24,seed+1)+.8*noise(x,z,4,seed+2);
    double pattern=1-ramp(-49,-36,x);
    double edge=frozen_detail::edge(x,z,seed);
    double fissure=pattern*std::max(0.,1.-edge/3.);
    double bank=pattern*(3*std::exp(-sq((edge-3.8)/1.6))-3*std::exp(-sq(edge/1.5)));
    double radius=sq(x/33.)+sq(z/29.);
    double mound=sq(std::max(0.,1.-radius));
    double cap=5.+2*noise(x,z,22,seed+3);
    // The inherited ice bed pinches out beneath a scalloped hollow.
    auto bowl=[&](double a,double b,double w,double h) {
        return 1.-ramp(.32,1.,sq((x-a)/w)+sq((z-b)/h));
    };
    double thaw=std::max({bowl(84,1,29,23),.8*bowl(63,-6,15,16),.7*bowl(106,8,16,17)});
    double ground=plain+bank+35*mound-23*thaw;
    Column c;
    c.raise(12+1.5*noise(x,z,38,seed+4),sandstone);
    if(fissure>0) {
        double depth=fissure*(19+2*noise(x,z,12,seed+5));
        c.raise(ground-2.5-depth,silt);
        c.raise(ground-2.5,ice);
    } else if(radius<.84) {
        double crown=ground-cap;
        double depth=std::min(crown-19.,44.*std::sqrt(1.-radius/.84));
        c.raise(crown-depth,silt);
        c.raise(crown,ice);
    } else if(x>36) {
        double thickness=12*ramp(36,49,x)*(1-ramp(0.,.8,thaw));
        c.raise(20,silt);
        c.raise(20+thickness,ice);
    }
    c.raise(ground-1.5,silt);
    c.raise(ground,thaw>.35?peat:soil);
    return c;
}

// IC-14 through IC-16. The ice surface and rock trough are separate.
// A basal passage opens through the ice front. Its floor is gravel over
// rock, its roof is ice, and no material occupies the intervening gap.
inline Column glacier(double x,double z,unsigned seed) {
    using enum Facies;
    double axis=4*std::sin(.045*x)+2*noise(x,z,31,seed+1);
    double side=std::abs(z-axis);
    double flank=ramp(16,85,side);
    double rock=16+23*(1-ramp(-128,47,x))+55*flank
               +3*noise(x,z,20,seed+2)+1.4*noise(x,z,5,seed+3);
    Column c;
    c.raise(rock-9,granite);
    c.raise(rock,limestone);
    double bed=rock+2.;
    c.raise(bed,gravel);
    double front=x+.011*sq(side)+1.8*noise(x,z,11,seed+4);
    double cover=1-ramp(59,66,front);
    double sheet=96-.19*(x+128)-8*flank+2*noise(x,z,24,seed+5);
    double thick=cover*std::max(0.,sheet-bed);
    if(thick>0) {
        // Crack walls converge downwards. Their roots leave a continuous
        // lower sheet. Thin snow is absent on steep freshly exposed ice.
        double fracture=0.;
        for(double centre:{-70.,-39.,-8.,19.}) {
            double offset=x-centre-.19*z-1.4*std::sin(z*.14)
                         -.65*noise(x,z,4,seed+6);
            double depth=(centre>0?12.:28.)*std::max(0.,1.-std::abs(offset)/4.5);
            fracture=std::max(fracture,depth);
        }
        double roof=bed+thick-std::min(fracture,.8*thick);
        double tunnel=18.*ramp(5,23,x)*std::sqrt(std::max(0.,1.-sq((z-2*std::sin(x*.08))/10.)));
        if(roof>bed+tunnel) {
            c.add(bed+tunnel,roof,ice);
            double snowpack=cover*ramp(0.,12.,thick)*(1-ramp(0.,3.,fracture))
                           *(2.2+3.*(1-ramp(-109,-24,x))+.8*noise(x,z,5,seed+7));
            if(snowpack>1.e-8)c.raise(roof+snowpack,snow);
        }
    } else {
        // Detached shallow seasonal drift on exposed ground ahead of
        // the cliff. No underlying glacier is implied by a snow surface.
        double drift=1-sq((x-105)/17.)-sq((z+2)/25.);
        if(drift>0)c.raise(bed+5.*sq(drift),snow);
    }
    return c;
}
} // namespace formations::atlas
