#include "terrain_boundary.hpp"
#include "basin.hpp"
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("terrain boundary "+std::to_string(loc.line()));
}
void near(double a,double b) {check(std::abs(a-b)<1e-9);}

void cap() {
    near(TerrainCap{{1,1,1,1}}.volume(0,1),1);
    near(TerrainCap{{0,1,0,1}}.volume(.25,.75),.25);
    near(TerrainCap{{0,0,0,1}}.volume(0,1),1./3);
    near(TerrainCap{{1,1,1,0}}.volume(0,1),2./3);
    near(TerrainCap{{-2,3,-2,3}}.volume(0,1),.5);
    Geology g;
    for(auto cap:{TerrainCap{{-2,2,3,-1}},TerrainCap{{.1,.1,.3,.1}},
                   TerrainCap::relief(g,-8,-3),TerrainCap::relief(g,11,0)}) {
        auto shape=cap.facets(-8,2);
        Scene s{{{1,shape[0],0},{2,shape[1],0}},{}};

        double total=0,quad=0;
        for(int i=0;i<100;++i)for(int j=0;j<100;++j) {
            double u=(i+.5)/100,v=(j+.5)/100,y=cap.elevation(u,v);
            auto hit=s.first({u-8,300,v+2},{0,-1,0},600);
            check(hit.complete && hit.closestKnown);
            near(hit.closestKnown->metres,300-y);
            quad+=std::clamp(y-.25,0.,.5)/10000.;
        }
        for(int i=-10;i<250;++i)total+=cap.volume(i,i+1);
        near(total,cap.volume(-10,250));
        check(std::abs(cap.volume(.25,.75)-quad)<.0003);
    }
    auto b=TerrainCap::relief(g,-8,3),a=TerrainCap::relief(g,-9,3);
    for(int i=0;i<=16;i++)near(a.elevation(1,i/16.),b.elevation(0,i/16.));
    bool rejected=false;
    try {TerrainCap::relief(g,-2001,0);} catch(const std::invalid_argument &){rejected=true;}
    check(rejected);
}
void reliefSamples() {
    Geology g;
    // Bulk admission, including the uniform deep and sky shortcuts, must
    // preserve the same pre-carve relief even when a cell has been removed.
    check(g.dig(-1,-223,0));
    for(int y:{-224,40,512}) {
        std::array<Rock,8*8*8> cells;
        std::array<float,8*8> elevations;
        g.fill(-4,y,-4,8,8,8,cells,elevations);
        for(int z=0;z<8;z++)for(int x=0;x<8;x++) {
            auto c=g.column(x-4,z-4);
            check(elevations[x+8*z]==float(c.elevation));
            near(c.elevation,g.relief(x-3.5,z-3.5));
            for(int i=0;i<8;i++)check(cells[x+8*(i+8*z)]==g.sample(c,y+i));
        }
    }
    // Compare the generated interval against the first contiguous air
    // below the cap. Ignore its extension above the original surface.
    unsigned openings=0,buried=0;
    for(int z=-64;z<100;z+=2)for(int x=-46;x<46;x+=2) {
        auto c=g.column(x,z);
        auto [lo,hi]=c.upperGap();
        int y=c.top;
        while(y> -180 && g.sample(c,y-1)!=Rock::air)--y;
        if(y== -180) {check(lo==hi);continue;}
        check(std::min(hi,c.top)==y);
        if(y==c.top)++openings;else ++buried;
        while(y> -180 && g.sample(c,y-1)==Rock::air)--y;
        check(lo==y);
    }
    check(openings && buried);
}
void pond() {
    Geology g;
    using enum Terrace::Result;
    check(Terrace::inspect(g,2000,1).result==unavailable);
    check(Terrace::inspect(g,-211,-16,1).result==truncated);
    auto bowl=Terrace::inspect(g,-211,-16);
    check(bowl.result==closed && bowl.floor==52 && bowl.interior.size()==12);
    check(std::count(bowl.lip.begin(),bowl.lip.end(),Terrace::Position{-206,-15})==1);
    SettledBasin test(bowl.interior);
    near(test.capacityKg(),12000);
    near(test.volumeBelow(52.75),9);
    Liquid water{13500,13500*12*WaterPool::specificHeat};
    test.pour(water);
    near(water.kg,1500);
    near(test.level(),53);
    check(g.dig(-206,52,-15));
    near(g.inventory().mass,1350);
    auto open=Terrace::inspect(g,-211,-16);
    check(open.revision!=bowl.revision && open.result==lower && open.interior.empty());
    check(open.path.size()==11);
    for(size_t i=0;i<open.path.size();i++) {
        auto [x,z]=open.path[i];
        check(g.sample(x,52,z)==Rock::air);
        if(i) check(std::abs(x-open.path[i-1][0])+std::abs(z-open.path[i-1][1])==1);
        if(i+1==open.path.size())check(g.sample(x,51,z)==Rock::air);
    }
    auto resumed=Geology::restore(g.checkpoint());
    check(Terrace::inspect(resumed,-211,-16).path==open.path);
    check(resumed.replace(-206,52,-15));
    near(resumed.inventory().mass,0);
    check(Terrace::inspect(resumed,-211,-16).interior==bowl.interior);
    // The probe itself never transfers, duplicates or displaces liquid.
    near(test.inventory().kg,12000);
}
}
int main(){cap();reliefSamples();pond();}
