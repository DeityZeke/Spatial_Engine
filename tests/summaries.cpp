#include "summaries.hpp"
#include <chrono>
#include <iostream>

using namespace spatial;
namespace {
void check(bool ok) {
    if(!ok) throw std::runtime_error("Summary invariant failed");
}
Box cube(double x,double y,double z,double side=1) {
    Vec p{x,y,z};
    return {p,p+Vec{side,side,side}};
}
Aggregate scan(std::span<const SummaryChange> entries,Box query) {
    Aggregate result;
    for(auto &entry:entries) {
        auto b=entry.support;
        Box part{{std::max(b.lo.x,query.lo.x),std::max(b.lo.y,query.lo.y),std::max(b.lo.z,query.lo.z)},
                 {std::min(b.hi.x,query.hi.x),std::min(b.hi.y,query.hi.y),std::min(b.hi.z,query.hi.z)}};
        auto e=part.hi-part.lo;
        if(e.x<=0 || e.y<=0 || e.z<=0) continue;
        auto v=entry.value;
        result.add(v.unknown?Aggregate::unavailable(part):Aggregate::uniform(part,v.low,v.weight/v.covered));
    }
    return result;
}
void validate() {
    SparseSummaries index;
    Box square{{0,0,0},{2,1,2}},corner=cube(1,0,1);
    SparseScalar heat;
    std::array<SparseScalar::Region,1> hot{{{corner,SparseScalar::Value{30,2}}}};
    heat.edit({},hot);
    for(int x=0;x<2;++x) for(int z=0;z<2;++z) {
        auto region=heat.at({x+.5,.5,z+.5});
        check(bool(region)==(x==1 && z==1));
        if(region) check(region->known && region->known->scalar==30);
    }
    check(heat.summaries().nodes()==1 && heat.summaries().query(square).value.mean()==30);
    auto oldHeat=heat;
    std::array<Box,1> remove{corner};
    hot[0]={cube(-1,0,-1),SparseScalar::Value{0}};
    heat.edit(remove,hot);
    check(!heat.at(corner.lo) && oldHeat.at(corner.lo)->known->scalar==30);
    check(heat.at({-.5,.5,-.5})->known->scalar==0);
    hot[0].known.reset();
    heat.edit({},hot);
    check(!heat.at({-.5,.5,-.5})->known && heat.summaries().all().unknown==1);
    remove[0]=hot[0].support;
    heat.edit(remove,{});
    check(!heat.summaries().nodes() && heat.summaries().all().empty());
    auto change=[&](std::initializer_list<SummaryChange> batch) {index.publish(batch);};
    check(index.nodes()==0 && index.query(square).value.empty());
    change({{corner,Aggregate::uniform(corner,30,2)}});
    auto one=index.query(square);
    check(index.nodes()==1 && one.value.records==1 && one.value.covered==1 && one.value.mean()==30 &&
          one.value.total==60 && one.value.bounds==corner && index.query(cube(0,0,1)).value.empty());
    Box overlapping=cube(1.5,0,1);
    try {change({{overlapping,Aggregate::uniform(overlapping,3)}});check(false);}
    catch(const std::invalid_argument &){}
    check(index.revision()==one.revision);
    auto snapshot=index;
    change({{corner,{}}});
    check(index.nodes()==0 && !index.bytes() && !index.all().mean() && snapshot.all()==one.value);
    auto big=cube(-512,-512,-512,512);
    change({{big,Aggregate::uniform(big,7)}});
    check(index.nodes()==1 && index.query(cube(-10,-10,-10,.25)).value.total==7./64);
    Box a=cube(-1,0,0),b=cube(0,0,0,2),c=cube(2,0,0);
    change({{big,{}},{a,Aggregate::uniform(a,8,4)},{b,Aggregate::uniform(b,12)},{c,Aggregate::unavailable(c)}});
    auto partial=index.query({{-.5,0,0},{.5,1,1}}).value;
    check(partial.records==2 && partial.weight==2.5 && partial.total==22 && partial.mean()==8.8);
    check(!index.all().mean() && index.all().unknown==1 && index.all().low==8 && index.all().high==12);
    change({{a,{}},{c,{}},{b,Aggregate::uniform(b,-2)}});
    check(index.all().low==-2 && index.all().high==-2);
    auto prior=index.revision();
    try {change({{b,{}},{b,{}}});check(false);}catch(const std::invalid_argument &){}
    check(index.revision()==prior && index.all().total==-16);
    for(int i=0;i<30;++i) {
        std::vector<SummaryChange> parts{{b,{}}},merge{{b,Aggregate::uniform(b,-2)}};
        for(int z=0;z<2;++z) for(int y=0;y<2;++y) for(int x=0;x<2;++x) {
            auto p=cube(x,y,z);
            parts.push_back({p,Aggregate::uniform(p,-2)});
            merge.push_back({p,{}});
        }
        index.publish(parts);
        check(index.all().total==-16 && index.all().records==8);
        index.publish(merge);
        check(index.all().total==-16 && index.all().records==1);
    }
}
using Clock=std::chrono::steady_clock;
double us(Clock::time_point t) {return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
void compare(unsigned pitch,bool bench) {
    std::vector<SummaryChange> entries;
    for(int x=-16;x<16;++x) for(int y=-4;y<4;++y) for(int z=-16;z<16;++z) {
        auto box=cube(x,y,z);
        entries.push_back({box,Aggregate::uniform(box,20+x+z,5+y)});
    }
    SparseSummaries index(pitch);
    auto start=Clock::now();
    index.publish(entries);
    double build=us(start);
    auto old=index;
    auto &first=entries.front();
    first.value=Aggregate::uniform(first.support,300);
    start=Clock::now();
    index.publish({&first,1});
    double edit=us(start);
    check(old.all().high==50 && index.all().high==300 && index.updated()<index.nodes());
    double cached=0,linear=0;
    size_t visits=0,clipped=0;
    int n=bench?512:32;
    for(int i=0;i<n;++i) {
        double x=(i%32)-16.25,z=(i*7%32)-16.5;
        Box q{{x,-4,z},{x+16,4,z+16}};
        start=Clock::now();
        auto r=index.query(q);
        cached+=us(start);
        visits+=r.visited;
        clipped+=r.clipped;
        start=Clock::now();
        auto expected=scan(entries,q);
        linear+=us(start);
        check(r.value==expected && r.revision==2);
    }
    if(bench) std::cout<<pitch<<','<<entries.size()<<','<<index.nodes()<<','<<index.bytes()<<','<<build<<','
        <<edit<<','<<index.updated()<<','<<n<<','<<visits<<','<<clipped<<','<<cached/n<<','<<linear/n<<'\n';
}
}
int main(int argc,char**) {
    validate();
    if(argc>1) std::cout<<"pitch_m,entries,nodes,tracked_B,build_us,edit_us,changed_nodes,queries,visited,clipped,query_mean_us,scan_mean_us\n";
    for(int m:{1,4,8,16}) compare(m,argc>1);
}
