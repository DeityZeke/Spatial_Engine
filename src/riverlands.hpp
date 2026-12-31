#pragma once
#include "geology_noise.hpp"
#include <array>

namespace spatial {
// Kilometre-scale regional intent, evaluated in survey metres. The narrow
// strokes on the chart are catchment axes, never an inventory of water.
struct Riverlands {
    unsigned seed;
    enum Region {alpine,foothills,uplands,oldGrowth,mixed,meadow,karst,wetWood,marsh,
                 badlands,steppe,prairie,valley,lake,count};
    struct Label {const char *name; double x,z;};
    static constexpr std::array<Label,count> labels{{
        {"Alpine Peaks",-840,-1660},{"Conifer Foothills",-1440,-995},
        {"Cold Uplands",320,-1240},{"Old-growth Forest",-1510,-294},
        {"Mixed Woodland",-1350,527},{"Meadows",-521,-237},
        {"Karst Hills",-524,705},{"Wet Woodland",-1350,1220},{"Marsh",-1540,1710},
        {"Badlands",1480,-1380},{"Dry Steppe",1430,-425},{"Prairie",1250,1180},
        {"River Valley",-123,28},{"Lake",10,1510}
    }};
    // The upper and lower bends share a single course at every latitude.
    double course(double z) const {
        using namespace spatial::geology_detail;
        double bend=-72+172*std::sin((z+710)*.00435)+41*noise(0,z,302,seed+34)+23*noise(0,z,104,seed+35);
        // Route between the fault and the terrace, west of the red gorge,
        // then into the lake. Keep the existing survey sites undisturbed.
        bend=std::lerp(bend,-122.,1-ramp(60.,310.,std::abs(z)));
        bend=std::lerp(bend,-326.+42*noise(0,z,147,seed+53),1-ramp(239.,440.,std::abs(z-646.)));
        return std::lerp(bend,25.+58*noise(0,z,218,seed+54),1-ramp(86.,356.,std::abs(z-1490.)));
    }
    struct Tributary {double headX,headZ,joinZ,bow;};
    static constexpr Tributary branches[]={
        {-1480,-940,-610,1.42},{1210,-915,-326,.74},
        {-826,665,894,1.12},{786,1306,1410,.91}
    };
    double branchZ(unsigned i,double t) const {
        using namespace spatial::geology_detail;
        auto b=branches[i];
        // Hold the derivative above zero even across seed changes. All
        // tributaries meet the main stem without climbing the grade.
        double bend=(b.bow-1.)*t*(1.-t);
        double s=noise(i,0,1,seed+82);
        if(t<=0 || t>=1)return t<=0?b.headZ:b.joinZ;
        return std::lerp(b.headZ,b.joinZ,t+bend+
                         .041*s*std::sin(6.283185307*t)+.009*std::sin(25.13274123*t));
    }
    struct Sample {
        Region area;
        double channel,tributary,shore; // lateral distances, negative inside the lake
        // Distance to the reference shoreline. Widths are independent of drawing scale.
        double bank() const {return std::min({channel-25.,tributary-10.,shore});}
        unsigned chart() const {return bank()<12?15:unsigned(area)+1;}
    };
    static double stage(double z) {return std::max(6.,30.-.02*z);}
    Sample at(double x,double z) const {
        using namespace spatial::geology_detail;
        double d=std::abs(x-course(z));
        double river=z>=-1330?d:std::hypot(d,z+1330);
        double brook=4000;
        for(unsigned i=0;i<std::size(branches);++i) {
            auto b=branches[i];
            if(z<std::min(b.headZ,b.joinZ)-240 || z>std::max(b.headZ,b.joinZ)+240)continue;
            double end=course(b.joinZ);
            double t=std::clamp((x-b.headX)/(end-b.headX),0.,1.);
            brook=std::min(brook,std::hypot(x-std::lerp(b.headX,end,t),z-branchZ(i,t)));
        }
        double u=x+121*noise(x,z,564,seed+13)+46*noise(x,z,176,seed+14)+10*noise(x,z,51,seed+15);
        double v=z+127*noise(x,z,504,seed+16)+41*noise(x,z,152,seed+17)+12*noise(x,z,58,seed+18);
        double shore=std::hypot((x-10)*1.10+.24*(u-x),z-1510+.27*(v-z))-242;
        auto inside=[&](double cx,double cz,double a,double b){return sq((u-cx)/a)+sq((v-cz)/b)<1;};
        Region r;
        if(shore<0)r=lake;
        else if(river<146+.35*(u-x) || shore<76)r=valley;
        else if(v< -1130-.00022*sq(u+922) && u<581)r=alpine;
        else if(u>827+.11*(v+1400) && v< -743-.20*(u-1100))r=badlands;
        else if(v< -785-.00016*sq(u-154) && u<962)r=uplands;
        else if(u>765-.25*(v+662) && v<302+.23*(u-1340))r=steppe;
        else if(v>1118+.29*(u+1091) && u<132)r=inside(-1520,1760,470,449)?marsh:wetWood;
        else if(inside(-520,710,366,446))r=karst;
        else if(inside(-1510,-307,389,429))r=oldGrowth;
        else if(u< -923-.22*v && v<80+.30*(u+1444))r=foothills;
        else if(u< -876+.12*v)r=mixed;
        else if(u>597-.31*v)r=prairie;
        else r=meadow;
        return {r,river,brook,shore};
    }
    // Same graded bed on the metre columns and the eastern triangle sheet.
    static double bed(const Sample &p,double z,double texture) {
        using namespace geology_detail;
        double bank=p.bank();
        double depth=1.7+2.8*(1-ramp(0.,25.,p.channel))+10*ramp(0.,190.,-p.shore);
        return stage(z)+std::clamp(bank*.39,-depth,8.)+texture*std::min(.7,std::abs(bank)*.11);
    }
    double terrain(const Sample &p,double x,double z,double original) const;
};
} // namespace spatial
