// VIEW-01. One row of survey lamps, matched orthographic samples.
// Reuse the workshop study dimensions. Keep its independent renderer intact.
#include "terrain.hpp"
#include "../benchmarks/sx_ray.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
namespace sx=sxray;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("pitch replay line "+std::to_string(p.line()));
}
constexpr int width=240,height=288;
enum Finish : unsigned {empty,iron,brass,copper,amber,glass,handle,rail};
constexpr Vec colours[]={{},{48,66,78},{233,165,80},{41,113,114},{255,144,39},{255,216,116},
                        {233,165,80},{48,66,78}};
double square(double a){return a*a;}
Finish lamp(double x,double y,double z) {
    // Continuous circular loop in place of the study's 48 joined rods.
    if(y>.37 && square(std::hypot(x,y-.42)-.045)+z*z<=square(.005))return handle;
    double r=std::sqrt(x*x+z*z);
    if(y>=.035 && y<=.27 && std::abs(r-.095)<=.006) {
        // Fold eight radial rails into one octant.
        double u=std::max(std::abs(x),std::abs(z)),v=std::min(std::abs(x),std::abs(z));
        if(square(u-.095)+v*v<=square(.006) ||
           square(u-.095/std::sqrt(2.))+square(v-.095/std::sqrt(2.))<=square(.006))return rail;
    }
    if(y<.049 && r<.117-y*.22)return y<.012?iron:brass;
    if(y<.074 && r<.095)return iron;
    if(y>.266 && y<.284 && r<.122)return brass;
    if(y>.282 && y<.352 && r<.116-(y-.282)*1.17)return copper;
    if(y>.348 && y<.378 && r<.047)return y>.366?brass:iron;
    if(y>.068 && y<=.266 && r<.081+.012*std::sin((y-.07)*16)) {
        if(std::abs(y-.107)<.004 || std::abs(y-.232)<.004)return brass;
        return y<.112 || y>.227?amber:glass;
    }
    return empty;
}
// Independent outer projection onto the XY plane. Rails need only intersect
// the ray at some depth, so each contributes a fixed horizontal interval.
bool outline(double x,double y) {
    x=std::abs(x);
    if(y<0)return false;
    if(std::abs(std::hypot(x,y-.42)-.045)<=.005)return true;
    if(y>.348 && y<.378 && x<.047)return true;
    if(y>.282 && y<.352 && x<.116-(y-.282)*1.17)return true;
    if(y>.266 && y<.284 && x<.122)return true;
    if(y>=.035 && y<=.27 && (std::abs(x-.095)<=.006 || std::abs(x-.095/std::sqrt(2.))<=.006 || x<=.006))return true;
    if(y>.068 && y<=.266 && x<.081+.012*std::sin((y-.07)*16))return true;
    return y<.074 && x<(y<.049?.117-.22*y:.095);
}
struct Plate {
    static constexpr int stride=4*width;
    std::vector<unsigned char> bytes=std::vector<unsigned char>(stride*height*2*3);
    void set(int x,int y,Vec value) {
        for(int k=0;k<3;++k)bytes[(y*stride+x)*3+k]=static_cast<unsigned char>(std::clamp(value[k],0.,255.));
    }
    void save(const char *file) const {
        std::ofstream out(file,std::ios::binary);
        out<<"P6\n"<<stride<<' '<<height*2<<"\n255\n";
        out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
        check(bool(out));
    }
};
size_t render(Plate &plate,Vec anchor,int col) {
    int n=256>>col;
    double cells=2*n;
    std::vector<sx::Cell> content;
    auto start=Clock::now();
    for(int z=n/4;z<3*n/4;z++)for(int y=0;y<n;y++)for(int x=n/4;x<3*n/4;x++){
        auto finish=lamp((x+.5)/cells-.25,(y+.5)/cells,(z+.5)/cells-.25);
        if(finish)content.push_back({{x,y,z},finish});
    }
    sx::Grid grid(n,content,sx::packed);
    double build=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::cout<<1000/cells<<" mm "<<content.size()<<" cells "<<grid.counted()<<" bytes "<<build<<" ms build\n";
    // The ledge supplies a common horizontal base. Half-open frame ownership
    // lets each ray visit exactly one lamp, even between adjacent footprints.
    for(int row=0;row<2;row++) {
        double distance=row?4.:1.5;
        double scale=720./distance;
        std::vector<sx::Ray> rays;
        rays.reserve(width*height);
        for(int y=0;y<height;y++)for(int x=0;x<width;x++) {
            Vec eye=anchor+Vec{(x+.5-width*.5)/scale,.235+(height*.5-y-.5)/scale,-distance};
            rays.push_back({(eye-anchor+Vec{.25,0,.25})*cells,{0,0,cells},distance+.25});
        }
        std::vector<sx::Hit> hits(rays.size());
        std::array<double,5> times{};
        sx::Work work;
        for(auto &ms:times){
            start=Clock::now();
            for(size_t j=0;j<hits.size();j++)hits[j]=grid.trace(rays[j],work);
            ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        }
        std::sort(times.begin(),times.end());
        unsigned both=0,either=0,loops=0,rails=0;
        int top=height,base=-1;
        for(int y=0;y<height;y++)for(int x=0;x<width;x++) {
            int i=y*width+x;
            auto h=hits[i];
            double u=(x+.5-width*.5)/scale,v=.235+(height*.5-y-.5)/scale;
            bool expected=outline(u,v);
            both+=expected && h.value;
            either+=expected || h.value;
            Vec c=Vec{44,55,62}*(.79+.34*y/height);
            if(v<0)c=Vec{94,79,67}*(.96-.54*std::exp(-square(u/.13)-square(v/.014)));
            if(h.value) {
                check(h.value<=rail && std::abs(h.entry-(distance-.25+h.p[2]/cells))<1.e-10);
                check(lamp((h.p[0]+.5)/cells-.25,(h.p[1]+.5)/cells,(h.p[2]+.5)/cells-.25)==h.value);
                top=std::min(top,y);base=std::max(base,y);
                loops+=h.value==handle;
                rails+=h.value==rail;
                double light=.76+.13*std::cos(24*u)-u*1.3;
                if(h.value==amber || h.value==glass)light=1.0+.17*std::cos(19*u);
                c=colours[h.value]*light;
            }
            plate.set(col*width+x,row*height+y,c);
        }
        check(either && both>.83*either && std::abs(base-top+1-.47*scale)<.12*scale);
        if(col<2)check(loops && rails);
        std::cout<<"  "<<distance<<" m "<<base-top+1<<" px "<<loops<<" loop "<<rails
                 <<" rail "<<100.*both/either<<"% "<<times[2]<<" ms\n";
    }
    return content.size();
}
void trial(const save::Bytes &survey,const char *file,std::array<size_t,4> *sizes=nullptr) {
    Walker w;
    auto t=Terrain::restore(survey,w);
    Vec aim=t.world().westView(0).aim;
    int z=int(std::floor(aim.z)),x=int(std::floor(aim.x));
    int y=t.world().surface(x,z);
    // Locate a two-metre bench on top of a continuous pair of ledge cells.
    for(int i=0;i<40 && t.world().surface(x+1,z)!=y;i++)y=t.world().surface(++x,z);
    check(t.world().surface(x+1,z)==y);
    Plate plate;
    for(int i=0;i<4;i++){
        Vec anchor{x+.25+.5*i,double(y),z+.5};
        check(t.materialAt(anchor)==Rock::air && Geology::solid(t.materialAt(anchor-Vec{0,pitch,0})));
        auto count=render(plate,anchor,i);
        if(sizes)(*sizes)[i]=count;
    }
    if(file)plate.save(file);
    check(t.checkpoint(w)==survey);
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkPitches() {
    Terrain terrain;
    Walker w;
    terrain.populate(true,true,3701,true,Uplands::Recipe::wild);
    terrain.visitEast(w,6);
    std::array<size_t,4> sizes{};
    trial(terrain.checkpoint(w),nullptr,&sizes);
    std::string out;
    for(unsigned i=0;i<sizes.size();++i) {
        if(i)out+="\n";
        out+=std::to_string(2u<<i)+" mm nominal    "+std::to_string(sizes[i])+" occupied cells";
    }
    return out;
}
}
#else
int main(int argc,char **argv) try {
    Terrain terrain;
    Walker w;
    terrain.populate(true,true,3701,true,Uplands::Recipe::wild);
    terrain.visitEast(w,6);
    trial(terrain.checkpoint(w),nullptr);
    for(int i=1;i<argc;i+=2)trial(save::read(argv[i]),i+1<argc?argv[i+1]:nullptr);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
#endif
