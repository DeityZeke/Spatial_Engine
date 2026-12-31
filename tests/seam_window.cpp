#include "terrain.hpp"
#include "../benchmarks/ren_window.hpp"
#include <iostream>

namespace {
using namespace clearing;
namespace ren=ren_window;
using records::valid;

void trial(const save::Bytes &bytes,bool blend) {
    Walker eye;
    auto t=Terrain::restore(bytes,eye);
    t.visit(eye,18);
    auto hit=t.target(eye);
    valid(hit && hit->cell==terrain_air_site::cut);
    auto [x,y,z]=hit->cell;
    auto &ground=t.world();
    ren::Window window;
    unsigned steps=0,transitions=0,seen=0;
    double seam=0,peak=0;
    auto visit=[&](int px,int pz){
        int admitted=window.refresh(ground,px,pz,0,true);
        ren::Window rebuilt;
        rebuilt.refresh(ground,px,pz,0,false);
        valid(rebuilt.pages==window.pages);
        ++steps;
        for(int i=0;i<20;i++){
            double angle=i*.3141592653589793;
            double dense=-1.57,current=-1.57,previous=0;
            int pitch=0;
            for(int d=2;d<=1480;d++) {
                int u=px+int(std::round(d*std::cos(angle)));
                int v=pz+int(std::round(d*std::sin(angle)));
                auto exact=ren::read(ground,u,v);
                auto [width,h]=window.estimate(u,v,blend);
                if(!width || exact.material==Rock::unknown){pitch=0;continue;}
                seen|=width;
                double delta=h-exact.y;
                if(width==1 && !blend)valid(delta==0);
                if(pitch && pitch!=width){
                    seam=std::max(std::abs(delta-previous),seam);
                    transitions++;
                }
                pitch=width;
                previous=delta;
                dense=std::max(dense,std::atan2(exact.y-y-10.,d));
                current=std::max(current,std::atan2(h-y-10.,d));
            }
            peak=std::max(peak,std::abs(current-dense));
        }
        return admitted;
    };
    valid(visit(x,z)==ren::total && !visit(x,z));
    auto before=window.estimate(x,z);
    t.excavate(eye);
    valid(t.materialAt(terrain_air_site::aim)==Rock::air);
    auto repaired=visit(x,z);
    auto cut=window.estimate(x,z);
    valid(before.first==1 && cut.first==1 && cut.second<before.second && repaired>0 && repaired<ren::total);
    for(int d:{7,13,30,38,64,127,263,592,904,592,263,127,64,38,30,13,7,0})visit(x+d,z-d/3);
    valid(window.estimate(x,z)==cut);
    t.replace(eye);
    visit(x,z);
    valid(window.estimate(x,z)==before);
    std::cout<<(blend?"blend ":"hard ")<<steps<<" poses, "<<transitions<<" transitions, mask "<<seen
             <<", peak jump residual "<<seam<<" m, skyline error "<<peak*180/3.14159265
             <<" degrees, cut "<<before.second<<" to "<<cut.second<<" in "<<repaired<<" pages\n";
    valid(seen==127 && transitions>1000 && seam<(blend?9.1:18.3) && peak<.038);
    valid(repaired==13 && std::abs(cut.second-39)<1.e-6);
}
}
int main(int argc,char **argv) try {
    Terrain t;
    Walker eye;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(eye,6);
    for(bool blend:{false,true}) {
        trial(t.checkpoint(eye),blend);
        for(int i=1;i<argc;i++)trial(save::read(argv[i]),blend);
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
