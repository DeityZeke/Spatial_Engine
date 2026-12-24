#include "meshing.hpp"
#include "spatial.hpp"
#include <iostream>
#include <fstream>
using namespace clearing::inspection;

int main(int argc,char **argv) {
    if(argc!=2 && argc!=3) return 2;
    auto a=load(argv[1]);
    std::ofstream csv;
    if(argc==3) {
        csv.exceptions(std::ios::badbit|std::ios::failbit);
        csv.open(argv[2]);
        csv<<"path,centre_x_cell,removed,blocks,indices,patch_B,rebuild_ms\n";
    }
    double reference[3]{};
    size_t units=0;
    for (auto path:{Path::faces,Path::greedy,Path::archive}) {
        auto b=buildSurfaces(a,path,argv[1]);
        auto &m=b.mesh;
        std::cout<<names[int(path)]<<" bytes "<<m.bytes()<<" quads "<<b.rectangles<<" / "<<b.units
                 <<" partial "<<b.clipped<<std::endl;
        if(path==Path::faces) units=b.units;
        if(path==Path::greedy && (units!=b.units || b.rectangles>=units || !b.clipped)) return 3;
        auto point=[&](size_t i){
            auto &p=m.vertices.at(m.indices.at(i)).point;
            return spatial::Vec{p[0],p[1],p[2]};
        };
        for(int id=0;id<3;++id) {
            auto [first,count,placement]=b.ranges[id];
            if(!count || count%3) return 4;
            double area=0;
            for(size_t i=first;i<first+count;i+=3) {
                auto n=cross(point(i+1)-point(i),point(i+2)-point(i));
                auto &v=m.vertices[m.indices[i]].normal;
                double size=length(n);
                if(size<1e-14 || std::abs(dot(n,{v[0],v[1],v[2]}))<size*.9999) {
                    std::cerr<<"invalid triangle "<<id<<" "<<i<<" "<<size<<std::endl;
                    return 5;
                }
                area+=size*.5;
            }
            std::cout<<id<<" triangles "<<count/3<<" area "<<area<<std::endl;
            if(path==Path::faces) reference[id]=area;
            else if(std::abs(reference[id]-area)>1e-6) return 6;
        }
        if(path!=Path::archive) {
            for(int x:{0,16,-16,32,-32,48,-48,64,-64,80,-80,96}) {
                auto cut=cutTest(a,path,x);
                if(argc==3)
                    csv<<names[int(path)]<<','<<x<<','<<cut.removed<<','<<cut.blocks<<','<<cut.indices
                       <<','<<cut.bytes<<','<<cut.rebuildMs<<'\n';
                else break;
            }
        }
    }
}
