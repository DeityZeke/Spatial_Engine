#include "space_query.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("space graph at "+std::to_string(at.line()));
}
void near(std::optional<double> actual,double expected,std::source_location at=std::source_location::current()) {
    check(actual && std::abs(*actual-expected)<1.e-12,at);
}
SpaceRegion empty(Box box) {
    return {box,{7,2,8},SpaceStatus::known,{ConvexSpace::box(box)},{}};
}
SpaceRegion ramp(double x,bool reverse) {
    auto r=empty({{x,0,0},{x+1,1,1}});
    r.solids.push_back({r.free.front(),reverse?7u:0u});
    Vec n{0,1,reverse?1.:-1.},p{0,0,reverse?1.:0.};
    check(r.free.front().clip(n*(-1),p));
    check(r.solids.front().poly.clip(n,p));
    return r;
}
void crossingRamps() {
    // Above y=z on the left, above y=1-z on the right. At the
    // interface the shared width is max(0, 2y-1).
    std::array supports{ramp(0,false),ramp(1,true)};
    SpaceGraph graph(supports);
    check(graph.known() && graph.components==1 && graph.links.size()==1);
    near(graph.links[0].sill,.5);
    near(graph.links[0].top,1);
    near(graph.links[0].opening.normal.x,1);
    near(graph.links[0].opening.centre().y,5./6.);
    near(graph.aperture(0,1),.25);
    for(int i=0;i<=16;++i) {
        double h=i/16.,d=std::max(0.,h-.5);
        near(graph.aperture(0,1,h),d*d);
        near(graph.aperture(1,0,h),d*d);
        for(auto &s:supports)near(s.capacity(h),h*h/2);
    }
    check(graph.walls.size()==4);
    for(auto &wall:graph.walls) {
        const auto &face=wall.face;
        if(face.normal.x) {
            near(face.area(),.25);
            near(face.normal.x,wall.material?-1.:1.);
        } else {
            near(face.area(),std::sqrt(2.));
            near(face.normal.y,1/std::sqrt(2.));
            near(face.normal.z,(wall.material?1.:-1.)/std::sqrt(2.));
        }
    }
    Vec left{.25,.25,.125},right{1.75,.25,.875};
    near(graph.path(left,right).value().spill,.5);
    near(graph.path(right,left).value().spill,.5);
    near(graph.path(left,{1.5,.875,.5}).value().spill,.875);
    check(!graph.path(left,{.5,.25,.25})); // lies on the rock
    check(!graph.path(left,{.5,.25,.5}));
    check(!graph.path(left,{-1,.25,.5}));
    near(supports[0].occupied(0),.5);
    near(supports[0].occupied(7),0);
    near(supports[0].occupied(),.5);
}
void membrane() {
    // A single finest-pitch solid separates two free parts of one
    // support, despite 99.9% free volume.
    double x=.5+pitch;
    std::array cells{empty({{0,0,0},{1,1,1}})};
    auto &cell=cells[0];
    cell.free={ConvexSpace::box({{0,0,0},{.5,1,1}}),ConvexSpace::box({{x,0,0},{1,1,1}})};
    cell.solids={{ConvexSpace::box({{.5,0,0},{x,1,1}}),3}};
    Vec from{.2,.2,.2},to{.8,.2,.2};
    {
        SpaceGraph shut(cells);
        check(shut.components==2 && shut.links.empty() && shut.walls.size()==2);
        auto path=shut.path(from,to).value();
        check(!path.connected && std::isinf(path.spill) && path.spill>0);
        near(cell.occupied(),pitch);
        near(cell.capacity(),1-pitch);
    }
    cell.solids[0].poly=ConvexSpace::box({{.5,0,0},{x,.75,1}});
    cell.free.push_back(ConvexSpace::box({{.5,.75,0},{x,1,1}}));
    SpaceGraph open(cells);
    check(open.components==1 && open.links.size()==2 && open.walls.size()==3);
    near(open.path(from,to).value().spill,.75);
    near(cell.capacity(.875),.875-.75*pitch);
}
void contact() {
    std::array cells{empty({{0,0,0},{1,1,1}}),empty({{0,1,0},{1,2,.5}}),
                     empty({{0,1,.5},{1,2,1}}),empty({{1,0,1},{2,1,2}})};
    SpaceGraph graph(cells);
    check(graph.components==2 && graph.links.size()==3);
    near(graph.aperture(0,1,1),0);
    near(graph.aperture(0,1,1+pitch),.5);
    near(graph.aperture(0,2),.5);
    near(graph.aperture(1,2,1.5),.5);
    near(graph.aperture(2,3),0); // corner
    near(graph.aperture(0,3),0); // edge
    Vec a{.25,.25,.25};
    near(graph.path(a,{.5,1,.5}).value().spill,1); // shared T junction
    check(!graph.path(a,{1,.5,1})); // disconnected choices at one seed
    check(!graph.aperture(0,0) && !graph.aperture(1,4));
}
void failures() {
    auto a=empty({{0,0,0},{1,1,1}}),b=empty({{1,0,0},{2,1,1}});
    auto reject=[&](SpaceRegion other,SpaceStatus status) {
        std::array cells{a,other};
        SpaceGraph graph(cells);
        check(graph.status==status && !graph.aperture(0,1) && !graph.path({},{1,1,1}));
        check(graph.nodes.empty() && graph.walls.empty() && graph.links.empty());
    };
    for(auto status:{SpaceStatus::unavailable,SpaceStatus::unsupported,SpaceStatus::limit}) {
        auto other=b;
        other.status=status;
        check(!other.capacity() && !other.occupied());
        reject(other,status);
    }
    reject(a,SpaceStatus::invalid);
    reject(empty({{1-pitch,0,0},{2,1,1}}),SpaceStatus::invalid);
    auto other=b;
    other.free.clear();
    reject(other,SpaceStatus::invalid);
    ++b.stamp.edits;
    reject(b,SpaceStatus::invalid);
    --b.stamp.edits;
    ++b.stamp.geometry;
    reject(b,SpaceStatus::invalid);
    ++b.stamp.owner;
    std::array distinct{a,b};
    SpaceGraph graph(distinct);
    check(graph.known() && graph.components==1);
    double nan=std::numeric_limits<double>::quiet_NaN();
    check(!a.capacity(nan) && !graph.aperture(0,1,nan) && !graph.path({},{nan,0,0}));
    check(SpaceGraph(std::vector<SpaceRegion>(65537)).status==SpaceStatus::limit);
}
void detour() {
    // A tall ridge across the whole surveyed square. The shorter path
    // goes over its crest. The single lower saddle is far to one side.
    constexpr int n=64;
    std::vector<SpaceRegion> tiles;
    for(int z=0;z<n;++z)for(int x=0;x<n;++x) {
        double h=x==n/2?(z==2?.375:.875):0.;
        Vec p{double(x),0,double(z)};
        auto cell=empty({p,p+Vec{1,1,1}});
        if(h) {
            cell.free[0]=ConvexSpace::box({p+Vec{0,h,0},p+Vec{1,1,1}});
            cell.solids.push_back({ConvexSpace::box({p,p+Vec{1,h,1}}),1});
        }
        tiles.push_back(std::move(cell));
    }
    Vec a{.5,.125,63.5},b{63.5,.125,63.5};
    for(int i=0;i<2;++i) {
        if(i)std::reverse(tiles.begin(),tiles.end());
        SpaceGraph graph(tiles);
        check(graph.components==1 && graph.links.size()==2*n*(n-1));
        near(graph.path(a,b).value().spill,.375);
        near(graph.path(b,a).value().spill,.375);
    }
}
} // namespace

int main() {
    crossingRamps();
    membrane();
    contact();
    failures();
    detour();
}
