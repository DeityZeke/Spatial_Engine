// GEO-05. Carry a regular grid beam between survey sites. Only the local
// endpoints are grid quantities. Neither pose is aligned to the grid.
#include "checkpoint.hpp"
#include "grid_encoding.hpp"
#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial;
using preview::GridEncoding;
void check(bool ok, std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("vertex replay at line "+std::to_string(at.line()));
}
Rigid anchor(const Terrain &t,unsigned location,double yaw) {
    auto p=t.world().westView(location).aim;
    int x=int(std::floor(p.x)), z=int(std::floor(p.z));
    Vec landed{x+.327,double(t.world().surface(x,z)),z+.823};
    check(Geology::solid(t.materialAt(landed-Vec{0,pitch,0})) && t.materialAt(landed)==Rock::air);
    return Rigid::rotation({0,1,0},yaw,landed);
}
void run(const save::Bytes &bytes) {
    Walker original;
    auto t=Terrain::restore(bytes,original);
    auto first=anchor(t,0,.185);
    auto restored=Terrain::restore(t.checkpoint(original),original);
    auto second=anchor(restored,2,-.798);
    check(length(second.origin-first.origin)>100);
    unsigned tested=0;
    for(Cell cells:{255,256,32768,65535,65536}) {
        GridBox beam{{-128,0,-64},{cells-128,128,64}};
        auto bounds=beam.bounds();
        for(bool coarsen:{false,true}) {
            auto e=GridEncoding::choose(std::span(&beam,1),coarsen);
            if(cells==65536 && !coarsen) {
                check(!e);
                continue;
            }
            check(e && e->origin==beam.lo);
            Cell stride=coarsen && !(cells%128)?128:1;
            check(e->stride==stride && e->bits==(cells/stride<256?8u:16u));
            // Store the actual compact payload before the transfer. Decode
            // after moving, without consulting the local source geometry.
            std::vector<unsigned char> packet;
            for(unsigned k=0;k<8;++k) {
                Vec corner{k&1?bounds.hi.x:bounds.lo.x,k&2?bounds.hi.y:bounds.lo.y,k&4?bounds.hi.z:bounds.lo.z};
                for(unsigned u:e->encode(corner))
                    for(unsigned shift=0;shift<e->bits;shift+=8)
                        packet.push_back(static_cast<unsigned char>(u>>shift));
            }
            check(packet.size()==3*e->bits);
            unsigned cursor=0;
            for(unsigned k=0;k<8;++k) {
                std::array<double,3> p;
                for(unsigned axis=0;axis<3;++axis) {
                    unsigned offset=0;
                    for(unsigned shift=0;shift<e->bits;shift+=8)
                        offset|=unsigned(packet.at(cursor++))<<shift;
                    Cell value=e->origin[axis]+offset*e->stride;
                    check(value==((k>>axis)&1?beam.hi:beam.lo)[axis]);
                    p[axis]=value*pitch;
                }
                Vec v{p[0],p[1],p[2]};
                check(bounds.contains(v)==(k==0));
                for(auto pose:{first,second}) {
                    auto world=pose.point(v);
                    check(length(pose.localPoint(world)-v)<1e-10);
                    check(pose.bounds(bounds).lo.y<=world.y && pose.bounds(bounds).hi.y>=world.y);
                    ++tested;
                }
            }
            for(Vec bad:{bounds.lo+Vec{pitch*.5,0,0},bounds.lo+Vec{double(1u<<e->bits)*pitch*stride,0,0}}) {
                try {e->encode(bad);check(false);}
                catch(const std::range_error &) {}
            }
        }
    }
    check(tested==144 && restored.checkpoint(original)==bytes);
    std::cout<<tested<<" corner placements, "<<length(second.origin-first.origin)<<" m travel\n";
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    if(argc==1) {
        Terrain t;
        Walker home;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(home,4);
        run(t.checkpoint(home));
    } else {
        run(save::read(argv[1]));
        run(save::read(argv[2]));
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
