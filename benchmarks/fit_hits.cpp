#include "basin_view.hpp"
#include "preview.hpp"
#include <iostream>

using namespace clearing;

int main(int argc,char **argv) {
    if(argc!=2)throw std::invalid_argument("Pass the path to fit_hits.spv");
    std::cout<<"recipe,edits,direction,rays,misses,over_1mm,max_error_m,mean_error_m\n";
    using Recipe=formations::BasinSite::Recipe;
    for(auto recipe:{Recipe::vault,Recipe::fitted}) {
        Terrain t(true,true,recipe);
        Walker player;
        t.visit(player,43);
        for(unsigned cut:{0,1}) {
            if(cut)t.excavate(player);
            auto &s=t.basin()->regions[0];
            records::valid(s.cuts().size()==cut);
            packBasin(t,[](unsigned,auto){});
            auto v=t.basinWords;
            v[3]=unsigned(v.size());
            constexpr unsigned samples=10000;
            v.push_back(samples*3);
            std::vector<double> depths;
            auto ray=[&](Vec o,Vec d) {
                for(auto *p:{&o,&d}) {
                    *p={float(p->x),float(p->y),float(p->z)};
                    for(int i=0;i<3;++i)v.push_back(std::bit_cast<unsigned>(float((*p)[i])));
                }
                depths.push_back(s.first(o,d,48.).value().metres);
            };
            // Downward rays spanning the join, then opposing diagonal
            // paths, including starts inside warped strips.
            for(int j=0;j<3;++j)for(int i=0;i<int(samples);++i) {
                double x=-79.+.26*(i%100+.5),z=638.+.21*(i/100+.5);
                double sign=j==1?1.:-1.;
                ray({x,30,z},j==0?Vec{0,-1,0}:Vec{sign*.24,-1,sign*.19});
            }
            preview::Vulkan gpu(argv[1],nullptr,v);
            auto result=gpu.draw({}, {}, {});
            for(unsigned n=0;n<3;++n) {
                double worst=0,sum=0;
                unsigned misses=0,bad=0;
                for(unsigned i=n*samples;i<(n+1)*samples;++i) {
                    double t=std::bit_cast<float>(result[i]);
                    if(!(t>=0 && t<=48.)){++misses;continue;}
                    double e=std::abs(depths[i]-t);
                    worst=std::max(worst,e);sum+=e;bad+=e>.001;
                }
                std::cout<<unsigned(recipe)<<','<<cut<<','<<n<<','<<samples<<','<<misses<<','<<bad<<','
                         <<worst<<','<<sum/samples<<std::endl;
                if(misses || bad)return 1;
            }
        }
    }
}
