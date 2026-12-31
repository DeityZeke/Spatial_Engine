#include "terrain.hpp"
#include "village.hpp"
#include "visibility.hpp"
#include "regions.hpp"
#include "bounds_query.hpp"
#include "support_validation.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("discovery "+std::to_string(at.line()));
}
using Boxes=std::vector<Box>;
double &axisValue(Vec &v,int i) {return i==0?v.x:i==1?v.y:v.z;}
Box translate(Box b,Vec v) {return {b.lo+v,b.hi+v};}
Boxes terrain(const Terrain &t) {
    Boxes out;
    // The tower patch is roofless, clear of the subtracted galleries.
    t.basin()->regions[0].visitProjected({-94,0,634},{-70,0,654},[&](auto &f) {
        auto [a,b,c]=f.triangle;
        Box support{a,a};
        for(int d=0;d<3;++d) {
            axisValue(support.lo,d)=std::min({a[d],b[d],c[d]});
            axisValue(support.hi,d)=std::max({a[d],b[d],c[d]});
        }
        out.push_back(support);
    });
    return out;
}
Boxes structure(const Village &v,const Frame &frame,Vec base) {
    Boxes parts;
    for(size_t i=0;i<frame.geometry.items.size();++i)
        if(frame.shell.contains(i))parts.push_back(translate(frame.geometry.items[i].bounds(),base));
    check(!parts.empty());
    parts.push_back(translate(Panel::bounds(v.current.panel->solid()),base));
    return parts;
}
preview::Instance instance(Box b,float pad=0) {
    preview::Instance m{};
    for(int d=0;d<3;++d) {
        m.centre[d]=float((b.lo[d]+b.hi[d])*.5);
        m.extent[d]=float((b.hi[d]-b.lo[d])*.5)+pad;
    }
    return m;
}
struct View {float eye[3],forward[3];};
// Enumerate all eight corners against the independent four side
// planes in camera space. These horizontal views use cardinal axes.
bool visible(const preview::Instance &m,const View &v) {
    bool inside[4]{};
    for(int i=0;i<8;++i) {
        double p[3];
        for(int d=0;d<3;++d)
            p[d]=double(m.centre[d])-v.eye[d]+((i>>d)&1?1.:-1.)*m.extent[d];
        double z=p[0]*v.forward[0]+p[2]*v.forward[2],x=p[0]*v.forward[2]-p[2]*v.forward[0];
        inside[0]|=512*z+475*x>=-.95;
        inside[1]|=512*z-475*x>=-.95;
        inside[2]|=288*z+475*p[1]>=-.95;
        inside[3]|=288*z-475*p[1]>=-.95;
    }
    return inside[0] && inside[1] && inside[2] && inside[3];
}
using Mask=std::vector<bool>;
Mask visibility(Boxes boxes,const Boxes &building,Vec base) {
    auto n=boxes.size();
    boxes.insert(boxes.end(),building.begin(),building.end());
    std::vector<preview::Instance> parts;
    std::vector<RegionEntry> entries;
    for(auto b:boxes) {
        auto m=instance(b);
        Box projected{};
        for(int k=0;k<3;++k) {
            axisValue(projected.lo,k)=double(m.centre[k])-m.extent[k];
            axisValue(projected.hi,k)=double(m.centre[k])+m.extent[k];
        }
        entries.push_back({projected,unsigned(parts.size())});
        parts.push_back(m);
    }
    std::vector<View> views;
    for(float sign:{-1.f,1.f})for(float y:{-8.25f,-4.25f,2.25f,float(base.y)+1.25f}) {
        views.push_back({{-82.5f-sign*3,y,645},{sign,0,0}});
        views.push_back({{-82.5f,y,645-sign*3},{0,0,sign}});
        views.push_back({{float(base.x),y,float(base.z)-sign*2},{0,0,sign}});
    }
    Mask expected;
    bool land=false,cabin=false;
    for(auto &v:views)for(size_t i=0;i<parts.size();++i) {
        bool yes=visible(parts[i],v);
        expected.push_back(yes);
        if(i<n)land|=yes;else cabin|=yes;
    }
    check(land && cabin);
    size_t skipped=0;
    for(auto pitch:{8,16,32,64}) {
        RegionIndex index(entries,pitch);
        Mask found(expected.size());
        for(size_t i=0;i<views.size();++i) {
            auto &v=views[i];
            auto work=index.visit([&](Box b){return preview::inView(instance(b,.001f),v.eye,v.forward);},
                [&](unsigned id){found[i*parts.size()+id]=preview::inView(parts[id],v.eye,v.forward);});
            check(work.skipped+work.entries==parts.size());
            skipped+=work.skipped;
        }
        check(found==expected);
    }
    check(skipped>0);
    std::cout<<" supports "<<n<<"+"<<building.size()<<" skipped "<<skipped<<"/"<<expected.size()*4;
    return expected;
}

// Keep the three world axes distinct. Include exact flush contact and
// positions one engine tick either side of it on the moving axis.
void cargo(const Boxes &land,Box panel,Box rock) {
    size_t touches=0,overlap=0;
    for(Box target:{rock,panel})for(int axis=0;axis<3;++axis) {
        bool hit=false,clear=false,flush=false;
        for(double shift:{-1.,-pitch,0.,pitch,.25,.5,1.,2.}) {
            Boxes boxes{target,target==panel?rock:panel};
            for(auto b:land)if(b!=rock && b.lo.x>=-83 && b.hi.x<=-82 && b.lo.z>=644.5 && b.hi.z<=645.5)
                boxes.push_back(b);
            size_t count=boxes.size();
            auto origin=target.lo;
            axisValue(origin,axis)+=shift-(axis==1?.75:.5);
            for(int i=0;i<12;++i) {
                Vec lo=origin+Vec{.25*(i%2),.25*(i/4),.25*((i/2)%2)};
                boxes.push_back({lo,lo+Vec{.25,.25,.25}});
            }
            Mask expected(boxes.size()*boxes.size());
            for(size_t i=0;i<boxes.size();++i)for(size_t j=i+1;j<boxes.size();++j) {
                int positive=0;
                bool closed=true;
                for(int d=0;d<3;++d) {
                    double span=std::min(boxes[i].hi[d],boxes[j].hi[d])-std::max(boxes[i].lo[d],boxes[j].lo[d]);
                    closed&=span>=0;
                    positive+=span>0;
                }
                expected[i*boxes.size()+j]=closed;
                if(i==0 && j>=count) {
                    std::array two{boxes[i],boxes[j]};
                    check(detail::disjoint(two,[](const Box &b)->const Box &{return b;})==(positive!=3));
                    if(shift<0)check(!closed);
                    clear|=!closed;
                    hit|=positive==3;
                    flush|=closed && positive==2 && shift==0;
                    touches+=closed && positive==2;
                    overlap+=positive==3;
                }
            }
            for(auto mode:{PairSearch::fixedX,PairSearch::adaptive,PairSearch::hierarchy}) {
                Mask found(expected.size());
                candidatePairs(boxes,mode,[&](size_t i,size_t j) {
                    auto k=i*boxes.size()+j;
                    check(i<j && !found.at(k));found[k]=true;
                });
                check(found==expected);
            }
        }
        check(clear && hit && flush);
    }
    std::cout<<" moving face touches "<<touches<<" overlaps "<<overlap;
}

void run(const char *label,const save::Bytes &bytes,Style style) {
    Walker w{},eye{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.basin() && t.uplands->crown);
    auto east=t.uplands->checkpoint();
    t.visit(w,45);
    Village village(style,Village::playable,Village::Start::idle,1,false,true);
    auto frame=build(style,village.current,Layout::village);
    Vec base{-87,t.basin()->regions[0].column(-87,640)->height(),640};
    auto a=terrain(t),home=structure(village,frame,base);
    auto initialVillage=village.encode(eye);
    std::cout<<label;
    auto before=visibility(a,home,base);
    check(initialVillage==village.encode(eye));
    t.excavate(w);
    auto b=terrain(t);
    check(a.size()==b.size() && a!=b);
    auto cut=visibility(b,home,base);
    check(cut!=before);
    village.movePanel(0,true,eye,frame);
    auto moved=structure(village,frame,base);
    check(moved.back()!=home.back());
    auto stored=village.encode(eye);
    check(stored!=initialVillage);
    auto after=visibility(b,moved,base);
    check(after!=cut);
    size_t towerChanges=0,panelChanges=0;
    check(cut.size()==after.size());
    for(size_t k=0;k<cut.size();++k) {
        towerChanges+=before[k]!=cut[k];
        panelChanges+=after[k]!=cut[k];
    }
    std::cout<<" changed "<<towerChanges<<"+"<<panelChanges;
    auto edit=t.checkpoint(w);
    auto copy=Terrain::restore(edit,w);
    check(terrain(copy)==b && copy.uplands->checkpoint()==east);
    size_t i=0;
    while(i<a.size() && a[i]==b[i])++i;
    check(i<a.size());
    cargo(b,moved.back(),b[i]);
    check(t.checkpoint(w)==edit && stored==village.encode(eye));
    t.replace(w);
    village.movePanel(0,false,eye,frame);
    check(terrain(t)==a && structure(village,frame,base)==home);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",t.checkpoint(w),Style::grid);
    if(argc==3) {
        run("grid",save::read(argv[1]),Style::grid);
        run("mesh",save::read(argv[2]),Style::mesh);
    }
}
