// REN. Bounded, camera-relative cache of geological surface samples only.
// Neither occupancy nor world activity depend on this presentation trial.
#include "ren_window.hpp"
#include <chrono>
#include <iostream>
#include <string_view>

namespace {
using namespace spatial;
using records::valid;
using namespace ren_window;
struct Stats {
    int admitted;
    double preparation;
};
Stats visit(Window &w,const Geology &g,int x,int z,int altitude,bool retain) {
    using Clock=std::chrono::steady_clock;
    auto t=Clock::now();
    int admitted=w.refresh(g,x,z,altitude,retain);
    return {admitted,std::chrono::duration<double,std::micro>(Clock::now()-t).count()};
}
[[maybe_unused]] void run(int pass,int extent){
    Window cold,cache;
    Geology g(extent);
    int index=0;
    auto step=[&](std::string_view phase,int x,int z,int altitude=0){
        Stats a,b;
        bool swap=(pass+index)%2;
        if(swap)b=visit(cache,g,x,z,altitude,true);
        a=visit(cold,g,x,z,altitude,false);
        if(!swap)b=visit(cache,g,x,z,altitude,true);
        valid(a.admitted==total && cold.pages==cache.pages);
        if(phase=="steady")valid(b.admitted==0);
        if(phase=="retire")valid(b.admitted==total);
        if(phase=="cut" || phase=="return")valid(b.admitted==pitchCount);
        int present=0,shared=0;
        for(int i=0;i<total;i++){
            int level=i/64;
            auto &p=cache.pages[i];
            for(int v=0;v<page;++v)for(int u=0;u<page;++u) {
                auto &s=p.samples[u+v*page];
                present+=s.material!=Rock::unknown;
                int px=p.x+u*p.pitch,pz=p.z+v*p.pitch;
                if(level)if(auto q=cache.find(px,pz,level-1)){
                    valid(*q==s);
                    shared++;
                }
            }
        }
        // Signed direct probes, independent of page addressing.
        int validRays=0,missing=0;
        double diff=0,peak=0;
        for(int i=0;i<32;++i)for(int distance:{1,7,21,39,75,151,301,601,1201}){
            int px=x+int(distance*std::cos(i*.19634954)),pz=z+int(distance*std::sin(i*.19634954));
            auto direct=read(g,px,pz);
            auto [d,y]=cache.estimate(px,pz);
            if(!d){missing++;continue;}
            valid(direct.material!=Rock::unknown);
            double delta=std::abs(direct.y-y);
            if(d==1)valid(delta<1e-6);
            diff+=delta;peak=std::max(peak,delta);validRays++;
        }
        valid(validRays && shared);
        auto point=altitude?nullptr:cache.find(-206,-15,0);
        if(phase=="cut" || phase=="revisit")valid(point && point->y==52);
        if(phase=="return")valid(point && point->y==read(g,-206,-15).y && point->y>52);
        auto edge=uint64_t(extent/4)+1;
        std::cout<<extent<<','<<pass<<','<<index++<<','<<phase<<','<<x<<','<<z<<','<<(1<<altitude)<<','
                 <<edge*edge*8<<','<<cache.bytes()<<','<<present<<','<<shared<<','
                 <<a.admitted<<','<<b.admitted<<','<<a.preparation<<','<<b.preparation<<','
                 <<validRays<<','<<missing<<','<<diff/validRays<<','<<peak<<'\n';
    };
    step("cold",-206,-15);
    step("steady",-206,-15);
    valid(g.dig(-206,52,-15));
    step("cut",-206,-15);
    for(int i=1;i<=24;++i)step("fly",-206+10*i,-15+6*i);
    for(int i=23;i>=0;--i)step("reverse",-206+10*i,-15+6*i);
    step("climb",-206,-15,2);
    step("high",-206,-15,2);
    step("teleport",extent/2-1,-extent/2);
    step("revisit",-206,-15);
    valid(g.replace(-206,52,-15));
    step("return",-206,-15);
    for(unsigned i=0;i<Journal::capacity;++i)
        valid(g.dig(-206,52,-15) && g.replace(-206,52,-15));
    step("retire",-206,-15);
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkLevels() {
    Window cold,cache;
    Geology ground(4000);
    auto move=[&](int x) {
        auto pages=visit(cache,ground,x,-15,0,true);
        visit(cold,ground,x,-15,0,false);
        valid(cold.pages==cache.pages);
        return pages.admitted;
    };
    auto initial=move(-206);
    valid(initial==total && move(-206)==0 && ground.dig(-206,52,-15));
    auto cut=move(-206);
    valid(cut==pitchCount);
    auto travel=move(-169);
    move(-206);
    valid(ground.replace(-206,52,-15) && move(-206)==pitchCount);
    return "7 levels    "+std::to_string(initial)+" cold pages    0 steady\nCut    "+
        std::to_string(cut)+" refreshed    Travel    "+std::to_string(travel)+
        "\nAll pages match the independent rebuild.";
}
}
#else
int main()try{
    std::cout<<"extent_m,pass,step,phase,x,z,min_pitch_m,fixed_atlas_payload_B,cache_B,known_samples,shared_checks,"
               "fresh_pages,reused_path_admissions,fresh_us,retained_us,probes,missing,mean_abs_m,max_abs_m\n";
    for(int pass=0;pass<3;++pass)for(int extent:{1000,4000,16000,64000})run(pass,extent);
}catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
#endif
