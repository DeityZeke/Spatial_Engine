#include "shape_profiles.hpp"
#include "stack_fit.hpp"
#include <source_location>
#include <string>

namespace {
using namespace stack_fit;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("stack check at line "+std::to_string(loc.line()));
}
void near(double a,double b) {check(std::abs(a-b)<1.e-9);}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}

// Verify each octant's actual interior, including the footprint of
// every horizontal cap. A matching volume alone cannot detect a hole.
void split(const Store &s,unsigned index,double x,double z) {
    auto c=s.columns[index];
    for(unsigned j=0;j<c.count;++j) {
        Vec origin{x,(j+c.full)*s.side,z};
        auto parent=s.layer(c,j);
        std::array<std::vector<Triangle>,8> children;
        double sum=0;
        subdivide(parent,origin,s.side,[&](unsigned i,Vec o,Triangle f) {
            for(Vec v:{f.a,f.b,f.c})for(int k=0;k<3;++k)
                check(v[k]>=o[k]-1.e-12 && v[k]<=o[k]+.5*s.side+1.e-12);
            children[i].push_back(f);
            sum+=volume(f,o.y);
        });
        for(auto f:parent)sum-=volume(f,origin.y);
        near(sum,0.);
        for(unsigned k=0;k<8;++k) {
            Vec o=origin+Vec{double(k&1),double((k>>1)&1),double(k>>2)}*(s.side*.5);
            for(unsigned a=0;a<5;++a)for(unsigned b=0;b<5;++b) {
                double u=o.x+.1*a*s.side,v=o.z+.1*b*s.side;
                near(roof(children[k],o.y,u,v),std::clamp(s.height(index,u,v),o.y,o.y+s.side*.5));
            }
        }
    }
}

void profilesAndHoles() {
    for(unsigned mask=0;mask<16;++mask)for(bool flip:{false,true})for(double bend:{-1.,0.,1.}) {
        profiles::Profile p(mask,flip,4,bend);
        std::vector<Triangle> source;
        p.surface([&](Triangle f) {
            for(auto v:{&f.a,&f.b,&f.c})v->y*=4.;
            source.push_back(f);
        });
        Store s(1.);
        s.append(source);
        // Exact for a piecewise linear ramp with four equal steps,
        // after weighting the bend by each non-flat triangle's area.
        profiles::Corners h{};
        for(unsigned k=0;k<4;++k)h[k]=double((mask>>k)&1);
        double mean=profiles::mean(h,flip);
        if(flip){std::swap(h[0],h[1]);std::swap(h[2],h[3]);}
        for(unsigned k:{1,2})
            if(h[0]!=h[3] || h[k]!=h[0])mean+=bend*(1.-1./16.)/12.;
        near(s.inventory(),4.*mean);
        for(unsigned a=0;a<=12;++a)for(unsigned b=0;b<=12;++b) {
            double x=a/12.,z=b/12.;
            double y=4.*p.height(x,z);
            near(s.height(0,x,z),y);
            for(unsigned k=0;k<=64;++k) {
                double h=k*.0625;
                if(std::abs(y-h)>1.e-9)check(s.occupied(0,{x,h,z})==(h<y));
            }
        }
        split(s,0,0,0);
    }
    // Four identical nominal slopes in four stacked cubes would put
    // rock at y=3.125 but air at y=.875 for x=.25. The accepted linear
    // ramp rises to y=1 there. Only the clipped pieces reproduce it.
    Store ramp(1.);
    std::vector<Triangle> faces;
    profiles::Profile(10,false).surface([&](Triangle t) {
        for(auto p:{&t.a,&t.b,&t.c})p->y*=4;
        faces.push_back(t);
    });
    ramp.append(faces);
    check(ramp.columns[0].count==4 && ramp.occupied(0,{.25,.875,.5}));
    check(!ramp.occupied(0,{.25,1.,.5}) && !ramp.occupied(0,{.25,3.125,.5}));
}

void edited() {
    Strata::Layout l;
    l.x=l.z={0,1,2,3,4};
    l.joinedFloor=true;l.openZ=1;
    l.bottom=0;l.beds={{0,spatial::Rock::sandstone}};
    for(double z:l.z)for(double x:l.x) {
        double a=3.+2*x+.25*z,b=8.-1.5*x-.5*z,h=std::max(a,b);
        if(a!=b)l.folds.push_back({unsigned(l.nodes.size()),a-b});
        l.nodes.push_back({h,h,h,spatial::Rock::sandstone,spatial::Rock::sandstone});
    }
    Strata s(l);
    auto initial=Strata::total(s.retained()).volume;
    auto verify=[&] {
        Store fit(1.);
        for(unsigned j=0;j<4;++j)for(unsigned i=0;i<4;++i) {
            unsigned k=i+4*j;
            project(s,fit,i,j);
            split(fit,k,i,j);
            for(unsigned n=0;n<=32;++n) {
                double t=n/32.;
                if(i)near(fit.height(k-1,i,j+t),fit.height(k,i,j+t));
                if(j)near(fit.height(k-4,i+t,j),fit.height(k,i+t,j));
                auto hit=s.first({i+.215,16,j+t},{0,-1,0},18.);
                check(hit.has_value());
                near(16.-hit->metres,fit.height(k,i+.215,j+t));
            }
        }
        near(fit.inventory(),Strata::total(s.retained()).volume);
        near(fit.inventory()+Strata::total(s.stock()).volume,initial);
        Store one(1.);
        project(s,one,1,1);
        near(one.height(0,1.5,1.5),fit.height(5,1.5,1.5));
    };
    verify();
    check(s.dig(s.revision(),6,Strata::floor,1.125));
    verify();
    s=Strata::restore(l,s.checkpoint());
    verify();
    check(s.replace(s.revision()));
    verify();
    reject([&]{Store v(.5);project(s,v,1,1);});
    reject([&]{Store v(1.);project(s,v,4,1);});
    l.beds.push_back({1.,spatial::Rock::sandstone});
    Strata layered(l);
    reject([&]{Store v(1.);project(layered,v,1,1);});
}
}
int main() {
    reject([]{Store s(0.);});
    reject([]{Store s(1.);s.append({});});
    reject([]{
        Store s(1.);
        Triangle high{{0,0,0},{0,0,1},{1,65536.,0}};
        s.append({&high,1});
    });
    profilesAndHoles();
    edited();
}
