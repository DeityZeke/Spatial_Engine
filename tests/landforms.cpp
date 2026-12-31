#include "landforms.hpp"
#include <chrono>
#include <iostream>
#include <numeric>
#include <source_location>
#include <string_view>

namespace {
using namespace formations;
using namespace spatial;
using L=Landscape;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("landforms "+std::to_string(at.line()));
}
template<class F>void reject(F f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
int col(int x){return (x-L::x0)/L::pitch;}
int row(int z){return (z-L::z0)/L::pitch;}
struct Bounds {int west,north,east,south;};

// Independent sublevel-set oracle. Connect the submerged corners of
// each accepted triangle, including the diagonal. Count only components
// that cannot leave the box. The authoring pass has no flood labels.
int closed(const L &land,Bounds box,double level,bool above=false) {
    auto [x,z,x1,z1]=box;
    int width=col(x1)-col(x)+1,depth=row(z1)-row(z)+1;
    std::vector<int> root(width*depth),count(width*depth);
    std::vector<bool> open(width*depth);
    auto inside=[&](int k){return (land.height(col(x)+k%width,row(z)+k/width)<=level)!=above;};
    std::iota(root.begin(),root.end(),0);
    auto find=[&](int k){while(root[k]!=k){root[k]=root[root[k]];k=root[k];}return k;};
    for(int j=0;j<depth-1;++j)for(int i=0;i<width-1;++i) {
        int k=i+j*width;
        for(int mid:{k+1,k+width}) {
            int first=-1;
            for(int v:{k,mid,k+width+1})if(inside(v)) {
                if(first<0)first=v;
                else root[find(v)]=find(first);
            }
        }
    }
    int biggest=0;
    for(int i=0;i<width*depth;++i)if(inside(i)) {
        int k=find(i);++count[k];
        if(i%width==0 || i%width==width-1 || i<width || i>=width*(depth-1))open[k]=true;
    }
    for(int i=0;i<width*depth;++i)if(!open[i])biggest=std::max(biggest,count[i]);
    return biggest;
}

// Search the accepted surface itself for the narrow inset in the
// central arm. A broad V valley alone must not pass this test.
int slots(const L &s) {
    int rows=0;
    for(int z=1032;z<=1160;z+=4) {
        bool found=false;
        for(int i=col(1472);i<=col(1612);++i) {
            double bed=s.height(i,row(z));
            double wall=std::min(s.height(i-3,row(z)),s.height(i+3,row(z)));
            if(wall>bed+26. && s.rock(i,row(z))==Rock::gravel)found=true;
        }
        rows+=found;
    }
    return rows;
}
void relief(const L &land,bool wild) {
    int cone=closed(land,{1552,644,1736,836},215.);
    int caldera=closed(land,{1312,508,1648,840},199.);
    int plunge=closed(land,{892,532,1092,708},121.);
    int playa=closed(land,{1352,1256,1752,1556},74.);
    int valley=closed(land,{1216,916,1428,1208},127.);
    int pools=closed(land,{1076,1604,1288,1796},87.5);
    std::cout<<(wild?"wild":"rugged")<<" cone "<<cone<<" caldera "<<caldera<<" plunge "<<plunge
             <<" playa "<<playa<<" chalk "<<valley<<" pools "<<pools
             <<" slot rows "<<slots(land)<<std::endl;
    check((cone>=50)==wild && (caldera>=500)==wild && (plunge>=30)==wild);
    check((playa>=700)==wild && (valley>=400)==wild && (pools>=20)==wild);
    check(slots(land)==(wild?33:0));
}
void survey(unsigned seed) {
    Geology g(4000,384,3701,seed,true);
    L land(g,true,true,L::Recipe::wild),prior(g,true,true,L::Recipe::rugged);
    auto repeat=LandformBlueprint{}.preview(g);
    std::array<int,L::regionCount> population{};
    std::vector<uint32_t> words(L::count);
    int changed=0;
    for(int j=L::n-1;j>=0;--j)for(int i=0;i<L::n;++i) {
        int x=L::x0+i*L::pitch,z=L::z0+j*L::pitch;
        words[j*L::n+i]=land.cacheWord(i,j);
        auto before=prior.station(i,j),after=land.station(i,j);
        check(after==repeat.station(i,j));
        ++population.at(after.province);
        check(Geology::solid(after.cover) && land.height(i,j)>0 && land.height(i,j)<=465.);
        if(x<=812 || i==L::n-1 || j==0 || j==L::n-1 ||
           (x>=816 && x<=1004 && z>=924 && z<=1060) ||
           (x>=960 && x<=1216 && z>=1024 && z<=1280) ||
           (x>=1116 && x<=1252 && z>=1400 && z<=1536))
            check(after==before);
        changed+=after!=before;
    }
    auto restored=L::readmit(words);
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i)
        check(restored.station(i,j)==land.station(i,j));
    std::cout<<seed<<" changed "<<changed<<'\n';
    check(changed>70000);
    for(auto n:population){check(n>600);std::cout<<n<<' ';}
    std::cout<<'\n';
    for(unsigned k=0;k<L::landmarks;++k) {
        auto [eye,aim,name]=restored.landmark(k);
        check(*name && *land.regionName(eye.x,eye.z) && *land.regionName(aim.x,aim.z));
        check(eye.y>land.height(col(int(eye.x)),row(int(eye.z)))+1.75);
        check(length(aim-eye)>50.);
    }
    reject([&]{restored.landmark(L::landmarks);});
    relief(land,true);
    relief(prior,false);
}
void tune() {
    Geology g(4000,384,3701,3701,true);
    LandformBlueprint a;
    auto original=a.preview(g);
    a.diffusion=a.incision=0.;
    auto fresh=a.preview(g);
    unsigned eroded=0;
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i) {
        auto p=original.station(i,j),q=fresh.station(i,j);
        if(p!=q) {
            ++eroded;
            check(p.province==L::rift || p.province==L::caldera || p.province==L::icefield);
            check(q.cover==p.cover && q.province==p.province);
        }
    }
    std::cout<<"changed by weather "<<eroded<<'\n';
    check(eroded>10000);
    a.strike=std::numeric_limits<double>::quiet_NaN();
    reject([&]{a.preview(g);});
    reject([&]{L(Geology{},true,true,L::Recipe::wild);});
    reject([&]{L(g,true,true,L::Recipe(99));});
}

// Start on the exposed shelf. Follow real submerged edges of the
// triangles, then require a second open path through the original
// metre columns to X 1999. The interface is at a shared XZ position.
void coast(unsigned seed,bool expected) {
    Geology g(4000,384,3701,seed,true);
    LandformBlueprint b;
    b.margin=LandformBlueprint::Margin::inland;
    L land=expected?L(g,true,true,L::Recipe::wild):b.preview(g);
    constexpr int n=L::n;
    constexpr double level=LandformBlueprint::highstand;
    auto key=[](int x,int z){return col(x)+L::n*row(z);};
    std::vector<bool> wet(L::count);
    std::vector<int> flood,outer;
    constexpr int columns=144,first=800,last=1256;
    std::vector<bool> open(columns*(last-first));
    auto admit=[&](int k) {
        if(!open[k] && g.surface(1856+k%columns,first+k/columns)<level) {
            open[k]=true;
            outer.push_back(k);
        }
    };
    auto visit=[&](int k){
        if(!wet[k] && land.height(k%n,k/n)<level){wet[k]=true;flood.push_back(k);}
    };
    visit(key(1736,1120));
    for(size_t i=0;i<flood.size();++i) {
        int k=flood[i],x=k%n,z=k/n;
        if(x>col(1256)){visit(k-1);if(z>row(908))visit(k-n-1);}
        if(x<n-1){visit(k+1);if(z<row(1856))visit(k+n+1);}
        if(z>row(908))visit(k-n);
        if(z<row(1856))visit(k+n);
        if(x==n-1 && z<row(last))admit(columns*(z*4+L::z0-first));
    }
    int outlets=0;
    for(size_t i=0;i<outer.size();++i) {
        int k=outer[i];
        if(k%columns)admit(k-1);
        if(k%columns<columns-1)admit(k+1);else ++outlets;
        if(k>=columns)admit(k-columns);
        if(k+columns<int(open.size()))admit(k+columns);
    }
    int stack=closed(land,{1460,952,1816,1360},level,true);
    int island=closed(land,{1536,1608,1648,1788},level,true);
    int channels=0;
    bool was=false;
    for(int z=1344;z<1468;z+=4) {
        bool low=wet[key(1500,z)];
        channels+=!was && low;
        was=low;
    }
    auto name=land.landmark(6).name;
    std::cout<<seed<<(expected?" shore":" inland")<<" shelf "<<flood.size()<<" exits "<<outlets<<" stacks "<<stack
             <<" barrier "<<island<<" mouths "<<channels<<" bay "<<wet[key(1532,1164)]
             <<" lagoon "<<wet[key(1552,1696)]<<" route "<<name<<" outer "<<outer.size()<<" border "<<wet[key(1856,1120)]<<std::endl;
    check((std::string_view(name)=="Riven Cape")==expected);
    check((outlets>0)==expected && (channels==3)==expected);
    check((stack>=50)==expected && (island>=200)==expected);
    check(wet[key(1532,1164)]==expected && wet[key(1552,1696)]==expected);
    if(!expected)return;
    check(wet[key(1676,1564)]);
    check(land.rock(col(1628),row(1564))==Rock::limestone);
    check(land.height(col(1628),row(1564))>level);
    std::vector<uint32_t> words;
    for(int j=0;j<n;++j)for(int i=0;i<n;++i)words.push_back(land.cacheWord(i,j));
    L restored=L::readmit(words);
    for(unsigned k=6;k<L::landmarks;++k) {
        auto v=restored.landmark(k);
        check(std::string_view(v.name)==land.landmark(k).name);
        check(v.eye.y>restored.height(col(int(v.eye.x)),row(int(v.eye.z)))+1.75);
    }
}

// Optional end-to-end timing mode. Compare accepted physical triangles
// after the timed builds. A new label alone earns no area credit.
void profile() {
    std::cout<<"seed,repeat,rugged_ms,wild_ms,bytes,changed_triangles,cover_changes\n";
    for(unsigned seed:{3701u,7793u,9187u})for(int r=0;r<6;++r) {
        Geology g(4000,384,3701,seed,true);
        using clock=std::chrono::steady_clock;
        auto begin=clock::now();
        L first(g,true,true,r%2?L::Recipe::wild:L::Recipe::rugged);
        auto middle=clock::now();
        L second(g,true,true,r%2?L::Recipe::rugged:L::Recipe::wild);
        auto end=clock::now();
        double a=std::chrono::duration<double,std::milli>(middle-begin).count();
        double b=std::chrono::duration<double,std::milli>(end-middle).count();
        if(r%2)std::swap(a,b);
        int changed=0,materials=0;
        auto moved=[&](int i,int j){return first.height(i,j)!=second.height(i,j);};
        for(int j=0;j<L::n-1;++j)for(int i=0;i<L::n-1;++i) {
            bool cover=first.rock(i,j)!=second.rock(i,j);
            bool both=cover || moved(i,j) || moved(i+1,j+1);
            changed+=(both || moved(i+1,j))+(both || moved(i,j+1));
            materials+=2*cover;
        }
        std::cout<<seed<<','<<r<<','<<a<<','<<b<<','<<first.storageBytes()<<','
                 <<changed<<','<<materials<<'\n';
    }
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="profile"){profile();return 0;}
    for(auto seed:{3701u,7793u,9187u})survey(seed);
    for(auto seed:{1u,4u,6u}){coast(seed,true);coast(seed,false);}
    tune();
}
