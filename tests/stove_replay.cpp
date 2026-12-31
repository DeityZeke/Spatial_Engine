#include "terrain.hpp"
#include "yard.hpp"
#include "../benchmarks/sx_ray.hpp"
#include <iostream>
#include <filesystem>
#include <source_location>

namespace {
using namespace clearing;
namespace yard=clearing::inspection;
namespace sx=sxray;
void requireCheck(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("stove_replay.cpp "+std::to_string(loc.line()));
}

// A temporary observation window along the actual surveyed vein. Withhold
// one intervening cell and keep the farther, known surface as evidence.
void obstruction(Terrain &t,Walker &w){
    t.visit(w,4);
    auto target=t.target(w);
    requireCheck(target && target->kind==Rock::copper && target->metres>2);
    auto [x,y,z]=target->cell;
    Vec p{double(x),double(y),double(z)};
    spatial::Scene scene;
    scene.items.push_back({2,spatial::Box{p,p+Vec{1,1,1}},0});
    scene.items.push_back({1,spatial::GridBox{{x*1024,y*1024,z*1024},{(x+1)*1024,(y+1)*1024,(z+1)*1024}},0});
    for(int k:{0,-2,2}){
        scene.unavailable.clear();
        if(k)scene.unavailable.push_back({p+Vec{0,0,double(k)},p+Vec{1,1,double(k+1)}});
        auto hit=scene.first(w.eye,w.forward(),14);
        requireCheck(hit.complete==(k>=0) && hit.closestKnown && hit.closestKnown->id==1);
        requireCheck(hit.closestKnown->metres==target->metres);
    }
}

// Read the yard's private removal bits without changing its shared source.
std::vector<sx::Cell> extract(const yard::Library &lib,const yard::Damage &cut){
    auto &w=lib.source.words;
    std::vector<sx::Cell> cells;
    cells.reserve(lib.source.cells[0]);
    for(auto k:lib.full){
        auto pos=cut.find(k);
        if(pos!=cut.end())requireCheck(pos->second.clips.empty());
        int bx=int(k%w[4])*16,by=int(k/w[4]%w[5])*16,bz=int(k/(w[4]*w[5]))*16;
        auto base=lib.base(k);
        for(int j=0;j<4096;++j){
            if(!w[base+j] || (pos!=cut.end() && (pos->second[j/32]>>(j%32)&1)))continue;
            cells.push_back({{bx+(j&15),by+((j>>4)&15),bz+(j>>8)},w[base+j]});
        }
    }
    return cells;
}
void rays(const yard::Library &lib,const yard::Damage &cut,Vec site) {
    auto cells=extract(lib,cut);
    requireCheck(cells.size()<lib.source.cells[0]);
    auto &w=lib.source.words;
    Vec corner{double(int32_t(w[0])),double(int32_t(w[1])),double(int32_t(w[2]))};
    // A missing front tile affects only this observation. It must never
    // modify the persistent damage mask or turn into a clear sight line.
    int x=(-int(corner.x))&~3,y=(int(.56*128)-int(corner.y))&~3;
    int missing=0,hits=0,changed=0;
    for(int k=0;k<8;++k)cells.push_back({{x+(k&3),y+(k>>2),255},sx::unknown});
    for(auto mode:{sx::dda,sx::mvx16,sx::packed}){
        sx::Grid grid(256,cells,mode);
        sx::Work work;
        for(int j=0;j<256;j+=4)for(int i=0;i<256;i+=4){
            std::array<sx::Ray,16> lanes;
            std::array<sx::Hit,16> packet;
            for(int l=0;l<16;++l)
                lanes[l]={{i+.375+(l&3),j+.625+(l>>2),257},{0,0,-1},258};
            if(mode==sx::packed)grid.packet(lanes,packet,work);
            for(int l=0;l<16;++l){
                auto &r=lanes[l];
                auto actual=grid.trace(r,work);
                if(mode==sx::packed)requireCheck(packet[l].value==actual.value &&
                        packet[l].p==actual.p && packet[l].entry==actual.entry);
                if(i==x && j==y && l<8){
                    requireCheck(actual.value==sx::unknown && actual.entry==1);
                    ++missing;
                    continue;
                }
                double limit=r.end/128,whole=limit;
                auto eye=site+(corner+r.p)*(1./128);
                auto point=lib.pick(cut,eye-site,r.d,limit);
                requireCheck(bool(point)==bool(actual.value) && actual.value!=sx::unknown);
                if(point) {
                    ++hits;
                    requireCheck(std::abs(limit*128-actual.entry)<1.e-4);
                }
                if(mode==sx::packed){
                    lib.pick({},eye-site,r.d,whole);
                    changed+=std::abs(whole-limit)>1.e-8;
                }
            }
        }
    }
    requireCheck(missing==24 && changed>0);
    std::cout<<" cells "<<cells.size()-8<<" missing "<<missing<<" hits "<<hits<<" changed "<<changed;
}
void replay(const char *label,const yard::Library &lib,const save::Bytes &bytes){
    Walker w;
    auto t=Terrain::restore(bytes,w);
    obstruction(t,w);
    auto place=[](const Terrain &site,unsigned id){
        int x=-20+4*int(id%10),z=120+4*int(id/10);
        int y=site.world().surface(x,z);
        for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)
            y=std::max(y,site.world().surface(x+i,z+j));
        Vec p{x+.5,double(y),z+.5};
        requireCheck(site.materialAt(p)==Rock::air);
        return p;
    };
    constexpr unsigned selected=45;
    auto p=place(t,selected);
    auto pick=[&](Vec anchor,const yard::Damage &damage) {
        double limit=4;
        auto eye=anchor+Vec{0,.56,2};
        auto hit=lib.pick(damage,eye-anchor,{0,0,-1},limit);
        return std::pair{hit,limit};
    };
    auto [hit,dist]=pick(p,{});
    requireCheck(hit.has_value());
    auto damage=lib.cut({},*hit,12);
    yard::Pages pages;
    pages.start=unsigned(lib.packed.size());pages.limit=pages.start+1024*1024;
    auto load=[&](const yard::Damage &d){
        pages.update(lib,yard::Path::native,selected,d);
        requireCheck(pages.copies.size()==1 && pages.allocated.size()==1);
        pages.writes.clear();
    };
    load(damage);
    auto live=pages.live();
    requireCheck(live==4*lib.overlaySize(damage));
    t.visitWest(w,7);
    auto home=t.checkpoint(w);
    // Bind a single private edit to this exact site, slot and library.
    // Replaying it on a different observed terrain must fail closed.
    auto archive=lib.encode(selected,damage);
    spatial::records::Writer saved;
    saved.put(0x31565453);
    saved.put(spatial::records::checksum(home));
    saved.put(selected);
    saved.vec(p);
    for(auto word:archive)saved.put(word);
    spatial::records::seal(saved);
    auto read=[&](spatial::records::View host){
        auto r=spatial::records::openChecked(saved.data);
        spatial::records::valid(r.get()==0x31565453 && r.get()==spatial::records::checksum(host));
        unsigned id=r.get();
        spatial::records::valid(id==selected && r.vec()==p);
        yard::Words words;
        while(!r.rest.empty())words.push_back(r.get());
        return lib.decode(id,words);
    };
    bool rejected=false;
    try{read(bytes);}catch(const std::invalid_argument &){rejected=true;}
    requireCheck(rejected);
    pages.evict(selected);
    requireCheck(!pages.live() && pages.copies.empty() && pages.allocated.empty());
    auto t2=Terrain::restore(home,w);
    auto copy=read(t2.checkpoint(w));
    requireCheck(copy==damage && place(t2,selected)==p);
    load(copy);
    requireCheck(pages.live()==live);
    for(unsigned id=0;id<100;++id){
        auto q=place(t2,id);
        auto [point,d]=pick(q,id==selected?copy:yard::Damage{});
        if(id==selected)requireCheck(d>dist);
        else requireCheck(d==dist && point==hit && !pages.copies.contains(id));
    }
    std::cout<<label<<" shared "<<lib.packed.size()*4<<" private "<<live<<" saved "<<archive.size()*4<<" bound "<<saved.data.size();
    rays(lib,copy,p);
    std::cout<<'\n';
}
}
int main(int argc,char **argv){
    auto source=yard::stove(std::filesystem::path(__FILE__).parent_path().parent_path());
    yard::Library lib(source);
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    Walker w;
    t.visit(w,4);
    replay("fresh",lib,t.checkpoint(w));
    for(int i=1;i<argc;++i)replay(argv[i],lib,save::read(argv[i]));
}
