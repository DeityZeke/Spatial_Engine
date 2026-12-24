#pragma once
#include "spatial.hpp"

namespace spatial {
// A sparse acceleration structure over borrowed identities. Bucket by centre,
// but always test the union of complete supports, including crossing objects.
struct RegionEntry {
    Box support;
    uint32_t id;
};
struct RegionStats {
    size_t regions{},skipped{},entries{};
};
class RegionIndex {
    struct Node {
        Box support;
        uint32_t first,count,escape;
    };
    std::vector<Node> nodes;
    std::vector<uint32_t> ids;
  public:
    RegionIndex()=default;
    RegionIndex(std::span<const RegionEntry>,unsigned leafMetres);
    size_t bytes() const { return nodes.size()*sizeof(Node)+ids.size()*sizeof(uint32_t); }
    size_t regions() const { return nodes.size(); }
    // The predicate must conservatively accept enclosing boxes. The caller
    // checks individual supports in accepted leaves and owns the actual data.
    template<class Accept,class Visit>
    RegionStats visit(Accept accept,Visit visitId) const {
        RegionStats stats;
        for(size_t i=0;i<nodes.size();) {
            auto &n=nodes[i++];
            ++stats.regions;
            if(!accept(n.support)) {
                stats.skipped+=n.count;
                i=n.escape;
            } else if(n.escape==i) {
                stats.entries+=n.count;
                for(auto j=n.first;j<n.first+n.count;++j) visitId(ids[j]);
            }
        }
        return stats;
    }
};
} // namespace spatial
