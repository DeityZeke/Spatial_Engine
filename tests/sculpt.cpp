#include "../examples/sculpt.hpp"
#include <source_location>
#include <string>

using namespace sculpt;
namespace {
void check(bool pass,std::source_location at=std::source_location::current()) {
    if(!pass)throw std::runtime_error("G1 sculpt check "+std::to_string(at.line()));
}
template<class F> void rejected(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}

void triangleControl() {
    Metrics unitCube;
    for(int k=0;k<3;k++) for(int sign:{0,1}) {
        Vec p=unit[k]*sign,u=unit[(k+1)%3],v=unit[(k+2)%3];
        if(!sign)std::swap(u,v);
        unitCube.add({p,p+u,p+u+v});
        unitCube.add({p,p+u+v,p+v});
    }
    check(std::abs(unitCube.volume-1)<1e-12);
    check(norm(unitCube.centre()-Vec{.5,.5,.5})<1e-12);
    check(std::abs(unitCube.inertiaY(6)-1)<1e-12);
    for(int bits=1;bits<15;bits++) {
        std::array<Corner,4> points{{{{0,0,0},1},{{1,0,0},1},{{0,1,0},1},{{0,0,1},1}}};
        for(int j=0;j<4;j++)if(bits&(1<<j))points[j].d=-1;
        auto affine=[&](Vec p) {
            return (1-p.x-p.y-p.z)*points[0].d+p.x*points[1].d+p.y*points[2].d+p.z*points[3].d;
        };
        int n=0;
        auto inspect=[&](Triangle t){
            n++;
            auto [a,b,c]=t;
            for(Vec p:{a,b,c})check(affine(p)==0);
            check(affine(a+cross(b-a,c-a))>0);
        };
        section(points,inspect);
        check(n==(std::popcount(unsigned(bits))==2?2:1));
    }
}
void specimen(Form f) {
    Sample s{f};
    using Point=std::array<double,3>;
    std::map<std::pair<Point,Point>,int> unmatched;
    spatial::Scene scene;
    unsigned id=0;
    auto m=sweep(s,16,false,[&](Triangle t) {
        auto [a,b,c]=t;
        auto edge=[&](Vec p,Vec q){
            Point key{p.x,p.y,p.z},other{q.x,q.y,q.z};
            check(key!=other);
            if(key<other)unmatched[{key,other}]++;
            else unmatched[{other,key}]--;
        };
        edge(a,b);edge(b,c);edge(c,a);
        if(++id%73==0) {
            auto centre=(a+b+c)*(1./3);
            auto n=cross(b-a,c-a);
            check(std::abs(value(s,centre,16))<1e-10);
            if(norm(n)>1e-7) {
                check(value(s,centre+n*.00001,16)>0);
                check(value(s,centre-n*.00001,16)<0);
            }
        }
        scene.items.push_back({id,t,0});
    });
    for(auto &e:unmatched)check(!e.second);
    check(m.volume>.1 && m.inertiaY(s.density())>0 && norm(m.closure)<1e-9);
    unsigned hits=0;
    for(int j=-4;j<=4;j++)for(int k=-4;k<=4;k++) {
        Vec p{j*.199+.0049,2.8,k*.175-.0147};
        auto first=scene.first(p,{0,-1,0},3);
        check(first.complete);
        if(first.closestKnown) {
            p.y-=first.closestKnown->metres;
            check(std::abs(value(s,p,16))<1e-10);
            check(value(s,p+Vec{0,1e-8,0},16)>0);
            check(value(s,p-Vec{0,1e-8,0},16)<0);
            hits++;
        }
    }
    check(hits>0);
    auto old=s.checkpoint();s.cut=true;
    auto bytes=s.checkpoint();
    auto edit=Sample::read(bytes);
    auto v=stats(edit,16).volume;
    check(v<m.volume && edit.form==f && edit.cut);
    check(stats(Sample::read(old),16).volume==m.volume);
    check(edit.checkpoint()==bytes);
    bytes[4]^=1;
    rejected([&]{(void)Sample::read(bytes);});
    bytes.resize(7);
    rejected([&]{(void)Sample::read(bytes);});
}
void fineRock() {
    // Narrow broad phase for one high-resolution ray. The full contour
    // streams past this query without retaining a second copy of it.
    constexpr Vec p{-.2671,2.8,.5513};
    spatial::Scene scene;
    unsigned id=0;
    auto stone=Sample::read(Sample{Form::stone,true}.checkpoint());
    auto mixed=sweep(stone,128,false,[&](Triangle t){
        auto [a,b,c]=t;
        if(p.x<std::min({a.x,b.x,c.x}) || p.x>std::max({a.x,b.x,c.x}) ||
           p.z<std::min({a.z,b.z,c.z}) || p.z>std::max({a.z,b.z,c.z})) return;
        scene.items.push_back({++id,t,0});
    });
    check(mixed.mixed>0 && mixed.mixed<mixed.cells);
    auto hit=scene.first(p,{0,-1,0},3);
    check(hit.complete && hit.closestKnown);
    auto q=p-Vec{0,hit.closestKnown->metres,0};
    check(std::abs(value(stone,q,128))<1e-10);
    check(value(stone,q+Vec{0,1e-6,0},128)>0);
    check(value(stone,q-Vec{0,1e-6,0},128)<0);
    check(norm(mixed.closure)<1e-8);
}
void basin() {
    Dish full{},cut{true};
    check(full.spill()==1 && cut.spill()==.5);
    check(std::abs(full.below(1)-1)<1e-12);
    check(std::abs(full.level(.125)-.5)<1e-12);
    check(std::abs(cut.below(1)-full.below(1)-.25)<1e-12);
    check(std::abs(cut.below(.5)-1./6)<1e-12);
    rejected([&]{cut.level(cut.below(.5)+1e-6);});
    // Independently integrate the water column above the first scene
    // surface. Fractional shoreline points and a newly dry outside rim.
    for(auto d:{full,cut}) {
        spatial::Scene scene;
        unsigned id=0;
        for(int x=-1;x<=0;x++)for(int z=-1;z<=0;z++)
            for(auto t:d.patch(x,z).facets(x,z))scene.items.push_back({++id,t,0});
        double sum=0;
        for(int j=0;j<200;j++)for(int k=0;k<200;k++) {
            Vec p{(j+.5)/100-1.,2.,(k+.5)/100-1.};
            auto hit=scene.first(p,{0,-1,0},3);
            check(hit.complete && hit.closestKnown);
            sum+=std::max(0.,d.spill()-2+hit.closestKnown->metres)/10000;
        }
        check(std::abs(sum-d.below(d.spill()))<.0002);
        check(std::abs(d.below(d.level(.08))-.08)<1e-12);
    }
}
}
int main() {
    triangleControl();
    for(auto form:forms)specimen(form);
    check(value({Form::arch},{0,.83,0},128)>0);
    check(value({Form::arch},{-.78,.83,0},128)<0);
    check(value({Form::arch},{-.78,.83,0},128)==value({Form::arch,true},{-.78,.83,0},128));
    rejected([]{spacing(100);});
    check(value({Form::hill},{.68,.58,.65},128)>0);
    check(value({Form::hill},{.68,.22,.65},128)<0);
    fineRock();
    basin();
}
