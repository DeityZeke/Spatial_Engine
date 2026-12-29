#include "basin_view.hpp"
#include "preview.hpp"
#include <iostream>

using namespace clearing;

// Exercise the same chart and sparse cut projection as both Terrain clients.
// Quantize the ray inputs once, so the double reference sees the GPU origins.
int main(int argc,char **argv) {
    if(argc!=2)throw std::invalid_argument("Pass the path to chisel_hits.spv");
    std::cout<<"pitch_mm,cuts,view,rays,misses,over_1mm,max_error_m,mean_error_m,eye_material,behind_material\n";
    bool ok=true;
    for(unsigned level:{0,6}) {
        Terrain t(true,true);
        Walker player;
        t.visit(player,49);
        t.chiselLevel=level;
        for(unsigned n:{0,1,3,8}) {
            if(!n && level)continue;
            while(t.basin()->scars().size()<n) {
                auto before=t.basin()->scars().size();
                auto note=t.excavate(player);
                if(t.basin()->scars().size()!=before+1)throw std::runtime_error(note);
            }
            packBasin(t,[](unsigned,auto){});
            auto v=t.basinWords;
            v[3]=unsigned(v.size());
            v[120]=t.wallOpen();
            constexpr unsigned samples=10000;
            unsigned groups=n>1?5:3,count=samples*groups;
            v.push_back(count);
            struct Contact {double metres; Rock eye,behind;};
            std::vector<Contact> control;
            auto ray=[&](Vec o,Vec d) {
                for(auto *p:{&o,&d}) {
                    *p={float(p->x),float(p->y),float(p->z)};
                    for(int i=0;i<3;++i)v.push_back(std::bit_cast<unsigned>(float((*p)[i])));
                }
                Walker w{o,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
                auto hit=t.target(w);
                if(!hit)throw std::runtime_error("Missing CPU control hit");
                control.push_back({hit->metres,t.materialAt(o),
                    t.materialAt(o+w.forward()*(hit->metres+.00025))});
            };
            Vec corner=n?t.basin()->scars().front().lo:Vec{-106,-4.5625,629};
            auto side=t.chiselSize();
            for(unsigned j=0;j<groups;++j)for(unsigned i=0;i<samples;++i) {
                double u=(i%100+.5)/100,vv=(i/100+.5)/100;
                double x=corner.x+side*u,y=corner.y+side*vv;
                if(j==0)ray({x,y,626.7},{0,0,1});
                if(j==1)ray({-110+8*u,3,628+8*vv},{0,-1,0});
                if(j==2)ray({x+.7*side,y,corner.z-2*side},{-.34,-.02,1});
                if(j==3)ray({x,y,corner.z+side*.75},{.021,.011,1});
                if(j==4)ray({x,y,corner.z+side*1.45},{-.33,-1,.06});
            }
            preview::Vulkan gpu(argv[1],nullptr,v);
            auto result=gpu.draw({}, {}, {});
            constexpr const char *names[]={"front","above","oblique","inside","floor"};
            for(unsigned j=0;j<groups;++j) {
                double worst=0,sum=0;
                unsigned misses=0,bad=0,eye=0,behind=0;
                for(unsigned i=j*samples;i<(j+1)*samples;++i) {
                    double depth=std::bit_cast<float>(result[i]);
                    eye+=result[i+count]!=unsigned(control[i].eye);
                    behind+=result[i+count*2]!=unsigned(control[i].behind);
                    if(!(depth>=0 && depth<=14.)){++misses;continue;}
                    double e=std::abs(control[i].metres-depth);
                    if(e>.001 && !bad)std::cerr<<"mismatch "<<i<<" "<<control[i].metres<<" "<<depth<<" at "<<corner.x<<" "<<corner.y<<" "<<corner.z<<"\n";
                    worst=std::max(worst,e);sum+=e;bad+=e>.001;
                }
                std::cout<<side*1000<<','<<n<<','<<names[j]<<','<<samples<<','<<misses<<','<<bad<<','
                         <<worst<<','<<sum/samples<<','<<eye<<','<<behind<<std::endl;
                if(misses || bad || eye || behind)ok=false;
            }
        }
    }
    return ok?0:1;
}
