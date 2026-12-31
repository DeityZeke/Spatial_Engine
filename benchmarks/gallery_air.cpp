#include "gallery_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace spatial;
using records::valid;
using A=formations::GalleryAir;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point begin) {
    return std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
}
void compare(const Geology &g,int pitch) {
    auto start=Clock::now();
    A base(g,pitch);
    auto build=us(start);
    constexpr const char *names[]={"open","reverse","shaft_shut","north_shut","blind","isolated"};
    for(int i=0;i<6;++i) {
        A a=base;
        start=Clock::now();
        a.wind(i==1?-6.:6.);
        if(i==2)a.seal(A::shaft,true);
        if(i==3)a.seal(A::north,true);
        if(i==5)a.isolateBlind(true);
        double change=us(start);
        valid(a.release(i>=4));
        A replay=a;
        int previous=0;
        for(int end:{30,120}) {
            int ticks=(end-previous)*60;
            start=Clock::now();
            for(int j=0;j<ticks;++j)a.advance();
            double tick=us(start)/ticks;
            if(previous) {
                for(int j=0;j<ticks;++j)replay.advance();
                valid(a.checkpoint(g)==replay.checkpoint(g));
            }
            auto bytes=a.checkpoint(g);
            start=Clock::now();
            replay=A::restore(bytes,g);
            double restart=us(start);
            valid(bytes==replay.checkpoint(g));
            auto s=a.work();
            auto gas=a.inventory(),out=a.exported(),in=a.imported();
            auto total=gas+out+in*(-1.);
            double air=(total.air-s.volume)*A::density;
            double oxygen=total.oxygen-s.volume*AirField::oxygen;
            double tracer=total.smoke-A::tracer,heat=total.joules-A::energy;
            valid(std::abs(air)<1.e-5 && std::abs(oxygen)<1.e-5 && std::abs(tracer)<1.e-6 && std::abs(heat)<1.e-4);
            std::cout<<g.regionSeed()<<','<<pitch<<','<<names[i]<<','<<end<<','<<s.volume<<','<<s.zones
                     <<','<<s.interfaces<<','<<s.iterations<<','<<s.imbalance;
            for(auto p:{A::north,A::south,A::shaft})std::cout<<','<<a.area(p);
            for(auto p:{A::north,A::south,A::shaft})std::cout<<','<<a.flux(p);
            for(auto p:{A::north,A::south,A::shaft})std::cout<<','<<a.exported(p).smoke;
            std::cout<<','<<gas.air*A::density<<','<<in.air*A::density<<','<<out.air*A::density
                     <<','<<a.blindContents().smoke<<','<<gas.smoke<<','<<out.smoke<<','<<gas.joules
                     <<','<<out.joules<<','<<air<<','<<oxygen<<','<<tracer<<','<<heat
                     <<','<<build<<','<<change<<','<<tick<<','<<restart<<','<<a.storageBytes()<<','<<bytes.size()<<'\n';
            previous=end;
        }
    }
}
}
int main() {
    std::cout<<"seed,pitch_m,trial,seconds,volume_m3,zones,links,iterations,max_imbalance_m3s_unit,"
                "north_m2,south_m2,shaft_m2,north_m3s,south_m3s,shaft_m3s,north_g,south_g,shaft_g,"
                "held_kg,in_kg,out_kg,blind_g,held_g,out_g,held_J,out_J,air_error_kg,oxygen_error_m3,"
                "tracer_error_g,heat_error_J,build_us,control_us,tick_us,restart_us,retained_B,save_B\n"
             <<std::setprecision(12);
    for(unsigned seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        for(int pitch:{8,4})compare(g,pitch);
    }
}
