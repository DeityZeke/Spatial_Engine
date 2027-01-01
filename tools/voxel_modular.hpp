#pragma once
#include "voxel_mesh.hpp"
#include "cell_shapes.hpp"
#include <algorithm>
#include <cmath>

namespace voxel {
enum class Modular { solid=13, tube, arch, grip, rim, taper, knob };

// A quadrant turns from an axial run A through (2,-1) repeated B
// times, (1,-1) repeated C times, (1,-2) repeated B times and the
// final axis A. For odd diameters the two half runs share one cell.
// All joins between non-axial runs are at lattice vertices.
struct DiskRuns {
    int diameter{},b{},c{};
    double a() const {return diameter*.5-3*b-c;}
    static DiskRuns choose(int d) {
        if(d<2 || d>256)throw std::invalid_argument("Disk diameter must be 2 to 256");
        if(d<=3)return {d}; // compact quarter or side + corner
        // Minimise the worst deviation of the vertices and the
        // distances to the supporting lines. Preserve deliberate
        // transitions once all three slope runs fit in a quadrant.
        double r=d*.5,best=d;
        DiskRuns result{};
        for(int b=d>=7;6*b<d;++b)
            for(int c=d>=9 || !b;2*(3*b+c)<d;++c) {
                double a=r-3*b-c;
                double error=std::max(std::hypot(a,r),std::hypot(a+2*b,r-b))-r;
                if(b)error=std::max(error,r-(a+2*r)/std::sqrt(5.));
                if(c)error=std::max(error,r-(a+b+r)/std::sqrt(2.));
                if(error<best){best=error;result={d,b,c};}
            }
        return result;
    }
};

// A constant-size recipe. No cell image is built until the caller
// chooses to preview or apply a stamp. All words reference canonical
// rotated templates, including the inside faces of tubes.
class ModularBrush {
    Modular style;
    Key dims,axis,local;
    unsigned material;
    DiskRuns outer{},bore{};
    int trim{},wall{};
    static int component(int a) {return std::abs(a)-1;}
    static int crossAxis(int a,int b) {
        int c=6-std::abs(a)-std::abs(b);
        return ((std::abs(a)%3+1==std::abs(b))==(a*b>0))?c:-c;
    }
    struct Rotations {
        Key basis[24]{};
        unsigned bits[7][7]{};
        Rotations() {
            for(int a=-3;a<=3;++a)for(int b=-3;b<=3;++b)
                if(a && b && std::abs(a)!=std::abs(b)) {
                    unsigned r=clearing::inspection::oriented(0,a,b);
                    basis[r>>20]={a,b,crossAxis(a,b)};
                    bits[a+3][b+3]=r;
                }
        }
    };
    static const Rotations &rotations() {
        static const Rotations table;
        return table;
    }
    unsigned piece(unsigned id,int a,int b) const {
        return material | (id<<12) | rotations().bits[a+3][b+3];
    }
    unsigned diagonal(int a,int b) const {return piece(2,-a,b);}
    unsigned shoulder(int a,int b,int c) const {
        // Shape 3 has a common +Y normal and inward X and Z axes.
        return crossAxis(-a,b)==-c?piece(3,-a,b):piece(3,-c,b);
    }
    unsigned tri(unsigned id,int a,int b,int c) const {
        return crossAxis(a,b)==c?piece(id,a,b):piece(id,b,a);
    }
    struct Edge {int depth,normal;};
    static Edge edge(int p,int d,int dir) {
        return 2*p<d?Edge{p,-dir}:Edge{d-1-p,dir};
    }
    // Depth is measured inward from the closest two faces. On a
    // shallow segment the occupied side satisfies 2u+v >= 3B+C.
    // On the diagonal segment it satisfies u+v >= 2B+C.
    unsigned disk(DiskRuns r,Edge u,Edge v,bool reverse=false) const {
        int d=r.diameter;
        if(d==2)return piece(16,u.normal,v.normal);
        if(d==3) {
            if(u.depth && v.depth)return material;
            if(u.depth)return piece(17,v.normal,u.normal);
            if(v.depth)return piece(17,u.normal,v.normal);
            return piece(18,u.normal,v.normal);
        }
        if(u.depth>v.depth)std::swap(u,v);
        int sign=reverse?-1:1;
        auto whole=[&](bool in){return in!=reverse?material:0u;};
        if(u.depth<0)return whole(false);
        if(u.depth<r.b) {
            int cut=3*r.b+r.c-2*u.depth-v.depth;
            if(cut<=0 || cut>=3)return whole(cut<=0);
            return piece((cut==1)!=reverse?15:7,-sign*v.normal,sign*u.normal);
        }
        int cut=2*r.b+r.c-u.depth-v.depth;
        if(cut!=1)return whole(cut<=0);
        return diagonal(sign*u.normal,sign*v.normal);
    }
    unsigned round(int x,int y,int z) const {
        bool planar=style==Modular::arch || style==Modular::grip;
        int d=outer.diameter;
        if(style==Modular::arch)y+=d/2;
        if(style==Modular::grip)x+=d/2;
        Edge u=edge(x,d,axis[0]),v=planar?edge(y,d,axis[1]):edge(z,d,axis[2]);
        auto a=disk(outer,u,v);
        if(!a || !bore.diameter)return a;
        u.depth-=wall;v.depth-=wall;
        auto b=disk(bore,u,v,true);
        if(b==material)return a;
        if(a!=material && b)throw std::logic_error("Two boundaries in one cell");
        return b;
    }
    unsigned chamfer(Edge x,Edge z,int y) const {
        // Intersect the octagon with three linear constraints in the
        // tapered section. Inward depths exceed the rise independently
        // and together exceed trim + rise. At an integral breakpoint
        // the two surviving planes either meet or one implies the other.
        int t=y-local[1]+wall;
        int a=x.normal,b=axis[1],c=z.normal;
        if(t<0) {
            int k=trim-x.depth-z.depth;
            return k<1?material:k==1?diagonal(a,c):0u;
        }
        int k=t+trim-x.depth-z.depth;
        if(x.depth<t || z.depth<t || k>1)return 0;
        if(k==1)return tri(19,a,b,c);
        if(x.depth==t && z.depth==t)return shoulder(a,b,c);
        if(x.depth==t)return diagonal(a,b);
        if(z.depth==t)return diagonal(c,b);
        return k==0?tri(8,a,b,c):material;
    }
    unsigned knob(Edge x,Edge y,Edge z) const {
        // Intersection of three orthogonal octagonal extrusions.
        int xy=trim-x.depth-y.depth,xz=trim-x.depth-z.depth,yz=trim-y.depth-z.depth;
        if(std::max({xy,xz,yz})>1)return 0;
        int a=x.normal,b=y.normal,c=z.normal;
        if(xy==1) {
            if(yz==1)return xz==1?tri(20,a,b,c):shoulder(a,b,c);
            return xz==1?shoulder(b,a,c):diagonal(a,b);
        }
        if(xz==1)return yz==1?shoulder(a,c,b):diagonal(a,c);
        return yz==1?diagonal(b,c):material;
    }
public:
    ModularBrush(Modular kind,Key size,unsigned orientation,int thickness,unsigned color)
        :style(kind),dims(size),material(color),wall(thickness) {
        if(kind<Modular::solid || kind>Modular::knob || !color || color>24 || orientation>=24 ||
           std::ranges::any_of(size,[](int n){return n<1 || n>256;}) ||
           size[0]*size[1]*size[2]>131072)
            throw std::invalid_argument("Invalid modular shape, size, rotation or material");
        axis=rotations().basis[orientation];
        for(int i=0;i<3;++i)local[i]=size[component(axis[i])];
        auto [x,y,z]=local;
        if(kind==Modular::arch && x!=2*y)
            throw std::invalid_argument("Arch needs local X = 2 times Y. Z sets depth.");
        if(kind==Modular::grip && y!=2*x)
            throw std::invalid_argument("Grip needs local Y = 2 times X. Z sets depth.");
        bool half=kind==Modular::grip || kind==Modular::arch;
        if(!half && (x!=z || x<2))
            throw std::invalid_argument("Set local X and Z to the same diameter, at least 2.");
        if(kind==Modular::knob && x!=y)
            throw std::invalid_argument("Knob needs equal X, Y and Z.");
        if(kind==Modular::rim && y!=1)
            throw std::invalid_argument("Set rim thickness (local Y) to 1.");
        if(kind==Modular::rim)wall=1;
        if((kind==Modular::taper || kind==Modular::rim) && (x<4 || wall<1 || wall>y || wall>=x/2))
            throw std::invalid_argument("Taper needs diameter >= 4 and wall from 1 to min(Y, X/2 - 1).");
        trim=std::max(1,int(std::round(x*(1-std::sqrt(.5)))));
        if(kind==Modular::solid || kind==Modular::tube || half) {
            outer=DiskRuns::choose(kind==Modular::grip?y:x);
            if(kind!=Modular::solid) {
                if(wall<2 || wall>(outer.diameter-4)/2)
                    throw std::invalid_argument("Use wall >= 2 and leave a bore at least 4 cells wide.");
                bore=DiskRuns::choose(outer.diameter-2*wall);
            }
        }
    }
    unsigned operator()(Key p) const {
        for(int i=0;i<3;++i)if(p[i]<0 || p[i]>=dims[i])throw std::out_of_range("Outside brush");
        auto at=[&](int i) {
            int k=p[component(axis[i])];
            return axis[i]<0?local[i]-1-k:k;
        };
        int x=at(0),y=at(1),z=at(2);
        if(outer.diameter)return round(x,y,z);
        Edge a=edge(x,local[0],axis[0]),c=edge(z,local[2],axis[2]);
        if(style==Modular::knob)return knob(a,edge(y,local[1],axis[1]),c);
        return chamfer(a,c,y);
    }
};
} // namespace voxel
