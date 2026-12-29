// REN. Bounded, camera-relative cache of geological surface samples only.
// Neither occupancy nor world activity depend on this presentation trial.
#include "geology.hpp"
#include <chrono>
#include <iostream>
#include <string_view>

namespace {
using namespace spatial;
using records::valid;
constexpr int pitchCount=7,across=8,page=8,total=pitchCount*across*across;
struct Sample {
    float y;
    Rock material;
    bool operator==(const Sample &)const=default;
};
static_assert(sizeof(Sample)==8);
struct Page {
    int x,z,pitch;
    std::array<Sample,page*page> samples;
    bool operator==(const Page &)const=default;
};
Sample read(const Geology &g,int x,int z){
    auto c=g.column(x,z);
    int y=c.top;
    while(y> -g.depth() && g.sample(c,y-1)==Rock::air)--y;
    if(y== -g.depth())return {0,Rock::unknown};
    // Keep the relief at an intact cap, the first actual floor for an
    // opening. Neither approach can represent multiple vertical passages.
    return {float(y==c.top?c.elevation:y),g.sample(c,y-1)};
}
int floorIndex(int x,int stride) {
    return x/stride-(x%stride<0);
}
unsigned slot(int i,int j,int level) {
    return unsigned(64*level)+8*(unsigned(j)&7)+(unsigned(i)&7);
}
struct Window {
    std::vector<Page> pages=std::vector<Page>(total);
    Revision cursor=0;
    size_t bytes() const {return sizeof(*this)+pages.capacity()*sizeof(Page);}
    int refresh(const Geology &g,int x,int z,int altitude,bool retain) {
        int admitted=0;
        for(int l=0;l<pitchCount;++l) {
            int stride=1<<(l+altitude),width=page*stride;
            int left=floorIndex(x,width)-across/2;
            int low=floorIndex(z,width)-across/2;
            for(int j=low;j<low+across;++j)for(int i=left;i<left+across;++i) {
                auto &p=pages[slot(i,j,l)];
                int a=i*width,b=j*width;
                if(retain && p.x==a && p.z==b && p.pitch==stride) {
                    if(cursor==g.revision())continue;
                    Box columns{{double(a),-double(g.depth()),double(b)},
                                {double(a+width),512.,double(b+width)}};
                    if(!g.journal().affects(cursor,g.terrain,{Channel::geometry},columns))continue;
                }
                p.x=a;p.z=b;p.pitch=stride;
                for(int v=0;v<page;++v)for(int u=0;u<page;++u)
                    p.samples[u+page*v]=read(g,a+u*stride,b+v*stride);
                admitted++;
            }
        }
        cursor=g.revision();
        return admitted;
    }
    const Sample *find(int x,int z,int level)const{
        int d=pages[level*64].pitch;
        int i=floorIndex(x,page*d),j=floorIndex(z,page*d);
        auto &p=pages[slot(i,j,level)];
        if(i*page*d!=p.x || j*page*d!=p.z)return nullptr;
        valid(x%d==0 && z%d==0 && p.pitch==d);
        return &p.samples[(x-p.x)/d+page*((z-p.z)/d)];
    }
    // Query the finest available four-sample patch. Unknown never counts
    // as a dry floor. Return the pitch used along with the interpolation.
    std::pair<int,double> estimate(int x,int z)const{
        for(int l=0;l<pitchCount;l++){
            int d=pages[64*l].pitch,a=floorIndex(x,d)*d,b=floorIndex(z,d)*d;
            auto nw=find(a,b,l),ne=find(a+d,b,l),sw=find(a,b+d,l),se=find(a+d,b+d,l);
            if(!nw || !ne || !sw || !se)continue;
            for(auto q:{nw,ne,sw,se})if(q->material==Rock::unknown)return {0,0};
            double u=double(x-a)/d,v=double(z-b)/d;
            return {d,std::lerp(std::lerp(nw->y,ne->y,u),std::lerp(sw->y,se->y,u),v)};
        }
        return {0,0};
    }
};
struct Stats {
    int admitted;
    double preparation;
};
Stats visit(Window &w,const Geology &g,int x,int z,int altitude,bool retain) {
    using Clock=std::chrono::steady_clock;
    auto t=Clock::now();
    int admitted=w.refresh(g,x,z,altitude,retain);
    return {admitted,std::chrono::duration<double,std::micro>(Clock::now()-t).count()};
}
void run(int pass,int extent){
    Window cold,cache;
    Geology g(extent);
    int index=0;
    auto step=[&](std::string_view phase,int x,int z,int altitude=0){
        Stats a,b;
        bool swap=(pass+index)%2;
        if(swap)b=visit(cache,g,x,z,altitude,true);
        a=visit(cold,g,x,z,altitude,false);
        if(!swap)b=visit(cache,g,x,z,altitude,true);
        valid(a.admitted==total && cold.pages==cache.pages);
        if(phase=="steady")valid(b.admitted==0);
        if(phase=="retire")valid(b.admitted==total);
        if(phase=="cut" || phase=="return")valid(b.admitted==pitchCount);
        int present=0,shared=0;
        for(int i=0;i<total;i++){
            int level=i/64;
            auto &p=cache.pages[i];
            for(int v=0;v<page;++v)for(int u=0;u<page;++u) {
                auto &s=p.samples[u+v*page];
                present+=s.material!=Rock::unknown;
                int px=p.x+u*p.pitch,pz=p.z+v*p.pitch;
                if(level)if(auto q=cache.find(px,pz,level-1)){
                    valid(*q==s);
                    shared++;
                }
            }
        }
        // Signed direct probes, independent of page addressing.
        int validRays=0,missing=0;
        double diff=0,peak=0;
        for(int i=0;i<32;++i)for(int distance:{1,7,21,39,75,151,301,601,1201}){
            int px=x+int(distance*std::cos(i*.19634954)),pz=z+int(distance*std::sin(i*.19634954));
            auto direct=read(g,px,pz);
            auto [d,y]=cache.estimate(px,pz);
            if(!d){missing++;continue;}
            valid(direct.material!=Rock::unknown);
            double delta=std::abs(direct.y-y);
            if(d==1)valid(delta<1e-6);
            diff+=delta;peak=std::max(peak,delta);validRays++;
        }
        valid(validRays && shared);
        auto point=altitude?nullptr:cache.find(-206,-15,0);
        if(phase=="cut" || phase=="revisit")valid(point && point->y==52);
        if(phase=="return")valid(point && point->y==read(g,-206,-15).y && point->y>52);
        auto edge=uint64_t(extent/4)+1;
        std::cout<<extent<<','<<pass<<','<<index++<<','<<phase<<','<<x<<','<<z<<','<<(1<<altitude)<<','
                 <<edge*edge*8<<','<<cache.bytes()<<','<<present<<','<<shared<<','
                 <<a.admitted<<','<<b.admitted<<','<<a.preparation<<','<<b.preparation<<','
                 <<validRays<<','<<missing<<','<<diff/validRays<<','<<peak<<'\n';
    };
    step("cold",-206,-15);
    step("steady",-206,-15);
    valid(g.dig(-206,52,-15));
    step("cut",-206,-15);
    for(int i=1;i<=24;++i)step("fly",-206+10*i,-15+6*i);
    for(int i=23;i>=0;--i)step("reverse",-206+10*i,-15+6*i);
    step("climb",-206,-15,2);
    step("high",-206,-15,2);
    step("teleport",extent/2-1,-extent/2);
    step("revisit",-206,-15);
    valid(g.replace(-206,52,-15));
    step("return",-206,-15);
    for(unsigned i=0;i<Journal::capacity;++i)
        valid(g.dig(-206,52,-15) && g.replace(-206,52,-15));
    step("retire",-206,-15);
}
}
int main()try{
    std::cout<<"extent_m,pass,step,phase,x,z,min_pitch_m,fixed_atlas_payload_B,cache_B,known_samples,shared_checks,"
               "fresh_pages,reused_path_admissions,fresh_us,retained_us,probes,missing,mean_abs_m,max_abs_m\n";
    for(int pass=0;pass<3;++pass)for(int extent:{1000,4000,16000,64000})run(pass,extent);
}catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
