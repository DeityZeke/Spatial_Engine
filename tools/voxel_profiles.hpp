#pragma once
#include "voxel_mesh.hpp"
#include "cell_shapes.hpp"
#include <bit>
#include <numbers>

namespace voxel {
// A profile is a transient brush. It emits ordinary rotated MVX1 words.
// Sample in a plane once and reuse each accepted cut along the extrusion.
enum class Profile { solid=4, tube, ramp, fillet, blade, bend, grip, diagonal, rim };
class FittedBrush {
    int u{},v{},width{},height{};
    Key dims{};
    std::vector<unsigned> words;
    struct Candidate {unsigned shape; int x,y; uint64_t mask;};
    template<class F> static uint64_t sample(F inside) {
        uint64_t m=0;
        for(int j=0;j<8;++j)for(int i=0;i<8;++i) {
            // Offset alternate rows to avoid a sample line coinciding
            // with a diagonal slope. Half of a wedge covers 32 samples.
            double a=(i+((j&1)?.625:.375))/8.,b=(j+.5)/8.;
            if(inside(a,b))m|=uint64_t(1)<<(i+8*j);
        }
        return m;
    }
    static const auto &catalog() {
        static const auto all=[] {
            std::vector<Candidate> result{{0,1,2,~uint64_t(0)}};
            for(unsigned s:{1,2,4,5,7,9,10,11,12,13,14})
                for(int x:{1,-1,2,-2})for(int y:{1,-1,2,-2})if(std::abs(x)!=std::abs(y)) {
                    auto mask=sample([&](double a,double b){
                        auto at=[&](int axis){return ((std::abs(axis)==1?a:b)-.5)*(axis<0?-1:1);};
                        bool hit=true;
                        spatial::cellPlanes(s,[&](Vec n,double h){hit&=at(x)*n.x+at(y)*n.y<=h;});
                        return hit;
                    });
                    if(std::ranges::none_of(result,[&](auto &c){return c.mask==mask;}))
                        result.push_back({s,x,y,mask});
                }
            return result;
        }();
        return all;
    }
    static Key axes(unsigned orientation) {
        for(int x=-3;x<=3;++x)for(int y=-3;y<=3;++y)if(x && y && std::abs(x)!=std::abs(y))
            if((clearing::inspection::oriented(0,x,y)>>20)==orientation) {
                int z=6-std::abs(x)-std::abs(y);
                int sign=(std::abs(x)%3+1==std::abs(y))?1:-1;
                return {x,y,z*sign*(x*y>0?1:-1)};
            }
        throw std::invalid_argument("Invalid profile orientation");
    }
public:
    FittedBrush(Profile style,Key size,unsigned orientation,int wall,unsigned material) {
        dims=size;
        if(int(style)<4 || int(style)>12 || !material || material>24 ||
           std::ranges::any_of(size,[](int n){return n<=0 || n>256;}) ||
           size[0]*size[1]*size[2]>131072)
            throw std::invalid_argument("Invalid profile size or material");
        auto basis=axes(orientation);
        bool upright=style==Profile::solid || style==Profile::tube || style==Profile::blade ||
                     style==Profile::diagonal || style==Profile::rim;
        u=basis[0];v=basis[upright?2:1];
        width=size[std::abs(u)-1];height=size[std::abs(v)-1];
        if(style==Profile::tube && (wall<1 || wall>=(std::min(width,height)+1)/2))
            throw std::invalid_argument("Tube needs room for the wall and a central opening");
        if(style==Profile::ramp && width!=height)
            throw std::invalid_argument("For 1:1 slopes, give local X and Y equal sizes");
        if(style==Profile::rim && size[std::abs(basis[1])-1]!=1)
            throw std::invalid_argument("The bevel is a single layer. Set local Y thickness to one cell.");
        if(style==Profile::bend && (wall<1 || wall>width))
            throw std::invalid_argument("Stem width must fit inside local X");
        if(style==Profile::grip && (wall<1 || wall>=width || 2*wall>=height))
            throw std::invalid_argument("Grip needs room for the wall and opening");
        if(style==Profile::diagonal && (wall<1 || width!=height || wall>width))
            throw std::invalid_argument("Give the diagonal blade a square local XZ footprint and a narrower wall");
        auto map=[&](int axis){return (std::abs(axis)==1?u:v)*(axis<0?-1:1);};
        std::vector<unsigned> cuts;
        for(auto &c:catalog())
            cuts.push_back(material|(c.shape?clearing::inspection::oriented(c.shape,map(c.x),map(c.y)):0));
        auto sq=[](double x){return x*x;};
        auto inside=[&](double x,double y) {
            double a=x/width,b=y/height;
            if(style==Profile::fillet)return a*a+b*b<=1;
            if(style==Profile::blade)return std::abs(2*b-1)<=std::sin(a*std::numbers::pi);
            if(style==Profile::diagonal)
                return std::abs(x-y)*std::numbers::sqrt2<=wall*std::sin((a+b)*.5*std::numbers::pi);
            if(style==Profile::grip)
                return sq(a)+sq(2*b-1)<=1 && sq(x/(width-wall))+sq((2*y-height)/(height-2*wall))>=1;
            if(style==Profile::bend)
                return std::abs(x-width*.5+(width-wall)*.5*std::sin(2*std::numbers::pi*b))<=wall*.5;
            return sq(2*a-1)+sq(2*b-1)<=1 && (style!=Profile::tube ||
                sq((2*x-width)/(width-2*wall))+sq((2*y-height)/(height-2*wall))>=1);
        };
        words.reserve(width*height);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            if(style==Profile::ramp) {
                words.push_back(x<y?0:x>y?material:material|clearing::inspection::oriented(2,u,v));
                continue;
            }
            auto target=sample([&](double i,double j){return inside(x+i,y+j);});
            if(!target || !~target){words.push_back(target?material:0);continue;}
            // Minimise occupancy disagreement plus a small riser penalty.
            // Break ties by absolute area error. Air and full cells compete too.
            int area=std::popcount(target),best=65*area+area;
            unsigned result=0;
            for(size_t i=0;i<cuts.size();++i) {
                auto m=catalog()[i].mask;
                // A vertical run exaggerates little axis-aligned risers.
                // Prefer a continuous diagonal where the sampled error
                // differs by only a few subcells.
                unsigned id=catalog()[i].shape;
                int penalty=id==1 || id>=9 ? 5:0;
                int cost=65*(std::popcount(m^target)+penalty)+std::abs(std::popcount(m)-area);
                if(cost<best){result=cuts[i];best=cost;}
            }
            words.push_back(result);
        }
        if(style==Profile::rim) {
            // One exposed cardinal edge per full cell can accept an
            // additional top chamfer. Retain every fitted side cut.
            for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
                auto &w=words[x+y*width];
                if(w!=material)continue;
                int side=x==0 || !words[x-1+y*width]?-u:
                         x==width-1 || !words[x+1+y*width]?u:
                         y==0 || !words[x+(y-1)*width]?-v:
                         y==height-1 || !words[x+(y+1)*width]?v:0;
                if(side)w|=clearing::inspection::oriented(4,side,basis[1]);
            }
        }
    }
    unsigned operator()(Key cell) const {
        for(int i=0;i<3;++i)if(cell[i]<0 || cell[i]>=dims[i])throw std::out_of_range("Outside brush");
        auto index=[&](int axis,int length) {
            int t=cell[std::abs(axis)-1];
            return axis<0?length-1-t:t;
        };
        return words.at(index(u,width)+width*index(v,height));
    }
};
}
