#include "basin_view.hpp"
#include "preview.hpp"
#include <iostream>

using namespace clearing;

int main(int argc,char **argv) {
    bool tower=argc==3 && std::string_view(argv[2])=="--tower";
    if(argc!=2 && !tower)throw std::invalid_argument("Pass the path to fit_hits.spv [--tower]");
    std::cout<<"recipe,edits,direction,rays,misses,over_1mm,max_error_m,mean_error_m\n";
    using Recipe=formations::BasinSite::Recipe;
    for(auto recipe:tower?std::array{Recipe::fitted,Recipe::joined}:std::array{Recipe::vault,Recipe::fitted}) {
        Terrain t(true,true,recipe);
        Walker player;
        t.visit(player,tower?45:43);
        for(unsigned cut:{0,1}) {
            if(cut)t.excavate(player);
            auto &s=t.basin()->regions[0];
            records::valid(s.cuts().size()==cut);
            packBasin(t,[](unsigned,auto){});
            auto v=t.basinWords;
            v[3]=unsigned(v.size());
            constexpr unsigned samples=10000;
            unsigned groups=tower?5:3;
            v.push_back(samples*groups);
            std::vector<double> depths;
            auto ray=[&](Vec o,Vec d) {
                for(auto *p:{&o,&d}) {
                    *p={float(p->x),float(p->y),float(p->z)};
                    for(int i=0;i<3;++i)v.push_back(std::bit_cast<unsigned>(float((*p)[i])));
                }
                auto hit=s.first(o,d,48.);
                if(!hit){
                    std::cerr<<"CPU miss at "<<o.x<<","<<o.y<<","<<o.z<<" in group "<<depths.size()/samples<<"\n";
                    throw std::runtime_error("Missing control surface");
                }
                depths.push_back(hit->metres);
            };
            // Downward rays spanning the join, then opposing diagonal
            // paths, including starts inside warped strips.
            for(unsigned j=0;j<groups;++j)for(int i=0;i<int(samples);++i) {
                double x=-79.+.26*(i%100+.5),z=638.+.21*(i/100+.5);
                double sign=j==1?1.:-1.;
                if(!tower || j==3)ray({x,30,z},j==0?Vec{0,-1,0}:Vec{sign*.24,-1,sign*.19});
                else if(j==4)ray({-97.+.02*(i%100+.5),-8,664.+.03*(i/100+.5)},{0,1,0});
                else {
                    Vec d=j==0?Vec{0,-1,0}:Vec{sign*.21,-1,sign*.33};
                    ray(Vec{-87.+.08*(i%100+.5),-3.,643.+.09*(i/100+.5)}-d*32.,d);
                }
            }
            preview::Vulkan gpu(argv[1],nullptr,v);
            auto result=gpu.draw({}, {}, {});
            for(unsigned n=0;n<groups;++n) {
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
