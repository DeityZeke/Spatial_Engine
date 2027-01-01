#include "authored.hpp"
#include <charconv>
#include <cstdio>
#include <set>

namespace clearing::authored {
namespace {
using namespace mvx;
constexpr int edge=256;
constexpr unsigned maxChunks=8192, maxCells=10000000;
void check(bool ok,const char *message) {
    if(!ok)throw std::runtime_error(message);
}
Key chunk(Key p) {
    for(auto &v:p)v=(v+edge)/16-edge/16;
    return p;
}
unsigned offset(Key p) {return (p[0]&15)+16*(p[1]&15)+256*(p[2]&15);}
bool allowed(Key p) {
    return std::ranges::all_of(p,[](int n){return n>=-edge && n<edge;});
}
bool valid(unsigned v,size_t palette) {
    return !v || ((v&4095) && (v&4095)<palette && ((v>>12)&255)<shapeNames.size() && (v>>20)<24);
}
unsigned validate(Key k,const Block &block,size_t palette,unsigned shapes=shapeNames.size()) {
    for(int v:k)check(v>=-16 && v<16,"MVX chunk outside supported coordinate range");
    unsigned n=0;
    for(unsigned v:block)if(v) {
        check(valid(v,palette) && ((v>>12)&255)<shapes,"Invalid MVX material, shape or rotation");
        ++n;
    }
    check(n!=0,"Empty MVX chunk");
    return n;
}

// Accept only the ordered, compact full-object dialect emitted by the
// reference and maker. Unsupported pivots, metadata and layered formats
// must fail admission instead of being silently discarded on the next edit.
bool plain(View label) {
    return !label.empty() && label.size()<=64 && std::ranges::all_of(label,[](unsigned char c){
        return c>=32 && c<127 && c!='"' && c!='\\';
    });
}
std::string header(const Object &obj) {
    check(plain(obj.name),"Use a short plain MVX name");
    check(obj.scale==128 || obj.scale==256,"Use 128 or 256 cells per metre");
    check(obj.palette.size()>=2 && obj.palette.size()<=colors.size() && obj.palette.size()==obj.labels.size()
          && obj.palette[0]==0 && obj.labels[0]=="Empty","Invalid MVX palette");
    std::string s=R"({"version":1,"name":")"+obj.name+R"(","voxelSize":)";
    s+=obj.scale==128?"0.0078125":"0.00390625";
    s+=R"(,"palette":[)";
    for(unsigned i=0;i<obj.palette.size();++i) {
        check(plain(obj.labels[i]) && obj.palette[i]<0x1000000,"Invalid MVX palette entry");
        char entry[128];
        std::snprintf(entry,sizeof(entry),"%s{\"name\":\"%s\",\"color\":\"#%06x\"}",i?",":"",obj.labels[i].c_str(),obj.palette[i]);
        s+=entry;
    }
    s+=R"(],"pivot":{"position":[0,0,0],"orientationEulerXYZDegrees":[0,0,0]},"chunkSize":16,"chunkCount":)";
    s+=std::to_string(obj.chunks.size());
    // Keep the historical header byte-for-byte when all occupied words fit.
    bool modular=std::ranges::any_of(obj.chunks,[](auto &entry) {
        return std::ranges::any_of(entry.second,[](unsigned w){return ((w>>12)&255)>=legacyShapes;});
    });
    s+=modular?R"(,"shapeLibrary":"spatial-modular-v1")":R"(,"shapeLibrary":"microvoxel-studio-v2")";
    s+=R"(,"orientationLibrary":"cube-rotations-bfs-xyz-v1","mode":"full")";
    if(obj.variation)s+=R"(,"variation":true)";
    return s+"}";
}
unsigned metadata(Object &obj,View h,unsigned &shapes) {
    auto consume=[&](View literal) {
        if(!h.starts_with(literal))return false;
        h.remove_prefix(literal.size());
        return true;
    };
    auto expect=[&](View literal) {
        check(consume(literal),"Expected compact MVX1 full metadata, zero pivot and a supported shape library");
    };
    auto name=[&]() {
        auto end=h.find('"');
        check(end!=View::npos && plain(h.substr(0,end)),"Unsupported MVX name or palette label");
        std::string result(h.substr(0,end));
        h.remove_prefix(end+1);
        return result;
    };
    expect(R"({"version":1,"name":")");
    obj.name=name();
    expect(R"(,"voxelSize":)");
    if(consume("0.00390625"))obj.scale=256;
    else check(consume("0.0078125"),"MVX cell pitch must be 1/128 or 1/256 metre");
    expect(R"(,"palette":[)");
    obj.labels.clear();
    obj.palette.clear();
    do {
        check(obj.palette.size()<colors.size(),"MVX supports up to 24 nonempty palette entries");
        expect(R"({"name":")");
        obj.labels.push_back(name());
        expect(R"(,"color":"#)");
        check(h.size()>=6,"Truncated MVX palette");
        unsigned rgb=0;
        auto result=std::from_chars(h.data(),h.data()+6,rgb,16);
        check(result.ec==std::errc{} && result.ptr==h.data()+6,"Invalid MVX colour");
        obj.palette.push_back(rgb);
        h.remove_prefix(6);
        expect(R"("})");
    } while(consume(","));
    check(obj.palette.size()>=2 && obj.palette[0]==0 && obj.labels[0]=="Empty","Invalid MVX palette");
    expect(R"(],"pivot":{"position":[0,0,0],"orientationEulerXYZDegrees":[0,0,0]},"chunkSize":16,"chunkCount":)");
    unsigned chunks{};
    auto result=std::from_chars(h.data(),h.data()+h.size(),chunks);
    check(result.ec==std::errc{} && chunks && chunks<=maxChunks && h.front()!='0',"Invalid MVX chunk count");
    h.remove_prefix(result.ptr-h.data());
    if(consume(R"(,"shapeLibrary":"spatial-modular-v1")"))shapes=shapeNames.size();
    else expect(R"(,"shapeLibrary":"microvoxel-studio-v2")");
    expect(R"(,"orientationLibrary":"cube-rotations-bfs-xyz-v1","mode":"full")");
    obj.variation=consume(R"(,"variation":true)");
    check(h=="}","Unsupported additional MVX metadata");
    return chunks;
}
}

// Resolve signed basis vectors through the same rotation registry as the
// inspection image. Never assume orientation IDs compose arithmetically.
unsigned turn(unsigned orientation,unsigned axis) {
    check(orientation<24 && axis<3,"Invalid MVX rotation");
    static const auto table=[] {
        std::array<std::array<unsigned,3>,24> next{};
        constexpr int turned[3][3]={{1,3,-2},{-3,2,1},{2,-1,3}};
        for(int x=-3;x<=3;++x)for(int y=-3;y<=3;++y)if(x && y && std::abs(x)!=std::abs(y)) {
            unsigned r=inspection::oriented(0,x,y)>>20;
            for(int a=0;a<3;++a) {
                auto map=[&](int v){return (v<0?-1:1)*turned[a][std::abs(v)-1];};
                next[r][a]=inspection::oriented(0,map(x),map(y))>>20;
            }
        }
        return next;
    }();
    return table[orientation][axis];
}
unsigned shade(unsigned rgb,mvx::Key p) {
    // Two correlated triangular waves in object coordinates. Integer
    // arithmetic gives the same gain for negative cells and on the GPU.
    unsigned x=p[0],y=p[1],z=p[2];
    int a=std::abs(int((x+5*y+3*z)&31)-16);
    int b=std::abs(int((3*x-2*y+7*z)&63)-32);
    unsigned gain=240+a+b/2;
    unsigned result=0;
    for(int shift:{0,8,16})
        result|=std::min(255u,(((rgb>>shift)&255)*gain+128)/256)<<shift;
    return result;
}
unsigned Object::at(mvx::Key p) const {
    if(!allowed(p))return 0;
    auto it=chunks.find(chunk(p));
    return it==chunks.end()?0:it->second[offset(p)];
}
void Object::put(mvx::Key p,unsigned word) {
    check(allowed(p),"Edit exceeds cell bounds -256 through 255");
    check(valid(word,palette.size()),"Invalid material, shape or rotation");
    auto k=chunk(p);
    auto it=chunks.find(k);
    if(it==chunks.end()) {
        if(!word)return;
        check(cells<maxCells,"Cell budget exhausted");
        check(chunks.size()<maxChunks,"Chunk budget exhausted");
        it=chunks.try_emplace(k).first;
    }
    auto &v=it->second[offset(p)];
    if(!v && word){check(cells<maxCells,"Cell budget exhausted");++cells;}
    if(v && !word)--cells;
    v=word;
    if(!word && std::ranges::none_of(it->second,[](auto x){return x!=0;}))chunks.erase(it);
}
inspection::Assets Object::inspection() const {
    return inspection::sculpt(chunks,palette,scale);
}

mvx::Bytes serialize(const Object &obj) {
    check(obj.cells && obj.cells<=maxCells && obj.chunks.size()<=maxChunks,"Empty or oversized object");
    auto h=header(obj);
    mvx::Bytes out={'M','V','X','1'};
    auto put=[&](unsigned x,int n=4){for(int i=0;i<n;++i)out.push_back(uint8_t(x>>(8*i)));};
    put(unsigned(h.size()));
    out.insert(out.end(),h.begin(),h.end());
    unsigned count=0;
    auto write=[&](const mvx::Key &key,const mvx::Block &b) {
        count+=validate(key,b,obj.palette.size());
        for(int n:key)put(unsigned(n));
        unsigned runs=1;
        for(unsigned i=1;i<b.size();++i)runs+=b[i]!=b[i-1];
        if(runs*6>=b.size()*4) {
            put(0,1);put(4096);
            for(auto v:b)put(v);
        } else {
            put(1,1);put(runs);
            for(unsigned i=0,j;i<b.size();i=j) {
                j=i+1;
                while(j<b.size() && b[j]==b[i])++j;
                put(j-i,2);put(b[i]);
            }
        }
    };
    // Keep order for retained chunks and append new ones in key order.
    // A removed chunk must never be resurrected by this hint.
    std::set<mvx::Key> written;
    for(auto &key:obj.sourceOrder) {
        auto it=obj.chunks.find(key);
        if(it!=obj.chunks.end() && written.insert(key).second)write(key,it->second);
    }
    for(auto &[key,b]:obj.chunks)if(!written.contains(key))write(key,b);
    check(count==obj.cells,"Inconsistent MVX cell count");
    return out;
}
Object decode(const mvx::Bytes &bytes) {
    mvx::Reader r{bytes};
    check(r.read()==0x3158564d,"Expected MVX1");
    auto n=r.read();
    check(n<8192 && n<=bytes.size()-8,"Invalid MVX header length");
    Object obj;
    unsigned shapes=legacyShapes;
    auto chunks=metadata(obj,{reinterpret_cast<const char *>(bytes.data()+8),n},shapes);
    r.pos+=n;
    obj.sourceOrder.reserve(chunks);
    while(chunks--) {
        auto k=r.key();
        auto block=r.block();
        obj.cells+=validate(k,block,obj.palette.size(),shapes);
        check(obj.cells<=maxCells && obj.chunks.emplace(k,std::move(block)).second,
              "Duplicate MVX chunk or too many cells");
        obj.sourceOrder.push_back(k);
    }
    check(r.pos==bytes.size(),"Unsupported trailing MVX data");
    return obj;
}
}
