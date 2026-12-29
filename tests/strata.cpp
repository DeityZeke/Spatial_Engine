#include "../examples/strata_site.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("strata at "+std::to_string(at.line()));
}
void near(double value,double expected,std::source_location at=std::source_location::current()) {
    if(std::abs(value-expected)>1.e-9*(1+std::abs(expected)))
        std::cerr<<std::setprecision(16)<<value<<" differs from "<<expected<<'\n';
    check(std::abs(value-expected)<=1.e-9*(1+std::abs(expected)),at);
}
void rejected(auto fn) {
    try {fn();}
    catch(const std::invalid_argument &) {return;}
    check(false);
}
void conserved(const Strata &s,const Strata::Ledger &original) {
    auto current=s.retained();
    for(size_t r=0;r<original.size();++r) {
        auto old=original[r],rock=current[r],stock=s.stock()[r];
        near(rock.volume+stock.volume,old.volume);
        near(rock.mass+stock.mass,old.mass);
        near(rock.capacity+stock.capacity,old.capacity);
        near(rock.energy+stock.energy,old.energy);
        check(stock.volume>=-1.e-10 && stock.mass>=-1.e-7);
    }
}

// Every directed edge occurs exactly once and has a reverse. Check the link
// of each vertex too. Two disjoint fans touching at one vertex would pass
// the edge-count check alone.
void shell(const Strata &s) {
    using Key=std::array<double,3>;
    auto key=[](Vec p)->Key{return {p.x,p.y,p.z};};
    std::map<Key,std::map<Key,Key>> links;
    auto closed=s.surface(true);
    double volume=0;
    Vec origin=s.bounds().lo;
    size_t ceilings=0;
    for(const auto &face:closed) {
        auto [a,b,c]=face.triangle;
        auto n=cross(b-a,c-a);
        check(length(n)>1.e-12);
        check(links[key(a)].emplace(key(b),key(c)).second);
        check(links[key(b)].emplace(key(c),key(a)).second);
        check(links[key(c)].emplace(key(a),key(b)).second);
        volume+=dot(a-origin,cross(b-origin,c-origin)) / 6.;
        if(face.part==Strata::edge || face.part==Strata::underside)continue;
        bool roof=face.part==Strata::ceiling;
        ceilings+=roof;
        check(roof?n.y<0:n.y>0);
        // Approach the open interior of each triangle vertically. Surface
        // shading groups never enter the query.
        auto p=(a+b+c)*(1./3);
        Vec dy{0,roof?-1.e-7:1.e-7,0};
        check(s.sample(p+dy)==Rock::air);
        check(s.sample(p-dy)==face.rock);
    }
    for(auto &[centre,ring]:links) {
        auto start=ring.begin()->first,v=start;
        size_t remaining=ring.size();
        do {
            check(remaining>0 && ring.contains(v));
            --remaining;
            v=ring.at(v);
        } while(v!=start);
        check(remaining==0);
    }
    auto solid=Strata::total(s.retained());
    near(volume,solid.volume);
    std::cout<<"closed_faces "<<closed.size()<<" unique_positions "<<links.size()
             <<" ceiling_faces "<<ceilings<<" shell_m3 "<<volume<<" ledger_m3 "<<solid.volume<<'\n';
}

// Geometric capacity of a dry depression. Clip each triangle at the
// specified level, then integrate the linearly varying depth exactly.
std::pair<double,double> depression(const Strata &s,double level) {
    double area=0,volume=0;
    for(auto &face:s.surface()) {
        auto [a,b,c]=face.triangle;
        Vec last=c;
        std::array<Vec,4> q;
        unsigned count=0;
        for(Vec p:{a,b,c}) {
            if((last.y<level)!=(p.y<level))
                q[count++]=last+(p-last)*((level-last.y)/(p.y-last.y));
            if(p.y<level)q[count++]=p;
            last=p;
        }
        for(unsigned i=2;i<count;i++) {
            double flat=.5*cross(q[i-1]-q[0],q[i]-q[0]).y;
            area+=flat;
            volume+=flat*(level-(q[0].y+q[i-1].y+q[i].y)/3);
        }
    }
    return {area,volume};
}
void depressionTest() {
    Strata::Layout site;
    site.bottom=-4;
    site.x=site.z={-2,-1,0,1,2};
    for(size_t i=0;i<25;++i)site.nodes.push_back({0,0,0,
        i%5<2?Rock::limestone:Rock::granite,Rock::limestone,1,1});
    Strata s(site);
    auto original=s.retained();
    near(Strata::total(original).volume,64);
    check(s.sample({-2,-4,-2})==Rock::limestone);
    check(s.sample({0,0,0})==Rock::air);
    check(s.sample({-2.001,-1,0})==Rock::unknown);
    check(s.sample({2,-.1,0})==Rock::unknown);
    check(s.sample({0,-4.01,0})==Rock::unknown);
    auto start=s.revision();
    check(s.dig(start,12,Strata::floor,.5));
    // Six right triangles of area 0.5 m², each exactly one third of
    // its enclosing prism. Three come from each host material.
    auto left=s.stock()[unsigned(Rock::limestone)],right=s.stock()[unsigned(Rock::granite)];
    near(left.volume,.25);near(right.volume,.25);
    near(left.mass,650);near(right.mass,677.5);
    near(left.capacity,650*860);near(right.energy,677.5*790*12);
    conserved(s,original);
    check(s.journal().affects(start,Strata::domain,{Channel::geometry},Box{{-.1,-.3,-.1},{.1,.1,.1}}));
    check(!s.journal().affects(start,Strata::domain,{Channel::geometry},Box{{1.2,-.4,1.2},{2,1,2}}));
    auto [footprint,atSpill]=depression(s,0.);
    near(footprint,3.);
    near(atSpill,.5);
    auto [half,part]=depression(s,-.25);
    near(half,.75);
    near(part,.0625);
    shell(s);
    // Vertical edge, shared knot and shared diagonal probes. One dry face
    // is approached from below, another at a shallow angle.
    for(Vec p: {Vec{0,1,0},Vec{0,1,-.5},Vec{.5,1,.5}}) {
        auto hit=s.first(p,{0,-1,0},3);
        check(bool(hit));
        near(hit->metres,p.x==0 && p.z==0?1.5:1.25);
    }
    auto shallow=s.first({-1.5,.00001,1.5},{1,-.00001,0},2);
    check(bool(shallow));near(shallow->metres,1);
    auto inside=s.first({.5,-1,.5},{0,1,0},2);
    check(bool(inside));near(inside->metres,.75);
    auto atFace=s.first({0,-.5,0},{0,1,0},0.);
    check(atFace && atFace->metres==0.);
    check(!s.first({0,1,0},{0,-1,0},1.49));
    check(!s.first({0,-1,0},{0,-1,0},5.));
    rejected([&]{s.first({},{},1);});
    auto saved=s.checkpoint();
    check(!s.dig(start,12,Strata::floor,.5) && !s.replace(start));
    check(!s.dig(s.revision(),0,Strata::floor,.5));
    check(!s.dig(s.revision(),12,Strata::floor,-.5));
    check(s.checkpoint()==saved);
    auto corrupt=saved;corrupt.back()^=1;
    rejected([&]{Strata::restore(site,corrupt);});
    // Resealed but invalid v1 data. A perimeter knot, bad version,
    // impossible revision or unsupported face must still fail.
    for(size_t offset:{4u,12u,24u,28u}) {
        records::Writer bad{saved};
        bad.data.resize(saved.size()-4);
        bad.data[offset]=offset==28?Strata::edge:0;
        records::seal(bad);
        rejected([&]{Strata::restore(site,bad.data);});
    }
    auto conflict=site;conflict.nodes[0].base=Rock::granite;
    rejected([&]{Strata::restore(conflict,saved);});
    conflict=site;conflict.x[2]=conflict.x[1];
    rejected([&]{Strata malformed(conflict);});
    auto replay=Strata::restore(site,saved);
    check(saved==replay.checkpoint());
    // Overlapping support and journal retirement leave prior receipts valid.
    for(unsigned i=0;i<Journal::capacity+1;++i) {
        check(replay.dig(replay.revision(),13,Strata::floor,.25));
        conserved(replay,original);
        check(replay.replace(replay.revision()));
    }
    conserved(replay,original);
    check(replay.replace(replay.revision()) && !replay.replace(replay.revision()));
    conserved(replay,original);
    near(Strata::total(replay.stock()).volume,0.);
    near(depression(replay,0.).second,0.);
}

// A 2-pitch-wide fracture under a one-pitch lid. The end tapers either
// close the gap or terminate the lid. Assess straight paths only.
void fracture(unsigned portals) {
    Strata::Layout site;
    site.x={-3,-2,-pitch,0,pitch,2,3};
    site.z={-3,-2,-1,0,1,2,3};
    site.bottom=-1;
    for(double z:site.z)for(double x:site.x) {
        bool end=(z==-2 && portals>=1) || (z==2 && portals==2);
        double gap=(std::abs(z)<=1 || end) && x==0?2.:0.;
        double crest=std::abs(x)==3 || std::abs(z)==3 || end?gap:2+pitch;
        site.nodes.push_back({0,gap,crest,Rock::limestone,Rock::granite,0,0});
    }
    Strata s(site);
    shell(s);
    Vec eye{0,1,0};
    for(int direction:{-1,1}) {
        auto obstruction=s.first(eye,{0,0,double(direction)},3.);
        bool enclosed=direction<0?portals<1:portals<2;
        check(bool(obstruction)==enclosed);
        if(enclosed)near(obstruction->metres,1.5);
    }
    auto roof=s.first(eye,{0,1,0},5),sky=s.first({0,3,0},{0,-1,0},5);
    check(roof && sky && roof->face.part==Strata::ceiling && sky->face.part==Strata::top);
    near(2.-roof->metres-sky->metres,pitch);
    check(!s.dig(s.revision(),24,Strata::ceiling,pitch));
    check(!s.dig(s.revision(),24,Strata::top,pitch));
    check(s.revision()==1 && s.cuts().empty());
    auto opening=[&] {
        auto gap=[&](double x) {
            auto c=*s.column(x,0);
            return c.soffit-c.ground;
        };
        return .5*pitch*(gap(-pitch)+2*gap(0)+gap(pitch));
    };
    near(opening(),2*pitch);
    check(s.dig(s.revision(),24,Strata::floor,.25));
    near(opening(),2.25*pitch);
    check(s.replace(s.revision()));
    near(opening(),2*pitch);
}

void causeway() {
    auto layout=formations::causeway(Geology{});
    Strata s(layout);
    auto original=s.retained();
    shell(s);
    Scene exposed;
    double underCover=0;
    unsigned witness=0;
    for(auto &f:s.surface()) {
        exposed.items.push_back({unsigned(exposed.items.size()+1),f.triangle,1});
        if(f.part!=Strata::ceiling)continue;
        auto [a,b,c]=f.triangle;
        auto p=(a+b+c)*(1./3);
        auto col=*s.column(p.x,p.z);
        double headroom=p.y-col.ground;
        underCover+=headroom*std::abs(cross(b-a,c-a).y)*.5;
        if(headroom<2 || col.crest-p.y<1)continue;
        ++witness;
        // Inside a shaft three distinct forward crossings must all be
        // reachable by advancing the origin past the preceding one.
        double y=layout.bottom;
        for(auto part:{Strata::floor,Strata::ceiling,Strata::top}) {
            auto hit=s.first({p.x,y,p.z},{0,8,0},100);
            check(hit && hit->face.part==part);
            double surface=part==Strata::floor?col.ground:part==Strata::ceiling?p.y:col.crest;
            near(hit->metres,surface-y);
            y=surface+.001;
        }
    }
    check(witness && underCover>0);
    std::cout<<"under_cover_m3 "<<underCover<<" triple_crossings "<<witness<<'\n';
    unsigned hits=0;
    for(unsigned i=1;i<=96;++i) {
        Vec o{-96+16*std::cos(3.342*i),-10.+(i%20),576+17*std::sin(.91*i)};
        Vec d{std::sin(.127*i),std::sin(.43*i),std::cos(1.35*i)};
        auto actual=s.first(o,d,21.51);
        auto ref=exposed.first(o,d,21.51).closestKnown;
        check(bool(ref)==bool(actual));
        if(ref) {
            ++hits;
            near(actual->metres,ref->metres);
            check(actual->face.triangle==std::get<Triangle>(exposed.items[ref->id-1].shape));
        }
    }
    check(hits && hits<96);
    unsigned i=0;
    for(auto &n:layout.nodes) {
        if(n.soffit-n.ground>2 && n.crest-n.soffit>1)break;
        ++i;
    }
    check(i<layout.nodes.size());
    auto &k=layout.nodes[i];
    double x=layout.x[i%layout.x.size()],z=layout.z[i/layout.x.size()];
    for(auto part:{Strata::ceiling,Strata::top,Strata::floor}) {
        check(s.dig(s.revision(),i,part,.25));
        conserved(s,original);
    }
    auto column=*s.column(x,z);
    near(column.soffit,k.soffit+.25);near(column.ground,k.ground-.25);near(column.crest,k.crest-.25);
    check(s.sample({x,column.soffit,z})==k.cap);
    check(s.sample({x,column.crest,z})==Rock::air);
    shell(s);
    auto bytes=s.checkpoint();
    auto copy=Strata::restore(layout,bytes);
    check(copy.checkpoint()==bytes && copy.revision()==s.revision());
    conserved(copy,original);
    for(unsigned j=0;j<3;++j) {
        check(copy.replace(copy.revision()));
        conserved(copy,original);
    }
    near(Strata::total(copy.stock()).volume,0.);
    auto after=*copy.column(x,z);
    near(after.ground,k.ground);near(after.soffit,k.soffit);near(after.crest,k.crest);
}
} // namespace

int main() {
    std::cout<<std::setprecision(14);
    depressionTest();
    for(unsigned n=0;n<=2;++n)fracture(n);
    causeway();
}
