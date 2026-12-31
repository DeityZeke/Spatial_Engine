#include "gallery_air.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using A=formations::GalleryAir;
void check(bool x,std::source_location here=std::source_location::current()) {
    if(!x)throw std::runtime_error("gallery_air.cpp "+std::to_string(here.line()));
}
template<class Try> void reject(Try f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
void run(A &x,int ticks){while(ticks--)x.advance();}
void account(const A &x) {
    auto total=x.inventory()+x.exported()+x.imported()*(-1.);
    check(std::abs(total.air-x.work().volume)<1.e-5);
    check(std::abs(total.oxygen-total.air*AirField::oxygen)<1.e-5);
    check(std::abs(total.smoke-A::tracer)<1.e-6 && std::abs(total.joules-A::energy)<1.e-4);
}
// Independent ungrouped flood from the release site. Use the bulk
// geology query and a separate sky test, counting oriented unit faces.
void geometry(const Geology &g,const A &x) {
    auto b=x.bounds();
    int w=int(b.hi.x-b.lo.x),h=int(b.hi.y-b.lo.y),d=int(b.hi.z-b.lo.z);
    std::vector<Rock> rock(w*h*d);
    g.fill(int(b.lo.x),int(b.lo.y),int(b.lo.z),w,h,d,rock);
    auto shaft=g.westView(7).aim;
    auto key=[&](Vec p){return int(p.x-b.lo.x)+w*(int(p.y-b.lo.y)+h*int(p.z-b.lo.z));};
    std::vector<bool> seen(rock.size()),out(rock.size());
    for(int z=0;z<d;++z)for(int i=0;i<w;++i) {
        auto p=b.lo+Vec{i+.5,0,z+.5};
        double top=g.surface(int(std::floor(p.x)),int(std::floor(p.z)));
        if(std::hypot(p.x-shaft.x,p.z-shaft.z)<18.)top=std::max(120.,top);
        for(int y=0;y<h;++y)out[i+w*(y+h*z)]=b.lo.y+y>=top;
    }
    std::vector<Vec> queue{x.pulsePoint()};
    seen[key(queue.front())]=true;
    constexpr Vec steps[]={{1,0,0},{0,1,0},{0,0,1}};
    std::array<int,3> faces{};
    double centre=g.westView(5).aim.z;
    for(size_t i=0;i<queue.size();++i) {
        Vec p=queue[i];
        check(rock[key(p)]==Rock::air);
        for(auto dir:steps)for(int sign:{1,-1}) {
            auto q=p+dir*sign;
            if(!b.contains(q))continue;
            int k=key(q);
            if(rock[k]!=Rock::air || seen[k])continue;
            if(out[k])++faces[p.z<centre-45?0:p.z>centre+45?1:2];
            else {seen[k]=true;queue.push_back(q);}
        }
    }
    check(seen[key(x.blindPoint())] && seen[key(g.westView(7).eye)]);
    check(x.blindPoint().x>g.westView(5).aim.x+24);
    check(int(queue.size())==x.work().volume);
    for(auto p:{A::north,A::south,A::shaft})check(faces[p]>0 && x.area(p)==faces[p]);
}
void edits(const Geology &g,A original) {
    A live=original;
    check(live.release());run(live,300);
    auto bytes=live.checkpoint(g);
    auto p=live.pulsePoint();
    int x=int(std::floor(p.x)),y=int(p.y),z=int(std::floor(p.z));
    while(g.sample(x,y,z)==Rock::air)--y;
    auto edited=g;
    check(edited.dig(x,y,z));
    check(!live.sync(edited) && live.checkpoint(g)==bytes);
    reject([&]{live.checkpoint(edited);});
    reject([&]{A::restore(bytes,edited);});
    auto base=original.work().volume;
    check(original.sync(edited) && original.work().volume==base+1);
    check(original.checkpoint(edited)==A(edited).checkpoint(edited));
    check(edited.replace(x,y,z));
    check(original.sync(edited) && original.work().volume==base);
    // Different history with the same support is safe to rebind. An
    // exhausted history alone cannot certify this. Compare exact cuts.
    for(int i=0;i<=int(Journal::capacity);++i)check(edited.dig(400+i,0,100));
    auto old=live.inventory();
    // A different branch hides a local cut behind many distant edits.
    // Equal revision counts and unrelated recent records prove nothing.
    auto fork=g;
    check(fork.dig(499,0,100));
    check(fork.dig(x,y,z));
    for(int i=0;i<=int(Journal::capacity);++i)check(fork.dig(500+i,0,100));
    auto region=live.bounds();
    auto local=fork.removedCells(region);
    check(local.size()==1 && local.front()==std::array<int,3>{x,y,z});
    region.hi.x=x+.5;
    check(fork.removedCells(region).empty());
    check(fork.revision()==edited.revision());
    check(!live.sync(fork) && live.checkpoint(g)==bytes);
    check(live.sync(edited) && live.inventory()==old);
    check(!live.sync(g));
    auto resumed=A::restore(live.checkpoint(edited),edited);
    run(live,100);run(resumed,100);
    check(live.checkpoint(edited)==resumed.checkpoint(edited));
}
void exercise(const Geology &g) {
    A a(g),fine(g,4);
    geometry(g,a);
    check(fine.work().volume==a.work().volume && fine.work().zones>a.work().zones);
    check(a.work().imbalance<1.e-8 && fine.work().imbalance<1.e-8);
    reject([&]{a.wind(6.1);});
    reject([&]{a.area(A::ports);});
    a.wind(6.);
    std::array<double,3> f;
    for(auto p:{A::north,A::south,A::shaft}) {
        f[p]=a.flux(p);check(a.area(p)==fine.area(p) && f[p]!=0.);
    }
    check(f[0]<0. && f[1]>0. && std::abs(f[0]+f[1]+f[2])<1.e-7);
    a.wind(-6.);
    for(auto p:{A::north,A::south,A::shaft})check(a.flux(p)==-f[p]);
    a.wind(6.);
    auto base=a.checkpoint(g);
    a.seal(A::shaft,true);
    check(a.flux(A::shaft)==0. && std::abs(a.flux(A::north)-f[0])>1.);
    check(std::abs(a.flux(A::south)+a.flux(A::north))<1.e-7);
    a.seal(A::south,true);
    check(a.release() && !a.release());
    auto trapped=a.inventory();
    run(a,600);
    check(a.inventory()==trapped && a.exported()==Gas{} && a.imported()==Gas{});
    a.seal(A::south,false);a.seal(A::shaft,false);
    run(a,1802);
    check(a.exported(A::south).smoke>0. && a.inventory().smoke>1.);
    account(a);
    auto saved=a.checkpoint(g);
    auto resumed=A::restore(saved,g);
    check(saved==resumed.checkpoint(g));
    a.wind(-6.);resumed.wind(-6.);
    run(a,1731);run(resumed,1731);
    check(a.checkpoint(g)==resumed.checkpoint(g));
    account(a);
    saved[9]^=1;
    reject([&]{A::restore(saved,g);});
    A side=A::restore(base,g);
    side.isolateBlind(true);
    check(side.release(true));
    auto cell=side.blindContents();
    run(side,600);
    check(side.blindContents()==cell && !side.exported().smoke);
    auto closed=A::restore(side.checkpoint(g),g);
    check(closed.isolated() && closed.blindContents()==cell);
    side.isolateBlind(false);run(side,600);account(side);
    if(g.regionSeed()==3701)edits(g,A(g));
}
}
int main() {
    reject([]{A bad(Geology{});});
    for(unsigned seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        exercise(g);
        std::cout<<"Checked gallery "<<seed<<'\n';
    }
}
