#include "crown_water.hpp"
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <source_location>

// Allocation failure is confined to the due sweep in this executable.
namespace { int failAfter=-1; }
void *operator new(size_t size) {
    if(failAfter>=0 && failAfter--==0)throw std::bad_alloc();
    if(auto p=std::malloc(size?size:1))return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,size_t) noexcept {std::free(p);}

namespace {
using namespace formations;
using namespace spatial;
using W=CrownWater;
constexpr int n=W::n;
void check(bool test,std::source_location at=std::source_location::current()) {
    if(!test)throw std::runtime_error("crown_water.cpp "+std::to_string(at.line()));
}
template<class Try> void rejected(Try attempt) {
    try {attempt();}catch(const std::invalid_argument &){return;}
    check(false);
}
void ticks(W &x,int count) {for(int i=0;i<count;++i)x.advance();}

// Independent station graph oracle. Submerge corners in each triangle at
// the proposed threshold and join only submerged portions of that facet.
bool connected(const W &x,double head) {
    std::vector<int> parent(n*n);
    std::iota(parent.begin(),parent.end(),0);
    auto root=[&](int k){while(parent[k]!=k)k=parent[k];return k;};
    for(int j=0;j<n-1;++j)for(int i=0;i<n-1;++i) {
        int a=i+j*n;
        for(int mid:{a+1,a+n}) {
            int first=-1;
            for(int v:{a,mid,a+n+1})if(x.point(v).y<=head) {
                if(first>=0)parent[root(v)]=root(first);
                else first=v;
            }
        }
    }
    return root(x.receiver)==root(x.downstream);
}
double lowest(W &x) {
    auto s=x.spill();
    check(s && connected(x,*s) && !connected(x,*s-1./16.));
    auto builds=x.preparations(),searches=x.searches();
    check(x.spill()==s && builds==x.preparations() && searches==x.searches());
    return *s;
}
// Clip a facet against the free surface and integrate depth on a fan of
// planar triangles. Independent of sorting and cubic inversion in the solver.
double integrated(const W &x,int k,double y) {
    int a=k/2%W::width+k/(2*W::width)*n;
    Vec poly[]={x.point(a),x.point(a+(k%2?n:1)),x.point(a+n+1)};
    Vec clipped[6];int count=0;
    for(int i=0;i<3;++i) {
        auto u=poly[i],v=poly[(i+1)%3];
        if(u.y<=y)clipped[count++]=u;
        if((u.y<=y)!=(v.y<=y))clipped[count++]=u+(v-u)*((y-u.y)/(v.y-u.y));
    }
    double sum=0;
    for(int i=2;i<count;++i) {
        auto origin=clipped[0],b=clipped[i-1],c=clipped[i];
        auto p=b-origin,q=c-origin;
        sum+=std::abs(p.x*q.z-p.z*q.x)*(3*y-origin.y-b.y-c.y)/6.;
    }
    return sum;
}
void balance(const W &x) {
    double v=x.reserve();
    int count=0;
    for(int k=0;k<W::triangles;++k) {
        double amount=x.volume(k);
        check(amount>=0.);
        if(!amount){check(x.stage(k)==-1000.);continue;}
        ++count;
        double actual=integrated(x,k,x.stage(k));
        check(std::abs(actual-amount)<1.e-7);
        v+=actual;
    }
    auto sum=x.inventory();
    check(std::abs(v-W::supply)<1.e-6 && count==x.wetCount());
    check(std::abs(sum.kg-W::supply*1000.)<1.e-5);
    check(std::abs(sum.joules-W::supply*1000.*W::heat)<.05);
}
void seams(const W &x,const Landscape &land) {
    for(int id=0;id<W::regions;++id)for(int j=0;j<=W::span;++j)for(int i=0;i<=W::span;++i) {
        int a=x.i0+(id%W::across)*W::span+i,b=x.j0+(id/W::across)*W::span+j;
        auto base=land.station(a,b);
        base.elevation+=x.offset(a,b);
        check(x.station(id,i,j)==base && x.point(x.vertex(a,b)).y==base.elevation/16.);
    }
}
void faults(const W &start,const W &expected) {
    auto before=start.checkpoint();
    for(int ordinal=0;;++ordinal) {
        W trial=start;
        failAfter=ordinal;
        try {
            trial.advance();
            failAfter=-1;
            check(ordinal>0 && trial.checkpoint()==expected.checkpoint());
            return;
        } catch(const std::bad_alloc &) {failAfter=-1;}
        check(trial.checkpoint()==before && trial.wetPages()==start.wetPages());
        trial.advance();
        check(trial.checkpoint()==expected.checkpoint());
    }
}

// Construct a valid one-parcel checkpoint from a dry geometry receipt.
// It deliberately fills one facet to test a wet construction refusal.
save::Bytes fill(const W &x,int k,double volume) {
    auto dry=x.checkpoint();
    auto r=records::openChecked(dry);
    records::Writer b;
    for(int i=0;i<11;++i)b.put(r.get());
    b.wide(r.wide());b.real(r.real());
    double kg=volume*1000.;
    b.real(r.real()-kg);b.real(r.real()-kg*W::heat);
    for(int i=0;i<W::regions;++i){b.put(r.get());b.wide(r.wide());b.put(r.get());}
    check(!r.get() && r.rest.empty());
    b.put(1);b.put(k);b.real(kg);b.real(kg*W::heat);
    records::seal(b);
    return std::move(b.data);
}
void wetPlacement(W x) {
    int k=2*(x.pass%n+x.pass/n*W::width);
    auto low=std::min({x.point(x.pass).y,x.point(x.pass+1).y,x.point(x.pass+n+1).y});
    auto full=integrated(x,k,low+6.);
    auto original=x.checkpoint();
    rejected([&]{x.load(fill(x,k,full+1.));});
    check(x.checkpoint()==original);
    x.load(fill(x,k,full));
    auto before=x.checkpoint();
    check(!x.barrier(true) && x.checkpoint()==before);
    x.load(original);
    x.load(fill(x,k,full*.2));
    auto y=x.stage(k),vol=x.volume(k);
    check(x.barrier(true) && x.stage(k)>y && x.volume(k)==vol);
    check(x.barrier(false) && x.stage(k)==y);
    balance(x);
}
void lifecycle(const Landscape &land,unsigned seed) {
    W x(land,seed),ref(land,seed,W::Layout::joined);
    auto dry=x.checkpoint();
    check(dry==ref.checkpoint() && !x.wetCount() && !x.scratchBytes());
    seams(x,land);
    check(x.point(x.source).y>x.point(x.receiver).y && x.receiver!=x.downstream);
    check(x.pass%n%W::span==0 || x.pass/n%W::span==0);
    check(x.point(x.pass).y==lowest(x) && lowest(x)==lowest(ref));
    check(x.preparations()<W::regions);
    if(seed==3701)wetPlacement(x);
    double high=lowest(x);
    unsigned studies=x.searches(),prepared=x.preparations();
    auto kit=x.stock();
    check(kit.volume==64. && kit.mass>0.);
    check(x.barrier(true) && !x.cut(true) && !x.barrier(true));
    check(x.searches()==studies && x.preparations()==prepared);
    check(x.stock().mass==0. && lowest(x)>high && x.preparations()>prepared);
    seams(x,land);
    int changed=0;
    for(int id=0;id<W::regions;++id)changed+=x.revision(id)>1;
    check(changed>=2 && changed<=4);
    check(x.barrier(false) && x.cut(true) && !x.barrier(true));
    check(x.stock().mass==2*kit.mass && lowest(x)<high);
    seams(x,land);
    check(x.cut(false) && lowest(x)==high);
    x.load(dry);
    check(x.checkpoint()==dry && !x.excavated());
    rejected([&]{x.available(-1,true);});
    rejected([&]{x.admit(W::regions);});
    auto prior=dry;
    prior.pop_back();
    rejected([&]{x.load(prior);});
    prior=dry;prior[10]^=1;
    rejected([&]{x.load(prior);});
    rejected([&]{x.load(W(land,seed+1).checkpoint());});
    check(x.checkpoint()==dry);
    for(int id=0;id<W::regions;++id)x.retire(id);
    check(!x.station(0,0,0) && x.checkpoint()==dry);
    for(int id=W::regions-1;id>=0;--id)x.admit(id);
    seams(x,land);
    x.feeding=ref.feeding=true;
    int claims=0;
    bool split=false,merge=false;
    for(int step=1;step<=360;++step) {
        if(step==15)for(int id=0;id<W::regions;++id)x.retire(id);
        if(step==220) {
            check(x.gross()>0 && x.around(x.receiver)>0.);
            check(x.barrier(true) && ref.barrier(true));
        }
        if(step==270) {
            double wet=x.around(x.receiver);
            check(x.barrier(false) && ref.barrier(false));
            check(x.around(x.receiver)==wet && x.cut(true) && ref.cut(true));
        }
        if(step==330)check(x.cut(false) && ref.cut(false));
        ticks(x,5);ticks(ref,6);
        if(step==245) {
            auto saved=x.checkpoint();
            W fresh(land,seed);
            for(int id=0;id<W::regions;++id)fresh.retire(id);
            fresh.load(saved);check(fresh.checkpoint()==saved);
            x=std::move(fresh);
        }
        if(seed==3701 && claims<3 && ref.wetPages()>x.wetPages()) {
            faults(x,ref);++claims;
        }
        x.advance();
        split|=x.last.branches>0;merge|=x.last.merges>0;
        if(step==1)check(x.wetCount()==1 && !x.gross());
        if(step%37==0 || step==360)check(x.checkpoint()==ref.checkpoint());
    }
    check(split && merge && (seed!=3701 || claims==3));
    check(x.around(x.downstream)>0. && x.wetPages()>1);
    balance(x);
    for(int id=0;id<W::regions;++id)check(!x.resident(id));
    int affected=W::owner(2*(x.pass%n+x.pass/n*W::width));
    double held=x.owned(affected);
    check(held>0.);
    x.available(affected,false);
    check(!x.spill());
    auto paused=x.checkpoint();
    check(!x.recover() && !x.cut(true) && !x.barrier(true) && x.checkpoint()==paused);
    rejected([&]{x.admit(affected);});
    W resumed(land,seed);
    resumed.load(paused);
    check(!resumed.available(affected) && resumed.owned(affected)==held);
    ticks(x,60);ticks(resumed,60);
    check(x.owned(affected)==held && x.last.blocked>0 && x.checkpoint()==resumed.checkpoint());
    balance(x);
    x.available(affected,true);
    check(!x.resident(affected) && lowest(x)==high);
    ticks(x,60);
    check(x.owned(affected)!=held);
    for(int id=0;id<W::regions;++id)x.admit(id);
    seams(x,land);
    check(x.recover() && !x.wetPages() && !x.feeding);
    balance(x);
}
}
int main() {
    for(unsigned seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        Landscape land(g,true,true,Landscape::Recipe::wild);
        lifecycle(land,seed);
        std::cout<<"Checked Crown Massif seed "<<seed<<'\n';
    }
}
