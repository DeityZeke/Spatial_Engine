#include "draft_site.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>

using namespace clearing;
namespace {
using Clock=std::chrono::steady_clock;
using records::valid;

void run(DraftSite &s,int metres,const char *phase,int ticks) {
    std::array<double,3> ms{};
    auto start=Clock::now();
    for(int i=0;i<ticks;++i) s.step(&ms);
    double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/ticks;
    auto bytes=s.checkpoint().size();
    valid(bytes<=save::maxBytes && s.air.ticks==s.extra->gas.ticks());
    for(int i=0;i<3;++i) {
        s.view=AirView(i);
        auto &f=s.fire();
        auto r=s.at(f.position);
        auto soot=i==2?s.extra->gas.air().inventory().smoke:i?s.air.inventory().smoke:s.trial->field.inventory().smoke;
        std::cout<<metres<<','<<phase<<','<<(i==0?"series":i==1?"control":"experimental")<<','
            <<s.air.ticks<<','<<ticks<<','<<s.lift()<<','<<r.degrees<<','<<r.oxygen<<','<<soot<<','
            <<s.rack().remaining(f,s.rack().selected).fuelKg<<','<<ms[i]*1000/ticks<<','<<us<<','<<bytes<<'\n';
    }
}
void edit(DraftSite &s,int axis,int x,int y,int z) {
    s.axis=axis;
    s.cursor[0]=x;
    s.cursor[1]=y;
    s.cursor[2]=z;
    valid(s.toggle());
}
}
int main() {
    std::cout<<"shaft_m,phase,model,tick,steps,up_m3_s,source_C,source_O2,soot_g,wood_kg,model_us,all_us,lab_bytes\n"
             <<std::setprecision(12);
    DraftSite s(true,Style::grid,LabModels::all);
    run(s,0,"sealed",4000);
    auto start=s.checkpoint();
    for(int metres:{1,2,3}) {
        s.restore(start);
        s.arrange(6);
        if(metres!=2) {
            // Remove the top ring or extend the shaft by another ring.
            int y=metres==1?3:4;
            for(int edge:{3,4}) {
                edit(s,0,edge,y,3);
                edit(s,2,3,y,edge);
            }
        }
        run(s,metres,"burn",600);
        valid(s.toggleFire());
        run(s,metres,"out",1200);
        edit(s,1,3,2+metres,3);
        run(s,metres,"cap",200);
        edit(s,1,3,2+metres,3);
        valid(s.toggleFire());
        run(s,metres,"relight",400);
    }
}
