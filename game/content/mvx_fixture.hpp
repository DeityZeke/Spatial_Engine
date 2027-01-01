#pragma once
// Shared, bounded reader for the pinned MVX fixtures. No script execution.
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace clearing::mvx {
using Key = std::array<int32_t,3>;
using Block = std::array<uint32_t,4096>;
using Bytes = std::vector<uint8_t>;
using View = std::string_view;
inline void require(bool test) {
    if (!test) throw std::runtime_error("Unexpected MVX fixture data");
}
inline View between(View text, View marker, View stop) {
    auto start = text.find(marker);
    require(start != View::npos);
    text.remove_prefix(start+marker.size());
    auto end = text.find(stop);
    require(end != View::npos);
    return text.substr(0,end);
}
inline Bytes decode(View text) {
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
    View header(unsigned version, unsigned chunks=1256) {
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
        return h;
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
} // namespace clearing::mvx
