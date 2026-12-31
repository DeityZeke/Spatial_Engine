#include "basin_view.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using formations::BasinRead;
using formations::BasinSite;
using Bytes=save::Bytes;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("basin replay "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1.e-8,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)<tolerance)return;
    std::cerr<<" values "<<a<<", "<<b<<"\n";
    check(false,at);
}

// Reapply the incremental publication to a separate consumer.
struct Projection {
    std::vector<uint32_t> image;
    void publish(Terrain &t) {
        check(t.basin()!=nullptr);
        packBasin(t,[&](unsigned offset,auto words) {
            if(t.fullBasin)image.resize(t.basinWords.size());
            check(offset+words.size()<=image.size());
            std::copy(words.begin(),words.end(),image.begin()+offset);
        });
        check(image==t.basinWords);
        t.fullBasin=t.dirtyChips=t.dirtyProfile=false;
        t.dirtyBasin={};
    }
};

// Recover the common elevations directly from GEO1 at every shared
// station, then check both sides of each linear span and half-open owner.
void handoff(Terrain &t,Walker &w,bool returnTrip) {
    const auto &a=t.formation()->layout();
    const auto &b=t.basin()->regions[0].layout();
    check(a.z.back()==608 && b.z.front()==608);
    std::vector<double> bed;
    for(size_t i=0;i<a.x.size();++i) {
        double x=a.x[i],y=0;
        for(double dx:{-.5,.5})for(double dz:{-.5,.5})y+=.25*t.world().relief(x+dx,608+dz);
        bed.push_back(y);
        auto j=std::find(b.x.begin(),b.x.end(),x);
        check(j!=b.x.end());
        near(a.nodes[a.nodes.size()-a.x.size()+i].ground,y);
        near(b.nodes[j-b.x.begin()].ground,y);
    }
    for(size_t i=1;i<a.x.size();++i)for(double f:{0.,.25,.5,.75}) {
        double x=std::lerp(a.x[i-1],a.x[i],f),y=std::lerp(bed[i-1],bed[i],f);
        for(double z:{608.-1.e-7,608.,608.+1.e-7}) {
            check(Geology::solid(t.materialAt({x,y-.0001,z})));
            check(t.materialAt({x,y+.0001,z})==Rock::air);
        }
    }
    double y=t.formation()->column(-96,607.5)->height();
    w={{-96,y+2.4,607.5},0,0};
    t.follow=true;
    for(int direction:{1,-1}) {
        for(int i=0;i<10;++i) {
            auto old=w.eye;
            t.move(w,direction,0,0,.1);
            check(t.materialAt(w.eye)==Rock::air && t.materialAt((old+w.eye)*.5)==Rock::air);
        }
        near(w.eye.z,direction>0?608.5:607.5);
        if(!returnTrip)break;
    }
    t.follow=false;
}

void walk(const Terrain &t,Walker &w,int steps) {
    for(int i=0;i<steps;++i) {
        Vec prior=w.eye;
        t.move(w,1.,0.,0.,.1);
        check(t.materialAt(w.eye)==Rock::air && t.materialAt((prior+w.eye)*.5)==Rock::air);
    }
}
void levels(Terrain &t) {
    // Settle on both surfaces at the same address. The upper path
    // must never replace the connected air interval under the arch.
    t.follow=true;
    auto c=t.formation()->column(-96,569).value();
    check(c.roof());
    for(double y:{c.ground,c.crest}) {
        Walker w{{-96,y+1.5,569},0,0};
        for(int i=0;i<110;++i)t.move(w,0,0,0,0);
        near(w.eye.y,y+2.4);
        check(t.materialAt(w.eye)==Rock::air);
    }
    Walker lower{{-96,-7.65,670},0,0};
    walk(t,lower,40);
    near(lower.eye.z,674.);
    check(lower.eye.y< -5.);
    t.follow=false;
}

using Tri=std::array<unsigned,3>;
// Enumerate triangles by the diagonal of each source quad, independent
// of the provider's clipped faces and its choice of contact triangle.
void triangles(const Strata::Layout &l,auto visit) {
    unsigned nx=unsigned(l.x.size());
    for(unsigned k=0;k+nx+1<l.nodes.size();++k)if(k%nx!=nx-1) {
        if(l.reversed(k)) {
            visit(Tri{k,k+1,k+nx});
            visit(Tri{k+1,k+nx,k+nx+1});
        } else {
            visit(Tri{k,k+1,k+nx+1});
            visit(Tri{k,k+nx,k+nx+1});
        }
    }
}
Vec vertex(const Strata::Layout &l,unsigned k) {
    return {l.stationX(k),l.nodes[k].ground,l.z[k/l.x.size()]};
}
double area(const Strata::Layout &l,Tri p) {
    auto a=vertex(l,p[0]),b=vertex(l,p[1]),c=vertex(l,p[2]);
    return .5*std::abs(cross(b-a,c-a).y);
}
// The tower keeps the higher of two inclined planes. The selected
// vertex values alone overestimate the height across the joint.
void checkSlopes(const Terrain &t,bool report=false) {
    auto &s=t.basin()->regions[0];
    auto &l=s.layout();
    int jumps=0,warps=0;
    triangles(l,[&](Tri tri) {
        bool warp=false,positive=false,negative=false;
        Vec sum{};
        double left=0,right=0;
        for(auto k:tri) {
            auto v=vertex(l,k);
            double d=l.delta(k);
            positive|=d>0;negative|=d<0;
            warp|=v.x!=l.x[k%l.x.size()];
            sum=sum+v;
            left+=v.y+std::min(d,0.);
            right+=v.y-std::max(d,0.);
        }
        if(!warp && !(positive && negative))return;
        warps+=warp;jumps+=positive && negative;
        double y=std::max(left,right)/3.;
        if(positive && negative)check(y<sum.y/3.);
        double x=sum.x/3.,z=sum.z/3.;
        near(s.column(x,z)->height(),y);
        check(Geology::solid(t.materialAt({x,y-.0001,z})) && t.materialAt({x,y+.0001,z})==Rock::air);
    });
    check(warps>100 && jumps>10);
    if(report)std::cout<<" fitted triangles "<<warps<<" crossing triangles "<<jumps;
}

// A floor cut is an affine hat on each incident triangle. The same
// displacement moves both planes at a tower joint, preserving their
// intersection. Its integral is projected area times depth / 3.
Vec lower(Terrain &t,const Walker &w,int side) {
    auto q=t.target(w,Terrain::Picking::provider);
    check(q && q->shaped && q->region==side && q->shaped->face.part==Strata::floor);
    auto &s=side<0?*t.formation():t.basin()->regions[side];
    auto k=q->shaped->knot;
    auto p=vertex(s.layout(),k);
    p.y-=.25;
    check(Geology::solid(t.materialAt(p)));
    auto initial=Strata::total(s.stock()).volume;
    double areaSum=0;
    triangles(s.layout(),[&](Tri tri) {
        if(std::find(tri.begin(),tri.end(),k)!=tri.end())areaSum+=area(s.layout(),tri);
    });
    auto count=s.cuts().size();
    t.excavate(w);
    check(s.cuts().size()==count+1 && s.cuts().back().knot==k);
    near(s.cuts().back().previous-s.cuts().back().value,.625);
    near(Strata::total(s.stock()).volume-initial,areaSum*.625/3.);
    check(t.materialAt(p)==Rock::air);
    return p;
}

// Verify the reported escape level by flooding only the below-level
// component from the surveyed seed, then admitting tied stations.
double depression(const Terrain &t) {
    auto pit=t.hollowMeasure().value();
    auto &l=t.basin()->regions[1].layout();
    auto nx=l.x.size(),nz=l.z.size();
    check(l.warp.positions.empty() && l.folds.empty());
    auto seed=size_t(std::find(l.x.begin(),l.x.end(),-96.)-l.x.begin())+
              nx*(std::find(l.z.begin(),l.z.end(),709.)-l.z.begin());
    std::vector<bool> wet;
    auto reachesRim=[&](bool ties) {
        wet.assign(nx*nz,false);
        wet.at(seed)=true;
        std::vector<size_t> open{seed};
        for(size_t i=0;i<open.size();++i) {
            size_t k=open[i];
            if(k%nx==0 || k%nx==nx-1 || k/nx==0 || k/nx==nz-1)return true;
            for(size_t n:{k-1,k+1,k-nx,k+nx,k-nx-1,k+nx+1}) {
                double h=l.nodes[n].ground;
                if(!wet[n] && (h<pit.spill || (ties && h==pit.spill))) {
                    wet[n]=true;
                    open.push_back(n);
                }
            }
        }
        return false;
    };
    check(pit.spill>l.nodes.at(seed).ground && reachesRim(true) && !reachesRim(false));
    // Integrate a full triangular prism, a submerged tip, or a full
    // prism with its negative-depth corner removed.
    double volume=0;
    triangles(l,[&](Tri tri) {
        if(!wet[tri[0]] && !wet[tri[1]] && !wet[tri[2]])return;
        std::array<double,3> d;
        for(int i=0;i<3;++i)d[i]=pit.spill-l.nodes[tri[i]].ground;
        std::sort(d.begin(),d.end());
        auto [a,b,c]=d;
        double sum=a+b+c;
        if(b<=0)sum=c*c*c/((c-a)*(c-b));
        else if(a<0)sum-=a*a*a/((b-a)*(c-a));
        volume+=area(l,tri)*sum/3.;
    });
    near(pit.volume,volume);
    return volume;
}

constexpr Box halves[2]={{{-97,0,671},{-95,5,672}},{{-97,0,672},{-95,5,674}}};
using Pair=std::array<SpaceRegion,2>;
Pair web(const auto &s) {return {s.space(halves[0]),s.space(halves[1])};}

// The web is two metres thick. The cutter is 2.5 x 3.5 m, with
// two 1 m chamfers. Its centre is half a metre into owner 1.
void opening(const BasinSite &s,const Pair &parts) {
    SpaceGraph graph(parts);
    check(graph.known());
    if(!s.open()) {
        for(auto &p:parts)near(p.capacity().value(),0.);
        near(graph.aperture(0,1).value(),0.);
        near(s.receipt().volume,0.);
        return;
    }
    near(s.passage.spillHeight(),.4375);
    near(s.passage.cutArea(),7.75);
    near(s.receipt().volume,15.5);
    near(parts[0].capacity().value(),2*.75*(2.5+3.25)/2.);
    near(parts[1].capacity().value(),15.5-4.3125);
    near(graph.aperture(0,1).value(),6.5);
    near(graph.aperture(0,1,1.).value(),.75);
    auto path=graph.path({-96,2,671.75},{-96,2,673.});
    check(path && path->connected);
    auto stock=s.stock();
    for(unsigned k=1;k<stock.size();++k) {
        double remaining=parts[0].occupied(k).value()+parts[1].occupied(k).value();
        // Across y=0..5 the web contains four horizontal beds.
        double depth=Rock(k)==Rock::limestone?.625:Rock(k)==Rock::sandstone?4.125:
                     Rock(k)==Rock::shale?.25:0.;
        near(remaining+stock[k].volume,depth*6.);
    }
}
void independent(const Terrain &t,Vec tower,Vec pit) {
    auto &site=*t.basin();
    BasinRead r(site);
    for(int first:{1,0}) {
        r.admit(t.world(),first);
        auto partial=web(r);
        SpaceGraph missing(partial);
        check(partial[first].known() && !partial[1-first].capacity());
        check(missing.status==SpaceStatus::unavailable && !missing.aperture(0,1));
        check(r.sample(tower)==(first?Rock::unknown:Rock::air));
        check(r.sample(pit)==(first?Rock::air:Rock::unknown));
        r.admit(t.world(),1-first);
        check(r.sample(tower)==Rock::air && r.sample(pit)==Rock::air);
        auto frozen=web(r);
        r.retire(first);
        check(SpaceGraph(web(r)).status==SpaceStatus::unavailable);
        r.retire(1-first);
        check(r.decodedBytes()==0);
        opening(site,frozen);
    }
}

// Additional site-derived trial. Preserve the two surveyed surfaces,
// introduce inclined beds, and repeat the wall cut on the copied site.
// The live Terrain recipe keeps horizontal materials.
double tilted(BasinSite site,formations::BasinCut plan,unsigned joint) {
    for(auto &s:site.regions) {
        auto l=s.layout();
        l.dipX=.125;l.dipZ=.03125;
        // Preserve every interface at the centre of the original wall.
        for(auto &bed:l.beds)bed.base-=9.;
        s=Strata(std::move(l));
    }
    auto baseline=web(site);
    check(site.excavate(site.generation(),plan));
    auto opened=web(site);
    auto inventory=site.stock();
    near(site.receipt().volume,15.5);
    for(unsigned k=1;k<inventory.size();++k) {
        double removed=0;
        for(int i:{0,1})removed+=baseline[i].occupied(k).value()-opened[i].occupied(k).value();
        near(inventory[k].volume,removed);
    }
    // Cut the same surveyed tower joint, reconstruct each provider
    // independently and compare material on either side of the wall.
    auto &north=site.regions[0];
    auto first=north.layout();
    check(first.delta(joint)!=0.);
    auto total=north.retained();
    check(north.dig(north.revision(),joint,Strata::floor));
    auto after=north.retained();
    for(unsigned k=1;k<total.size();++k)near(total[k].volume-after[k].volume,north.stock()[k].volume,1.e-7);
    std::cout<<" tilted wall limestone "<<inventory[unsigned(Rock::limestone)].volume
             <<" tilted tower kg "<<Strata::total(north.stock()).mass;
    for(int i:{1,0}) {
        auto &s=site.regions[i];
        auto copy=Strata::restore(i?s.layout():first,s.checkpoint());
        check(copy.checkpoint()==s.checkpoint());
        auto cut=site.passage.removed(copy,true);
        for(unsigned k=1;k<cut.size();++k)
            near(cut[k].volume,baseline[i].occupied(k).value()-opened[i].occupied(k).value());
    }
    return inventory[unsigned(Rock::limestone)].volume;
}

// Red Basin protects its outside rows. Extract a roofless strip from
// both sides to exercise the provider's separately enabled joined rim.
void unlocked(const BasinSite &site) {
    auto strip=[&](unsigned side) {
        auto &source=site.regions[side].layout();
        Strata::Layout l;
        l.bottom=source.bottom;l.beds=source.beds;l.owner=source.owner;
        l.openZ=source.openZ;l.joinedFloor=true;
        for(double x:source.x)if(x>=-72 && x<=-68)l.x.push_back(x);
        for(double z:source.z)if(z>=671 && z<=673)l.z.push_back(z);
        for(double z:l.z)for(double x:l.x) {
            auto j=std::find(source.z.begin(),source.z.end(),z)-source.z.begin();
            auto i=std::find(source.x.begin(),source.x.end(),x)-source.x.begin();
            l.nodes.push_back(source.nodes.at(j*source.x.size()+i));
        }
        check(l.nodes.size()==15);
        return l;
    };
    std::array charts{Strata(strip(0)),Strata(strip(1))};
    auto image=[&](int side) {
        std::vector<uint32_t> words(15*9);
        packChartRegion(charts[side],{},words,[](unsigned,auto){},&charts[1-side]);
        return words;
    };
    auto north=image(0),south=image(1);
    auto equal=[](auto &a,auto &b){return std::equal(a.end()-45,a.end(),b.begin());};
    check(equal(north,south));
    for(int i:{1,0}) {
        auto &s=charts[i];
        check(s.dig(s.revision(),i?2:12,Strata::floor));
        near(Strata::total(s.stock()).volume,.15625);
        s=Strata::restore(strip(i),s.checkpoint());
        north=image(0);south=image(1);
        check(equal(north,south)==(i==0));
    }
}
struct State {
    Bytes gorge,district;
    std::vector<uint32_t> projection;
    bool operator==(const State &) const=default;
};
State replay(const char *label,const Bytes &bytes,bool raised) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    std::cout<<label<<" bytes "<<bytes.size();
    check(t.checkpoint(w)==bytes && t.formation() && t.basin() && t.uplands && t.uplands->crown);
    check(t.uplands->crown->placed()==raised);
    auto east=t.uplands->checkpoint(),world=t.world().checkpoint();
    check(t.world().regionSeed()==3701 && t.basin()->joined() && t.basin()->fitted());
    Projection published;
    published.publish(t);
    auto original=published.image,rock=packChart(*t.formation());
    auto pristine=*t.basin();
    unlocked(pristine);
    levels(t);
    handoff(t,w,true);
    t.visit(w,22);
    auto floor=lower(t,w,-1);
    handoff(t,w,false);
    Walker saved{};
    auto across=t.checkpoint(w);
    t=Terrain::restore(across,saved);
    check(across==t.checkpoint(saved) && t.materialAt(floor)==Rock::air);
    near(saved.eye.z,608.5);
    published.publish(t);
    check(published.image==original);
    std::cout<<" seam stations "<<t.formation()->layout().x.size()<<" gorge "<<floor.z;
    // Two unlocked cuts adjacent to the rim update a common normal
    // fan. With both edits pending the host must retire neither owner.
    for(int i:{0,1}) {
        double z=671.5+i;
        auto y=t.basin()->regions[i].column(-70,z)->height();
        w={{-70,y+1.4,z},0,-1.48};
        auto other=t.basin()->regions[1-i].checkpoint();
        lower(t,w,i);
        check(other==t.basin()->regions[1-i].checkpoint());
    }
    check(t.fullBasin);
    t.retireDistantBasin({0,100,0});
    check(t.basin()!=nullptr);
    published.publish(t);
    checkSlopes(t,true);
    t.visit(w,43);
    auto mesa=lower(t,w,0);
    published.publish(t);
    t.visit(w,45);
    auto tower=lower(t,w,0);
    auto &north=t.basin()->regions[0];
    auto &joint=north.cuts().back();
    check(north.layout().delta(joint.knot)!=0.);
    published.publish(t);
    checkSlopes(t);
    std::cout<<" mesa "<<mesa.x<<" tower "<<tower.x;
    t.visit(w,40);
    auto dry=depression(t);
    auto pit=lower(t,w,1);
    auto expanded=depression(t);
    near(expanded-dry,.3125);
    std::cout<<" pit "<<dry<<" to "<<expanded;
    published.publish(t);
    t.visit(w,35);
    auto closed=web(*t.basin());
    opening(*t.basin(),closed);
    using A=Terrain::Adjust;
    for(auto a:{A::narrower,A::narrower,A::lower,A::lower,A::sill,A::sill,A::sill})t.adjust(a);
    w.eye.z+=.5;
    auto cut=t.aimedCut(w,t.target(w));
    check(cut && *cut==formations::BasinCut{10,14,3,4,false});
    auto tiltedLime=tilted(std::move(pristine),*cut,joint.knot);
    t.excavate(w);
    check(t.wallOpen() && t.tool()==cut);
    auto open=web(*t.basin());
    opening(*t.basin(),open);
    auto horizontalLime=t.basin()->stock()[unsigned(Rock::limestone)].volume;
    check(std::abs(tiltedLime-horizontalLime)>1.e-5);
    std::cout<<" horizontal wall limestone "<<horizontalLime;
    std::swap(open[0],closed[0]);
    check(SpaceGraph(open).status==SpaceStatus::invalid);
    for(int i=-20;i<=20;++i) {
        double dz=i/16.,z=672.5+dz;
        double base=.75+.25*dz,top=base+3.5-std::max(0.,std::abs(dz)-.25);
        for(double x:{-96.75,-96.,-95.25}) {
            check(Geology::solid(t.materialAt({x,base-.001,z})) && t.materialAt({x,base+.001,z})==Rock::air);
            check(Geology::solid(t.materialAt({x,top+.001,z})) && t.materialAt({x,top-.001,z})==Rock::air);
        }
    }
    published.publish(t);
    independent(t,tower,pit);
    levels(t);
    t.follow=true;
    walk(t,w,70);
    near(w.eye.x,-96.);
    t.replace(w);
    check(t.wallOpen());
    auto active=t.checkpoint(w);
    State edited{t.formation()->checkpoint(),t.basin()->checkpoint(),published.image};
    t=Terrain::restore(active,w);
    check(t.checkpoint(w)==active && t.materialAt(w.eye)==Rock::air);
    published.publish(t);
    check(published.image==edited.projection);
    t.lantern=w.eye;
    t.follow=true;
    walk(t,w,65);
    near(w.eye.x,-89.5);
    t.replace(w);check(t.wallOpen());
    t.lantern.reset();
    t.visitEast(w,6);
    auto away=t.checkpoint(w);
    t.retireDistantBasin(w.eye);
    check(!t.basin() && t.materialAt(tower)==Rock::unknown && t.materialAt(pit)==Rock::unknown);
    check(t.checkpoint(w)==away && t.materialAt(floor)==Rock::air);
    t.visit(w,35);
    published.publish(t);
    check(published.image==edited.projection && t.basin()->checkpoint()==edited.district);
    for(auto p:{pit,tower,mesa,floor})check(t.materialAt(p)==Rock::air);
    checkSlopes(t);
    near(depression(t),expanded);
    t.replace(w);
    check(!t.wallOpen());
    opening(*t.basin(),web(*t.basin()));
    // The projection also stores the current, unapplied tool settings.
    for(auto a:{A::wider,A::wider,A::higher,A::higher,A::sill,A::sill})t.adjust(a);
    check(t.tool()==formations::BasinCut{});
    t.visit(w,40);t.replace(w);
    near(depression(t),dry);
    for(int pose:{45,43,32,33}) {t.visit(w,pose);t.replace(w);}
    for(auto &s:t.basin()->regions)check(s.cuts().empty() && Strata::total(s.stock()).volume==0.);
    published.publish(t);
    check(published.image==original);
    t.visit(w,22);
    t.replace(w);
    check(packChart(*t.formation())==rock && Geology::solid(t.materialAt(floor)));
    check(world==t.world().checkpoint() && east==t.uplands->checkpoint());
    std::cout<<" projected bytes "<<edited.projection.size()*4<<" passed\n";
    return edited;
}
}

int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(12);
    check(argc==1 || argc==3);
    Terrain fresh;
    Walker w{};
    fresh.populate(true,true,3701,true,Uplands::Recipe::wild);
    fresh.visitEast(w,6);
    auto control=replay("generated",fresh.checkpoint(w),false);
    if(argc==3) {
        check(control==replay("grid",save::read(argv[1]),true));
        check(control==replay("mesh",save::read(argv[2]),true));
    }
}
