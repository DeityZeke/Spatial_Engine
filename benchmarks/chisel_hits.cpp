#include "basin_view.hpp"
#include "preview.hpp"
#include <iostream>
#include <string_view>

using namespace clearing;
using Recipe=formations::BasinSite::Recipe;
namespace {
// Exercise the same chart and sparse cut projection as both Terrain clients.
// Quantize inputs once, so the double reference sees the GPU origins.
struct Probes {
    const Terrain &t;
    std::vector<uint32_t> v;
    struct Contact {double metres; Rock eye,behind;};
    std::vector<Contact> control;
    std::vector<Rock> section;
    size_t published{};
    unsigned inclined{};

    explicit Probes(Terrain &terrain):t(terrain) {
        packBasin(terrain,[&](unsigned,auto words){published+=words.size_bytes();});
        terrain.fullBasin=terrain.dirtyChips=false;
        v=t.basinWords;
        v[3]=unsigned(v.size());
        v[120]=t.wallOpen();
        v.push_back(0);
    }
    Vec append(Vec p) {
        p={float(p.x),float(p.y),float(p.z)};
        for(int i=0;i<3;++i)v.push_back(std::bit_cast<unsigned>(float(p[i])));
        return p;
    }
    void ray(Vec o,Vec d) {
        records::valid(section.empty());
        o=append(o);
        d=append(d);
        Walker w{o,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
        auto hit=t.target(w);
        if(!hit)throw std::runtime_error("Missing CPU control hit");
        control.push_back({hit->metres,t.materialAt(o),
            t.materialAt(o+w.forward()*(hit->metres+.00025))});
    }
    void point(Vec p) {section.push_back(t.materialAt(append(p)));}

    bool report(const char *shader,unsigned groups,auto prefix,std::vector<uint32_t> *views=nullptr) {
        unsigned count=unsigned(control.size()),samples=count/groups;
        records::valid(samples && samples*groups==count && (groups==1 || section.empty()));
        records::valid(3*count+section.size()+inclined<=preview::Vulkan::width*preview::Vulkan::height);
        v[v[3]]=count;
        v[121]=unsigned(section.size());
        v[122]=inclined;
        preview::Vulkan gpu(shader,nullptr,v);
        auto result=gpu.draw({}, {}, {});
        bool ok=true;
        for(unsigned j=0;j<groups;++j) {
            double worst=0,sum=0;
            unsigned misses=0,bad=0,eye=0,behind=0;
            for(unsigned i=j*samples;i<(j+1)*samples;++i) {
                double depth=std::bit_cast<float>(result[i]);
                eye+=result[i+count]!=unsigned(control[i].eye);
                if(result[i+count*2]!=unsigned(control[i].behind) && behind<2) {
                    std::cerr.precision(15);
                    std::cerr<<"behind mismatch "<<i<<" "<<control[i].metres<<" "<<depth<<" "<<unsigned(control[i].behind)<<" "<<result[i+count*2]<<"\n";
                }
                behind+=result[i+count*2]!=unsigned(control[i].behind);
                if(!(depth>=0 && depth<=14.)){++misses;continue;}
                double e=std::abs(control[i].metres-depth);
                if(e>.001 && !bad)std::cerr<<"mismatch "<<i<<" "<<control[i].metres<<" "<<depth<<"\n";
                worst=std::max(worst,e);sum+=e;bad+=e>.001;
            }
            prefix(j);
            std::cout<<samples<<','<<misses<<','<<bad<<','<<worst<<','<<sum/samples<<','<<eye<<','<<behind;
            if(!section.empty()) {
                unsigned wrong=0;
                for(unsigned i=0;i<section.size();++i)wrong+=result[3*count+i]!=unsigned(section[i]);
                std::cout<<','<<section.size()<<','<<wrong;
                if(wrong)ok=false;
            }
            if(views) {
                unsigned wrong=0;
                for(unsigned i=0;i<inclined;++i)wrong+=result[3*count+section.size()+i]!=1;
                std::cout<<','<<inclined<<','<<wrong;
                if(wrong)ok=false;
                // Keep the three common views to compare edit orders.
                records::valid(groups==1 && samples>=30000);
                views->clear();
                for(unsigned k=0;k<3;++k) {
                    auto first=result.begin()+k*count;
                    views->insert(views->end(),first,first+30000);
                }
            }
            std::cout<<std::endl;
            if(misses || bad || eye || behind)ok=false;
        }
        return ok;
    }
};

void carve(Terrain &t,const Walker &w) {
    auto before=t.basin()->scars().size();
    auto note=t.excavate(w);
    if(t.basin()->scars().size()!=before+1)throw std::runtime_error(note);
}

bool baseline(const char *shader) {
    std::cout<<"pitch_mm,cuts,view,rays,misses,over_1mm,max_error_m,mean_error_m,eye_material,behind_material\n";
    bool ok=true;
    for(unsigned level:{0,6}) {
        Terrain t(true,true,Recipe::outcrop);
        Walker player;
        t.visit(player,49);
        t.chiselLevel=level;
        for(unsigned n:{0,1,3,8}) {
            if(!n && level)continue;
            while(t.basin()->scars().size()<n)carve(t,player);
            Probes probes(t);
            constexpr unsigned samples=10000;
            unsigned groups=n>1?5:3;
            Vec corner=n?t.basin()->scars().front().lo:Vec{-106,-4.5625,629};
            auto side=t.chiselSize();
            for(unsigned j=0;j<groups;++j)for(unsigned i=0;i<samples;++i) {
                double u=(i%100+.5)/100,vv=(i/100+.5)/100;
                double x=corner.x+side*u,y=corner.y+side*vv;
                if(j==0)probes.ray({x,y,626.7},{0,0,1});
                if(j==1)probes.ray({-110+8*u,3,628+8*vv},{0,-1,0});
                if(j==2)probes.ray({x+.7*side,y,corner.z-2*side},{-.34,-.02,1});
                if(j==3)probes.ray({x,y,corner.z+side*.75},{.021,.011,1});
                if(j==4)probes.ray({x,y,corner.z+side*1.45},{-.33,-1,.06});
            }
            ok&=probes.report(shader,groups,[&](unsigned j){
                constexpr const char *names[]={"front","above","oblique","inside","floor"};
                std::cout<<side*1000<<','<<n<<','<<names[j]<<',';
            });
        }
    }
    return ok;
}

bool overlap(const char *shader) {
    std::cout<<"recipe,case,strokes,boxes,blocks,edit_bytes,rays,misses,over_1mm,max_error_m,mean_error_m,"
                "eye_material,behind_material,section_points,section_material\n";
    bool ok=true;
    for(auto recipe:{Recipe::outcrop,Recipe::overlapping}) {
        Terrain t(true,true,recipe);
        auto &site=*t.basin();
        Walker player;
        t.visit(player,49);
        // Exclude the initial station chart from subsequent edit writes.
        packBasin(t,[](unsigned,auto){});
        t.fullBasin=false;
        auto trial=[&](const char *name) {
            Probes p(t);
            // Keep the same three views as support changes under them.
            for(unsigned i=0;i<10000;++i) {
                double u=(i%100+.5)/100,v=(i/100+.5)/100;
                double x=-106+.5*u,y=-4.5625+.5*v;
                p.ray({x,y,626.7},{0,0,1});
                p.ray({x,y,629.375},{.021,.011,1});
                p.ray({-110+8*u,3,628+8*v},{0,-1,0});
            }
            for(auto &[key,boxes]:site.support())for(auto box:boxes) {
                // Exercise every block, including sparse holes missed by
                // the fixed views. Shoot through the centre from above.
                auto mid=(box.lo+box.hi)*.5;
                p.ray({mid.x,3,mid.z},{0,-1,0});
            }
            for(auto &[key,boxes]:site.support())for(auto box:boxes) {
                auto mid=(box.lo+box.hi)*.5;
                for(auto face:{box.lo,box.hi})for(double e:{-.0005,0.,.0005}) {
                    p.point({face.x+e,mid.y,mid.z});
                    p.point({mid.x,face.y+e,mid.z});
                    p.point({mid.x,mid.y,face.z+e});
                }
            }
            ok&=p.report(shader,1,[&](unsigned) {
                std::cout<<unsigned(recipe)<<','<<name<<','<<site.scars().size()<<','<<site.supportCount()
                         <<','<<site.support().size()<<','<<p.published<<',';
            });
        };
        carve(t,player);
        carve(t,player);
        trial("touch");
        t.replace(player);
        records::valid(site.scars().size()==1);
        trial("undo");
        if(site.overlapping()) {
            t.centeredChisel=true;
            t.chiselLevel=1;
            carve(t,player);
            trial("partial");
            auto prior=t.basinWords;
            t.visit(player,52);
            player.eye.x+=.078125;
            carve(t,player);
            records::valid(formations::Outcrop::overlap(site.scars()[1],site.scars()[2]));
            trial("cross");
            t.replace(player);
            trial("undo_cross");
            records::valid(t.basinWords==prior);
            t.centeredChisel=false;
            t.chiselLevel=6;
            for(unsigned i=0;i<8;++i)carve(t,player);
            records::valid(site.supportCount()<site.scars().size());
            trial("merged");
        }
        // Disperse non-touching fine cuts over the patch, leaving the
        // original tunnel in place while switching to the directory.
        unsigned target=site.overlapping()?formations::Outcrop::boxLimit:96;
        t.chiselLevel=6;
        for(unsigned i=0;i<4096 && site.supportCount()<target;++i) {
            unsigned cell=(i*353)%4096;
            Walker down{{-109.9375+.125*(cell%64),3,628.0625+.125*(cell/64)},0,-std::atan2(1.,0.)};
            if(!t.aimedCell(down,t.target(down)))continue;
            if(site.overlapping() && site.supportCount()==32) {
                trial("flat");
                auto prior=t.basinWords;
                carve(t,down);
                records::valid(site.supportCount()==33);
                trial("indexed");
                t.replace(down);
                trial("undo_index");
                records::valid(t.basinWords==prior);
            }
            carve(t,down);
        }
        records::valid(site.supportCount()==target);
        trial("sparse");
    }
    return ok;
}

bool wedge(const char *shader) {
    std::cout<<"case,strokes,pieces,ramps,blocks,edit_bytes,rays,misses,over_1mm,max_error_m,mean_error_m,"
                "eye_material,behind_material,section_points,section_material,incline_normals,wrong_normal\n";
    Terrain t(true,true,Recipe::wedge);
    Walker player;
    t.visit(player,49);
    packBasin(t,[](unsigned,auto){});
    t.fullBasin=false;
    const auto &site=*t.basin();
    const auto &ramps=site.voids().ramps();
    bool ok=true;
    auto trial=[&](const char *name) {
        Probes p(t);
        // Three identical views for each order, including oblique rays.
        for(unsigned i=0;i<10000;++i) {
            double u=(i%100+.5)/100,v=(i/100+.5)/100;
            double x=-106+.625*u,y=-4.6875+.625*v;
            p.ray({x,y,626.7},{0,0,1});
            p.ray({x+.4,y,628.1},{-.32,-.02,1});
            p.ray({-110+8*u,3,628+8*v},{0,-1,0});
        }
        // Cross retained inclines from inside, including rays whose
        // components have like signs and a nonzero diagonal crossing rate.
        size_t blocks=site.support().size(),inclines=0;
        for(auto &[key,boxes]:ramps) {
            blocks+=!site.support().contains(key);
            inclines+=boxes.size();
            for(auto b:boxes)for(double f:{.25,.5,.75}) {
                auto q=b.lo+(b.hi-b.lo)*f;
                if(!Geology::solid(t.materialAt(q-Vec{0,.0005,0})))continue;
                for(Vec d:{Vec{0,0,1},Vec{0,-1,0},Vec{0,.5,1},Vec{0,-1,-.5}}) {
                    p.ray(q-d*((b.hi.y-b.lo.y)/8),d);
                    ++p.inclined;
                }
            }
        }
        for(bool slope:{false,true}) {
            for(auto &[key,boxes]:slope?ramps:site.support())for(auto b:boxes) {
                auto mid=(b.lo+b.hi)*.5;
                for(double e:{-.0005,0.,.0005}) {
                    for(auto f:{b.lo,b.hi}) {
                        p.point({f.x+e,mid.y,mid.z});
                        p.point({mid.x,f.y+e,mid.z});
                        p.point({mid.x,mid.y,f.z+e});
                    }
                    if(slope)for(double f:{.25,.5,.75})
                        p.point(b.lo+(b.hi-b.lo)*f+Vec{0,e,0});
                }
            }
        }
        std::vector<uint32_t> views;
        ok&=p.report(shader,1,[&](unsigned) {
            std::cout<<name<<','<<site.scars().size()<<','<<site.supportCount()<<','<<inclines
                     <<','<<blocks<<','<<p.published<<',';
        },&views);
        return views;
    };
    auto cube=[](Vec lo,double size=.5){return Box{lo,lo+Vec{size,size,size}};};
    auto undo=[&] {
        size_t before=site.scars().size();
        t.replace(player);
        records::valid(site.scars().size()+1==before);
    };
    // The ramp crosses a half-metre page boundary in all three axes.
    auto a=cube({-106,-4.5625,629}),b=cube({-105.875,-4.6875,629.25});
    records::valid(t.carve(a,false));
    auto flat=trial("cube"),prior=t.basinWords;
    records::valid(t.carve(b,true));
    auto pair=trial("cube_wedge");
    undo();
    records::valid(trial("undo_wedge")==flat && t.basinWords==prior);
    undo();
    records::valid(t.carve(b,true));
    auto slope=trial("wedge");
    prior=t.basinWords;
    records::valid(t.carve(a,false));
    records::valid(trial("wedge_cube")==pair);
    undo();
    records::valid(trial("undo_cube")==slope && t.basinWords==prior);
    records::valid(t.carve(a,false));
    // Guarantee a fully buried incline even for the finest tool. As
    // the directory switches on, check mixed and single-kind pages.
    for(unsigned i=0;i<64;++i) {
        auto c=cube({-109.75+.5*(i%16),-9.75,628.125+.5*(i/16)},formations::Outcrop::fine);
        records::valid(t.carve(c,i%2==0));
        if(!i)trial("fine");
        if(site.supportCount()==32) {
            auto before=trial("flat");
            prior=t.basinWords;
            c.lo.z+=.125;c.hi.z+=.125;
            records::valid(t.carve(c,i%2!=0));
            trial("indexed");
            undo();
            records::valid(trial("undo_index")==before && t.basinWords==prior);
            return ok;
        }
    }
    return false;
}
} // namespace

int main(int argc,char **argv) {
    if(argc==2)return baseline(argv[1])?0:1;
    if(argc==3 && std::string_view(argv[2])=="--overlap")return overlap(argv[1])?0:1;
    if(argc==3 && std::string_view(argv[2])=="--wedge")return wedge(argv[1])?0:1;
    throw std::invalid_argument("Pass the path to chisel_hits.spv [--overlap|--wedge]");
}
