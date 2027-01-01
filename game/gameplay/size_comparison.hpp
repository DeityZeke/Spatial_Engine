#pragma once
#include "clearing.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace clearing::shared {
// A static calibration bench. All dimensions are metres, expressed relative
// to the front row on the worktop. Convert to float only in this local frame.
struct SizeComparison {
    static constexpr Vec origin{4096,0,0};
    static constexpr double floor=-.9,standing=floor+1.65;
    static constexpr Box platform{{-8,floor-.22,-8},{8,floor,8}};
    static constexpr Box counter{{-2.85,-.105,-.25},{2.85,0,1.25}};
    struct Sample {
        double x,side;
        unsigned rgb;
        const char *label;
        constexpr Box box() const {return {{x-side*.5,0,0},{x+side*.5,side,side}};}
    };
    static constexpr std::array<Sample,8> blocks{{
        {-2.000,.001,0xffc35c,"1 mm"},
        {-1.978,.008,0x69e2cb,"8 mm"},
        {-1.941,.016,0x6dbbff,"16 mm"},
        {-1.875,1./16.,0xff9666,"1/16 m"},
        {-1.64,.1,0xffc35c,"0.1 m"},
        {-1.02,.25,0x69e2cb,"0.25 m"},
        {-.12,.5,0x6dbbff,"0.5 m"},
        {1.45,1.,0xff9666,"1 m"}
    }};
    static bool contains(Vec eye) {
        auto p=eye-origin;
        return std::abs(p.x)<=8 && std::abs(p.z)<=8 && p.y>0 && p.y<=2;
    }
    // 0 is the overall view. 9 frames the four millimetre samples together.
    static Walker view(unsigned choice) {
        Vec eye{-.24,standing,-3.54},focus{-.16,.23,.28};
        if(choice==9) {
            eye={-1.938,.071,-.116};
            focus={-1.938,.029,.007};
        } else if(choice) {
            auto &b=blocks.at(choice-1);
            eye={b.x+.78*b.side,1.45*b.side,-2.18*b.side};
            focus={b.x,.46*b.side,.35*b.side};
        }
        auto f=focus-eye;
        return {eye+origin,std::atan2(f.x,f.z),std::atan2(f.y,std::hypot(f.x,f.z))};
    }
    static void walk(Walker &w,double ahead,double right,double distance) {
        auto p=w.eye-origin;
        double c=std::cos(w.yaw),s=std::sin(w.yaw);
        double step=distance/std::max(1.,std::hypot(ahead,right));
        // Leaving a close inspection steps back onto the front aisle.
        if(p.y!=standing && p.x<counter.hi.x+.25)p.z=std::min(p.z,counter.lo.z-.35);
        p.y=standing;
        auto blocked=[](double x,double z){
            return x>counter.lo.x-.25 && x<counter.hi.x+.25 &&
                   z>counter.lo.z-.25 && z<counter.hi.z+.25;
        };
        double x=std::clamp(p.x+step*(s*ahead+c*right),-7.64,7.64);
        if(!blocked(x,p.z))p.x=x;
        double z=std::clamp(p.z+step*(c*ahead-s*right),-7.64,7.64);
        if(!blocked(p.x,z))p.z=z;
        w.eye=p+origin;
    }
};
} // namespace clearing::shared
