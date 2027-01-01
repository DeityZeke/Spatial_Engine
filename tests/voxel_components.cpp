#include "voxel_components.hpp"
#include <bit>
#include <chrono>
#include <iostream>
#include <set>
#include <source_location>

namespace {
using namespace voxel;
#define VOXEL_PREVIEW_HEADLESS
#include "voxel_preview.inl"

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::logic_error("Part check at "+std::to_string(at.line()));
}
void rejects(auto operation,std::source_location at=std::source_location::current()) {
    try {operation();}
    catch(const std::exception &){return;}
    check(false,at);
}
// Build independent rotation matrices by the published MVX enumeration.
struct Basis {
    Vec x{1,0,0},y{0,1,0},z{0,0,1};
    bool operator==(const Basis &) const=default;
    Vec rotate(Vec v) const {return x*v.x+y*v.y+z*v.z;}
};
std::vector<Basis> rotations() {
    std::vector<Basis> axes(1);
    for(unsigned i=0;i<axes.size();++i)for(int turn=0;turn<3;++turn) {
        auto next=axes[i];
        for(auto v:{&next.x,&next.y,&next.z}) {
            auto [x,y,z]=*v;
            *v=turn==0?Vec{x,-z,y}:turn==1?Vec{z,y,-x}:Vec{-y,x,z};
        }
        if(std::ranges::find(axes,next)==axes.end())axes.push_back(next);
    }
    check(axes.size()==24);
    return axes;
}
void reflectedGeometry() {
    Object source,target;
    unsigned count=0;
    for(unsigned id=0;id<art::shapeNames.size();++id)
        for(unsigned turn=0;turn<24;++turn) {
            source.put({int(id)-13,int(turn)-8,16},1|(id<<12)|(turn<<20));
            ++count;
        }
    // The first cell is a cube. Give its positive X face an offset
    // cylinder centre so a wrong reflection or translation is observable.
    source.finish[{-13,-8,16}]=art::Finish{1,31,-33,1,false}.pack();
    Component part(source);
    auto axes=rotations();
    auto image=source.inspection();
    auto contains=[&](unsigned word,Vec point) {
        auto offset=clearing::inspection::planes(image.words,word);
        auto read=[&]{return std::bit_cast<float>(image.words.at(offset++));};
        for(unsigned n=image.words.at(offset++);n;--n) {
            Vec normal{read(),read(),read()};
            if(dot(point,normal)>read())return false;
        }
        return true;
    };
    size_t probes=0;
    for(unsigned i=0;i<24;++i)for(bool mirror:{false,true}) {
        Placement p{{-17,-16,14},i,mirror};
        auto batch=part.place(target,p);
        check(batch.size()==count);
        auto b=axes[i];if(mirror)b.x=b.x*-1;
        std::map<Key,unsigned> cells;
        unsigned finished=0;
        for(auto &e:batch) {
            check(!e.before && cells.emplace(e.p,e.after).second);
            if(!e.nextFinish)continue;
            ++finished;
            auto f=art::Finish::read(e.nextFinish);
            Vec centre{e.p[0]+.5,e.p[1]+.5,e.p[2]+.5};
            Vec expected=b.rotate({4.5,0,1});
            auto lit=f.normal(centre+b.x*.5,b.x);
            check(length(lit-expected*(1./length(expected)))<1.e-9);
        }
        check(finished==1);
        auto range=b.rotate({double(art::shapeNames.size()-1),23,0});
        source.each([&](Key key,unsigned original) {
            auto local=b.rotate({double(key[0]+13),double(key[1]+8),0});
            Key dest;
            for(int k=0;k<3;++k)dest[k]=p.lower[k]+int(local[k]-std::min(0.,range[k]));
            auto transformed=cells.at(dest);
            check((transformed&0xfffff)==(original&0xfffff));
            for(int u=0;u<128;++u) {
                Vec point{std::fmod(.243+u*.231,1.)-.5,
                          std::fmod(.547+u*.143,1.)-.5,
                          std::fmod(.824+u*.077,1.)-.5};
                check(contains(original,point)==contains(transformed,b.rotate(point)));
                ++probes;
            }
        });
    }
    std::cout<<count<<" oriented templates x 48 rigid transforms, "<<probes<<" occupancy comparisons\n";
}
void transaction() {
    Object model,source;
    source.put({-1,15,0},(2<<12)|17);
    source.put({0,16,0},18);
    model.put({1,1,1},18);
    auto sourceBytes=art::serialize(source);
    Component part(source);
    Placement p{{-17,15,-2},0,true,3,{0,0,2}};
    check(part.extent(p)==Key{2,2,5});
    auto views=boundary(model);
    auto saved=art::serialize(model);
    auto edits=part.place<Stroke>(model,p);
    check(edits.size()==6 && saved==art::serialize(model));
    editBoundary(model,views,edits,false);
    check(model.cells==7 && sourceBytes==art::serialize(source));
    for(int z:{-2,0,2}) {
        check((model.at({-16,15,z})&4095)==17);
        check(model.at({-17,16,z})%4096==18);
        check(!model.at({-17,15,z}));
    }
    auto baked=art::serialize(model);
    auto surfaces=views.size();
    rejects([&]{editBoundary(model,views,edits,false);});
    check(art::serialize(model)==baked && views.size()==surfaces);
    editBoundary(model,views,edits,true);
    check(art::serialize(model)==saved);
    editBoundary(model,views,edits,false);
    check(art::serialize(model)==baked);
    rejects([&]{part.place(model,p);});
    check(art::serialize(model)==baked);
    source={};
    auto reopened=art::decode(baked);
    check(reopened.chunks==model.chunks);
    // A new assembly can reuse the saved result with no access to the source.
    auto second=Component(reopened).place(Object{},{{},0,false,2,{40,0,0},11});
    check(second.size()==14);
    for(auto &e:second)check((e.after&4095)==11);

    Object empty;
    rejects([&]{Component missing(empty);});
    for(auto invalid:{Placement{{},24},Placement{{256,0,0}},Placement{{},0,false,0},
                      Placement{{},0,false,65},Placement{{},0,false,2},
                      Placement{{},0,false,2,{1,1,0}},Placement{{},0,false,2,{-1,0,0}},
                      Placement{{},0,false,2,{511,0,0}},Placement{{},0,false,1,{},25}})
        rejects([&]{part.place(empty,invalid);});
    empty.scale=256;
    rejects([&]{part.place(empty,p);});
    empty.scale=128;
    check(part.place(empty,{{},0,false,2,{1,0,0}}).size()==4); // overlapping bounds, disjoint cells
    empty.labels[17]="Other";
    rejects([&]{part.place(empty,p);});
    empty.labels[17]=names[17];empty.palette[17]^=1;
    rejects([&]{part.place(empty,p);});
    p.tint=18;
    check(part.place(empty,p).size()==6);
    std::cout<<"undo, redo, nested bake, pitch, palette, bounds and overlap passed\n";
}

void benchmark() {
    // A synthetic boundary crossing placement, separate from all library art.
    Object source,empty;
    for(int x=0;x<8;++x)for(int y=0;y<32;++y)for(int z=0;z<4;++z)
        source.put({x,y,z},y==31?17u|(2u<<12):18);
    Placement p{{-21,-11,-2},2,true,8,{8,0,0}};
    Component prepared(source);
    auto reference=prepared.place<Stroke>(empty,p);
    Object baked;
    SkinList surface;
    editBoundary(baked,surface,reference,false);
    auto bytes=art::serialize(baked);
    Placement single{p.lower};
    Component whole(art::decode(bytes));
    auto detached=whole.place<Stroke>(empty,single);
    auto order=[](auto &v){std::ranges::sort(v,{},&CellEdit::p);};
    order(reference);order(detached);
    check(reference.size()==detached.size());
    for(unsigned i=0;i<reference.size();++i)
        check(reference[i].p==detached[i].p && reference[i].after==detached[i].after);
    std::cout<<"1 part x 8 copies, prepared cell bytes "<<prepared.cellBytes()
             <<", placement bytes "<<sizeof(Placement)<<", baked raw cell bytes "
             <<baked.chunks.size()*sizeof(Block)<<", prepared whole cell bytes "<<whole.cellBytes()
             <<", MVX bytes "<<bytes.size()<<"\n";
    using Clock=std::chrono::steady_clock;
    auto time=[&](const char *name,auto operation) {
        std::vector<double> samples;
        for(int i=0;i<101;++i) {
            auto t=Clock::now();
            auto result=operation();
            check(result==reference.size());
            if(i)samples.push_back(std::chrono::duration<double,std::micro>(Clock::now()-t).count());
        }
        std::sort(samples.begin(),samples.end());
        std::cout<<name<<" us n=100 p50/p95/p99/max "<<samples[49]<<" "<<samples[94]<<" "
                 <<samples[98]<<" "<<samples[99]<<"\n";
    };
    time("prepared plan",[&]{return prepared.place(empty,p).size();});
    time("plan plus full overlap sort",[&]{auto v=prepared.place<Stroke>(empty,p);order(v);return v.size();});
    time("prepared whole plan",[&]{return whole.place(empty,single).size();});
    time("decode whole and plan",[&]{return Component(art::decode(bytes)).place(empty,single).size();});
    time("plan and publish",[&]{
        Object model;
        SkinList skin;
        auto edits=prepared.place<Stroke>(model,p);
        editBoundary(model,skin,edits,false);
        return model.cells;
    });
}
}
int main(int argc,char **argv)try {
    reflectedGeometry();
    transaction();
    if(argc==2 && std::string_view(argv[1])=="--profile")benchmark();
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
