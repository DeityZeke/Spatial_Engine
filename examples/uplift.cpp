#include "landscape.hpp"
#include "geology_noise.hpp"
#include <numeric>

namespace formations {
using namespace spatial::geology_detail;
namespace {
// Frozen authoring profiles. Heights and spacing are metres. Incision
// and smoothing are dimensionless shaping gains per authoring pass.
struct Blueprint {double rise,incision,smoothing;int rounds;};
constexpr Blueprint profiles[]={{},{98,0,0,0},{98,.09,.072,14},{132,.062,.042,12}};
constexpr int stride=4,side=Landscape::edge/(Landscape::pitch*stride)+1;
constexpr double spacing=Landscape::pitch*stride;
struct Node {
    double original,bed,area;
    int to;
};
}
void Landscape::shape(unsigned seed,Recipe recipe) {
    spatial::records::valid(unsigned(recipe)<std::size(profiles));
    auto spec=profiles[unsigned(recipe)];
    std::vector<Node> grid(side*side);
    std::vector<int> order(grid.size());
    std::iota(order.begin(),order.end(),0);
    std::vector<double> next(grid.size());
    unsigned key=mix(seed^0x8d7bae13u);
    // A resistant core surrounded by subsidiary ridges. Start from the
    // existing accepted landscape to retain its fine forms as residuals.
    for(int j=0;j<side;++j)for(int i=0;i<side;++i) {
        double x=x0+spacing*i,z=z0+spacing*j;
        double axis=603.+77*noise(0,z,275,key)+40*noise(x,z,121,key+1);
        double dome=std::hypot((x-axis)/187.,(z-1110.-175*noise(x,z,540,key+2))/460.);
        double up=spec.rise*(1-ramp(.04,1.,dome));
        double folds=35*noise(x,z,102,key+3)+19*noise(x,z,51,key+4);
        double h=height(i*stride,j*stride);
        grid[i+j*side]={h,h+up+folds,0,-1};
    }
    for(int pass=0;pass<spec.rounds;++pass) {
        // Steepest descending D8 routes give an acyclic accumulation
        // graph. Interior minima retain drainage. No assumed ocean outlet.
        for(int k:order) {
            auto &a=grid[k];a.area=1.;a.to=-1;
            if(k%side==0 || k%side==side-1 || k<side || k>=side*(side-1))continue;
            double best=0;
            for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)if(x || z) {
                int m=k+z*side+x;
                double slope=(a.bed-grid[m].bed)/(x && z?std::sqrt(2.):1.);
                if(slope>best){best=slope;a.to=m;}
            }
        }
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return grid[a].bed>grid[b].bed || (grid[a].bed==grid[b].bed && a<b);
        });
        for(int k:order)if(grid[k].to>=0)grid[grid[k].to].area+=grid[k].area;
        for(int k:order) {
            auto [base,h,area,to]=grid[k];
            next[k]=h;
            if(k%side==0 || k%side==side-1 || k<side || k>=side*(side-1))continue;
            double avg=.25*(grid[k-1].bed+grid[k+1].bed+grid[k-side].bed+grid[k+side].bed);
            double incision=0;
            if(to>=0) {
                bool diagonal=std::abs(k-to)>1 && std::abs(k-to)!=side;
                double erosion=spec.incision*std::sqrt(area)/(diagonal?std::sqrt(2.):1.);
                incision=(h-grid[to].bed)*std::min(.75,erosion);
            }
            next[k]=h+spec.smoothing*(avg-h)-incision;
        }
        for(int k:order)grid[k].bed=next[k];
    }
    // Only the interior mountain belt accepts changes. No drainage
    // sample here becomes an inlet or changes an existing hydraulic bed.
    for(int j=1;j<n-1;++j)for(int i=1;i<n-1;++i) {
        double x=x0+pitch*i,z=z0+pitch*j;
        double weight=ramp(360.,495.,x)*(1-ramp(696.,812.,x))*
                      ramp(423.,558.,z)*(1-ramp(1752.,1870.,z));
        if(!weight)continue;
        int k=i/stride+(j/stride)*side;
        double u=double(i%stride)/stride,v=double(j%stride)/stride;
        auto diff=[&](int offset){auto &a=grid[k+offset];return a.bed-a.original;};
        double delta=std::lerp(std::lerp(diff(0),diff(1),u),std::lerp(diff(side),diff(side+1),u),v);
        auto &s=data[i+j*n];
        double h=std::clamp(s.elevation/16.+weight*delta,18.,465.);
        s.elevation=std::int16_t(std::round(16*h));
        if(h>226. && weight*delta>1.)s.cover=spatial::Rock::granite;
    }
}
unsigned Biomes::at(unsigned seed,double x,double z) const {
    // Bilinear samples of broad terrain means, independent of local
    // habitat transitions at a stream, scree slope or wet pocket.
    double u=std::clamp((x+2000.)/125.-.5,0.,side-1.);
    double v=std::clamp((z+2000.)/125.-.5,0.,side-1.);
    int i=std::min(int(u),side-2),j=std::min(int(v),side-2);
    int k=i+j*side;
    double h=std::lerp(std::lerp(elevation[k],elevation[k+1],u-i),
                       std::lerp(elevation[k+side],elevation[k+side+1],u-i),v-j);
    double cool=h-.046*z+37*noise(x,z,730,seed+721);
    double wet=550.-x+480*noise(x,z,687,seed+722);
    if(h>169. || cool>195.)return 0;
    if(cool>119.)return 1;
    if(wet>60.)return 2;
    return wet< -695.?3:4;
}
} // namespace formations
