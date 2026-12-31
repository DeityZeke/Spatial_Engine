#include "terrain.hpp"
#include "geology_noise.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Map=Uplands::Map;
using Recipe=Map::Recipe;
using namespace spatial::geology_detail;
using formations::Biomes;
using Bytes=save::Bytes;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("habitat_replay.cpp "+std::to_string(at.line()));
}
void rejects(auto op) {
    try {op();}catch(const std::invalid_argument &){return;}
    check(false);
}
struct Version {
    const char *label;
    bool organic;
    Recipe recipe;
    int passes;
    double rise,incision,smooth;
    int archive; // First argv index of the optional pair, zero for generated controls.
};
constexpr Version legacy{"SRV9",false,Recipe::authored,0,0,0,0,7},
                  organic{"SRVA",true,Recipe::authored,0,0,0,0,5},
                  uplift{"SRVB-1",true,Recipe::uplift,0,98,0,0,0},
                  incised{"SRVB-2",true,Recipe::incised,14,98,.09,.072,3},
                  rugged{"SRVB-3",true,Recipe::rugged,12,132,.062,.042,0},
                  wild{"SRVB-4",true,Recipe::wild,12,132,.062,.042,1};

// Independent reference on WQ5 stations. Walk the complete path from
// each source instead of propagating accumulated area in sorted order.
// Compare the result after applying it to every accepted 4 m station.
struct Ridge {
    static constexpr int w=97;
    std::vector<double> delta;
    Ridge(const Map &base,unsigned seed,Version v):delta(w*w) {
        if(!v.rise)return;
        unsigned key=mix(seed^0x8d7bae13u);
        std::vector<double> h(w*w),next;
        for(int k=0;k<w*w;++k) {
            int x=320+16*(k%w),z=384+16*(k/w);
            double across=(x-603.-77*noise(0,z,275,key)-40*noise(x,z,121,key+1))/187.;
            double along=(z-1110.-175*noise(x,z,540,key+2))/460.;
            double u=std::clamp((std::sqrt(across*across+along*along)-.04)/.96,0.,1.);
            double hill=v.rise*(1.-u*u*(3.-2*u));
            double ridges=35*noise(x,z,102,key+3)+19*noise(x,z,51,key+4);
            delta[k]=base.height(4*(k%w),4*(k/w));
            h[k]=delta[k]+hill+ridges;
        }
        for(int pass=0;pass<v.passes;++pass) {
            std::vector<int> downhill(w*w,-1),upstream(w*w);
            for(int k=w+1;k<w*(w-1);++k) {
                if(k%w==0 || k%w==w-1)continue;
                double best=0;
                for(int step:{-w-1,-w,-w+1,-1,1,w-1,w,w+1}) {
                    double drop=h[k]-h[k+step];
                    if(drop<=0)continue;
                    double slope=drop*drop*(std::abs(step)==1 || std::abs(step)==w?1.:.5);
                    if(slope>best){best=slope;downhill[k]=k+step;}
                }
            }
            for(int start=0;start<w*w;++start)
                for(int k=start;k>=0;k=downhill[k])++upstream[k];
            next=h;
            for(int j=1;j<w-1;++j)for(int i=1;i<w-1;++i) {
                int k=i+j*w,t=downhill[k];
                double laplace=(h[k-w]+h[k+w]+h[k-1]+h[k+1])/4.-h[k];
                next[k]+=v.smooth*laplace;
                if(t<0)continue;
                double pitch=std::hypot(t%w-i,t/w-j);
                next[k]-=std::min(.75,v.incision*std::sqrt(upstream[k])/pitch)*(h[k]-h[t]);
            }
            h.swap(next);
        }
        for(int k=0;k<w*w;++k)delta[k]=h[k]-delta[k];
    }
    Map::Station expected(Map::Station base,int i,int j) const {
        int x=320+i*4,z=384+j*4;
        if(x<=360 || x>=812 || z<=423 || z>=1870)return base;
        double taper=ramp(360,495,x)*ramp(812,696,x)*ramp(423,558,z)*ramp(1870,1752,z);
        double change=0;
        for(int a=0;a<=1;++a)for(int b=0;b<=1;++b) {
            int width=a?i%4:4-i%4,depth=b?j%4:4-j%4;
            change+=width*depth*delta[i/4+a+w*(j/4+b)]/16.;
        }
        change*=taper;
        double y=std::clamp(base.elevation/16.+change,18.,465.);
        base.elevation=std::int16_t(std::round(y*16.));
        if(change>1. && y>226.)base.cover=Rock::granite;
        return base;
    }
};

struct Metrics {
    int pieces=0,largest=0;
};
Metrics patches(std::vector<int> ids,int width) {
    Metrics out;
    int n=int(ids.size());
    std::vector<int> queue;
    for(int k=0;k<n;++k)if(ids[k]>=0) {
        int id=ids[k];
        ids[k]=-1;
        queue.assign(1,k);
        for(size_t p=0;p<queue.size();++p) {
            int here=queue[p];
            for(int to:{here-width,here+width,here-1,here+1}) {
                if(to<0 || to>=n || std::abs(to%width-here%width)>1 || ids[to]!=id)continue;
                ids[to]=-1;
                queue.push_back(to);
            }
        }
        ++out.pieces;
        out.largest=std::max(out.largest,int(queue.size()));
    }
    return out;
}
// Evaluate the climate bands in increasing priority, using the sampled
// surface height. The western river margin follows the physical meander.
int classify(const Geology &g,int x,int z,double h) {
    unsigned seed=g.regionSeed();
    if(!g.organic()) {
        unsigned s=mix(seed^0x13e5au);
        auto zone=[](int a,int b,unsigned key) {
            double t=a+89*noise(b,0,381,key)+21*noise(b,0,104,key+1);
            return int(t>=-1000)+int(t>=0)+int(t>=1000);
        };
        int id=zone(x,z,s)+4*zone(z,x,s+9);
        check(g.territory(x,z).id==unsigned(id));
        return id;
    }
    auto t=g.habitat(x,z,h);
    unsigned c=mix(seed^0xfda9bu);
    double warmth=.745+.000101*z+.14*noise(x,z,518,c)-.00225*h;
    double shadow=ramp(-320,1430,x+810+318*noise(x,z,606,c+7));
    double moisture=.86-.37*shadow-.12*ramp(35,88,h)+.26*noise(x,z,490,c+1)+.13*noise(x,z,142,c+2);
    check(std::abs(t.warmth-std::clamp(warmth,0.,1.))<1.e-12);
    check(std::abs(t.moisture-std::clamp(moisture,0.,1.))<1.e-12);
    int id=moisture>.61?3:moisture>.48?7:5;
    if(warmth<.51 && moisture>.51)id=2;
    if(moisture<.34)id=6;
    if(h<53 && moisture>.73)id=4;
    if(warmth<.34)id=1;
    if(x< -1100 && z>210 && z<840 && h<43) {
        unsigned s=mix(seed^0xc17d2u);
        double offset=80.*(double(mix(s+4)>>8)/8388608.-1);
        double river=-1530.+offset+73*noise(0,z,198,s+2)+21*noise(0,z,97,s+3);
        if(std::abs(x-river)<38.)id=8;
    }
    if(h>175 || warmth<.19)id=0;
    check(t.id==unsigned(id));
    return id;
}
struct Survey {
    std::vector<int> labels,broad;
    std::vector<float> west;
    std::vector<Map::Station> stations;
    std::vector<double> accepted;
    bool operator==(const Survey &) const=default;
};
// Follow the CPU atlas inputs at 8 m pixel centres. Build the major
// climate means with world-coordinate bins, independently of pixel IDs.
void census(const Terrain &t,Survey &survey) {
    constexpr int n=500;
    auto &g=t.world();
    auto &u=*t.uplands;
    survey.labels.resize(n*n);
    Biomes broad;
    std::array<int,Biomes::side*Biomes::side> counts{};
    int changed=0,mixed=0;
    for(int j=n-1;j>=0;--j)for(int i=n-1;i>=0;--i) {
        int x=8*i-1996,z=8*j-1996;
        bool east=x>=320 && x<1856 && z>=384 && z<1920;
        float h=float(east?u.overview((x-320)/4,(z-384)/4):g.relief(x,z));
        if(east)check(h==survey.accepted[(x-320)/4+Map::n*((z-384)/4)]);
        int id=classify(g,x,z,h);
        survey.labels[i+j*n]=id;
        if(east && g.organic())changed+=unsigned(id)!=g.territory(x,z).id;
        if(x< -500) {
            survey.west.push_back(h);
            auto weight=g.territory(x,z).influence;
            double a=std::abs(x+880),b=std::abs(z-16);
            double expected=g.organic()?
                ramp(-500.,-735.+82*noise(z,0,276,471),x)*ramp(136.,344.,std::hypot(a,b)):
                ramp(-500.,-680.,x)*ramp(96.,220.,std::max(a,b));
            check(std::abs(weight-expected)<1.e-12);
            if(weight>0 && weight<1) {
                check(g.column(x,z).elevation==g.relief(x+.5,z+.5));
            }
            mixed+=weight>0 && weight<1;
        }
        int tile=(x+2000)/125+32*((z+2000)/125);
        ++counts.at(tile);broad.elevation[tile]+=h;
    }
    auto local=patches(survey.labels,n);
    std::cout<<" local "<<local.pieces<<" mixed "<<mixed<<" elevated_labels "<<changed;
    check(mixed==(g.organic()?16711:13232));
    if(g.organic())check(local.pieces>250 && changed>1000);
    else check(local.pieces==(g.regionSeed()==7793?17:16) && changed==0);
    if(!u.divided())return;
    for(size_t k=0;k<counts.size();++k)broad.elevation[k]/=counts[k];
    survey.broad.resize(n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i)
        survey.broad[i+j*n]=int(broad.at(g.regionSeed(),8*i-1996,8*j-1996));
    auto major=patches(survey.broad,n);
    check(major.pieces>4 && major.pieces*5<local.pieces);
    // Frozen 8 m fragmentation counts for WQ6, from regions/relief.csv.
    if(u.profile()==Recipe::incised) {
        if(g.regionSeed()==3701)check(local.pieces==709 && major.pieces==28);
        if(g.regionSeed()==7793)check(local.pieces==603 && major.pieces==23);
        if(g.regionSeed()==9187)check(local.pieces==590 && major.pieces==30);
    }
    std::cout<<" major "<<major.pieces<<" largest_m2 "<<major.largest*64;
}

void karst(const Terrain &t) {
    auto &g=t.world();
    std::vector<int> peaks;
    int carbonate=0;
    // Survey the 300 x 312 m cone field. Count distinct
    // high islands where the column actually exposes a carbonate body.
    for(int z=1172;z<1484;z+=4)for(int x=-1900;x< -1600;x+=4) {
        auto column=g.column(x,z);
        int y=g.surface(x,z);
        bool lime=g.sample(column,y-6)==Rock::limestone;
        check(t.materialAt({x+.5,y-5.5,z+.5})==g.sample(column,y-6));
        carbonate+=lime;
        peaks.push_back(lime && y>146?1:-1);
    }
    auto high=patches(peaks,75);
    std::cout<<" carbonate "<<carbonate<<" high_groups "<<high.pieces;
    check(carbonate==5850);
    if(g.organic())check(high.pieces==(g.regionSeed()==3701?4:g.regionSeed()==7793?5:6) && high.largest>9);
    else check(high.pieces==0);
}
void protect(Uplands &u) {
    auto original=u.checkpoint();
    for(auto p:{Vec{1088,0,1152},Vec{876,0,988},Vec{968,0,988},Vec{320,0,1300}})
        u.grade(p,false);
    if(u.crown)u.grade(u.crown->point(u.crown->pass),false);
    check(u.checkpoint()==original);
}
void edit(Terrain &t,Walker &w) {
    auto &u=*t.uplands;
    auto prior=u.checkpoint();
    int i=75,j=175;
    if(u.crown && u.crown->contains(i,j))j=295;
    Vec p{320.+4*i,0,384.+4*j};
    double y=u.top(p.x,p.z);
    u.grade(p,false);
    check(u.top(p.x,p.z)==y-.25);
    u.publish([](unsigned,auto){});
    check(u.overview(i,j)==y-.25);
    auto bytes=t.checkpoint(w);
    Walker camera{};
    auto copy=Terrain::restore(bytes,camera);
    check(copy.checkpoint(camera)==bytes);
    auto &after=*copy.uplands;
    check(after.profile()==u.profile() && after.top(p.x,p.z)==y-.25);
    after.grade(p,true);
    check(after.top(p.x,p.z)==y && after.checkpoint()==prior);
}

Survey replay(const char *label,unsigned seed,Version version,const Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    std::cout<<label<<" "<<seed<<" "<<version.label<<" bytes "<<bytes.size();
    check(t.checkpoint(w)==bytes && t.uplands);
    auto &u=*t.uplands;
    const auto &g=t.world();
    check(g.regionSeed()==seed && g.organic()==version.organic);
    check(u.profile()==version.recipe && u.divided()==(version.rise>0));
    check(bool(u.hollow)==version.organic && bool(u.crown)==(version.recipe==Recipe::wild));
    Map before(g,true,true);
    Ridge reference(before,seed,version);
    Survey result;
    result.stations.resize(Map::count);
    result.accepted.resize(Map::count);
    int shaped=0,overlays=0,protectedCount=0;
    double maximum=0;
    u.publish([](unsigned,auto){});
    for(int k=0;k<Map::count;++k) {
        int i=k%Map::n,j=k/Map::n,x=320+4*i,z=384+4*j;
        auto a=before.station(i,j),b=u.land().station(i,j);
        bool control=(x>=816 && x<=1004 && z>=924 && z<=1060) ||
                     (x>=960 && x<=1216 && z>=1024 && z<=1280) ||
                     (x>=1116 && x<=1252 && z>=1400 && z<=1536);
        if(control){check(a==b);++protectedCount;}
        if(version.recipe!=Recipe::wild || x<=812)check(reference.expected(a,i,j)==b);
        if(x<=812)shaped+=a.elevation!=b.elevation;
        if(i>=12 && i<=122 && j>=16 && j<=367)maximum=std::max(maximum,b.elevation/16.);
        result.stations[k]=b;
        result.accepted[k]=u.top(x,z);
        check(u.overview(i,j)==result.accepted[k]);
        overlays+=result.accepted[k]!=b.elevation/16.;
    }
    check(version.rise?shaped>39000:shaped==0);
    check(maximum>300 && maximum<=465.);
    std::cout<<" shaped "<<shaped<<" maximum "<<maximum<<" overlays "<<overlays
             <<" protected "<<protectedCount;
    protect(u);
    check(t.checkpoint(w)==bytes);
    auto physical=u.checkpoint();
    t.visitWest(w,4);
    check(w.eye==g.westView(4).eye && t.materialAt(w.eye)==Rock::air);
    u.retire();check(!u.live());
    karst(t);
    census(t,result);
    t.visitEast(w,6);
    check(u.live() && t.materialAt(w.eye)==Rock::air && physical==u.checkpoint());
    for(int k=Map::count-1;k>=0;--k) {
        int i=k%Map::n,j=k/Map::n;
        check(result.stations[k]==u.land().station(i,j));
        check(result.accepted[k]==u.elevation(i,j));
    }
    edit(t,w);
    std::cout<<std::endl;
    return result;
}

Bytes fresh(unsigned seed,Version v) {
    Walker w{};
    Terrain t;
    t.populate(true,true,seed,v.organic,v.recipe);
    t.visitEast(w,6);
    return t.checkpoint(w);
}
void failure() {
    auto state=fresh(3701,incised);
    Walker w{};
    for(unsigned invalid:{0u,5u,~0u}) {
        records::Writer out;
        out.data.assign(state.begin(),state.end()-4);
        for(int k=0;k<4;++k)out.data[k+4]=std::uint8_t(invalid>>(8*k));
        records::seal(out);
        rejects([&]{Terrain::restore(out.data,w);});
    }
    auto terrain=Terrain::restore(state,w);
    const auto &g=terrain.world();
    rejects([&]{g.habitat(0,0,std::numeric_limits<double>::quiet_NaN());});
    rejects([&]{g.habitat(2000,0,0.);});
    rejects([&]{Geology().habitat(0,0,0.);});
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(8);
    check(argc>=1 && argc<=9 && argc%2==1);
    failure();
    for(unsigned seed:{3701u,7793u,9187u})for(auto v:{legacy,organic,uplift,incised,rugged,wild}) {
        auto control=replay("new",seed,v,fresh(seed,v));
        int i=v.archive;
        if(seed!=3701 || !i || i>=argc)continue;
        auto a=replay("grid",seed,v,save::read(argv[i]));
        auto b=replay("mesh",seed,v,save::read(argv[i+1]));
        check(a==b && a.stations==control.stations && a.west==control.west);
        check(a.labels==control.labels && a.broad==control.broad);
        int edits=0;
        for(int k=0;k<Map::count;++k)if(a.accepted[k]!=control.accepted[k]) {
            ++edits;
            check(320+4*(k%Map::n)==472 && 384+4*(k/Map::n)==1044);
            check(a.accepted[k]==control.accepted[k]+4.);
            std::cout<<"Accepted overlay at "<<320+4*(k%Map::n)<<","<<384+4*(k/Map::n)
                     <<" m change "<<a.accepted[k]-control.accepted[k]<<" m\n";
        }
        check(edits==(v.recipe==Recipe::wild?1:0));
    }
}
