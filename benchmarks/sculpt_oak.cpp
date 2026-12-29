#include "../examples/sculpt_arch.hpp"
#include "../examples/sculpt_oak.hpp"
#include "yard.hpp"
#include <chrono>
#include <iostream>

namespace {
using namespace clearing::inspection;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
template<class Create>
void measure(unsigned trial,const char *name,Create generate) {
    auto start=Clock::now();
    auto a=generate();
    double build=us(start);
    std::cout<<trial<<','<<name<<','<<a.cells[0]<<','<<a.shaped[0]<<','<<a.words[10]
             <<','<<build<<','<<a.words.size()*4;
    Ranges ranges;
    Library control(a);
    start=Clock::now();
    auto m=stoveSurface(a,Path::greedy,{},control.full,ranges);
    std::cout<<','<<us(start)<<','<<m.indices.size()/3;
    for(bool compact:{false,true}) {
        start=Clock::now();
        Library lib(a,compact);
        double pack=us(start);
        start=Clock::now();
        Stream s(m,0,compact);
        double stream=us(start);
        std::cout<<','<<lib.packed.size()*4<<','<<pack<<','<<s.words.size()*4<<','<<stream;
    }
    if(a.words[10]) {
        double limit=4;
        auto hit=control.pick({},{.005,.63,1},{0,0,-1},limit).value();
        for(bool cove:{false,true}) {
            start=Clock::now();
            auto d=control.scoop({},hit,12,cove);
            double brush=us(start);
            auto bytes=control.encode(4,d).size()*4;
            std::cout<<','<<brush<<','<<d.size()<<','<<control.overlaySize(d)*4<<','<<bytes
                     <<','<<control.removedVolume(d)*1.e6;
        }
    } else std::cout<<",,,,,,,,,,";
    std::cout<<'\n';
}
}
int main(int argc,char **argv) {
    if(argc!=2)return 1;
    std::cout<<"trial,model,cells,shaped,compound,prepare_us,source_bytes,extract_us,triangles,"
               "base_bytes,pack_us,mesh_bytes,stream_us,compact_bytes,compact_us,shared_mesh_bytes,shared_stream_us,"
               "scoop_us,scoop_blocks,scoop_overlay_bytes,scoop_save_bytes,scoop_cm3,"
               "cove_us,cove_blocks,cove_overlay_bytes,cove_save_bytes,cove_cm3\n";
    for(unsigned i=1;i<=3;++i) {
        measure(i,"stove",[&]{return clearing::inspection::stove(argv[1]);});
        measure(i,"arch",clearing::masonry::arch);
        measure(i,"G2",clearing::woodcraft::stump);
        measure(i,"oak",clearing::woodcraft::oldOak);
    }
}
