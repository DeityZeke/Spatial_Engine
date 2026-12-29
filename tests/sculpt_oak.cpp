#include "../examples/sculpt_arch.hpp"
#include "../examples/sculpt_oak.hpp"
#include "yard.hpp"
#include <bit>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing::inspection;
using spatial::Vec;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Oak check failed on line "+std::to_string(at.line()));
}
void compression(const Assets &a) {
    Library baseline(a),packed(a,true);
    check(packed.packed.size()<=baseline.packed.size());
    for(unsigned slot=0;slot<packed.slots;++slot) {
        unsigned b=packed.base(slot);
        for(unsigned i=0;i<(b?4096u:1u);++i) {
            unsigned value=b?a.words.at(b+i):0;
            check(packed.packedCell(slot,i)==value && baseline.packedCell(slot,i)==value);
        }
    }
}
void sphere() {
    auto f=[](float v){return std::bit_cast<uint32_t>(v);};
    check(std::abs(cellVolume({2,f(1),0,0,f(.25f),f(1),0,0,f(.25f)},0)-.75)<1e-9);
    clearing::mvx::Block block;
    block.fill(1);
    auto a=clearing::inspection::sculpt({{{0,0,0},block}},{0,1},128,{{1,0,0,0}});
    Library lib(a,true);
    Vec centre{.0625,.0625,.0625};
    auto d=lib.scoop({},centre,5);
    double cells=lib.removedVolume(d)*128*128*128;
    double ball=4*std::numbers::pi*125/3;
    std::cout<<"Sphere volume "<<cells<<" vs "<<ball<<" cells\n";
    check(cells>=ball && cells<ball*1.03);
    check(lib.scoop(d,centre,5)==d);
    check(lib.decode(4,lib.encode(4,d))==d);
    double range=2;
    auto hit=lib.pick(d,centre,{1,0,0},range);
    check(hit && std::abs(hit->x*128-13)<.1);
    check(lib.packedCell(0,0)==1 && lib.packedCell(0,4095)==1);
}
// Reconstruct every referenced vertex as the raster shader would. Compare
// the edited block patches against a fresh extraction, including decoration.
double verify(Pages &p,Words &gpu,const Library &lib,const Damage &d) {
    for(auto &[at,w]:p.writes) {
        check(at>=p.start && at+w.size()<=gpu.size());
        std::copy(w.begin(),w.end(),gpu.begin()+at);
    }
    p.writes.clear();
    Ranges ranges;
    auto fresh=stoveSurface(lib.source,Path::greedy,lib.expand(d),lib.full,ranges);
    std::vector<preview::IndexRange> draw;
    p.draw(4,0,draw);
    size_t next=0;
    double v=0;
    Vec tri[3];
    for(auto r:draw)for(unsigned j=0;j<r.count;++j) {
        auto &vert=fresh.vertices.at(fresh.indices.at(next));
        unsigned at=gpu.at(r.first+j),code=gpu.at(at);
        auto get=[&](unsigned i){return std::bit_cast<float>(gpu.at(i));};
        unsigned axis=(code>>31)?((code>>25)&7):code>>27;
        bool face=(code>>30)==2;
        unsigned attr=at-(code&0x1fffffffu);
        for(int i=0;i<3;++i) {
            float x=code>>31?get(at+1+i):(int(code>>(i*9)&511)-256)/128.f;
            float n=face?get(attr+i):int(axis/2)==i?(axis%2?-1.f:1.f):0;
            check(x==vert.point[i] && n==vert.normal[i]);
        }
        tri[next%3]={vert.point[0],vert.point[1],vert.point[2]};
        unsigned color=face?gpu.at(attr+3):code>>31?code&0x1ffffffu:gpu.at(at+1);
        check(color==vert.color);
        if(++next%3==0)v+=dot(tri[0],cross(tri[1],tri[2]));
    }
    check(next==fresh.indices.size());
    return v/6;
}
void oak() {
    auto a=clearing::woodcraft::oldOak();
    compression(a);
    check(a.words[10]>1000 && a.words[9]>100000);
    Library lib(a,true);
    auto point=[&](const Damage &d) {
        double limit=3;
        return lib.pick(d,{.005,.63,1},{0,0,-1},limit).value();
    };
    auto front=point({});
    auto round=lib.scoop({},front,12);
    auto both=lib.scoop(round,front+Vec{.04,0,0},12,true);
    check(point(round).z<front.z-.09 && point({})==front);
    check(lib.removedVolume(both)>lib.removedVolume(round));
    check(difference(both,both).empty() && difference(round,both)==difference(both,round));
    auto data=lib.encode(4,both);
    check(lib.decode(4,data)==both);
    auto refused=[&](unsigned id,const Words &record){
        try {lib.decode(id,record);}catch(const std::runtime_error &){return true;}
        return false;
    };
    check(refused(5,data));
    data.back()^=1;
    check(refused(4,data));
    data.resize(data.size()/2);
    check(refused(4,data));
    Pages p;
    p.start=unsigned(lib.packed.size());
    p.limit=p.start+yardWords(true);
    p.mesh(lib,Path::greedy);
    Words gpu(p.limit);
    auto whole=verify(p,gpu,lib,{});
    p.update(lib,Path::greedy,5,round);
    auto unrelated=p.copies.at(5).volume.first;
    for(auto &d:{round,both,Damage{}}) {
        p.update(lib,Path::greedy,4,d);
        check(p.copies.at(5).volume.first==unrelated && p.copies.at(5).damage==round);
        double removed=whole-verify(p,gpu,lib,d);
        std::cout<<"Removed "<<removed<<" vs "<<lib.removedVolume(d)<<" m3\n";
        check(std::abs(removed-lib.removedVolume(d))<1e-7);
    }
}
} // namespace
int main(int argc,char **argv) {
    check(argc==2);
    compression(clearing::inspection::stove(argv[1]));
    compression(clearing::masonry::arch());
    compression(clearing::woodcraft::stump());
    sphere();
    oak();
}
