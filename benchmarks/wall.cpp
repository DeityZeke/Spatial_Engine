// Fixture reader for the archived Field Lab v0.13 wall and the cast iron stove.
// Never execute the HTML.
// Deliberately accepts only this export layout. No game or engine dependency.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Key = std::array<int32_t,3>;
using Block = std::array<uint32_t,4096>;
using Bytes = std::vector<uint8_t>;
using View = std::string_view;
void require(bool test) {
    if (!test) throw std::runtime_error("Unexpected MVX fixture data");
}
View between(View text, View marker, View stop) {
    auto start = text.find(marker);
    require(start != View::npos);
    text.remove_prefix(start+marker.size());
    auto end = text.find(stop);
    require(end != View::npos);
    return text.substr(0,end);
}
Bytes decode(View text) {
    constexpr View alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::array<int,256> table;
    table.fill(-1);
    for (int i=0; i<64; ++i)
        table[unsigned(alphabet[i])] = i;
    require(text.size()%4==0);
    Bytes result;
    result.reserve(text.size()/4*3);
    unsigned word = 0, bits = 0;
    for (unsigned char c : text) {
        if (c=='=') break;
        require(table[c]>=0);
        word = (word<<6) | unsigned(table[c]);
        bits += 6;
        if (bits>=8) {
            bits -= 8;
            result.push_back(uint8_t(word>>bits));
        }
    }
    return result;
}
struct Reader {
    const Bytes &bytes;
    size_t pos{};
    unsigned read(unsigned n=4) {
        require(n <= bytes.size()-pos);
        unsigned v=0;
        for (unsigned i=0; i<n; ++i)
            v |= unsigned(bytes[pos++])<<(8*i);
        return v;
    }
    Key key() {
        return {int32_t(read()),int32_t(read()),int32_t(read())};
    }
    void header(unsigned version, unsigned chunks=1256) {
        require(read()==0x3058564d+(version<<24));
        auto n=read();
        require(n<=bytes.size()-pos);
        View h(reinterpret_cast<const char *>(bytes.data()+pos),n);
        require(h.find("\"chunkCount\":"+std::to_string(chunks)+",")!=View::npos);
        for (auto marker : {"\"chunkSize\":16","\"voxelSize\":0.0078125"})
            require(h.find(marker)!=View::npos);
        if (chunks==497) {
            require(h.find("\"shapeLibrary\":\"microvoxel-studio-v2\"")!=View::npos);
            require(h.find("\"orientationLibrary\":\"cube-rotations-bfs-xyz-v1\"")!=View::npos);
        }
        pos+=n;
    }
    Block block(bool layered=false) {
        Block values;
        unsigned mode=read(1), count=read();
        if (mode==2 && layered)
            values.fill(count);
        else if (!mode) {
            require(count==values.size());
            for (auto &v : values) v=read();
        } else {
            require(mode==1 && count<=values.size());
            unsigned j=0;
            while (count--) {
                unsigned run=read(2), value=read();
                require(run && j+run<=values.size());
                std::fill_n(values.begin()+j,run,value);
                j+=run;
            }
            require(j==values.size());
        }
        return values;
    }
};
struct Surface {
    size_t sections{}, vertices{}, indices{}, bytes{}, onGrid{};
    void scan(View cache) {
        while (true) {
            auto start=cache.find("\"b\":[");
            if (start==View::npos) break;
            cache.remove_prefix(start+5);
            std::array<Bytes,4> channels;
            for (auto &data:channels) {
                View payload=between(cache,"\"","\"");
                data=decode(payload);
                bytes+=data.size();
                cache.remove_prefix(payload.data()+payload.size()+1-cache.data());
            }
            auto &[pos,normals,colors,idx]=channels;
            size_t n=pos.size()/12;
            require(n && pos.size()==12*n && normals.size()==6*n && colors.size()==3*n && idx.size()%6==0);
            Reader points{pos}, faces{idx};
            for (size_t i=0; i<n; ++i) {
                bool aligned=true;
                for (int axis=0; axis<3; ++axis) {
                    float v=std::bit_cast<float>(points.read())*1024;
                    require(std::isfinite(v));
                    aligned &= (v==std::round(v));
                }
                onGrid+=aligned;
            }
            while (faces.pos<idx.size())
                require(faces.read(2)<n);
            vertices+=n;
            indices+=idx.size()/2;
            ++sections;
        }
    }
};
// Count interfaces that a cube-only interior face test would skip. A shaped
// neighbour may cover only part of a face. These are candidates, not triangles.
int stove(const char *path) {
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    if (!input || input.tellg()!=1079179)
        throw std::runtime_error("Expected examples/Cast_iron_stove.mvx");
    Bytes data(1079179);
    require(bool(input.seekg(0).read(reinterpret_cast<char *>(data.data()),data.size())));
    auto start = Clock::now();
    Reader r{data};
    r.header(1,497);
    std::map<Key,Block> chunks;
    for (int i=0; i<497; ++i) {
        auto k=r.key();
        for (int a : k) require(a>=-6251 && a<=6251);
        require(chunks.emplace(k,r.block()).second);
    }
    require(r.pos==data.size());
    auto decoded=Clock::now();
    std::array<size_t,15> counts{};
    std::set<unsigned> orientations, materials;
    size_t interfaces=0, seams=0;
    for (auto &[k,block] : chunks) {
        for (unsigned i=0; i<block.size(); ++i) {
            auto v=block[i];
            if (!v) continue;
            unsigned shape=(v>>12)&255, rot=v>>20, material=v&4095;
            require(material && material<=16 && shape<counts.size() && rot<24);
            ++counts[shape];
            materials.insert(material);
            if (shape) orientations.insert(rot);
            for (unsigned axis=0; axis<3; ++axis) {
                unsigned stride=1u<<(4*axis);
                bool boundary=(i/stride)%16==15;
                unsigned next;
                if (boundary) {
                    auto other=k;
                    ++other[axis];
                    auto it=chunks.find(other);
                    if (it==chunks.end()) continue;
                    next=it->second[i-15*stride];
                } else next=block[i+stride];
                if (next && (shape || ((next>>12)&255))) {
                    ++interfaces;
                    seams+=boundary;
                }
            }
        }
    }
    require(counts==std::array<size_t,15>{833909,0,9061,237,0,0,0,0,34});
    auto finish=Clock::now();
    using Ms=std::chrono::duration<double,std::milli>;
    std::cout<<"chunks,mvx1_B,decoded_B,cubes,wedges,corners,beveled_corners,materials,shaped_rotations,"
               "shaped_interfaces,cross_chunk,decode_ms,scan_ms\n"
             <<chunks.size()<<','<<data.size()<<','<<chunks.size()*sizeof(Block)<<','<<counts[0]<<','
             <<counts[2]<<','<<counts[3]<<','<<counts[8]<<','<<materials.size()<<','<<orientations.size()
             <<','<<interfaces<<','<<seams<<','<<Ms(decoded-start).count()<<','<<Ms(finish-decoded).count()<<'\n';
    return 0;
}
}
int main(int argc,char **argv) try {
    if (argc>1 && View(argv[1])=="--stove")
        return stove(argc>2 ? argv[2] : "examples/Cast_iron_stove.mvx");
    std::ifstream input(argc>1 ? argv[1] : "docs/research/Microvoxel_Field_Lab_v0.13.html",
                        std::ios::binary|std::ios::ate);
    if (!input || input.tellg()!=53065151)
        throw std::runtime_error("Expected archived v0.13 HTML, run from repository root");
    std::string html(53065151,'\0');
    require(bool(input.seekg(0).read(html.data(),html.size())));
    auto time=Clock::now();
    auto elapsed=[&] {
        auto now=Clock::now();
        double ms=std::chrono::duration<double,std::milli>(now-time).count();
        time=now;
        return ms;
    };
    auto full=decode(between(html,"const wallSource=\"","\""));
    Reader raw{full};
    raw.header(1);
    std::map<Key,Block> source;
    size_t occupied=0, shaped=0;
    for (unsigned i=0; i<1256; ++i) {
        auto k=raw.key();
        auto [it,inserted]=source.emplace(k,raw.block());
        require(inserted);
        for (auto v : it->second) {
            occupied+=v!=0;
            shaped+=((v>>12)&255)!=0;
        }
    }
    require(raw.pos==full.size() && occupied==3623059);
    double nativeMs=elapsed();
    auto layers=decode(between(html,"const layeredSource=\"","\""));
    Reader split{layers};
    split.header(2);
    std::map<Key,bool> seen;
    size_t shell=0, inside=0;
    for (unsigned i=0; i<1256; ++i) {
        auto k=split.key();
        require(seen.emplace(k,true).second);
        auto &original=source.at(k);
        unsigned a=split.read(), b=split.read();
        size_t base=split.pos;
        auto skin=split.block(true);
        require(split.pos-base==a);
        auto core=split.block(true);
        require(split.pos-base==a+b);
        for (int j=0; j<4096; ++j) {
            require(!(skin[j] && core[j]) && (skin[j]|core[j])==original[j]);
            shell+=skin[j]!=0;
            inside+=core[j]!=0;
        }
    }
    require(split.pos==layers.size() && shell==231532 && inside==3391527);
    double layeredMs=elapsed();
    Surface cache;
    cache.scan(between(html,"const faceCache12=",";"));
    require(cache.sections==888 && cache.vertices==342456 && cache.indices==550584 && cache.bytes==8292744);
    double cacheMs=elapsed();
    std::cout<<"chunks,occupied,shaped,shell,core,mvx1_B,mvx2_B,decoded_B,batches,vertices,triangles,cache_B,"
                "grid_vertices,native_ms,layer_check_ms,cache_check_ms,instances,shared_B,transform_B,private_B\n";
    // Compare logical replication to a single immutable source and one changed chunk.
    struct Instance {
        std::array<float,12> pose{};
        const std::map<Key,Block> *asset;
        std::unique_ptr<Block> edited;
    };
    for (unsigned count : {1,4,12,100,1000}) {
        std::vector<Instance> instances(count);
        for (unsigned i=0; i<count; ++i) {
            instances[i].asset=&source;
            instances[i].pose={1,0,0,2.f*i,0,1,0,0,0,0,1,0};
        }
        auto &first=source.begin()->second;
        auto cell=std::find_if(first.begin(),first.end(),[](auto v){return v!=0;});
        require(cell!=first.end());
        auto &edit=instances.back().edited;
        edit=std::make_unique<Block>(first);
        (*edit)[cell-first.begin()]=0;
        require(*cell && (count==1 || !instances.front().edited));
        size_t decoded=source.size()*sizeof(Block);
        std::cout<<source.size()<<','<<occupied<<','<<shaped<<','<<shell<<','<<inside<<','<<full.size()
                 <<','<<layers.size()<<','<<decoded<<','<<cache.sections<<','<<cache.vertices<<','
                 <<cache.indices/3<<','<<cache.bytes<<','<<cache.onGrid<<','<<nativeMs<<','<<layeredMs
                 <<','<<cacheMs<<','<<count<<','<<decoded<<','<<count*sizeof(Instance::pose)<<','<<sizeof(*edit)<<'\n';
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
