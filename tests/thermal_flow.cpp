#include "thermal_flow.hpp"
#include "box_projection.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <source_location>

using namespace spatial;
namespace {
using Mode=ThermalFlow::Mode;
using Boundary=ThermalFlow::Boundary;
using Grid=FlowParcelGrid;
constexpr Box box{{6,0,6},{10,4,10}};
constexpr Vec source{8.25,.25,8.25};
constexpr double dt=.05;
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Thermal flow check at line "+std::to_string(here.line()));
}
template<class F> void rejects(F action) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false);
}
auto wall(double x=8) {
    Scene s;
    gridBox(s,{{x-1./32,0,6},{x+1./32,4,10}},1,0);
    return IndependentAir::panels(16,6,s);
}
void singleCell() {
    // One heated cell on the floor. Four equal lateral returns and a
    // vertical outlet share the same potential correction.
    Box b{{8,0,8},{8.5,.5,8.5}};
    Grid g(b,.5);
    g.set(source,{1,7500});
    ThermalFlow f(16,6,b,Mode::fresh,Boundary::open);
    auto w=f.advance(g,dt,0);
    double q=.25*(1.6*25/75)*4/5;
    check(std::abs(f.flux({8.25,.5,8.25},1)-q)<1e-12);
    check(std::abs(f.flux({8,.25,8.25},0)-q/4)<1e-12);
    check(f.flux({8.25,0,8.25},1)==0);
    check(std::abs(w.transport.exported.smoke-dt*q/.125)<1e-12);
    check(std::abs(g.inventory().joules-7500*(1-dt*q/.125))<1e-10);
    double before=q;
    f.advance(g,dt,0);
    check(f.flux({8.25,.5,8.25},1)<before);
}
void fixedControl() {
    Grid g(box,.5);
    g.set(source,{1,9000});
    ThermalFlow f(16,6,box,Mode::fresh,Boundary::fixed);
    // One prescribed centre and a symmetric support reproduce R10c.
    Box same{{6,0,6},{10.5,2.5,10.5}};
    Grid cells(same,.5);
    cells.set(source,{1,9000});
    ThermalFlow fixed(16,6,same,Mode::retained,Boundary::fixed);
    fixed.advance(cells,dt,.5);
    ImplicitFlow reference(16,6);
    ImplicitFlow::Thermal forcing[]={{source,60}};
    reference.update(.5,{},forcing);
    for(double y=.5;y<2.5;y+=.5) for(double x=6.25;x<10.5;x+=.5) {
        Vec p{x,y,8.25};
        check(std::abs(fixed.flux(p,1)-.25*reference.velocity(p).y)<1e-10);
    }
    for(int i=0;i<120;++i) check(f.advance(g,dt,0).transport.exported==Grid::Contents{});
    check(std::abs(g.inventory().smoke-1)<1e-12);
}
void compare(Mode mode,double tol) {
    ThermalFlow f(16,6,box,mode,Boundary::open,tol);
    Grid half(box,.5);
    auto slab=wall();
    double exported=0,in=0;
    size_t hits=0;
    for(int step=0;step<160;++step) {
        auto panels=step<70?slab:nullptr;
        double wind=step<40?0:step<65?.5:step<100?-.3:0;
        auto control=half;
        ThermalFlow fresh(16,6,box,Mode::fresh,Boundary::open);
        Grid::Deposit s[]={{source,step<80?Grid::Contents{.001,630}:Grid::Contents{}}};
        auto held=f;
        auto work=f.advance(half,dt,wind,panels,s);
        fresh.advance(control,dt,wind,panels,s);
        check(work.maxImbalance<1e-9 && work.patterns<=4 && work.relativeResidual<=tol+1e-12);
        if(step!=0 && step!=70) check(f.operatorId()==held.operatorId());
        if(step==70) check(work.builds==1 && work.patterns<=1);
        hits+=work.reusedPattern;
        if(step<70) check(f.flux({8,.25,8.25},0)==0 && half.at({7.75,.25,8.25}).smoke==0);
        double balance=0;
        for(double x=6.25;x<10;x+=.5) for(double z=6.25;z<10;z+=.5) {
            balance+=f.flux({x,4,z},1);
            double y=x-6;
            balance+=f.flux({10,y,z},0)-f.flux({6,y,z},0);
            balance+=f.flux({z,y,10},2)-f.flux({z,y,6},2);
        }
        check(std::abs(balance)<1e-9);
        for(double y=.5;y<=4;y+=.5) {
            Vec p{8.25,y,8.25};
            check(std::abs(f.flux(p,1)-fresh.flux(p,1))<(tol?.015:1e-9));
        }
        if(!tol) check(std::abs(half.inventory().joules-control.inventory().joules)<1e-6);
        exported+=work.transport.exported.joules;
        in+=s[0].amount.joules;
        check(std::abs(in-exported-half.inventory().joules)<1e-7);
    }
    check(exported>0 && (!tol || hits));
}
void patterns() {
    ThermalFlow f(16,6,box,Mode::basis,Boundary::open);
    auto p=wall();
    for(int i=0;i<3;++i) {
        Grid g(box,.25);
        g.set(source,{1,i==0?9000.:-4500.});
        if(i==2) g.set({7.25,.25,7.25},{0,3000});
        auto w=f.advance(g,dt,i?-.5:.5,p);
        if(!i) check(w.windSolves==1 && w.patterns==1);
        if(i==1) check(w.reusedPattern && !w.solves);
        if(i==2) check(!w.windSolves && w.patterns==2);
        // The same total energy at different inventory pitch drives the same flow.
        Grid coarse(box,.5);
        coarse.set(source,{1,i==0?9000.:-4500.});
        if(i==2) coarse.set({7.25,.25,7.25},{0,3000});
        ThermalFlow checkFlow(16,6,box,Mode::fresh,Boundary::open);
        checkFlow.advance(coarse,dt,i?-.5:.5,p);
        check(std::abs(f.flux({8.25,1,8.25},1)-checkFlow.flux({8.25,1,8.25},1))<1e-10);
    }
}
// Manufacture a known discrete solution independently of the thermal
// driver. The all-closed case determines differences up to one constant.
void boxCorrection() {
    for(auto dims:{std::array{1,1,1},std::array{5,3,19},std::array{4,21,7},std::array{32,4,1}}) {
        int n=dims[0]*dims[1]*dims[2];
        for(unsigned mask=0;mask<64;++mask) {
            std::array<bool,3> lo{},hi{};
            std::vector<projection::Edge> edges;
            int step=1;
            for(int d=0;d<3;++d) {
                lo[d]=mask&(1u<<d);
                hi[d]=mask&(8u<<d);
                for(int i=0;i<n;++i) {
                    int x=i/step%dims[d];
                    if(!x && lo[d]) edges.push_back({n,i,d,.25});
                    if(x+1<dims[d]) edges.push_back({i,i+step,d,.25});
                    else if(hi[d]) edges.push_back({i,n,d,.25});
                }
                step*=dims[d];
            }
            std::vector<double> exact(n+1),rhs(n+1),solution(n+1);
            for(int i=0;i<n;++i) exact[i]=((i*117+33)%127-63)/256.;
            for(auto e:edges) {
                double flow=(exact[e.a]-exact[e.b])*.25;
                rhs[e.a]+=flow;
                rhs[e.b]-=flow;
            }
            projection::BoxProjection plan(dims,lo,hi);
            double norm=0;
            check(plan.correct(edges,rhs,solution,norm) && norm<1e-12);
            for(auto e:edges)
                check(std::abs((solution[e.a]-solution[e.b])-(exact[e.a]-exact[e.b]))<1e-12);
            if(!edges.empty()) {
                // Stale coefficients must not modify the supplied potential.
                auto saved=solution;
                edges.front().area=0;
                check(!plan.correct(edges,rhs,solution,norm) && solution==saved);
            }
        }
    }
}

void connectedPressure() {
    using Solver=ThermalFlow::Solver;
    constexpr Box support{{0,0,0},{16,6,16}};
    ThermalFlow a(16,6,support,Mode::basis,Boundary::open,0,12288,Solver::separable);
    ThermalFlow b(16,6,support,Mode::basis,Boundary::open,0,12288);
    Grid x(support,.5);
    x.set({2.25,.25,3.25},{.1,9200});
    x.set({12.25,2.25,11.25},{.2,4300});
    auto y=x;
    auto slab=wall();
    auto held=a;
    double prior=0;
    for(int i=0;i<7;++i) {
        auto panels=i==3 || i==4?slab:nullptr;
        double wind=i<2?0:i<4?.25:-.25;
        auto u=a.advance(x,dt,wind,panels),v=b.advance(y,dt,wind,panels);
        check(!u.fallbacks && u.solves && u.maxImbalance<1e-9 && v.maxImbalance<1e-9);
        check(panels?u.direct==0:u.direct==u.solves);
        check(u.builds==size_t(i==0 || i==3 || i==5));
        if(i==0) {
            held=a;
            prior=a.flux({8,.25,8.25},0);
            check(std::abs(prior)>1e-10);
        }
        if(panels) check(a.flux({8,.25,8.25},0)==0);
        for(int k=0;k<32;++k) for(int j=0;j<12;++j) for(int h=0;h<32;++h) {
            Vec p{.25+h*.5,.25+j*.5,.25+k*.5};
            check(std::abs(x.at(p).joules-y.at(p).joules)<1e-7);
            check(std::abs(x.at(p).smoke-y.at(p).smoke)<1e-11);
            for(Vec delta:{Vec{.25,0,0},Vec{0,.25,0},Vec{0,0,.25}}) {
                int d=delta.x?0:delta.y?1:2;
                for(auto q:{p+delta,p-delta})
                    check(std::abs(a.flux(q,d)-b.flux(q,d))<1e-10);
            }
        }
        check(held.flux({8,.25,8.25},0)==prior);
    }
    auto snapshot=a;
    auto inventory=x.inventory();
    Grid::Deposit bad[]={{source,{1,400000}}};
    rejects([&]{a.advance(x,dt,0,nullptr,bad);});
    check(a.operatorId()==snapshot.operatorId() && x.inventory()==inventory);
    check(a.flux(source-Vec{.25,0,0},0)==snapshot.flux(source-Vec{.25,0,0},0));
}

void rollback() {
    Grid g(box,.25);
    ThermalFlow f(16,6,box,Mode::basis,Boundary::open);
    rejects([&]{f.flux(source,0);});
    g.set(source,{1,100});
    auto p=wall();
    f.advance(g,dt,.5,p);
    auto old=f;
    auto original=g;
    auto inventory=g.inventory();
    auto before=f.flux({8.25,1,8.25},1);
    Grid::Deposit bad[]={{source,{1,20}},{source,{0,400000}}};
    rejects([&]{f.advance(g,dt,-.5,nullptr,bad);});
    rejects([&]{f.advance(g,dt,0,wall(6));});
    rejects([&]{f.advance(g,10,1);});
    check(f.operatorId()==old.operatorId() && f.flux({8.25,1,8.25},1)==before && g.inventory()==inventory);
    auto a=f.advance(g,dt,.5,p),b=old.advance(original,dt,.5,p);
    check(a.solves==b.solves && g.inventory()==original.inventory());
}
}
int main() try {
    singleCell();fixedControl();patterns();rollback();
    boxCorrection();connectedPressure();
    for(auto m:{Mode::retained,Mode::warm,Mode::split,Mode::basis}) compare(m,0);
    compare(Mode::basis,.02);
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
