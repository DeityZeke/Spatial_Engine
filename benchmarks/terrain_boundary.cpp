#include "terrain_boundary.hpp"
#include <chrono>
#include <iostream>
using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
struct Sample {
    int x,z;
    const char *name;
};
}
int main() {
    Geology g;
    std::cout<<"case,count,mean_abs_height_m,max_height_m,render_mean_abs_height_m,render_max_height_m,"
                "net_shape_minus_geo1_m3,abs_shape_minus_geo1_m3,partial_slabs,"
                "build_and_integrate_us,query_render_us,terrace_us\n";
    for(Sample s: {Sample{-80,-200,"grass"},Sample{350,-88,"rock"},Sample{-110,580,"bed"},
                    Sample{0,-6,"scarp"},Sample{-214,-23,"terrace"}}) {
        constexpr int side=16,n=side*side;
        auto start=Clock::now();
        std::vector<TerrainCap> caps;
        std::vector<Geology::Column> nodes;
        for(int z=0;z<=side;++z) for(int x=0;x<=side;++x)
            nodes.push_back(g.column(s.x+x,s.z+z));
        double err=0,high=0,abs=0,net=0;
        int partial=0;
        for(int z=s.z;z<s.z+side;++z) for(int x=s.x;x<s.x+side;++x) {
            auto c=TerrainCap::relief(g,x,z);
            caps.push_back(c);
            auto top=g.column(x,z).top;
            double v=c.volume(-384,512)-384-top;
            net+=v;abs+=std::abs(v);
            for(int k=int(std::floor(*std::min_element(c.h.begin(),c.h.end())));
                k<*std::max_element(c.h.begin(),c.h.end());k++) {
                double f=c.volume(k,k+1);
                if(f>1.e-10 && f<1-1.e-10)partial++;
            }
            for(int j=0;j<8;++j) for(int i=0;i<8;++i) {
                double d=std::abs(c.elevation((i+.5)/8,(j+.5)/8)-top);
                err+=d/(n*64);high=std::max(high,d);
            }
        }
        auto integrated=Clock::now();
        double visible=0,peak=0;
        for(int z=0;z<side;++z) for(int x=0;x<side;++x) {
            // Centre-lattice bilinear reconstruction as in the near shader,
            // compared against the containing GEO1 column before carving.
            auto p=x+(side+1)*z;
            for(int j=0;j<8;++j) for(int i=0;i<8;++i) {
                double u=(i+.5)/8,v=(j+.5)/8;
                double a=std::lerp(nodes[p].elevation,nodes[p+1].elevation,u);
                double b=std::lerp(nodes[p+side+1].elevation,nodes[p+side+2].elevation,u);
                double delta=std::abs(std::lerp(a,b,v)-nodes[p+(i>=4)+(j>=4)*(side+1)].top);
                visible+=delta/(n*64);peak=std::max(peak,delta);
            }
        }
        auto sampled=Clock::now();
        auto bowl=Terrace::inspect(g,-211,-16);
        records::valid(bowl.interior.size()==12);
        auto us=[](auto d){return std::chrono::duration<double,std::micro>(d).count();};
        std::cout<<s.name<<','<<n<<','<<err<<','<<high<<','<<visible<<','<<peak<<','<<net<<','
                 <<abs<<','<<partial<<','<<us(integrated-start)<<','<<us(sampled-integrated)<<','
                 <<us(Clock::now()-sampled)<<'\n';
    }
}
