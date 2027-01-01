#include "river_mill.hpp"
#include <cmath>
#include <numbers>

namespace clearing::shared {
// Local, unposed joinery for both contact and presentation. Motion groups
// rotate about the same bearing or slide with the actual gate. The water
// volumes are projected separately and never become obstacles.
std::vector<RiverMill::Part> RiverMill::geometry(const Definition &d) {
    constexpr unsigned oak=0x04935733,heart=0x04563727,cut=0x04cb904c,teal=0x04216263,
        stone=0x0887857a,ashlar=0x0864615a,iron=0x0b364049,bronze=0x0bc58b42;
    std::vector<Part> out;
    out.reserve(880);
    auto add=[&](Vec lo,Vec hi,unsigned material,unsigned motion=0) {
        out.push_back({{lo,hi},material,motion});
    };
    const auto centre=rotor(d);
    auto r=d.radius;
    // An apron with a recessed channel. The two reservoirs share a
    // bearing elevation. The opening is on the inner face of each.
    add({-4,-1.5,-2},{4,.08,2},ashlar);
    double half=std::sqrt(d.area)*.5, lip=2.8-half;
    for(int sign:{-1,1}) {
        double x=2.8*sign,l=x-half,h=x+half;
        add({l-.12,.08,-half-.12},{h+.12,.2,half+.12},stone);
        for(double z:{-half-.055,half}) {
            add({l,.2,z},{h,1.6,z+.055},teal);
            for(double y:{.28,.94,1.54})add({l-.036,y,z-.012},{h+.036,y+.056,z+.071},iron);
            for(double edge:{l,h})add({edge-.045,.18,z-.045},{edge+.045,1.66,z+.092},oak);
            add({l-.08,1.6,z-.018},{h+.08,1.65,z+.071},cut);
        }
        double x0=sign<0?l-.055:h;
        add({x0,.2,-half},{x0+.055,1.6,half},teal);
        x0=sign<0?h:l-.055;
        add({x0,.2,-half},{x0+.055,1.6,-.1},teal);
        add({x0,.2,.1},{x0+.055,1.6,half},teal);
        add({x0,.5,-.1},{x0+.055,1.6,.1},teal);
        for(double v:{l-.055,h})add({v,1.60,-half-.055},{v+.055,1.65,half+.055},cut);
        // Each tank has a narrow external level sight. The client fills
        // it to exactly the published liquid height.
        add({x-.125,.2,half+.071},{x+.125,1.6,half+.083},iron);
        for(double edge:{x-.141,x+.119})
            add({edge,.2,half+.067},{edge+.022,1.6,half+.124},bronze);
        for(unsigned i=1;i<=13;++i) {
            double y=.2+.1*i;
            add({x-.119,y,half+.11},{x+(i%5?-.055:.018),y+.014,half+.121},bronze);
        }
        double start=sign<0?-lip+.055:.27,end=sign<0?-.27:lip-.055;
        for(int i=0;i<12;++i) {
            double a=std::lerp(start,end,i/12.),b=std::lerp(start,end,(i+1)/12.);
            double bed=.2+(centre.y-r-.24)*(sign<0?i:11-i)/11.;
            add({a,.08,-.23},{b,bed,.23},i%2?stone:ashlar);
            for(double z:{-.226,.185})add({a,bed,z},{b,bed+.075,z+.041},heart);
        }
    }
    for(double z:{-.165,.113})add({-lip+.055,.15,z},{-lip+.172,1.94,z+.052},heart);
    add({-lip+.054,1.84,-.225},{-lip+.19,1.96,.225},oak);
    add({-lip+.06,.20,-.111},{-lip+.107,.553,.111},iron,3);
    add({-lip+.108,.20,-.11},{-lip+.122,.235,.11},bronze,3);
    add({-lip+.095,.553,-.023},{-lip+.13,2.08,.023},bronze,3);
    add({-lip+.042,2.08,-.16},{-lip+.17,2.147,.16},teal,3);
    for(double z:{-.48,.39,1.57}) {
        add({-.29,.08,z-.104},{.29,.22,z+.091},stone);
        add({-.091,.22,z-.055},{.091,centre.y-.115,z+.055},oak);
        add({-.165,centre.y-.145,z-.081},{.165,centre.y-.074,z+.081},iron);
        for(double x:{-.128,.081})add({x,centre.y-.074,z-.054},{x+.047,centre.y+.08,z+.054},bronze);
        add({-.13,centre.y+.08,z-.06},{.13,centre.y+.114,z+.06},iron);
    }
    // Carve a twelve-spoke wheel on a fine square lattice. Merge adjacent
    // cells along a row, preserving the open sectors between the spokes.
    constexpr int n=24;
    double step=r/n;
    for(int row=-n;row<n;++row) {
        auto sample=[&](int col) {
            double x=(col+.5)/n,y=(row+.5)/n;
            double dist=std::hypot(x,y);
            double normal=std::abs(std::remainder(std::atan2(y,x),std::numbers::pi/6));
            if(dist<=1. && dist>=.74 && dist*std::sin(normal)<.05)return 1;
            if(dist<.21 || (dist<.77 && dist*std::sin(normal)<.046))return 2;
            if(dist<.85 && dist>=.71)return 3;
            return 0;
        };
        for(int i=-n;i<n;) {
            int type=sample(i),j=i+1;
            while(j<n && sample(j)==type)++j;
            double x=i*step,y=centre.y+row*step;
            if(type==1)add({x,y,-.285},{j*step,y+step,.285},cut,1);
            else if(type)for(double z:{-.264,.214})
                add({x,y,z},{j*step,y+step,z+.05},type==2?oak:heart,1);
            i=j;
        }
    }
    // Bronze bearing rings, distinct rotor and load shafts, and the
    // independently indexed millstone. The brass inlay reveals its phase.
    auto cylinder=[&](double radius,double z0,double z1,unsigned colour,unsigned motion,int slices=12) {
        for(int i=0;i<slices;++i) {
            double y=radius*(2.*i/slices-1.),t=radius/slices;
            double x=std::sqrt(std::max(0.,radius*radius-(y+t)*(y+t)));
            add({-x,centre.y+y,z0},{x,centre.y+y+2*t,z1},colour,motion);
        }
    };
    cylinder(.07,-.67,.68,iron,1,6);
    cylinder(.07,.68,1.79,iron,2,6);
    for(double z:{-.316,.267})cylinder(.17*r,z,z+.05,bronze,1);
    cylinder(.144,.51,.649,bronze,1);
    cylinder(.144,.703,.86,0x0c216263,2); // brass indicator while linked
    cylinder(.445,.954,1.346,stone,2,32);
    cylinder(.30,1.346,1.37,ashlar,2,24);
    cylinder(.135,1.37,1.409,bronze,2);
    add({-.023,centre.y+.14,1.371},{.023,centre.y+.435,1.399},cut,2);
    return out;
}
} // namespace clearing::shared
