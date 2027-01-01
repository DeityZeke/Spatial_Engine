#include "voxel_mesh.hpp"
#include <bit>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <source_location>
#include <sstream>
namespace {
using namespace voxel;
void check(bool ok,std::source_location s=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Voxel check failed at line "+std::to_string(s.line()));
}
void reject(auto action) {
    try {action();}
    catch(const std::exception &) {return;}
    check(false);
}
Mesh parse(const char *text) {
    std::istringstream in(text);
    return parseObj(in);
}
const char *cube=R"(# Six surfaces with negative indices, materials and slash syntax
v -1 -1 -1
v  1 -1 -1
v  1  1 -1
v -1  1 -1
v -1 -1  1
v  1 -1  1
v  1  1  1
v -1  1  1
vt 0 0
vn 0 0 -1
f 1/1/1 2/1/1 3/1/1 4/1/1
f -4 -3 -2 -1
f 1 2 6 5
f 2 3 7 6
f 1 4 8 5
usemtl Brass
f 4 3 7 8
)";
void shapes() {
    auto mesh=parse(cube);
    check(mesh.size()==12);
    auto shell=raster(mesh,{8});
    // Each side includes precisely the outermost layer. Shared corners
    // and diagonals are owned only once.
    check(shell.cells==8*8*8-6*6*6 && shell.at({0,7,0})==11 && !shell.at({0,1,0}));
    auto solid=raster(mesh,{8,4,true});
    check(solid.cells==8*8*8 && solid.at({0,2,0})==4);
    check(solid.inspection().cells[0]==512);
    mesh.resize(10);
    auto openBox=raster(mesh,{8,4,true});
    check(!openBox.at({0,1,0}) && openBox.cells==shell.cells-36);
    auto outline=parse("v 0 0 0\nv 4 0 0\nv 4 1 0\nv 1 1 0\nv 1 4 0\nv 0 4 0\nf 1 2 3 4 5 6\n");
    auto flat=raster(outline,{17});
    check(flat.cells==17*5*2-25 && flat.at({-6,14,0}) && !flat.at({5,14,0}));
    auto turned=raster(outline,{17,5,false,true});
    check(turned.cells==flat.cells && turned.at({-6,0,-6})==5);
    auto diagonal=parse("v 0 0 0\nv 2 0 2\nv 2 2 2\nv 0 2 0\nf 1 2 3 4\n");
    auto sheet=raster(diagonal,{32});
    for(int z=-16;z<16;++z)for(int x=-16;x<16;++x)
        check(bool(sheet.at({x,5,z}))==(std::abs(x-z)<=1));
    std::swap(diagonal[0].triangle.a,diagonal[0].triangle.c);
    check(raster(diagonal,{32}).chunks==sheet.chunks);
}
void errors() {
    for(auto s:{"","v 0 0 0\nf 1 2 3","v inf 2 0","v 0 0 0\nf 1 1 1",
                "v 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 3/1","v 0 0 0\nf -2 0 3",
                "v 1 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3//"})reject([&]{parse(s);});
    reject([]{raster(parse(cube),{193});});
    reject([]{raster(parse(cube),{8,0});});
    reject([]{raster({{{{0,1,0},{0,1,0},{0,1,0}},1}},{8});});
}
void formats() {
    Object asset;
    asset.put({-1,0,-16},8);asset.put({-17,5,3},9);
    check(asset.chunks.size()==2 && asset.at({-1,0,-16})==8);
    asset.put({-17,5,3},0);
    check(asset.chunks.size()==1 && asset.cells==1);
    reject([&]{asset.put({256,0,0},1);});
    reject([&]{asset.put({0,0,0},25);});
    for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x)
        asset.put({x,y,z},1+x%2);
    auto bytes=encode(asset);
    check(decodeAsset(bytes).chunks==asset.chunks);
    // Independently consume both compressed and raw chunks with the shared fixture reader.
    Reader r{bytes};
    auto h=r.header(1,2);
    check(h.find("microvoxel-studio-v2")!=View::npos);
    for(auto &[key,data]:asset.chunks){check(r.key()==key);check(r.block()==data);}
    check(r.pos==bytes.size());
    for(auto i:{0u,4u,20u,unsigned(bytes.size()-1)}) {
        auto bad=bytes;bad[i]^=255;
        reject([&]{decodeAsset(bad);});
    }
    auto truncated=bytes;
    truncated.pop_back();reject([&]{decodeAsset(truncated);});
    bytes.push_back(0);reject([&]{decodeAsset(bytes);});
    auto path=std::filesystem::temp_directory_path()/("voxel test "+std::to_string(std::random_device{}())+".mvx");
    save(asset,path,false);
    auto edited=open(path,{});
    edited.put({1,1,1},11);
    reject([&]{save(edited,path,false);});
    check(open(path,{}).chunks==asset.chunks);
    save(edited,path,true);
    check(open(path,{}).chunks==edited.chunks);
    std::filesystem::remove(path);
}
void templates() {
    namespace art=clearing::authored;
    Object obj;
    obj.scale=256;
    obj.name="Fluted cup";
    obj.labels[19]="Custom glaze";
    obj.palette[19]=0x881337;
    // Address all native shape/orientation pairs. Coordinates cross both
    // signed axes and chunk boundaries.
    for(unsigned s=0;s<art::shapeNames.size();++s)for(unsigned r=0;r<24;++r)
        obj.put({int(r)-12,int(s)-7,-1},(r<<20)|(s<<12)|19);
    auto extended=encode(obj);
    View tag="spatial-shaped-v1";
    auto first=std::search(extended.begin(),extended.end(),tag.begin(),tag.end());
    check(first!=extended.end());
    auto copy=decodeAsset(extended);
    // A v2-labelled stream may never introduce an extended cell.
    auto insertion=extended.erase(first,first+tag.size());
    View old="microvoxel-studio-v2";
    extended.insert(insertion,old.begin(),old.end());
    auto length=unsigned(extended[4])+256u*extended[5]+old.size()-tag.size();
    extended[4]=uint8_t(length);extended[5]=uint8_t(length>>8);
    reject([&]{decodeAsset(extended);});
    check(copy.cells==art::shapeNames.size()*24 && copy.chunks==obj.chunks && copy.scale==256 && copy.variation);
    check(copy.labels==obj.labels && copy.palette==obj.palette && copy.name==obj.name);
    auto image=copy.inspection();
    check(image.shaped[0]==(art::shapeNames.size()-1)*24 && image.words[3]==256);
    constexpr unsigned cuts[]={0,1,1,2,1,5,16,1,1,1,1,1,1,1,1,1,4,2,4,1,3,1,1,1,1};
    for(unsigned s=0;s<art::shapeNames.size();++s)for(unsigned r=0;r<24;++r) {
        auto a=clearing::inspection::planes(image.words,(s<<12)|(r<<20)|19);
        check(image.words[a]==cuts[s]);
        for(unsigned axis=0;axis<3;++axis) {
            auto next=art::turn(r,axis);
            auto b=clearing::inspection::planes(image.words,(s<<12)|(next<<20)|19);
            for(unsigned i=0;i<cuts[s];++i) {
                auto plane=[&](unsigned address) {
                    std::array<float,4> m;
                    for(unsigned j=0;j<4;++j)m[j]=std::bit_cast<float>(image.words[address+1+i*4+j]);
                    return m;
                };
                // A positive quarter-turn maps the next basis vector to
                // its successor. The plane offset stays invariant.
                auto from=plane(a), to=plane(b);
                unsigned u=(axis+1)%3,v=(axis+2)%3;
                check(from[axis]==to[axis] && from[u]==to[v] && -from[v]==to[u] && from[3]==to[3]);
            }
            for(int n=1;n<4;++n)next=art::turn(next,axis);
            check(next==r);
        }
    }
    reject([&]{art::turn(24,0);});
    reject([&]{art::turn(0,3);});
    for(unsigned word:{0x1000u,0x19001u,(24u<<20)|1,0x80000001u,4095u})
        reject([&]{copy.put({0,0,0},word);});
    check(copy.chunks==obj.chunks);
    copy.scale=127;
    reject([&]{encode(copy);});
    reject([]{raster(parse(cube),{8,1,false,false,0});});
    auto imported=raster(parse(cube),{8,21,true,false,256});
    check(imported.scale==256 && imported.at({0,1,0})==21);
    // Variation stays in object space and never mutates the saved palette.
    auto before=art::shade(copy.palette[19],{-4,-2,-8});
    obj.put({150,-15,-12},11);
    auto after=decodeAsset(encode(obj));
    check(after.palette==copy.palette && before==art::shade(after.palette[19],{-4,-2,-8}));
    int lo=255,hi=0,previous=0;
    for(int x=-32;x<32;++x) {
        auto c=art::shade(0x808080,{x,0,0});
        int v=c&255;
        check(c==unsigned(v)*0x010101 && v>=120 && v<=136);
        if(x!=-32)check(std::abs(previous-v)<=2);
        lo=std::min(lo,v);hi=std::max(hi,v);previous=v;
    }
    check(hi-lo>=8);
    obj.variation=false;
    check(!decodeAsset(encode(obj)).variation);
}
void shapedFixture() {
    auto root=std::filesystem::path(__FILE__).parent_path().parent_path();
    auto path=root/"examples/Cast_iron_stove.mvx";
    std::ifstream f(path,std::ios::binary);
    Bytes bytes(std::filesystem::file_size(path));
    check(bool(f.read(reinterpret_cast<char *>(bytes.data()),bytes.size())));
    auto start=std::chrono::steady_clock::now();
    auto initial=decodeAsset(bytes);
    auto loaded=std::chrono::steady_clock::now();
    auto unedited=encode(initial);
    auto written=std::chrono::steady_clock::now();
    auto reopened=decodeAsset(unedited);
    check(unedited==bytes);
    // The actual maker desktop edit paints one existing face brass.
    // Reversing only that palette change must recover the reference file.
    auto painted=voxel::open(root/"game/content/objects/stove.mvx",{});
    unsigned differences=0;
    initial.each([&](Key p,unsigned value){
        auto newValue=painted.at(p);
        if(value!=newValue) {
            check(newValue==((value&~4095u)|11u));
            ++differences;
            painted.put(p,value);
            std::cout<<"Reverted GUI paint "<<p[0]<<" "<<p[1]<<" "<<p[2]<<" "<<value<<" -> "<<newValue<<'\n';
        }
    });
    check(differences==1 && encode(painted)==bytes);
    check(initial.chunks==reopened.chunks && initial.name=="Cast iron stove" && !initial.variation);
    check(initial.cells==843241 && initial.scale==128 && initial.chunks.size()==497 && initial.labels.size()==17);
    check(initial.palette==reopened.palette && initial.labels==reopened.labels);
    // The original inspection adapter independently interprets the asset.
    check(clearing::inspection::stoveData(bytes).words==reopened.inspection().words);
    auto sameHeader=[&](const Bytes &b) {
        Reader x{bytes},y{b};
        check(x.header(1,497)==y.header(1,497));
    };
    sameHeader(unedited);
    unsigned shaped=0,mask=0;
    Key chosen{};
    initial.each([&](Key p,unsigned v) {
        auto id=(v>>12)&255;
        mask|=1<<id;
        if(id){++shaped;chosen=p;}
    });
    check(mask==((1<<0)|(1<<2)|(1<<3)|(1<<8)) && shaped==9332);
    unsigned original=reopened.at(chosen),material=1+(original&4095)%16;
    reopened.put(chosen,(original&~4095u)|material);
    auto edited=encode(reopened);
    sameHeader(edited);
    auto changed=decodeAsset(edited);
    check(changed.chunks==reopened.chunks && changed.at(chosen)!=original);
    changed.put(chosen,original);
    check(changed.chunks==initial.chunks);
    // The saved traversal hint never restores removed chunks. New coordinates
    // are still represented when an operation also clears an original chunk.
    auto first=changed.chunks.begin();
    for(auto v:first->second)changed.cells-=v!=0;
    changed.chunks.erase(first);
    changed.put({-256,255,255},3);
    check(decodeAsset(encode(changed)).chunks==changed.chunks);
    reject([&]{initial.put(chosen,17);});
    for(View marker:{"\"position\":[0","microvoxel-studio-v2","cube-rotations-bfs-xyz-v1","\"mode\":\"full"}) {
        auto bad=bytes;
        auto at=std::search(bad.begin(),bad.end(),marker.begin(),marker.end());
        check(at!=bad.end());
        at[marker.size()-1]='3';
        reject([&]{decodeAsset(bad);});
    }
    std::cout<<"Stove MVX1 occupied="<<initial.cells<<" shaped="<<shaped<<" chunks="<<initial.chunks.size()
             <<" metadata_equal=1 unedited_bytes_equal="<<(bytes==unedited)<<" original_bytes="<<bytes.size()
             <<" encoded_bytes="<<unedited.size()<<" localized_edit=1 decode_us="
             <<std::chrono::duration_cast<std::chrono::microseconds>(loaded-start).count()<<" encode_us="
             <<std::chrono::duration_cast<std::chrono::microseconds>(written-loaded).count()<<'\n';
}
}
int main() try {
    shapes();errors();formats();templates();shapedFixture();
    std::cout<<"Mesh import, coverage, enclosed fill, negative space, MVX editing and publication passed\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
