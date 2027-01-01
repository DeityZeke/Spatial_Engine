#include "terrain_boundary.hpp"
#include <set>

namespace spatial {
TerrainCap TerrainCap::relief(const Geology &g,int x,int z) {
    double edge=g.extent()/2;
    records::valid(x>=-edge && x<edge && z>=-edge && z<edge);
    return {{g.relief(x,z),g.relief(x+1,z),g.relief(x,z+1),g.relief(x+1,z+1)}};
}
double TerrainCap::elevation(double u,double v) const {
    records::valid(u>=0 && u<=1 && v>=0 && v<=1);
    return u>=v?(1-u)*h[0]+(u-v)*h[1]+v*h[3]:(1-v)*h[0]+(v-u)*h[2]+u*h[3];
}
std::array<Triangle,2> TerrainCap::facets(int x,int z) const {
    Vec a{double(x),h[0],double(z)},b{x+1.,h[1],double(z)};
    Vec c{double(x),h[2],z+1.},d{x+1.,h[3],z+1.};
    return {{{a,d,b},{a,c,d}}};
}
double TerrainCap::volume(double low,double high) const {
    records::valid(std::isfinite(low) && std::isfinite(high) && high>=low);
    // A horizontal cut near either extremum clips a similar triangle.
    // Its area scales quadratically and its mean depth is a third of
    // the maximum. Use the complementary triangle for the lower cut.
    auto slab=[&](double middle) {
        std::array<double,3> heights{h[0],middle,h[3]};
        std::sort(heights.begin(),heights.end());
        auto [a,b,c]=heights;
        if(high<=a) return (high-low)*.5;
        if(low>=c) return 0.;
        auto above=[&](double y) {
            double whole=((a-y)+(b-y)+(c-y))/6.;
            if(y<=a)return whole;
            if(y>=c)return 0.;
            if(y>=b)return (c-y)*(c-y)*(c-y)/(6.*(c-a)*(c-b));
            return whole+(y-a)*(y-a)*(y-a)/(6.*(b-a)*(c-a));
        };
        return above(low)-above(high);
    };
    return slab(h[1])+slab(h[2]);
}

Terrace Terrace::inspect(const Geology &g,int x,int z,size_t limit) {
    records::valid(limit>0 && limit<=4096);
    using enum Result;
    Terrace t{unavailable,g.revision(),0,{},{},{}};
    int y=g.surface(x,z);
    if(y<=-g.depth()) return t;
    t.floor=y;
    std::vector<Position> queue{{x,z}};
    std::map<Position,size_t> parent{{{x,z},0}};
    std::set<Position> wall;
    constexpr Position directions[]={{1,0},{0,1},{-1,0},{0,-1}};
    for(size_t k=0;k<queue.size();k++) {
        auto [i,j]=queue[k];
        for(auto [dx,dz]:directions) {
            Position p{i+dx,j+dz};
            if(parent.contains(p) || wall.contains(p))continue;
            auto column=g.column(p[0],p[1]);
            auto face=g.sample(column,y);
            if(face==Rock::unknown)return t;
            if(Geology::solid(face)) {
                wall.insert(p);
                if(g.sample(column,y+1)==Rock::air && g.surface(p[0],p[1])==y+1)t.lip.push_back(p);
                continue;
            }
            // No free-surface curve assumption through a ceiling.
            if(g.surface(p[0],p[1])>y) {t.result=unsupported;return t;}
            auto below=g.sample(column,y-1);
            if(below==Rock::unknown)return t;
            if(below==Rock::air) {
                t.result=lower;
                t.path.push_back(p);
                for(size_t at=k;;at=parent.at(queue[at])) {
                    t.path.push_back(queue[at]);
                    if(!at)break;
                }
                std::reverse(t.path.begin(),t.path.end());
                return t;
            }
            if(queue.size()>=limit){t.result=truncated;return t;}
            queue.push_back(p);
            parent.emplace(p,k);
        }
    }
    // A higher rim requires another layer of discovery to establish the
    // true spill elevation. Do not report a single layer as full capacity.
    if(t.lip.empty()){t.result=unsupported;return t;}
    t.result=closed;
    for(auto [i,j]:queue) t.interior.push_back({{double(i),double(y),double(j)},{i+1.,y+1.,j+1.}});
    return t;
}
} // namespace spatial
