#include "ground_cover.hpp"
#include "terrain.hpp"
#include "riverlands.hpp"
#include <bit>
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace flora;
using Clock=std::chrono::steady_clock;
using R=spatial::Riverlands;
void check(bool value,std::source_location where=std::source_location::current()) {
    if(!value)throw std::runtime_error("ground cover check at line "+std::to_string(where.line()));
}
using Heights=std::array<double,count*variants>;
Heights decode() {
    Heights top{};
    auto start=Clock::now();
    const auto &words=library();
    double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    check(models+words.size()<=Uplands::crownStart);
    unsigned total=0,shaped=0;
    for(unsigned i=0;i<count*2;++i) {
        auto model=flora::sculpt(Kind(i/2),i&1);
        // Trace from the positive face in each direction, independently of
        // the library builder's overwrite order, including transparent gaps.
        for(unsigned j=0;j<5120;++j) {
            unsigned expected=0;
            for(int a=j>=4096?63:31;a>=0 && !expected;--a) {
                int u=j%32,v=(j%2048)/32;
                int x=j<2048 || j>=4096?u:a,z=j<2048?a:j<4096?u:v,y=j<4096?v:a;
                auto value=model[x+32*(z+32*y)];
                if(value)expected=1+(value>>13);
            }
            unsigned k=count*2*1024+640*i+j/8;
            check(((words.at(k)>>(4*(j&7)))&15)==expected);
        }
        unsigned occupied=0;
        for(int y=0;y<64;++y)for(int z=0;z<32;++z)for(int x=0;x<32;++x) {
            auto ref=words.at(i*1024+x/4+8*(z/4)+64*(y/4));
            int bit=(x&3)+4*(z&3)+16*(y&3);
            auto cell=ref?flora::Cell(words.at(ref+bit/2)>>(16*(bit%2))):0;
            check(cell==model.at(x+32*(z+32*y)));
            if(cell) {
                ++occupied;
                top[i]=(y-1)/64.;
                check(((cell>>8)&31)>0);
                if(((cell>>8)&31)<31)++shaped;
            }
        }
        check(occupied>400 && occupied<10000);
        total+=occupied;
    }
    check(shaped>.95*total);
    std::cout<<"library "<<ms<<" ms, "<<words.size()*4<<" B, occupied "<<total<<" clipped "<<shaped<<"\n";
    return top;
}

void sites(unsigned seed,const Heights &top) {
    Terrain t;
    t.populate(true,true,seed,true,Uplands::Recipe::wild,spatial::Geology::Layout::riverlands);
    Cover cover;
    R plan{seed};
    auto field=[&](int x,int z) {
        std::array<int,count> census{};
        Vec eye{x+.5,46.,z+.5};
        t.prepare(eye);
        auto start=Clock::now();
        auto dirty=cover.update(t,eye,false);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        check(dirty.size()==196 && cover.update(t,eye,false).empty());
        std::array<double,196*16> patchTop;
        patchTop.fill(-1000.);
        int x0=int(std::floor(eye.x/8.))*8-56,z0=int(std::floor(eye.z/8.))*8-56;
        for(int k=z0*2;k<2*z0+224;++k)for(int i=x0*2;i<2*x0+224;++i) {
            unsigned page=(((i>>4)+280)%14)+14*(((k>>4)+280)%14);
            unsigned b=((i&15)>>2)+4*((k&15)>>2);
            auto first=page*562+b*35;
            auto index=first+2+2*(i&3)+8*(k&3);
            auto info=cover.packet.at(index+1);
            if(!info)continue;
            auto kind=Kind(((info&31)-1)/2);
            if(i>=2*x0+48 && i<2*x0+176 && k>=2*z0+48 && k<2*z0+176)census.at(kind)++;
            double y=std::bit_cast<float>(cover.packet[index]),scale=((info>>8)&255)*.01;
            check(y-.03125*scale>=std::bit_cast<float>(cover.packet[page*562+560])-.0001);
            check(y-.03125*scale>=std::bit_cast<float>(cover.packet[first])-.0001);
            auto &h=patchTop[page*16+b];
            h=std::max(h,y+top.at((info&31)-1)*scale);
            auto root=[&](int index,int strip,unsigned code){
                unsigned split=cover.packet[first+34]>>(strip*6);
                double edge[]={0,.3125+(split&3)*.125,.8125+((split>>2)&3)*.125,
                               1.3125+((split>>4)&3)*.125,2.};
                int slot=index&3;
                double p=(edge[slot]+edge[slot+1])*.5+(int(code)-8)/160.;
                check(p>edge[slot] && p<edge[slot+1] && int(p)==slot/2);
                return .5*(index-slot)+p;
            };
            double u=root(i,1+(k&3),info>>24&15),v=root(k,0,info>>28);
            if(kind==lily)check(std::abs(y-plan.stage(v))<1e-5);
            else if(t.eastern({u,0,v}))check(std::abs(y-t.uplands->top(u,v))<1e-4);
            else if(i%8==0 && k%8==0) {
                // Uncached relief at all four centres under this root.
                auto height=[&](int dx,int dz){return t.world().relief(.5*i+dx-.5,.5*k+dz-.5);};
                double a=u-.5*i+.5,b=v-.5*k+.5;
                double expected=(1-std::max(a,b))*height(0,0)+std::min(a,b)*height(1,1)+
                                std::abs(a-b)*(a>=b?height(1,0):height(0,1));
                check(std::abs(y-expected)<1e-4);
            }
        }
        // Every painted cell fits. Require tight bounds even on litter,
        // including pages with no plants or empty patches.
        for(unsigned page=0;page<196;++page) {
            double hi=-1000.;
            for(int b=0;b<16;++b) {
                auto tip=patchTop[page*16+b];
                auto bound=std::bit_cast<float>(cover.packet[page*562+b*35+1]);
                check(bound>=tip && bound<tip+.002);
                hi=std::max(hi,tip);
            }
            auto bound=std::bit_cast<float>(cover.packet[page*562+561]);
            check(bound>=hi && bound<hi+.002);
        }
        std::cout<<seed<<" "<<x<<" "<<z<<" ms "<<ms<<" |";
        for(auto n:census)std::cout<<" "<<n;
        std::cout<<"\n";
        auto saved=cover.packet;
        eye.x+=8;
        t.prepare(eye);
        check(cover.update(t,eye,false).size()==14);
        Cover cold;
        cold.update(t,eye,false);
        check(cold.packet==cover.packet);
        eye.x-=8;
        t.prepare(eye);
        check(cover.update(t,eye,false).size()==14 && cover.packet==saved);
        return census;
    };
    auto before=t.world().checkpoint();
    auto a=field(981,1955),b=field(1551,1764);
    for(auto &v:{a,b})check(v[tallgrass]+v[shortgrass]+v[tussock]>2800 && !v[reed] && !v[cattail]);
    int z=1810;
    while(z<1884 && plan.at(-1543.5,z).marshPool>2.4)++z;
    auto m=field(-1544,z);
    // Count rooted emergent stands by available bank, since deep water
    // can occupy most of a 64 m window where two pool lobes meet.
    int shoreline=0;
    for(int v=(z/8)*8-32;v<(z/8)*8+32;++v)for(int u=-1576;u< -1512;++u) {
        double lift=t.world().relief(u+.5,v+.5)-R::stage(v+.5);
        if(lift>=-.66 && lift<=2.3)++shoreline;
    }
    check(shoreline>80 && m[reed]+m[cattail]+m[sedge]>shoreline && m[cattail]>10 && m[lily]>0);
    auto f=field(-1533,-297);
    check(f[fern]+f[litter]>1000 && !f[cattail]);
    auto e=field(-522,-238);
    check(e[daisy]+e[lupine]>60);
    check(t.world().checkpoint()==before);
    Walker w{{-521.5,t.world().surface(-522,-238)+2.,-237.5},0,-1.46};
    auto original=cover.packet;
    t.excavate(w);
    check(t.world().count()>0);
    t.prepare(w.eye);
    check(!cover.update(t,w.eye,false).empty());
    auto cut=cover.packet;
    check(cut!=original);
    auto bytes=t.checkpoint(w);
    Walker again;
    auto copy=Terrain::restore(bytes,again);
    copy.prepare(again.eye);
    Cover replay;
    replay.update(copy,again.eye,false);
    check(replay.packet==cut && copy.checkpoint(again)==bytes);
    t.replace(w);
    t.prepare(w.eye);
    check(!cover.update(t,w.eye,false).empty() && cover.packet==original);
}
} // namespace
int main() {
    try {
        auto top=decode();
        for(unsigned seed:{3701u,7793u,1u,9187u})sites(seed,top);
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
