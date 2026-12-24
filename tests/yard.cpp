#include "yard.hpp"
#include <algorithm>
#include <bit>
#include <iostream>

using namespace clearing::inspection;
using spatial::Vec;
void ensure(bool ok) {
    if(!ok) throw std::logic_error("Yard comparison failed");
}
template<class F> void reject(F f) {
    try { f(); } catch(const std::exception &) { return; }
    throw std::logic_error("Invalid operation succeeded");
}
void match(const Words &gpu,const Pages &pages,unsigned id,const preview::Indexed &oracle) {
    std::vector<preview::IndexRange> draws;
    pages.draw(id,3,draws);
    size_t j=0;
    for(auto r:draws) {
        ensure(r.placement==3);
        for(unsigned i=0;i<r.count;++i) {
            auto address=gpu.at(r.first+i);
            auto word=gpu.at(address++);
            auto &v=oracle.vertices.at(oracle.indices.at(j++));
            if(word>>31) {
                for(auto f:v.point) ensure(std::bit_cast<float>(gpu.at(address++))==f);
                for(auto f:v.normal) ensure(std::bit_cast<float>(gpu.at(address++))==f);
            } else {
                unsigned axis=word>>27;
                for(int a=0;a<3;++a) {
                    ensure(v.point[a]*128==int((word>>(9*a))&511)-256);
                    ensure(v.normal[a]==(int(axis/2)==a ? (axis%2?-1:1) : 0));
                }
            }
            ensure(v.color==gpu.at(address));
        }
    }
    ensure(j==oracle.indices.size());
}
void verifyVolume(const Library &lib,const Words &gpu,unsigned dir,const Assets &full) {
    auto &w=full.words;
    for(unsigned k=0;k<lib.slots;++k) {
        auto ptr=gpu.at(dir+k),base=lib.base(k);
        if(!base) { ensure(!ptr); continue; }
        auto mask=ptr>>31 ? ptr&0x7fffffffu : 0;
        if(mask) ptr=gpu.at(mask);
        for(unsigned i=0;i<4096;++i) {
            unsigned v=gpu.at(ptr+i/2)>>(i%2*16)&65535;
            unsigned raw=(v&31)|((v>>5&15)<<12)|((v>>9)<<20);
            if(mask && (gpu.at(mask+1+i/32)>>(i%32)&1)) raw=0;
            ensure(raw==w[base+i]);
        }
    }
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    auto source=stove(argv[1]);
    Library lib(source);
    verifyVolume(lib,lib.packed,lib.directory,source);
    double limit=4;
    auto point=lib.pick({},Vec{0,.56,2},Vec{0,0,-1},limit);
    ensure(point && limit<2);
    auto first=lib.cut({},*point,12);
    auto both=lib.cut(first,*point+Vec{.52,0,0},17);
    ensure(!first.empty() && both.size()>first.size());
    auto record=lib.encode(4,both);
    ensure(lib.decode(4,record)==both);
    reject([&]{lib.decode(5,record);});
    record.back()^=1;
    reject([&]{lib.decode(4,record);});
    record.pop_back();
    reject([&]{lib.decode(4,record);});
    for(auto path:{Path::faces,Path::greedy}) {
        Pages pages;
        pages.start=unsigned(lib.packed.size());
        pages.limit=pages.start+4*1024*1024;
        auto gpu=lib.packed;
        gpu.resize(pages.limit);
        auto apply=[&]{
            for(auto &[address,w]:pages.writes) {
                ensure(address>=pages.start && address+w.size()<=pages.limit);
                std::copy(w.begin(),w.end(),gpu.begin()+address);
            }
            pages.writes.clear();
        };
        pages.mesh(lib,path);
        apply();
        auto initial=pages.live();
        Ranges ranges;
        auto original=stoveSurface(source,path,{},lib.full,ranges);
        Stream encoded(original,pages.start);
        std::cout<<names[int(path)]<<" float bytes "<<original.bytes()<<" packed "<<initial
                 <<" grid "<<encoded.exact<<" fallback "<<encoded.floating<<std::endl;
        ensure(encoded.exact && encoded.floating && initial<original.bytes());
        for(unsigned id=0;id<1000;++id) {
            std::vector<preview::IndexRange> draws;
            pages.draw(id,id,draws);
            ensure(draws.size()==1 && draws[0].count==original.indices.size());
        }
        auto compare=[&](unsigned id,const Damage &d) {
            auto fresh=source;
            for(auto &[k,mask]:d)
                for(unsigned i=0;i<4096;++i)
                    if((mask[i/32]>>(i%32))&1) fresh.words[lib.base(k)+i]=0;
            verifyVolume(lib,gpu,pages.copies.at(id).volume.first,fresh);
            auto full=stoveSurface(fresh,path,{},lib.full,ranges);
            match(gpu,pages,id,full);
        };
        pages.update(lib,path,4,first);
        apply();
        auto previous=pages.copies.at(4).patches;
        pages.update(lib,path,4,both);
        for(auto &[k,p]:previous) {
            ensure(pages.copies.at(4).patches.at(k).storage.first==p.storage.first);
            if(p.storage.count) ensure(!pages.writes.contains(p.storage.first));
        }
        pages.update(lib,path,17,first);
        apply();
        compare(4,both);
        compare(17,first);
        match(gpu,pages,5,original);
        auto staged=pages;
        staged.limit=staged.start+staged.common.count;
        reject([&]{staged.update(lib,path,10,both);});
        ensure(!pages.copies.contains(10));
        for(int n=0;n<10;++n) {
            pages.evict(4);
            pages.update(lib,path,4,both);
            apply();
        }
        compare(4,both);
        compare(17,first);
        pages.update(lib,path,4,{});
        pages.evict(17);
        ensure(pages.live()==initial && pages.copies.empty());
        match(gpu,pages,4,original);
    }
}
