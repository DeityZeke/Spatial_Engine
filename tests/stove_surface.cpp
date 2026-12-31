// Surveyed stove surface and native inspection replay.
#include "terrain.hpp"
#include "yard.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <source_location>
#ifdef STOVE_SURFACE_GPU
#include "preview.hpp"
#endif

namespace {
using namespace clearing;
using namespace clearing::inspection;
using Clock=std::chrono::steady_clock;
using Draws=std::vector<preview::IndexRange>;
namespace fs=std::filesystem;
constexpr unsigned id=45;
void check(bool ok,std::source_location at=std::source_location::current()){
    if(!ok)throw std::runtime_error("stove_surface.cpp "+std::to_string(at.line()));
}
double ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
struct Witness {int x,y,z;unsigned index;const char *name;};
constexpr Witness witnesses[]{
    {65,14,43,1,"Cast iron 0"},{26,19,46,7,"Iron raised 2"},
    {22,25,51,11,"Brass 2"},{-37,45,33,16,"Ember 4"}};
Assets inspect(const fs::path &root,const Library &lib) {
    std::ifstream f(root/"examples/Cast_iron_stove.mvx",std::ios::binary);
    mvx::Bytes file{std::istreambuf_iterator<char>(f),{}};
    mvx::Reader reader{file};
    auto header=reader.header(1,497);
    std::map<mvx::Key,mvx::Block> blocks;
    for(int i=0;i<497;++i){
        auto k=reader.key();
        check(blocks.emplace(k,reader.block()).second);
    }
    auto &w=lib.source.words;
    Words colors(w.begin()+w[7],w.begin()+w[7]+17);
    auto list=mvx::between(header,"\"palette\":[","]");
    for(unsigned i=0;i<17;++i){
        auto name=mvx::between(list,"\"name\":\"","\"");
        auto hex=mvx::between(list,"\"color\":\"#","\"");
        check(std::stoul(std::string(hex),nullptr,16)==colors[i]);
        for(auto p:witnesses)if(p.index==i)check(name==p.name);
        list.remove_prefix(list.find('}')+1);
    }
    for(auto p:witnesses){
        int closest=-10000;
        unsigned word=0;
        for(auto &[k,b]:blocks)if(k[0]==int(std::floor(p.x/16.)) && k[1]==p.y/16)
            for(int z=0;z<16;++z){
                unsigned v=b[(p.x&15)+16*(p.y%16+16*z)];
                if(v && k[2]*16+z>closest){closest=k[2]*16+z;word=v;}
            }
        check(closest==p.z && word==p.index);
    }
    // The scoop tool requires the fitted-cell directory. Supply one unused
    // legal slope in a scratch image. No source cell refers to it.
    auto copy=clearing::inspection::sculpt(blocks,colors,128,{{1,0,0,0}});
    Library scratch(copy);
    check(lib.full==scratch.full);
    for(auto k:lib.full)for(unsigned j=0;j<4096;++j)
        check(lib.packedCell(k,j)==scratch.packedCell(k,j));
    return copy;
}
size_t bytes(const Pages &p){
    size_t n=0;
    for(auto &[_,w]:p.writes)n+=4*w.size();
    return n;
}
void verify(const Library &lib,const Damage &d,Vec anchor) {
    for(auto p:witnesses)for(double z:{2.25,12.}) {
        Vec eye=anchor+Vec{(p.x+.375)/128,(p.y+.625)/128,z};
        double distance=14;
        auto hit=lib.pick(d,eye-anchor,{0,0,-1},distance);
        check(hit && std::abs(distance-(z-(p.z+1)/128.))<1.e-10);
        auto &w=lib.source.words;
        unsigned x=p.x-int32_t(w[0]),y=p.y-int32_t(w[1]),k=p.z-int32_t(w[2]);
        check(lib.packedCell(x/16+w[4]*(y/16+w[5]*(k/16)),x%16+16*(y%16+16*(k%16)))==p.index);
    }
}
// Compare every drawn corner after resolving relocation and reuse. Grid
// vertices occupy two words, float position/normal/colour vertices eight.
void compare(const Words &image,const Draws &draw,const preview::Indexed &full) {
    Stream control(full,0);
    size_t i=0;
    for(auto r:draw)for(unsigned j=0;j<r.count;++j) {
        auto a=image.at(image.at(r.first+j));
        auto from=image.at(r.first+j),to=control.words.at(i++);
        for(unsigned n=0;n<(a>>31?8u:2u);++n)check(image.at(from+n)==control.words.at(to+n));
    }
    check(i==full.indices.size());
}
#ifdef STOVE_SURFACE_GPU
void gpuCheck(const fs::path &dir,const Library &lib,const Pages &p,const Words &image,
              const Draws &draw,const preview::Indexed &full,Vec anchor) {
    auto prefix=(dir/"yard").string();
    auto shader=prefix+".comp.spv";
    unsigned start=unsigned(image.size());
    Stream replacement(full,start);
    preview::Vulkan gpu(shader.c_str(),nullptr,lib.packed,prefix.c_str(),
                        image.size()-p.start+replacement.words.size());
    preview::Vulkan::Write shared{p.start,std::span(image).subspan(p.start,p.common.count)};
    std::vector<preview::Vulkan::Write> writes;
    for(auto &[k,w]:p.writes)writes.push_back({k,w});
    auto volume=p.copies.at(id).volume;
    preview::Vulkan::Write control{volume.first,p.writes.at(volume.first)};
    auto begin=Clock::now();
    gpu.uploadWords({&control,1});
    std::cout<<" native_upload_ms "<<ms(begin);
    gpu.uploadWords({&shared,1});
    begin=Clock::now();
    gpu.uploadWords(writes);
    std::cout<<" patch_upload_ms "<<ms(begin);
    preview::Vulkan::Write complete{start,replacement.words};
    gpu.uploadWords({&complete,1});
    Draws all{{start,unsigned(full.indices.size()),0}};
    auto pose=[&](unsigned directory){
        float v[]{float(anchor.x),float(anchor.y),float(anchor.z),directoryWord(directory)};
        gpu.uploadSamples(v,{},true);
    };
    for(double z:{2.25,12.}) {
        preview::Camera camera{};
        camera.eye[0]=float(anchor.x);
        camera.eye[1]=float(anchor.y+.95);
        camera.eye[2]=float(anchor.z+z);
        camera.forward[2]=-1;
        camera.daylight=5;
        camera.lowerExtinction=1;
        auto frame=[&](const Draws &ranges) {
            camera.rain=ranges.empty()?0:3;
            auto result=gpu.draw(camera,{},{},{1,0,0},{},ranges);
            return Words(result.begin(),result.end());
        };
        pose(lib.directory);
        auto before=frame({});
        pose(p.copies.at(id).volume.first);
        auto native=frame({});
        auto nativeStats=gpu.retire();
        auto patch=frame(draw);
        auto stats=gpu.retire();
        check(patch==frame(all));
        unsigned covered=0,changed=0,diff=0;
        for(size_t i=0;i<patch.size();++i){
            auto solid=[](unsigned v){return (v&0xffffff)!=0;};
            covered+=solid(patch[i]);
            diff+=solid(patch[i])!=solid(native[i]);
            changed+=solid(before[i])!=solid(native[i]);
        }
        check(covered && changed && diff*100<covered);
        std::cout<<" view "<<z<<" covered "<<covered<<" changed "<<changed
                 <<" native_diff "<<diff<<" raster_ms "<<stats.rasterMs<<" native_gpu_ms "<<nativeStats.computeMs;
        // Compare only common foreground. Background pixels include the
        // ground and sky in albedo mode, and coverage has its own count.
        auto compareChannel=[&](int mode,int tolerance) {
            camera.daylight=float(mode);
            auto direct=frame({}),derived=frame(draw);
            check(derived==frame(all));
            unsigned mismatches=0;
            for(size_t i=0;i<patch.size();i++) {
                if(!(native[i]&0xffffff) || !(patch[i]&0xffffff))continue;
                for(int shift:{0,8,16}) {
                    int a=(direct[i]>>shift)&255,b=(derived[i]>>shift)&255;
                    if(std::abs(a-b)>tolerance){++mismatches;break;}
                }
            }
            return mismatches;
        };
        auto normals=compareChannel(4,1),materials=compareChannel(3,0);
        std::cout<<" normal_diff "<<normals<<" albedo_diff "<<materials;
        check(normals*100<covered && materials*100<covered);
        // Aim pixel (960,540) through the same source-cell witness. Its
        // centre lies half a pixel down and right of the optical axis.
        camera.daylight=3;
        for(auto w:witnesses){
            double shift=.5*(z-(w.z+1)/128.)/974.1858;
            camera.eye[0]=float(anchor.x+(w.x+.375)/128.-shift);
            camera.eye[1]=float(anchor.y+(w.y+.625)/128.+shift);
            auto color=lib.source.words.at(lib.source.words[7]+w.index);
            constexpr unsigned pixel=540*1920+960;
            check((frame({})[pixel]&0xffffff)==color);
            check((frame(draw)[pixel]&0xffffff)==color);
        }
    }
}
#endif
void run(const Library &source,const Library &lib,const save::Bytes &survey,[[maybe_unused]] fs::path shader) {
    Walker home;
    auto site=Terrain::restore(survey,home);
    auto anchor=[&](int x,int z){
        int y=site.world().surface(x,z);
        Vec p{x+.5,double(y),z+.5};
        check(Geology::solid(site.materialAt(p-Vec{0,.001,0})) && site.materialAt(p)==Rock::air);
        verify(source,{},p);
        return p;
    };
    auto a=anchor(0,136),b=anchor(-16,120);
    double reach=4;
    auto eye=a+Vec{20.75/128,219.375/128,2.25};
    auto hit=lib.pick({},eye-a,{0,0,-1},reach);
    check(hit && hit->z<0);
    auto cut=lib.scoop({},*hit,17);
    auto saved=lib.encode(id,cut);
    site=Terrain::restore(site.checkpoint(home),home);
    check(site.checkpoint(home)==survey && anchor(0,136)==a);
    check(lib.decode(id,saved)==cut);
    verify(lib,cut,a);
    verify(lib,cut,b);
    unsigned clips=0,shaped=0,removed=0;
    for(auto &[k,m]:cut) {
        clips+=unsigned(m.clips.size());
        for(unsigned j=0;j<4096;++j){
            bool gone=m[j/32]>>(j%32)&1;
            removed+=gone;
            if(gone || m.clips.contains(j))shaped+=lib.packedCell(k,j)>4095;
        }
    }
    check(clips && shaped && removed);
    Pages native,p;
    native.start=p.start=unsigned(lib.packed.size());
    native.limit=p.limit=p.start+yardWords(true);
    p.mesh(lib,Path::greedy);
    Words image=lib.packed;
    auto publish=[&]{
        for(auto &[k,w]:p.writes){
            if(image.size()<k+w.size())image.resize(k+w.size());
            std::copy(w.begin(),w.end(),image.begin()+k);
        }
    };
    publish();
    p.writes.clear();
    Draws original;
    p.draw(id,0,original);
    auto start=Clock::now();
    native.update(lib,Path::native,id,cut);
    double nativeMs=ms(start);
    start=Clock::now();
    p.update(lib,Path::greedy,id,cut);
    double updateMs=ms(start);
    publish();
    Draws draw;
    p.draw(id,0,draw);
    Ranges ranges;
    start=Clock::now();
    auto full=stoveSurface(lib.source,Path::greedy,lib.expand(cut),lib.full,ranges);
    double rebuildMs=ms(start);
    compare(image,draw,full);
    check(p.live()==p.common.count*4+bytes(p) && native.live()==bytes(native));
    std::cout<<" source_B "<<source.packed.size()*4<<" shared "<<p.start*4<<" common "<<p.common.count*4<<" native_B "<<bytes(native)
             <<" dirty_B "<<bytes(p)<<" indexed_B "<<full.bytes()<<" full_stream_B "<<Stream(full,0).words.size()*4
             <<" original_tri "<<original.at(0).count/3<<" edited_tri "<<full.indices.size()/3
             <<" removed "<<removed<<" clips "<<clips<<" shaped "<<shaped<<" changed "<<cut.size()
             <<" dirty "<<lib.affected(cut).size()<<" draws "<<draw.size()
             <<" native_ms "<<nativeMs<<" update_ms "<<updateMs<<" rebuild_ms "<<rebuildMs;
#ifdef STOVE_SURFACE_GPU
    gpuCheck(shader,lib,p,image,draw,full,a);
#endif
    p.writes.clear();
    p.update(lib,Path::greedy,id,cut);
    check(p.writes.empty());
    p.evict(id);
    check(p.live()==4*p.common.count);
    std::cout<<'\n';
}
}
int main(int argc,char **argv) try {
    auto root=fs::path(__FILE__).parent_path().parent_path();
    auto asset=stove(root);
    Library original(asset);
    auto edit=inspect(root,original);
    Library scratch(edit);
    auto dir=fs::path(argv[0]).parent_path();
    if(argc==1){
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        run(original,scratch,t.checkpoint(w),dir);
    }
    for(int i=1;i<argc;++i)run(original,scratch,save::read(argv[i]),dir);
} catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
