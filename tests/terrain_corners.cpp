#include "terrain.hpp"
#include <bit>
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("corner projection line "+std::to_string(at.line()));
}
using Clock=std::chrono::steady_clock;
// Scalar definition used by the old shader. Read the original page
// directly, with the same height extension, vertical wrap and chart cut.
bool occupied(const Terrain &t,int x,int y,int z) {
    auto &p=t.page(((x&127)>>3)+16*((z&127)>>3));
    int i=(x&7)+8*(z&7);
    auto hill=std::bit_cast<float>(p.words[1536+i]);
    y=std::min(y,int(std::floor(hill+.5f))-1);
    if(y<t.floorY() || y>=t.floorY()+192)return false;
    if(x>=-160 && x< -32 && z>=608 && z<736 && y>=-18)return false;
    if(x>=-128 && x< -64 && z>=544 && z<608 && y>=-12)return false;
    int ring=(y+768)%192;
    unsigned m=p.words[256*(ring>>5)+4*i+((ring&31)>>3)]>>(4*(ring&7));
    return (m&15)!=0 && (m&15)!=11;
}
void inspect(const Terrain &t,const std::vector<uint32_t> &gpu) {
    for(int id=0;id<256;++id) {
        auto &p=t.page(id);
        for(int i=0;i<64;++i) {
            int x=p.x+i%8,z=p.z+i/8;
            unsigned skyline=0;
            for(int y=t.floorY()+191;y>=t.floorY();--y) {
                int r=(y+768)%192;
                auto code=(p.words[256*(r/32)+4*i+(r%32)/8]>>(4*(r%8)))&15;
                if(code && code!=11){skyline=unsigned(y-t.floorY()+1);break;}
            }
            if(std::floor(std::bit_cast<float>(p.words[1536+i])+.5f)>t.floorY()+192)skyline=255;
            check((gpu.at(id*3072+i)>>24)==skyline);
            auto &next=t.page(((x+1)&127)/8+16*(((z+1)&127)/8));
            if(next.x<x-6 || next.z<z-6)continue;
            for(int y=t.floorY();y<t.floorY()+191;y+=5) {
                int r=(y+768)%192;
                unsigned q=gpu.at(id*3072+64*(r/4)+i)>>(4*(r%4));
                for(int j=0;j<8;++j) {
                    bool sample=occupied(t,x+(j&1),y+(j>>2),z+((j>>1)&1));
                    check(((q>>j)&1)==sample);
                }
            }
        }
    }
}
}
int main() {
    std::cout<<std::unitbuf;
    Terrain t;
    Walker w;
    std::vector<uint32_t> gpu(Terrain::stencilPage*Terrain::slots);
    auto update=[&](Vec eye,const char *name) {
        auto changes=t.prepare(eye);
        auto start=Clock::now();
        auto ids=t.projectCorners(changes);
        for(auto id:ids) {
            auto offset=id*Terrain::stencilPage;
            std::copy_n(t.stencil.begin()+offset,Terrain::stencilPage,gpu.begin()+offset);
        }
        auto us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        std::cout<<name<<','<<changes.size()<<','<<ids.size()<<','<<ids.size()*Terrain::stencilPage*4
                 <<','<<us<<'\n';
        check(gpu==t.stencil);
        inspect(t,gpu);
        return ids.size();
    };
    std::cout<<"phase,source_pages,projected_pages,bytes,host_us\n";
    w={{22.5,-8.1,761.7},-1.57079632679,-.1};
    check(update(w.eye,"first")==256);
    check(!update(w.eye,"static"));
    auto before=gpu;
    check(t.target(w).has_value());
    t.excavate(w);
    check(update(w.eye,"edit")==4 && gpu!=before);
    t.replace(w);
    check(update(w.eye,"return")==4 && gpu==before);
    check(update({31.,-8.,761.7},"x_seam")==32);
    check(update({31.,-66.,761.7},"vertical")==256);
    for(Vec p:{Vec{-284.9,3.6,444.3},Vec{-96,11,602},Vec{0,0,0},Vec{204,210,-343}}) {
        update(p,"travel");
        Terrain other;
        auto changes=other.prepare({p.x,t.floorY()+96.,p.z});
        other.projectCorners(changes);
        check(other.stencil==gpu);
    }
}
