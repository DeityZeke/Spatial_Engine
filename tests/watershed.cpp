#include "watershed.hpp"
#include <source_location>
#include <iostream>
using namespace formations;
using namespace spatial;
namespace {
using W=Watershed;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("watershed "+std::to_string(p.line()));
}
// Independent threshold oracle. Union the submerged corners of each
// linear triangle, including flats, without consulting the flood graph.
bool connected(const W &w,int target,int level) {
    std::array<int,W::count> parent;
    for(int i=0;i<W::count;++i)parent[i]=i;
    auto root=[&](int i){while(parent[i]!=i)i=parent[i];return i;};
    for(int z=0;z<W::width;++z)for(int x=0;x<W::width;++x) {
        int p=x+z*W::n;
        for(int mid:{p+1,p+W::n}) {
            int first=-1;
            for(int v:{p,mid,p+W::n+1})if(w.heights[v]<=level) {
                if(first<0)first=v;
                else parent[root(v)]=root(first);
            }
        }
    }
    return root(target)==root(w.source);
}
void routes(const W &w) {
    check(!w.outlets.empty());
    for(auto o:w.outlets) {
        check(w.heights[o.pass]==o.level && connected(w,o.sink,o.level));
        check(!connected(w,o.sink,o.level-1));
        auto p=w.path(o.sink);
        check(p.front()==w.source && p.back()==o.sink);
        for(int k:p)check(w.heights[k]<=o.level);
    }
}
void balance(const W &w) {
    double total=w.reserve();
    for(int i=0;i<W::triangles;++i)if(double v=w.volume(i)) {
        check(v>0 && std::abs(w.capacity(i,w.stage(i))-v)<1.e-7);
        total+=v;
    }
    check(std::abs(total-W::supply)<1.e-8);
    check(std::abs(w.inventory().joules-W::supply*1000*W::heat)<.01);
}
void reject(W &w,save::Bytes bytes) {
    auto prior=w.checkpoint();
    try {w.load(bytes);check(false);}catch(const std::invalid_argument &){}
    check(prior==w.checkpoint());
}
void checkRelief(const Geology &g,const Landscape &base) {
    using L=Landscape;
    for(auto profile:{L::Recipe::uplift,L::Recipe::incised,L::Recipe::rugged}) {
        L a(g,true,true,profile),b(g,true,true,profile);
        int changed=0;
        double summit=0;
        for(int j=L::n-1;j>=0;--j)for(int i=0;i<L::n;++i) {
            check(a.station(i,j)==b.station(i,j));
            int x=L::x0+L::pitch*i,z=L::z0+L::pitch*j;
            if(x<=360 || x>=812 || z<=423 || z>=1870)
                check(a.station(i,j)==base.station(i,j));
            else {
                changed+=a.height(i,j)!=base.height(i,j);
                summit=std::max(summit,a.height(i,j));
            }
        }
        check(changed>30000 && summit>300 && summit<480);
        check(W(a).checkpoint()==W(base).checkpoint());
    }
}
}
int main() {
    for(auto seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        Landscape land(g,true,true);
        checkRelief(g,land);
        W w(land),cut(land);
        check(w.source==cut.source && w.trench==cut.trench);
        check(!cut.change(0,-4) && !cut.change(w.source,INT_MAX));
        routes(w);
        auto dry=w.checkpoint();
        W pages(land,W::Layout::regions);
        check(!pages.resident() && pages.checkpoint()==dry);
        auto ref=w;
        pages.feeding=ref.feeding=true;
        double crossed=0;
        for(int sec=0;sec<1080;++sec) {
            if(sec==540)for(int k:w.trench)check(pages.change(k,-4) && ref.change(k,-4,true));
            if(sec==720) {
                W fresh(land,W::Layout::regions);
                for(int k:w.trench)check(fresh.change(k,-4));
                fresh.load(pages.checkpoint());
                pages=std::move(fresh);
            }
            for(int tick=0;tick<60;++tick) {
                pages.advance();ref.advance();
                if(tick%6==5)crossed+=pages.last.acrossKg;
            }
            if(sec%60==0)check(ref.checkpoint()==pages.checkpoint());
        }
        check(crossed>0 && pages.resident()>1 && pages.resident()<W::regions);
        check(ref.checkpoint()==pages.checkpoint());
        int region=W::owner(2*(pages.source/W::n*W::width+pages.source%W::n));
        pages.suspend(region,true);
        auto held=pages.owned(region);
        check(held>0 && !pages.change(pages.source,-4));
        auto stopped=pages.checkpoint();
        check(!pages.recover() && pages.checkpoint()==stopped && pages.owned(region)==held);
        auto drained=ref;
        check(drained.recover());
        pages.load(drained.checkpoint());
        check(!pages.suspended(region) && !pages.resident());
        pages.load(stopped);
        check(pages.checkpoint()==stopped);
        for(int bad:{-1,W::regions,32}) {
            try{pages.suspended(bad);}
            catch(const std::invalid_argument &){continue;}
            check(false);
        }
        for(int i=0;i<180;++i)pages.advance();
        check(pages.last.blocked>0 && pages.owned(region)==held && pages.suspended(region));
        balance(pages);
        pages.suspend(region,false);check(pages.recover());
        balance(pages);check(!pages.resident());
        w.advance();check(dry==w.checkpoint());
        if(seed==9187){check(w.trench.empty());continue;}
        auto full=w;
        for(int v:w.trench) {
            check(cut.change(v,-4) && full.change(v,-4,true));
            check(cut.sinks==full.sinks && cut.outlets.size()==full.outlets.size());
            for(size_t i=0;i<cut.outlets.size();++i) {
                auto a=cut.outlets[i],b=full.outlets[i];
                check(a.sink==b.sink && a.level==b.level);
            }
            for(int k=0;k<W::triangles;++k)
                check(cut.capacity(k,86.5)==full.capacity(k,86.5));
        }
        routes(cut);
        int a=w.receiver(),b=cut.receiver();
        check(a!=b && cut.spill(w.source,b)<w.spill(w.source,a));
        check(cut.spill(w.source,a)==w.spill(w.source,a));
        reject(cut,dry);
        if(seed==7793)continue;
        w.feeding=cut.feeding=true;
        for(int i=0;i<60*1440;++i) {
            w.advance();cut.advance();
            if(i==3599)check(!w.around(a) && !cut.around(b));
        }
        balance(w);balance(cut);
        check(w.around(a)>5 && !w.around(b) && cut.around(b)>25 && cut.around(a)<2);
        auto packet=cut.checkpoint();packet[6]^=1;reject(cut,packet);
        auto prior=cut.inventory();
        for(auto i=w.trench.rbegin();i!=w.trench.rend();++i)check(cut.change(*i,4));
        check(cut.outlets==w.outlets && cut.inventory().kg==prior.kg);
        cut.recover();balance(cut);check(!cut.feeding && cut.reserve()>2399.999);
    }
}
