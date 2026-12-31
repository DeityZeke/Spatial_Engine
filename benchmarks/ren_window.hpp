#pragma once
#include "geology.hpp"
namespace ren_window {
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
inline Sample read(const Geology &g,int x,int z){
    auto c=g.column(x,z);
    int y=c.top;
    while(y> -g.depth() && g.sample(c,y-1)==Rock::air)--y;
    if(y== -g.depth())return {0,Rock::unknown};
    // Keep the relief at an intact cap, the first actual floor for an
    // opening. Neither approach can represent multiple vertical passages.
    return {float(y==c.top?c.elevation:y),g.sample(c,y-1)};
}
inline int floorIndex(int x,int stride) {
    return x/stride-(x%stride<0);
}
inline unsigned slot(int i,int j,int level) {
    return unsigned(64*level)+8*(unsigned(j)&7)+(unsigned(i)&7);
}
struct Window {
    std::vector<Page> pages=std::vector<Page>(total);
    Revision cursor=0;
    std::array<std::pair<int,int>,pitchCount> origin{};
    size_t bytes() const {return sizeof(*this)+pages.capacity()*sizeof(Page);}
    int refresh(const Geology &g,int x,int z,int altitude,bool retain) {
        int admitted=0;
        for(int l=0;l<pitchCount;++l) {
            int stride=1<<(l+altitude),width=page*stride;
            int left=floorIndex(x,width)-across/2;
            int low=floorIndex(z,width)-across/2;
            origin[l]={left*width,low*width};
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
    std::pair<int,double> estimate(int x,int z,bool blend=false)const{
        int first=0;
        double sum=0,remaining=1,fallback=0;
        auto available=[&] {return std::pair{first,remaining==1?fallback:sum/(1-remaining)};};
        for(int l=0;l<pitchCount;l++){
            int d=pages[64*l].pitch,a=floorIndex(x,d)*d,b=floorIndex(z,d)*d;
            auto nw=find(a,b,l),ne=find(a+d,b,l),sw=find(a,b+d,l),se=find(a+d,b+d,l);
            if(!nw || !ne || !sw || !se)continue;
            for(auto q:{nw,ne,sw,se})if(q->material==Rock::unknown)
                return available();
            double u=double(x-a)/d,v=double(z-b)/d;
            double h=std::lerp(std::lerp(nw->y,ne->y,u),std::lerp(sw->y,se->y,u),v);
            if(!blend)return {d,h};
            // Fade through the outer page, using the actual footprint at this
            // pitch. Missing coarse evidence cannot replace a valid sample.
            auto [left,low]=origin[l];
            int end=(across*page-1)*d;
            int edge=std::min({x-left,z-low,left+end-x,low+end-z});
            double weight=l==pitchCount-1?1.:std::clamp(double(edge)/(page*d),0.,1.);
            if(!first){first=d;fallback=h;}
            sum+=weight*remaining*h;
            remaining*=1.-weight;
            if(!remaining)return {first,sum};
        }
        return available();
    }
};
} // namespace ren_window
