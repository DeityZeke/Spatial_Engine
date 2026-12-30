#include "basin_site.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("strata space at "+std::to_string(at.line()));
}
void near(double actual,double expected,std::source_location at=std::source_location::current()) {
    check(std::abs(actual-expected)<1.e-9,at);
}
// Independent integrated Strata ledger and point sampler.
void verify(const Strata &s) {
    const auto &l=s.layout();
    Box b{{l.x.front(),l.bottom,l.z.front()},{l.x.back(),6,l.z.back()}};
    auto r=measureSpace(s,b);
    auto ledger=s.retained();
    check(r.known());
    for(unsigned i=1;i<ledger.size();++i)near(r.occupied(i).value(),ledger[i].volume);
    near(*r.capacity(),volume(b)-Strata::total(ledger).volume);
    for(auto &solid:r.solids) {
        Vec centre{};
        for(auto &face:solid.poly.faces)centre=centre+face.centre();
        check(unsigned(s.sample(centre*(1./solid.poly.faces.size())))==solid.material);
    }
    SpaceGraph graph({&r,1});
    check(graph.known() && !graph.walls.empty());
    for(auto &wall:graph.walls) {
        auto c=wall.face.centre(),d=wall.face.normal*1.e-6;
        check(s.sample(c+d)==Rock::air && unsigned(s.sample(c-d))==wall.material);
    }
}
void layers() {
    Strata::Layout l;
    l.x=l.z={-2,-1,0,1,2};
    l.bottom=-4;
    l.beds={{-4,Rock::granite},{-.25,Rock::clay},{1.625,Rock::limestone},{2.75,Rock::sandstone}};
    l.dipX=.25;l.dipZ=-.125;
    for(double z:l.z)for(double x:l.x) {
        bool roof=std::max(std::abs(x),std::abs(z))<=1;
        l.nodes.push_back({0.,roof?2.:0.,roof?3.:0.,Rock::clay,Rock::limestone,1,1});
    }
    Strata s(l);
    verify(s);
    auto inner=measureSpace(s,{{-1,-1,-1},{1,4,1}});
    SpaceGraph graph({&inner,1});
    check(graph.known() && graph.components==2);
    check(!graph.path({0,1,0},{0,3.5,0}).value().connected);
    near(*inner.occupied(),8);
    for(int i=0;i<=40;++i) {
        double y=i/8.-1;
        near(*inner.capacity(y),4*(std::clamp(y,0.,2.)+std::max(0.,y-3)));
    }
    check(s.dig(s.revision(),12,Strata::floor,.25));
    verify(s);
    auto after=measureSpace(s,inner.region);
    check(after.stamp!=inner.stamp);
    near(*after.capacity()-*inner.capacity(),.25);
    for(auto &k:l.nodes)k.soffit=k.ground; // solid all the way to crest
    verify(Strata(l));
    l.warp={1,1,3,{-1.25,0.,1.125,-.75,.25,1.,-1.,-.25,.875},true};
    verify(Strata(l));
    l.beds.clear();
    l.dipX=l.dipZ=0.;
    for(unsigned i=0;i<l.nodes.size();++i)
        if(i%2)l.nodes[i].base=Rock::granite;
    verify(Strata(l));
}
void folded() {
    for(bool lower:{true,false}) {
        Strata::Layout l;
        l.x=l.z={-2,-1,0,1,2};
        l.bottom=-4;
        l.openZ=2;l.joinedFloor=true;l.lowerEnvelope=lower;
        l.beds={{-4,Rock::granite},{.75,Rock::clay}};
        l.dipX=.125;l.dipZ=-.125;
        for(double z:l.z)for(double x:l.x) {
            double d=.25+x+.5*z,h=1.+(x-z)*.125+(lower?-1.:1.)*std::abs(d);
            l.folds.push_back({unsigned(l.nodes.size()),2*d});
            l.nodes.push_back({h,h,h,Rock::clay,Rock::clay,1,1});
        }
        verify(Strata(l));
    }
}
void bore() {
    using namespace formations;
    BasinSite site(Geology{});
    // One measurement per owner, both intersecting the adjustable web.
    Box a{{-98,-1,669},{-94,7,672}},b{{-98,-1,672},{-94,7,675}};
    check(site.space({a.lo,b.hi}).status==SpaceStatus::unsupported);
    auto read=[&]{return std::array{site.space(a),site.space(b)};};
    auto prior=read();
    Vec p{-97.5,.125,671.75},q{-94.5,.125,672.25};
    check(!SpaceGraph(prior).path(p,q).value().connected);
    for(int lip:{0,2,3,4}) {
        check(site.excavate(site.generation(),BasinCut{10,14,lip,3,true}));
        auto r=read();
        SpaceGraph graph(r);
        auto path=graph.path(p,q).value();
        check(path.connected);
        near(path.spill,std::max(p.y,site.passage.spillHeight()));
        near(*r[0].capacity()+*r[1].capacity()-*prior[0].capacity()-*prior[1].capacity(),
             site.receipt().volume);
        for(double y=0;y<=6;y+=.25) {
            double v=0;
            for(unsigned i=0;i<2;++i)v+=*r[i].capacity(y)-*prior[i].capacity(y);
            near(v,site.passage.cutVolumeBelow(y));
        }
        std::array stale{prior[0],r[1]};
        check(SpaceGraph(stale).status==SpaceStatus::invalid);
        check(site.toggle(p,{}));
        check(!SpaceGraph(read()).path(p,q).value().connected);
    }
}
void bounds() {
    Strata::Layout l;
    l.bottom=-1;
    for(int i=0;i<=70;++i)l.x.push_back(i);
    l.z=l.x;
    l.nodes.resize(71*71,{0,0,0,Rock::granite,Rock::granite,1,1});
    Strata s(l);
    auto r=measureSpace(s,{{0,-1,0},{70,1,70}});
    check(r.status==SpaceStatus::limit && r.solids.empty() && r.free.empty() && !r.capacity());
    for(double x:{0.,-1.,std::numeric_limits<double>::quiet_NaN()})
        check(measureSpace(s,{{0,0,0},{x,1,1}}).status==SpaceStatus::invalid);
    check(measureSpace(s,{{-1,0,0},{1,1,1}}).status==SpaceStatus::unavailable);
}
}
int main() {layers();folded();bore();bounds();}
