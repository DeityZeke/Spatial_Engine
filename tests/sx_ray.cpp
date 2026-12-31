#include "sx_ray.hpp"
#include <iostream>
#include <random>

using namespace sxray;

// Independent exhaustive long-double half-space clip. Include each cell's
// six faces directly, never using traversal, a mask or the ray box helper.
static Hit reference(const std::vector<Cell> &cells,Ray r) {
    Hit result;
    long double best=r.end;
    for(auto [p,v]:cells) {
        long double lo=0,hi=best;
        auto limit=[&](long double rate,long double gap,bool exclusive) {
            if(rate<0)lo=std::max(lo,gap/rate);
            else if(rate>0)hi=std::min(hi,gap/rate);
            else if(gap<0 || (exclusive && gap==0))hi=0;
        };
        for(int k=0;k<3;++k) {
            long double x=(long double)r.p[k]-p[k];
            limit(-r.d[k],x,false);
            limit(r.d[k],1-x,true);
        }
        if(lo>=hi)continue;
        if(v!=unknown)for(auto [n,h]:planes(v)) {
            long double rate=0,gap=h;
            for(int k=0;k<3;++k) {
                rate+=(long double)n[k]*r.d[k];
                gap-=n[k]*((long double)r.p[k]-p[k]-.5L);
            }
            limit(rate,gap,false);
        }
        if(lo<hi) {
            result={p,v,double(lo)};
            best=lo;
        }
    }
    return result;
}
static void same(Hit a,Hit b) {
    if(a.value!=b.value || a.p!=b.p || (a.value && std::abs(a.entry-b.entry)>1e-9)) {
        std::cerr<<"expected "<<a.value<<' '<<a.entry<<" found "<<b.value<<' '<<b.entry<<'\n';
        throw std::runtime_error("nearest evidence differs");
    }
}
static void verify(int side,const std::vector<Cell> &scene,const std::vector<Ray> &rays) {
    std::vector<Hit> expected;
    for(auto r:rays)expected.push_back(reference(scene,r));
    for(Mode m:{direct,dda,hdda,prefix,footprint,axis,paged,line,mvx16,packed,axial,tight}) {
        if(m==mvx16 && (side<16 || side>256))continue;
        if((m==direct || m==paged || m==line) && side>256)continue;
        Grid grid(side,scene,m);
        Work w;
        for(size_t i=0;i<rays.size();++i) {
            auto r=rays[i];
            if(alignedOnly(m) && (r.d.x!=0)+(r.d.y!=0)+(r.d.z!=0)!=1)continue;
            same(expected[i],grid.trace(r,w));
        }
        // Querying the same local evidence under a composed moving frame
        // should not change the answer or trigger rebuilding.
        auto bytes=grid.counted();
        if(!alignedOnly(m))for(int n=0;n<64;++n) {
            auto frame=spatial::Rigid::rotation({1,3,-1},n*.3,{50,-30,0})
                .compose(spatial::Rigid::rotation({1,0,0},.3,{.2,.1,.3}));
            Ray world{{double(n),-10,1},{-.1,.7,.5},20};
            auto r=world.local(frame);
            same(reference(scene,r),grid.trace(r,w));
        }
        check(bytes==grid.counted());
    }
}
int main() {
    verify(4,{},{{{1,2,3},{1,1,1},10}});
    verify(4,{{{3,2,1},1}},{{{0,2,1},{1,0,0},4}});
    verify(4,{{{0,1,2},2}},{{{.5,1,2},{-1,0,0},.5}});
    {
        std::vector<Cell> oriented;
        std::vector<Ray> probes;
        for(unsigned i=0;i<360;++i) {
            Point p{int(i%24),int(i/24),2};
            oriented.push_back({p,((i/15)<<20)|((i%15)<<12)|7});
            for(double u:{.0625,.375,.9375})
                probes.push_back({vec(p)+Vec{u,1-u,2},{0,0,-1},3});
        }
        verify(32,oriented,probes);
    }
    {
        Grid grid(16,std::vector<Cell>{{{2,2,2},9u<<12|1}},packed);
        Work w;
        for(int n=0;n<256;++n) {
            auto frame=spatial::Rigid::rotation({1,3,2},n*.11,{50,1,-10})
                .compose(spatial::Rigid::rotation({2,-1,2},.7,{.2,.1,.3}));
            Ray world{frame.point({2.5,4,2.5}),frame.direction({0,-1,0}),5};
            same({{2,2,2},9u<<12|1,1.875},grid.trace(world.local(frame),w));
        }
    }
    // A nearer unknown prevents qualification. An unavailable region behind
    // a proved hit cannot. The low bit of the page is farthest on -X.
    std::vector<Cell> row{{{0,0,0},unknown},{{2,0,0},1},{{3,0,0},2},{{4,1,0},unknown},
                          {{5,1,0},1},{{6,2,0},3},{{7,2,0},unknown}};
    Ray reverse{{9,.5,.5},{-1,0,0},100};
    check(reference(row,reverse).value==2);
    check(reference(row,{{-1,.5,.5},{1,0,0},100}).value==unknown);
    verify(8,row,{reverse,{{8,2,0},{-1,0,0},10},{{0,1,0},{1,0,0},8},
                  {{0,2,0},{1,0,0},8},{{0,2,0},{1,0,0},6},{{0,2,0},{1,0,0},6.0000000001},
                  {{1,0,.75},{0,1,0},0},{{0,8,1},{0,-1,0},10},{{1,2,3},{-1,0,0},.25}});
    std::vector<Cell> scene;
    std::mt19937 rng(59061);
    for(int z=0;z<32;++z)for(int y=0;y<32;++y)for(int x=0;x<32;++x) {
        if(rng()%13)continue;
        auto v=unsigned((rng()%24<<20)|(rng()%15<<12)|(rng()%16+1));
        scene.push_back({{x,y,z},rng()%35?v:unknown});
    }
    std::vector<Ray> rays;
    auto random=[&]{return std::uniform_real_distribution<double>(-1.,1.)(rng);};
    for(int i=0;i<2800;++i) {
        Vec o{16+random()*22,16+random()*22,16+random()*22};
        Vec d{random(),random(),random()};
        if(i%7==0)d={double((i&1)?1:-1),0,0};
        rays.push_back({o,d,random()*30+31});
    }
    verify(32,scene,rays);
    // Adding the integer lane offset can round up to the next half-open cell.
    for(int axis:{0,1}) {
        const Cell corners[]={{{1,0,0},1},{{0,1,0},1}};
        Grid grid(4,corners,packed);
        Work work;
        std::array<Ray,16> packet;
        std::array<Hit,16> out;
        double edge=std::nextafter(1.,0.);
        Vec p{axis?.25:edge,axis?edge:.25,-1};
        for(int i=0;i<16;++i)
            packet[i]={p+Vec{double(i&3),double(i>>2),0},{0,0,1},6};
        try{grid.packet(packet,out,work);}
        catch(const std::runtime_error &){continue;}
        std::cerr<<"rounded packet changed lane ownership on axis "<<axis<<'\n';
        return 1;
    }
    {
        Grid grid(32,scene,packed);
        Work w;
        for(int dz:{-1,1})for(int y=0;y<32;y+=4)for(int x=0;x<32;x+=4) {
            std::array<Ray,16> packet;
            std::array<Hit,16> out;
            for(int i=0;i<16;++i)
                packet[i]={{x+(i&3)+.25,y+(i>>2)+.375,dz>0?-1.:33.},{0,0,double(dz)},34};
            grid.packet(packet,out,w);
            for(int i=0;i<16;++i)same(reference(scene,packet[i]),out[i]);
            packet[15].d.x=1.e-12;
            try{grid.packet(packet,out,w);}
            catch(const std::runtime_error &){continue;}
            throw std::runtime_error("divergent packet accepted");
        }
    }
    std::cout<<scene.size()<<" shaped cells, "<<rays.size()<<" randomized rays\n";

    // Exact boundary cases use dyadic planes, including rays on the slope.
    scene={{{15,15,15},2u<<12|1},{{16,16,16},3u<<12|2},{{31,31,31},1},
           {{3,3,3},9u<<12|1},{{4,3,3},1},{{0,0,0},1},{{22,1,0},unknown}};
    rays.clear();
    for(int x:{0,3,4,15,16,31,32})for(int y:{0,3,4,15,16,31,32})for(int z:{0,3,4,15,16,31,32})
        for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j)for(int k=-1;k<=1;++k)
            if(i||j||k)rays.push_back({vec({x,y,z}),vec({i,j,k}),64});
    for(double y:{3.,3.0625,3.125,3.75})rays.push_back({{-1,y,3.5},{1,0,0},8});
    rays.push_back({{-.5,15.25,15.25},{1,1e-18,0},128});
    rays.push_back({{-.5,15.25,15.25},{1,-1e-18,0},128});
    rays.push_back({{15.5,15.5,15.5},{-1,-1,-1},1e-20});
    verify(32,scene,rays);
    std::cout<<rays.size()<<" boundary queries\n";
    verify(4096,{{{4095,4095,4095},5},{{4095,0,0},3}},
           {{{-500000,.5,.5},{1,0,0},510000},{{0,0,0},{1,1,1},4096},
            {{0,4096,4096},{1,-1,-1},4096},{{4095,4095,4095},{-1,-1,-1},4096}});
    Work w;
    Grid grid(32,scene,prefix);
    for(Ray r:std::vector<Ray>{{{},{},1},{{},{1,0,0},-1},{{},{1,0,0},infinity},
                               {{infinity,0,0},{1,0,0},1},{{},{0,infinity,0},1}}) {
        try{grid.trace(r,w);}
        catch(const std::runtime_error &){continue;}
        throw std::runtime_error("invalid ray accepted");
    }
}
