#include "strata.hpp"
#include <limits>
#include <map>
#include <numbers>
#include <source_location>
#include <string>
#include <utility>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("fold check at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9,at);
}
void reject(auto fn,std::source_location at=std::source_location::current()) {
    try {fn();}
    catch(const std::invalid_argument &) {return;}
    check(false,at);
}
double dip(double x,double z) {return .125*x-.0625*z;}

// Two infinite planes over [-2,2]^2. The folded surface is the upper or
// lower of 1+dip+u and 1+dip-u/2. Only the chart builder samples knots.
struct PlanePair {
    Vec normal;
    double offset;
    bool lower;
    double u(double x,double z) const {return normal.x*x+normal.z*z+offset;}
    double height(double x,double z) const {
        double v=u(x,z);
        return 1+dip(x,z)+(lower?std::min(v,-.5*v):std::max(v,-.5*v));
    }
    Strata::Layout chart(int first=-2,int last=2) const {
        Strata::Layout l;
        l.x={-2,-1,0,1,2};
        for(int j=first;j<=last;++j)l.z.push_back(j);
        l.bottom=-6;
        l.openZ=first==0?1:2;
        l.joinedFloor=true;
        l.lowerEnvelope=lower;
        l.dipX=.125;l.dipZ=-.0625;
        l.beds={{-6,Rock::granite},{0,Rock::shale},{1,Rock::limestone},{1.5,Rock::sandstone}};
        for(double z:l.z)for(double x:l.x) {
            double h=height(x,z),d=1.5*u(x,z);
            if(d!=0.)l.folds.push_back({unsigned(l.nodes.size()),d});
            l.nodes.push_back({h,h,h,Rock::granite,Rock::granite,1,1});
        }
        return l;
    }

    // Integrate positive part of a*x+b*z+c by taking the antiderivative
    // once along each dimension. No use of the chart's triangulation.
    static double positive(double a,double b,double c) {
        a=std::abs(a);b=std::abs(b);
        if(b>a)std::swap(a,b);
        auto cube=[](double x){x=std::max(0.,x);return x*x*x;};
        auto square=[](double x){x=std::max(0.,x);return x*x;};
        if(b==0.)return 2*(square(c+2*a)-square(c-2*a))/a;
        return (cube(c+2*a+2*b)-cube(c-2*a+2*b)-cube(c+2*a-2*b)+cube(c-2*a-2*b))/(6*a*b);
    }
    double excess(double threshold) const {
        // max(v,-v/2) has disjoint positive lobes. Reflect u for the
        // lower envelope, which has the opposite sign after reflection.
        double c=lower?-offset:offset;
        return positive(normal.x,normal.z,c-threshold)
             + positive(.5*normal.x,.5*normal.z,-.5*c-threshold);
    }
    double total() const {return 16*7+(lower?-1:1)*excess(0);}
    double above(double bed) const {
        if(!lower)return bed>=1?excess(bed-1):16*(1-bed)+excess(0);
        if(bed>=1)return 0;
        return 16*(1-bed)-excess(0)+excess(1-bed);
    }
};

// A closed surface includes the folded top edge in its perimeter walls.
// Require paired, oppositely wound edges as well as the right signed volume.
void closed(const Strata &s,double expected) {
    using Point=std::array<long long,3>;
    auto key=[](Vec p)->Point {
        return {std::llround(1.e9*p.x),std::llround(1.e9*p.y),std::llround(1.e9*p.z)};
    };
    std::map<std::pair<Point,Point>,int> edges;
    double volume=0;
    for(auto &f:s.surface(true)) {
        auto [a,b,c]=f.triangle;
        check(length(cross(b-a,c-a))>0.);
        volume+=dot(a,cross(b,c))/6;
        for(auto [p,q]:{std::pair{a,b},std::pair{b,c},std::pair{c,a}})
            check(++edges[{key(p),key(q)}]==1);
    }
    for(auto &[edge,count]:edges)check(edges.contains({edge.second,edge.first}));
    near(volume,expected);
}

void compare(PlanePair p) {
    Strata s(p.chart());
    closed(s,p.total());
    auto ledger=s.retained();
    near(ledger[unsigned(Rock::granite)].volume,p.total()-p.above(0));
    near(ledger[unsigned(Rock::shale)].volume,p.above(0)-p.above(1));
    near(ledger[unsigned(Rock::limestone)].volume,p.above(1)-p.above(1.5));
    near(ledger[unsigned(Rock::sandstone)].volume,p.above(1.5));
    for(auto &f:s.surface()) {
        auto [a,b,c]=f.triangle;
        check(f.part==Strata::floor && cross(b-a,c-a).y>0);
        Vec centre=(a+b+c)*(1./3);
        near(centre.y,p.height(centre.x,centre.z));
    }
    auto probe=[&](double x,double z) {
        double h=p.height(x,z);
        auto c=s.column(x,z).value();
        near(c.ground,h);near(c.soffit,h);near(c.crest,h);
        near(s.first({x,7,z},{0,-1,0},16).value().metres,7-h);
        near(s.first({x,-5,z},{0,1,0},16).value().metres,h+5);
        check(s.sample({x,h+1.e-6,z})==Rock::air);
        check(Geology::solid(s.sample({x,h-1.e-6,z})));
    };
    for(int i=-4;i<4;++i)for(int j=-4;j<4;++j)probe(i*.5,j*.5);
    Vec n=p.normal,crease=n*(-p.offset);
    for(int i=-8;i<=8;++i)probe(crease.x-n.z*i/8.,crease.z+n.x*i/8.);

    // Travel parallel to the tilted beds. Each ray crosses both branches,
    // with an inside start for the upper envelope. Select the farther hit
    // separately to detect a buried plane mistaken for an exterior face.
    for(double sign:{1.,-1.}) {
        Vec d{n.x,dip(n.x,n.z),n.z};
        Vec eye=crease+Vec{0,1+dip(crease.x,crease.z)+(p.lower?-.125:.125),0}-d*sign;
        double left=p.lower?.125:.25,right=p.lower?.25:.125;
        double first=(1-(sign>0?left:right))*length(d);
        double second=(1+(sign>0?right:left))*length(d);
        auto pick=s.first(eye,d*sign,2).value();
        near(pick.metres,first);
        check(pick.face.rock==(p.lower?Rock::shale:Rock::limestone));
        check(!s.first(eye,d*sign,first-1.e-6));
        auto beyond=[&](Vec v){return sign*p.u(v.x,v.z)>0;};
        near(s.first(eye,d*sign,2,beyond).value().metres,second);
    }
}

void seam() {
    PlanePair p{{1,0,0},.25,false};
    auto a=p.chart(-2,0),b=p.chart(0,2);
    b.owner++;
    // The shared edit crosses the break at x=-.25 and the inclined
    // interface at y=1+dip. Each side owns only half the incident fan.
    for(auto l:{&a,&b})l->beds={{-6,Rock::granite},{1,Rock::shale}};
    Strata lowZ(a),highZ(b);
    constexpr double depth=.75;
    auto cut=[](Strata &s,unsigned knot) {
        auto before=s.revision();
        check(s.dig(before,knot,Strata::floor,depth));
        check(!s.dig(before,knot,Strata::floor,depth));
        check(!s.dig(s.revision(),knot,Strata::top,depth));
        check(s.cuts().size()==1);
    };
    cut(lowZ,12);cut(highZ,2);
    auto editHeight=[&](double x,double z) {
        double hat=std::max(0.,1-std::max({std::abs(x),std::abs(z),std::abs(x-z)}));
        return p.height(x,z)-depth*hat;
    };
    for(int i=-16;i<=16;++i) {
        double x=i/16.;
        for(auto s:{&lowZ,&highZ}) {
            double z=s==&lowZ?-.25:.25;
            near(s->column(x,z).value().ground,editHeight(x,z));
            near(s->first({x,4,0},{0,-1,0},8).value().metres,4-editHeight(x,0));
        }
    }
    check(!lowZ.column(0,0) && highZ.column(0,0));
    // At a fixed x the removed depth has two linear ramps and a plateau
    // of width |x|. Below the interface this leaves two small triangles
    // and a rectangle. Simpson integration is exact on each quadratic
    // between the two zeros, the ridge line and the central knot.
    auto area=[&](double x) {
        double q=std::max(0.,depth*(1-std::abs(x))-std::max(x+.25,-.5*(x+.25)));
        return q*(std::abs(x)+q/depth);
    };
    auto exact=[&](double u,double v){return (v-u)*(area(u)+4*area((u+v)/2)+area(v))/6;};
    double granite=exact(-.7,-.25)+exact(-.25,0)+exact(0,2./7);
    auto stock=[&](Rock r){return lowZ.stock()[unsigned(r)].volume+highZ.stock()[unsigned(r)].volume;};
    near(stock(Rock::granite),granite);
    near(stock(Rock::shale),depth-granite);
    for(auto s:{&lowZ,&highZ}) {
        auto &l=s==&lowZ?a:b;
        auto initial=Strata(l).retained();
        near(Strata::total(s->stock()).volume,depth/2);
        closed(*s,Strata::total(initial).volume-depth/2);
        auto bytes=s->checkpoint();
        auto replay=Strata::restore(l,bytes);
        check(replay.checkpoint()==bytes);
        auto retained=replay.retained();
        for(unsigned i=1;i<initial.size();++i) {
            near(replay.stock()[i].volume,s->stock()[i].volume);
            near(retained[i].volume+replay.stock()[i].volume,initial[i].volume);
            near(retained[i].mass+replay.stock()[i].mass,initial[i].mass);
        }
        check(replay.replace(replay.revision()));
        near(Strata::total(replay.stock()).volume,0.);
        closed(replay,Strata::total(initial).volume);
        auto other=l;
        other.folds.front().delta+=.125;
        reject([&]{Strata::restore(other,bytes);});
        other=l;
        other.lowerEnvelope=true;
        reject([&]{Strata::restore(other,bytes);});
    }
}

void extrema() {
    // Two adjacent cuts overlap at x=-.5. No original knot reaches the
    // base, yet one more cut would collapse the buried crease exactly.
    auto l=PlanePair{{1,0,0},.25,false}.chart();
    l.bottom=-1.5;
    for(auto &k:l.nodes)k.ground=k.soffit=k.crest=0;
    for(auto &f:l.folds)f.delta=std::copysign(2.5,f.delta);
    Strata s(l);
    check(!s.pocket(0,0));
    auto before=s.revision();
    check(s.dig(before,12,Strata::floor,.25));
    check(s.journal().affects(before,l.owner,{Channel::geometry},
                              Box{{-.51,-1.37,-.01},{-.49,-1.36,.01}}));
    check(s.dig(s.revision(),11,Strata::floor,.125));
    near(s.column(-.5,0)->ground,-1.4375);
    auto bytes=s.checkpoint();
    check(!s.dig(s.revision(),12,Strata::floor,.125));
    check(s.checkpoint()==bytes);
    near(Strata::total(s.stock()).volume,.375);
    auto replay=Strata::restore(l,bytes);
    near(replay.column(-.5,0)->ground,-1.4375);
    check(replay.replace(replay.revision()));
    near(replay.column(-.5,0)->ground,-1.375);
    near(Strata::total(replay.stock()).volume,.25);

    l.lowerEnvelope=true;
    Strata ridge(l);
    near(ridge.bounds().hi.y,1.25);
    near(ridge.first({-.5,2,0},{0,-1,0},3).value().metres,.75);
}

void malformed() {
    auto l=PlanePair{{1,0,0},.25,false}.chart();
    auto invalid=[&](auto alter) {
        auto copy=l;
        alter(copy);
        reject([&]{Strata trial(copy);});
    };
    invalid([](auto &c){c.folds.back().knot=unsigned(c.nodes.size());});
    invalid([](auto &c){c.folds[0]=c.folds[1];});
    invalid([](auto &c){std::swap(c.folds[0],c.folds[1]);});
    invalid([](auto &c){c.folds[0].delta=0;});
    invalid([](auto &c){c.folds[0].delta=std::numeric_limits<double>::infinity();});
    invalid([](auto &c){c.folds[0].delta=std::numeric_limits<double>::quiet_NaN();});
    invalid([](auto &c){c.joinedFloor=false;});
    invalid([](auto &c){c.folds.clear();c.lowerEnvelope=true;});
    invalid([](auto &c){c.warp.x=c.warp.z=c.warp.width=1;c.warp.positions={-.75};});
    invalid([](auto &c){c.folds[0].delta=30;c.folds[1].delta=-30;});
}
} // namespace

int main() {
    malformed();
    extrema();
    seam();
    for(double angle:{-45.,0.,15.,22.5,30.,45.,67.5,90.}) {
        double a=angle*std::numbers::pi/180;
        // Exact axial and diagonal ties exercise missing (zero) deltas.
        Vec n{angle==90?0.:std::cos(a),0,std::sin(a)};
        if(std::abs(angle)==45.)n.z=std::copysign(n.x,angle);
        for(double offset:{0.,.125,.375,.75})
            for(bool lower:{false,true})compare({n,offset,lower});
    }
}
