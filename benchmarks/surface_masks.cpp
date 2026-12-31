// SP-13. Headless surface accounting from restored survey pages.
#include "preview.hpp"
#include "sx_bits.hpp"
#include "terrain.hpp"
#include <filesystem>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using GPU=preview::Vulkan;
using Words=std::vector<uint32_t>;
using Totals=std::array<uint32_t,4>;
constexpr int edge=8,side=edge+2,width=side*4,pages=edge*edge*edge;
constexpr unsigned stride=14,header=4,capacity=header+stride*side*side*side;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("surface_masks.cpp "+std::to_string(at.line()));
}
struct Field {
    std::vector<uint8_t> cells;
    uint8_t &at(int x,int y,int z){return cells.at(x+width*(y+width*z));}
    Field(const Terrain &t,Terrain::Cell corner) {
        auto [x,y,z]=corner;
        std::vector<Rock> raw(width*width*width);
        t.world().fill(x,y,z,width,width,width,raw);
        for(auto rock:raw)cells.push_back(rock==Rock::unknown?sx_bits::unknown:uint8_t(rock));
    }
    Words pack(unsigned revision,unsigned material) {
        Words out{revision,revision,material,edge};
        for(int z=0;z<width;z+=4)for(int y=0;y<width;y+=4)for(int x=0;x<width;x+=4) {
            sx_bits::Page page;
            for(unsigned i=0;i<64;++i)page[i]=at(x+i%4,y+i/4%4,z+i/16);
            sx_bits::Evidence e(page);
            auto append=[&](uint64_t w){out.push_back(uint32_t(w));out.push_back(uint32_t(w>>32));};
            append(e.coverage.known);
            append(e.coverage.possible);
            append(e.coverage.full);
            for(auto id:e.id)append(id);
        }
        check(out.size()==capacity);
        return out;
    }
    // Direct scalar walk over raw cells, independent of the bit planes.
    Totals reference(int p,unsigned material,bool stale) const {
        if(stale)return {0,0,64*6,0};
        Totals total{};
        constexpr int delta[]{-1,1,-width,width,-width*width,width*width};
        auto solid=[](int c){return c>0 && c<sx_bits::unknown;};
        int x0=4*(p%edge+1),y0=4*(p/edge%edge+1),z0=4*(p/(edge*edge)+1);
        for(int z=0;z<4;++z)for(int y=0;y<4;++y)for(int x=0;x<4;++x) {
            int i=x0+x+width*(y0+y+width*(z0+z));
            auto here=cells[i];
            for(int d=0;d<6;++d) {
                auto near=cells[i+delta[d]];
                if(solid(here) && near==0) {
                    ++total[0];
                    total[1]+=here==material;
                    total[3]+=1+6*(x+4*y+16*z)+d;
                } else if(here!=0 && !solid(near))++total[2];
            }
        }
        return total;
    }
};
void upload(GPU &gpu,const Words &words,unsigned first=0,unsigned count=capacity) {
    GPU::Write batch{first,std::span(words).subspan(first,count)};
    gpu.uploadWords({&batch,1});
}
Totals observe(GPU &gpu,const char *phase,const Field &field,unsigned material,bool stale=false) {
    auto output=gpu.draw({}, {}, {});
    Totals all{};
    for(int p=0;p<pages;++p) {
        auto expected=field.reference(p,material,stale);
        for(int k=0;k<4;++k) {
            check(output[4*p+k]==expected[k]);
            all[k]+=expected[k];
        }
    }
    std::cout<<phase<<" area "<<all[0]<<" selected "<<all[1]<<" unresolved "<<all[2]
             <<" face_sum "<<all[3]<<'\n';
    return all;
}
void run(GPU &gpu,const char *name,const save::Bytes &bytes) {
    Walker home;
    auto t=Terrain::restore(bytes,home);
    check(t.checkpoint(home)==bytes && !t.section);
    // Require a covered base and four solid sides. Removing this parcel
    // reveals five faces and removes exactly the previous top.
    constexpr int x=-1;
    int z=188;
    auto solid=[&](int i,int j,int k){return Geology::solid(t.world().sample(i,j,k));};
    for(;z<256;++z) {
        int h=t.world().surface(x,z)-1;
        if(solid(x,h-1,z) && solid(x-1,h,z) && solid(x+1,h,z) &&
           solid(x,h,z-1) && solid(x,h,z+1))break;
    }
    check(z<256);
    int y=t.world().surface(x,z)-1;
    Walker tool{{x+.5,y+3.,z+.5},0,-std::numbers::pi/2};
    auto hit=t.target(tool,Terrain::Picking::provider);
    check(hit && hit->cell==Terrain::Cell{x,y,z});
    unsigned material=unsigned(hit->kind);
    // End of a page in all three axes. Adjacent groups consume this edit.
    Terrain::Cell corner{x-19,y-19,z-19};
    Field original(t,corner);
    auto revision=t.world().revision();
    check(revision<UINT32_MAX-2);
    auto packed=original.pack(unsigned(revision),material);
    std::cout<<name<<" selected "<<Geology::name(hit->kind)<<" at "<<x<<' '<<y<<' '<<z<<'\n';
    upload(gpu,packed);
    auto initial=observe(gpu,"intact",original,material);
    check(initial[1]>0 && initial[2]==0);
    t.excavate(tool);
    check(t.world().revision()==revision+1 && t.world().parcel(x,y,z));
    Field edited(t,corner);
    auto next=edited.pack(unsigned(revision+1),material);
    check(edited.at(19,19,19)==0);
    // Only the required revision changes. No stale area may be certified.
    upload(gpu,next,1,1);
    auto stale=observe(gpu,"stale",edited,material,true);
    check(stale[2]==6*64*pages);
    constexpr unsigned dirty=header+stride*(4+side*(4+side*4));
    for(unsigned i=header;i<capacity;++i)
        if(packed[i]!=next[i])check(i>=dirty && i<dirty+stride);
    upload(gpu,next,dirty,stride);
    upload(gpu,next,0,1);
    auto cut=observe(gpu,"cut",edited,material);
    check(cut[0]==initial[0]+4 && cut[2]==0);
    check(cut==observe(gpu,"retained",edited,material));
    auto saved=t.checkpoint(home);
    t=Terrain::restore(saved,home);
    check(t.checkpoint(home)==saved && Field(t,corner).cells==edited.cells);
    t.replace(tool);
    check(t.world().revision()==revision+2 && Field(t,corner).cells==original.cells);
    auto returned=original.pack(unsigned(revision+2),material);
    upload(gpu,returned,1,1);
    check(stale==observe(gpu,"stale_hole",original,material,true));
    upload(gpu,returned,dirty,stride);
    upload(gpu,returned,0,1);
    check(initial==observe(gpu,"returned",original,material));
    // Hide one cell on a page boundary and bound its neighbour only partially.
    original.at(19,19,19)=sx_bits::unknown;
    original.at(20,19,19)=uint8_t(material|sx_bits::partial);
    upload(gpu,original.pack(1,material));
    check(observe(gpu,"interrupted",original,material)[2]>0);
    // A final window starts at the real western edge. Exterior halo = unknown.
    Field rim(t,{-2004,t.world().surface(-2000,-700)-20,-720});
    upload(gpu,rim.pack(1,material));
    check(observe(gpu,"west_edge",rim,material)[2]>0);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    auto shader=(std::filesystem::path(argv[0]).parent_path()/"surface_masks.spv").string();
    GPU gpu(shader.c_str(),nullptr,{},nullptr,capacity);
    if(argc==1) {
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        run(gpu,"fresh",t.checkpoint(w));
    } else {
        run(gpu,"grid",save::read(argv[1]));
        run(gpu,"mesh",save::read(argv[2]));
    }
    std::cout<<"Summary bytes "<<pages*sizeof(Totals)<<" host buffer bytes "<<gpu.retire().readbackBytes<<'\n';
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
