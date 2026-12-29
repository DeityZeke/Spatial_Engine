#include "geography.hpp"
#include "preview.hpp"
#include <iostream>

using namespace clearing;

int main(int argc,char **argv) {
    bool shapes=argc==3 && std::string_view(argv[2])=="--shapes";
    if(argc!=2 && !shapes)throw std::invalid_argument("Pass the path to joint_hits.spv [--shapes]");
    using Recipe=Geography::Recipe;
    using Mode=Geography::Mode;
    std::cout<<"specimen,mode,cut,direction,rays,misses,over_1mm,worst_m,mean_m,column_max_m\n";
    std::vector<Recipe> recipes;
    if(shapes) {
        recipes={{Recipe::sample,Mode::refined,0,0,0,0,{9,0,2,2,8}},
                 {Recipe::quilt,Mode::refined,0,0,0,2,{9,1,1,1,4}},
                 {Recipe::terraces,Mode::refined,0,0,0,0,{9,0,2,0,4}}};
    } else for(auto family:{Recipe::mesa,Recipe::arete})
        for(auto mode:{Mode::refined,Mode::compound})recipes.push_back({family,mode,0,0,0,1});
    for(auto recipe:recipes) {
        Geography lab(recipe);
        bool tower=recipe.family==Recipe::mesa;
        auto name=tower?"tower":recipe.family==Recipe::arete?"arete":
                  recipe.family==Recipe::sample?"small":recipe.family==Recipe::quilt?"neighbours":"outcrops";
        Walker w;
        lab.visit(w,tower?Geography::detail:3);
        for(unsigned cut:{0,1}) {
            if(cut)records::valid(lab.cut(w) && lab.lastMask()==(tower?1:3));
            lab.publish();
            std::vector<uint32_t> v{1};
            v.insert(v.end(),lab.frame.words.begin(),lab.frame.words.end());
            constexpr unsigned samples=4096, count=3*samples;
            v.push_back(count);
            std::vector<double> depths,columns;
            for(unsigned j=0;j<3;++j)for(unsigned i=0;i<samples;++i) {
                double x=(i%64+.27)/64,z=(i/64+.77)/64;
                Vec o=tower?Vec{3.+5.*x,12,-10.5+3.*z}:Vec{-3.+6.*x,15,-4.+8.*z};
                double sign=j==1?1.:-1.;
                Vec d=j==0?Vec{0,-1,0}:Vec{.13*sign,-1,.14*sign};
                // Aim through the sample footprint. Probe the height
                // at the actual ray origin independently of the hit.
                o=o-Vec{d.x,0,d.z}*(o.y-(tower?2.25:10.));
                if(shapes) {
                    double s=recipe.shape.side();
                    double span=s*(recipe.width()+.09);
                    o=Vec{(x-.5)*span,4.*s,(z-.5)*span}-Vec{d.x,0,d.z}*(3.5*s);
                }
                for(auto *p:{&o,&d}) {
                    *p={float(p->x),float(p->y),float(p->z)};
                    for(int k=0;k<3;++k)v.push_back(std::bit_cast<uint32_t>(float((*p)[k])));
                }
                double depth=49.;
                for(auto &s:lab.tiles())if(auto hit=s->first(o,d,48.))
                    depth=std::min(depth,hit->metres);
                records::valid(depth<=48.);
                depths.push_back(depth);
                columns.push_back(lab.tiles()[o.z>=0]->column(o.x,o.z).value().ground);
            }
            preview::Vulkan gpu(argv[1],nullptr,v);
            auto result=gpu.draw({}, {}, {});
            for(unsigned n=0;n<3;++n) {
                double worst=0,sum=0,column=0;
                unsigned misses=0,bad=0;
                for(unsigned i=n*samples;i<(n+1)*samples;++i) {
                    double t=std::bit_cast<float>(result[i]);
                    double h=std::bit_cast<float>(result[i+count]);
                    if(!(t>=0 && t<=48.) || !std::isfinite(h)){++misses;continue;}
                    double e=std::abs(depths[i]-t);
                    worst=std::max(worst,e);sum+=e;bad+=e>.001;
                    column=std::max(column,std::abs(h-columns[i]));
                }
                std::cout<<name<<','<<unsigned(recipe.mode)<<','<<cut<<','<<n<<','
                         <<samples<<','<<misses<<','<<bad<<','<<worst<<','<<sum/samples<<','<<column<<std::endl;
                if(misses || bad || column>.001)return 1;
            }
        }
    }
}
