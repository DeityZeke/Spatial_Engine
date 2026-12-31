// Diagnostic orthographic plates. Reconstruct labelled column intervals
// directly, without closing a cave or filling it with the material above.
#include "soft_beds.hpp"
#include "hollow_beds.hpp"
#include "frozen_beds.hpp"
#include "uplift_beds.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
using namespace formations::atlas;
using spatial::Vec;
constexpr int width=1920,height=1080;
constexpr Vec palette[]={
    {125,141,156},{85,93,117},{211,131,79},{190,166,124},
    {245,224,164},{152,126,106},{215,159,94},{245,195,121},
    {130,82,56},{167,128,76},{87,177,213},{232,246,244},
    {177,118,95},{223,195,155},{89,90,119},{94,68,48}
};
static_assert(std::size(palette)==unsigned(Facies::count));
struct Pixel {unsigned char r,g,b;};
static_assert(sizeof(Pixel)==3);
Pixel colour(Vec c) {
    auto channel=[](double q){return static_cast<unsigned char>(std::clamp(q+.5,0.,255.));};
    return {channel(c.x),channel(c.y),channel(c.z)};
}
void render(std::filesystem::path file,Sampler sample,unsigned seed,double cut) {
    constexpr double dx=1./6.,dz=.25;
    constexpr int nx=1536;
    int nz=int((128.-cut)/dz);
    std::vector<Column> grid;
    grid.reserve((nx+1)*(nz+1));
    double peak=0;
    for(int j=0;j<=nz;++j)for(int i=0;i<=nx;++i) {
        grid.push_back(sample(-128.+i*dx,cut+j*dz,seed));
        peak=std::max(peak,grid.back().top());
    }
    auto at=[&](int i,int j)->const Column & {
        return grid[std::clamp(j,0,nz)*(nx+1)+std::clamp(i,0,nx)];
    };
    double vertical=std::min(14.,650./peak);
    std::vector<Pixel> pixels(width*height);
    for(int y=0;y<height;++y)
        std::fill_n(&pixels[y*width],width,colour(Vec{23,40,55}+Vec{19,20,17}*(double(y)/height)));
    // Parallel rays towards the upper left. A running horizon gives
    // terrain shadows on the top faces only. Section faces stay readable.
    for(int j=nz;j>=0;--j) {
        int left=62+int(std::round(253.*j/nz));
        int base=991-int(std::round(284.*j/nz));
        double horizon=0;
        for(int i=0;i<=nx;++i) {
            const auto &column=at(i,j);
            double h=column.top(),x=-128.+i*dx,z=cut+j*dz;
            double sx=(at(i+2,j).top()-at(i-2,j).top())/(4.*dx);
            double sz=(at(i,j+1).top()-at(i,j-1).top())/(2.*dz);
            double sun=std::max(0.,(.72+.54*sx+.42*sz)/std::sqrt(1.+sx*sx+sz*sz));
            horizon=std::max(h,horizon-dx*1.3);
            double shade=.78*std::exp(-.68*(horizon-h))+.22;
            double light=.6+.64*sun*shade;
            double texture=.98+.049*noise(x,z,2.,seed)+.036*noise(x,z,.42,seed+1);
            for(unsigned k=0;k<column.beds.size();++k) {
                auto b=column.beds[k];
                auto rgb=palette[unsigned(b.material)];
                double depth=(b.high-b.low)*vertical;
                auto front=rgb*.96;
                auto upper=rgb*(light*texture);
                if(b.material==Facies::peat && k+1==column.beds.size())upper=Vec{143,159,72}*(light*texture);
                int first=base-int(std::round(vertical*b.high)),last=base-int(std::round(vertical*b.low));
                if(first==last)continue;
                bool open=k+1==column.beds.size() || column.beds[k+1].low>b.high;
                int edge=open?std::min(last,first+1+int(std::max(0.,(b.high-at(i,j-1).top())*vertical))):first;
                if(first<0 || last>height)throw std::logic_error("clipped plate");
                auto face=colour(front*((i==nx || !j)?1.:.72));
                auto sky=colour(upper);
                for(int y=first;y<edge;++y)pixels[y*width+left+i]=sky;
                for(int y=edge;y<last;++y)pixels[y*width+left+i]=face;
                if(!open && depth>1.)pixels[first*width+left+i]=colour(front*.68);
            }
        }
    }
    std::ofstream out(file,std::ios::binary);
    out<<"P6\n"<<width<<" "<<height<<"\n255\n";
    out.write(reinterpret_cast<const char *>(pixels.data()),pixels.size()*sizeof(Pixel));
    out.close();
    if(!out)throw std::runtime_error("plate write failed");
    std::cout<<file.filename()<<" peak "<<peak<<" vertical px/m "<<vertical<<'\n';
}
}
int main(int argc,char **argv) try {
    if(argc<2 || argc>4)throw std::invalid_argument("section_atlas OUTPUT_DIR [SEED [Z_METRES]]");
    std::filesystem::path root(argv[1]);
    std::filesystem::create_directories(root);
    unsigned seed=argc>2?std::stoul(argv[2]):3701;
    double cut=argc>3?std::stod(argv[3]):0.;
    if(!(cut>=-128 && cut<=120))throw std::invalid_argument("cut outside [-128,120]");
    struct Site {const char *name; Sampler sample;};
    for(auto [name,sample]:std::initializer_list<Site>{
        {"dome",dome},{"graben",graben},{"island",island},{"cone",cone},{"springs",springs},
        {"pedestal",pedestal},{"bridge",bridge},{"gorge",gorge},{"karst",karst},
        {"talus",talus},{"permafrost",permafrost},{"glacier",glacier},
        {"coppice",coppice},{"loess",loess},
        {"bog",[](double x,double z,unsigned s){return bog(x,z,s);}},
        {"fen",[](double x,double z,unsigned s){return fen(x,z,s);}}
    })render(root/(std::string(name)+".ppm"),sample,seed,cut);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
