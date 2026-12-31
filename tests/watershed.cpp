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
}
int main() {
    for(auto seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        Landscape land(g,true,true);
        W w(land),cut(land);
        check(w.source==cut.source && w.trench==cut.trench);
        check(!cut.change(0,-4) && !cut.change(w.source,INT_MAX));
        routes(w);
        auto dry=w.checkpoint();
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
