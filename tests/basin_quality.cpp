#include "../examples/basin_site.hpp"
#include <iostream>
#include <map>
#include <source_location>

namespace {
using namespace spatial;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("basin quality at "+std::to_string(at.line()));
}

// These incidence and thickness criteria apply only to the unedited
// wash recipe. A deliberately thin slab in another chart is meaningful.
struct Stats {
    unsigned smallGap{},smallCap{},mixed{};
    double gap=1.e6,cap=1.e6;
    void observe(const Strata &s) {
        auto &nodes=s.layout().nodes;
        for(auto &k:nodes)if(k.ground<k.soffit && k.soffit<k.crest) {
            double g=k.soffit-k.ground,t=k.crest-k.soffit;
            smallGap+=g<.25;
            smallCap+=t<.25;
            gap=std::min(gap,g);
            cap=std::min(cap,t);
        }
        // A spurious slit can arise by joining a cap-only station
        // to a gap-only station across a triangle's long diagonal.
        for(auto &f:s.surface())if(f.part==Strata::ceiling) {
            bool supported=false;
            for(auto i:f.knots) {
                auto &k=nodes[i];
                supported|=k.ground<k.soffit && k.soffit<k.crest;
            }
            mixed+=!supported;
        }
    }
};

// Independently close each side for accounting. Check one cyclic
// neighbourhood per position, including the corners of both mouths.
void topology(const Strata &s) {
    using Key=std::array<double,3>;
    auto key=[](Vec p){return Key{p.x,p.y,p.z};};
    std::map<Key,std::map<Key,Key>> links;
    Vec origin=s.bounds().lo;
    double volume=0.;
    for(auto &f:s.surface(true)) {
        auto [a,b,c]=f.triangle;
        check(length(cross(b-a,c-a))>0.);
        check(links[key(a)].emplace(key(b),key(c)).second);
        check(links[key(b)].emplace(key(c),key(a)).second);
        check(links[key(c)].emplace(key(a),key(b)).second);
        volume+=dot(a-origin,cross(b-origin,c-origin))/6.;
    }
    for(auto &[centre,fan]:links) {
        auto first=fan.begin()->first,v=first;
        size_t remaining=fan.size();
        do {
            check(remaining>0 && fan.contains(v));
            --remaining;
            v=fan.at(v);
        } while(v!=first);
        check(!remaining);
    }
    check(std::abs(volume-Strata::total(s.retained()).volume)<1.e-6);
}

void skylight(const Strata &b) {
    // Probe the actual through-cut across the sloping throat. Local
    // coordinates here use eighths of a metre and avoid raster ties.
    for(int z=-27;z<=27;++z)for(int x=-21;x<=21;++x) {
        bool open=std::abs(x)<=16 && std::abs(z)<=20 && std::abs(x-z)<=24;
        auto c=b.column(-95.5+x*.125,684+z*.125);
        check(c && c->roof()!=open);
        if(std::abs(x)<16 && std::abs(z)<20 && std::abs(x-z)<24)
            check(!b.first({-95.5+x*.125,-6.,684+z*.125},{0,1,0},32.));
    }
}

void seam(const formations::BasinSite &site) {
    auto &a=site.regions[0],&b=site.regions[1];
    auto &axis=b.layout().x;
    double z=b.layout().z.front();
    check(z==672 && a.layout().z.back()==z && a.layout().x==axis);
    // Probe interior points of every shared edge. At the join itself
    // only B owns material. Both neighbouring faces must approach the
    // same height, including the underside and the exposed crest.
    constexpr double eps=1.e-8;
    for(size_t i=1;i<axis.size();++i)for(double t:{.125,.5,.875}) {
        double x=std::lerp(axis[i-1],axis[i],t);
        auto left=a.column(x,z-eps).value();
        auto right=b.column(x,z+eps).value();
        auto line=b.column(x,z).value();
        check(!a.column(x,z));
        for(auto q:{left,right}) {
            check(std::abs(q.ground-line.ground)<1.e-6);
            check(std::abs(q.soffit-line.soffit)<1.e-6);
            check(std::abs(q.crest-line.crest)<1.e-6);
        }
        for(double y:{line.ground-.001,line.ground+.001,line.soffit-.001,
                      line.soffit+.001,line.crest-.001,line.crest+.001}) {
            check(a.sample({x,y,z})==Rock::unknown);
            auto owner=b.sample({x,y,z});
            check(owner!=Rock::unknown && owner==a.sample({x,y,z-eps}) &&
                  owner==b.sample({x,y,z+eps}));
        }
    }
    // Neither accounting cap may stop a ray across the join.
    for(int x=-2;x<=2;++x)for(double sign:{-1.,1.}) {
        Vec eye{-96.+x,-7.,z-18.*sign},d{0,0,sign};
        check(!a.first(eye,d,36.) && !b.first(eye,d,36.));
    }
}
void capacities() {
    // Two isolated pits in a flat field. Every regular interior node
    // has six incident half-square triangles. Each pit is a pyramid
    // with base area 3 m2. Filling the first cannot count the second.
    Strata::Layout l;
    l.bottom=-8;
    l.x={0,1,2,3,4,5,6};l.z={0,1,2,3,4};
    for(auto z:l.z)for(auto x:l.x) {
        double y=z==2?(x==2?-2.:x==4?-3.:0.):0.;
        l.nodes.push_back({y,y,y,Rock::sand,Rock::sand});
    }
    Strata flat(l);
    auto a=flat.pocket(2,2),b=flat.pocket(4,2);
    check(a && b && std::abs(a->volume-2.)<1.e-12 && std::abs(b->volume-3.)<1.e-12 && a->spill==0.);
    check(!flat.pocket(3,2) && !flat.pocket(.3,2));
    // +X,+Z has a diagonal to the edge. -X,+Z does not.
    l.nodes[2*7+2]={-1,-1,-1,Rock::sand,Rock::sand};
    l.nodes[3*7+1]=l.nodes[4*7]={-.5,-.5,-.5,Rock::sand,Rock::sand};
    check(Strata(l).pocket(2,2)->spill==0.);
    l.nodes[3*7+3]=l.nodes[4*7+4]={-.5,-.5,-.5,Rock::sand,Rock::sand};
    check(Strata(l).pocket(2,2)->spill==-.5);
    l.nodes[2*7+2].crest=2.;
    check(!Strata(l).pocket(2,2));
}

void fittedRidges(const Geology &g,const formations::BasinSite &site) {
    using namespace formations;
    const BasinSite old(g,BasinSite::Recipe::vault);
    check(site.fitted() && !old.fitted() && !old.legacy());
    check(old.regions[1].checkpoint()==site.regions[1].checkpoint());
    for(unsigned j:{0,1}) {
        // Pin the two GEO2c bedded signatures before local placement.
        auto bytes=old.regions[j].checkpoint();
        auto reader=records::openChecked(bytes);
        reader.get();reader.get();
        check(reader.get()==(j?0x5793e56fu:0x1da879feu));
    }
    auto &s=site.regions[0],&base=old.regions[0];
    auto &l=s.layout();
    check(l.x==base.layout().x && l.z==base.layout().z);
    // Unchanged positions along the rectangular join, including
    // fractional probes at slanted triangle edges and both ends.
    for(int k=0;k<=512;++k) {
        double t=k/512.;
        for(double x:{17.5,44.}) {
            double z=672+std::lerp(-33.5,-14.,t);
            check(s.column(-96+x,z)->height()==base.column(-96+x,z)->height());
        }
        for(double z:{-33.5,-14.}) {
            double x=-96+std::lerp(17.5,44.,t);
            check(s.column(x,672+z)->height()==base.column(x,672+z)->height());
        }
    }
    // Compare with the continuous recipe, not the projected normals.
    for(bool branch:{false,true})for(int line:{-1,0,1}) {
        double worst=0.,prior=0.;
        for(int j=branch?-848:-1024;j<=(branch?-496:-608);++j) {
            double z=j/32.,x=basin_detail::eastMesa.fracture(z,branch)+line*(branch?2.61:1.94);
            double expected=basin_detail::relief(x,z,false).ground;
            Vec p{x-96,28,z+672};
            auto q=s.first(p,{0,-1,0},40).value();
            double height=p.y-q.metres;
            check(std::abs(height-s.column(p.x,p.z)->ground)<1.e-9);
            worst=std::max(worst,std::abs(height-expected));
            prior=std::max(prior,std::abs(base.column(p.x,p.z)->ground-expected));
        }
        check(worst<.16 && worst<prior*.25);
    }
}

void tower(const Geology &g,const formations::BasinSite &site) {
    using Site=formations::BasinSite;
    const Site old(g,Site::Recipe::fitted);
    check(site.joined() && !old.joined() && old.fitted());
    check(old.regions[1].checkpoint()==site.regions[1].checkpoint());
    auto &a=site.regions[0],&base=old.regions[0];
    auto &l=a.layout();
    check(l.localFolds && !l.folds.empty() && l.nodes.size()==base.layout().nodes.size());
    unsigned nx=unsigned(l.x.size());
    for(unsigned i=0;i<l.nodes.size();++i) {
        auto &k=l.nodes[i],&b=base.layout().nodes[i];
        check(k.ground==b.ground && k.soffit==b.soffit && k.crest==b.crest);
        check(l.stationX(i)==base.layout().stationX(i));
        if(i%nx+1==nx || i+nx>=l.nodes.size())continue;
        double z=(l.z[i/nx]+l.z[i/nx+1])*.5;
        double x=(l.stationX(i)+l.stationX(i+1)+l.stationX(i+nx)+l.stationX(i+nx+1))*.25;
        if(l.foldCell(i)) {
            check(x> -87 && x< -79 && z>643 && z<652);
        } else {
            auto q=a.column(x,z).value(),r=base.column(x,z).value();
            check(q.ground==r.ground && q.soffit==r.soffit && q.crest==r.crest);
        }
    }
    // A cut on the zero-difference ring still moves both contributors.
    // A mismatched recipe must never reinterpret the station history.
    auto i=l.folds.front().knot-nx;
    check(!l.delta(i) && l.foldCell(i));
    auto copy=a;
    auto before=copy.retained();
    check(copy.dig(copy.revision(),i,Strata::floor));
    auto &q=copy.layout().nodes[i];
    check(q.ground==q.crest);
    auto after=copy.retained();
    for(unsigned j=1;j<after.size();++j)
        check(std::abs(before[j].volume-after[j].volume-copy.stock()[j].volume)<1.e-7);
    auto reject=[](auto op) {
        try{op();}catch(const std::invalid_argument &){return;}
        check(false);
    };
    reject([&]{Strata::restore(base.layout(),copy.checkpoint());});
    reject([&]{auto c=l;c.nodes[i].crest+=1.;Strata bad(std::move(c));});
    reject([&]{auto c=l;c.folds.front().knot=nx+2;Strata bad(std::move(c));});
    reject([&]{auto c=l;c.folds={{l.warp.z*nx+l.warp.x,1.}};Strata bad(std::move(c));});
    reject([&]{auto c=l;c.folds.clear();Strata bad(std::move(c));});
}

void centralRock(const formations::BasinSite &site) {
    // Renderer early exit assumes the two galleries are completely
    // embedded in this protected band. Each boundary is affine over
    // each triangle. Check all corners, including the chart edge.
    for(auto &s:site.regions) {
        auto &l=s.layout();
        for(auto x:{-108.,-84.})check(std::binary_search(l.x.begin(),l.x.end(),x));
        for(unsigned i=0;i<l.nodes.size();++i) {
            auto x=l.x[i%l.x.size()],z=l.z[i/l.x.size()];
            if(std::abs(x+96)>12 || std::abs(z-672)>3)continue;
            auto &k=l.nodes[i];
            check(k.crest>6. && (k.soffit<0. || k.ground==k.soffit));
            check(site.protectedKnot(unsigned(z>672),i) || z==672);
        }
    }
}
}

int main() {
    Geology g;
    formations::BasinSite site(g,formations::BasinSite::Recipe::joined);
    fittedRidges(g,site);
    tower(g,site);
    Stats old,fresh;
    for(unsigned i:{0,1}) {
        Strata control(formations::redBasin(g,i,true));
        // Raw chart signatures from the unmodified d100611 generator.
        auto bytes=control.checkpoint();
        auto r=records::openChecked(bytes);
        r.get();r.get();
        check(r.get()==(i?0x5f827366u:0xf3fba622u));
        old.observe(control);
        fresh.observe(site.regions[i]);
        topology(site.regions[i]);
    }
    check(old.smallGap==72 && old.smallCap==27 && old.mixed==43);
    check(!fresh.smallGap && !fresh.smallCap && !fresh.mixed);
    check(fresh.gap>1.2 && fresh.cap>=.375);
    skylight(site.regions[1]);
    seam(site);
    capacities();
    centralRock(site);
    centralRock(formations::BasinSite(g,true));
    std::cout<<"minimum active knot gap "<<fresh.gap<<" m, cap "<<fresh.cap<<" m\n";
}
