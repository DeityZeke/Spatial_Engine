#pragma once
#include "records.hpp"
#include "terrain_boundary.hpp"
#include <numbers>

// G1. A bounded scalar-lattice provider for four local specimens. Shapes
// below author the nodes. The declared solid interpolates those nodes on
// six face-compatible tetrahedra per cube. No MVX IDs are assigned here.
namespace sculpt {
using spatial::Vec;
using spatial::Triangle;
using spatial::records::valid;
constexpr double pi=std::numbers::pi;
enum class Form : unsigned { stone, trunk, arch, hill };
inline constexpr Form forms[]{Form::stone,Form::trunk,Form::arch,Form::hill};
inline constexpr const char *names[]{"boulder","roots","arch","slope"};

inline double max3(double x,double y,double z) { return std::max(x,std::max(y,z)); }
inline double norm(Vec p){return std::sqrt(spatial::dot(p,p));}
inline double join(double a,double b,double radius) {
    double k=std::max(radius-std::abs(a-b),0.);
    return std::min(a,b)-k*k/(4*radius);
}
inline double brick(Vec p,Vec h,double bevel) {
    double a=std::abs(p.x)-h.x,b=std::abs(p.y)-h.y,c=std::abs(p.z)-h.z;
    return std::max(max3(a,b,c),max3(a+b,b+c,c+a)+bevel);
}
inline double boulder(Vec p) {
    auto [x,y,z]=p;
    // Weathered west face meets a broad split and a smaller detached spur.
    double f=norm({x*.85,(y-.55)*1.13,z*1.06})-.806;
    f=std::max(f,max3(.76*x+.23*y+.51*z-.873,
                      y+.19*x+.27*z-1.15,y-.69*x-.22*z-1.38));
    f=std::max(f,max3(.14*x-.31*y+z-.506,-x+.49*z-.936,-.4*x-z-.72));
    f=join(f,norm({(x-.737)*.95,(y-.198)*1.09,z+.045})-.36,.04);
    f+=.011*std::sin(9*x+5*z)*std::cos(9*y-z)+.003*std::sin(21*y+14*x+13*z);
    f=std::max(f,-.76*x+.71*z-.804);
    double fault=std::abs(x+.23*y+.22*z-.53+.016*std::sin(9*z-5*y))-.029;
    f=std::max(f,-std::max(fault,.45-y-z*.63));
    return std::max(f,-std::max(std::abs(y-.26*x-.39)-.023,.552-z-.23*x));
}
struct Limb {
    Vec a,b;
    double r,s;
    double distance(Vec p) const {
        Vec ab=b-a;
        double t=std::clamp(dot(ab,p-a)/dot(ab,ab),0.,1.);
        return norm((p-a)-ab*t)-(r+t*(s-r));
    }
};
// Shared control points for G1's continuous field and G2's discrete trunk.
namespace tree_form {
    inline constexpr Limb stem[]{
        {{-.045,.078,0},{.124,.69,.031},.345,.224},
        {{.124,.69,.031},{-.108,1.33,0},.225,.225},
        {{-.108,1.33,0},{-.34,1.771,-.005},.216,.146},
        {{-.34,1.771,-.005},{-.325,2.16,.023},.145,.088},
        {{-.08,1.285,0},{.34,1.65,.08},.177,.119},
        {{.34,1.65,.08},{.57,2.04,.06},.119,.082},
        {{.396,1.767,.075},{.782,1.91,.255},.083,.045},
        {{-.286,1.655,-.01},{-.742,1.843,.135},.118,.076},
        {{-.733,1.84,.13},{-.84,1.97,.142},.074,.048},
        {{.093,.773,.105},{.294,.965,.293},.101,.064}
    };
    inline constexpr Limb roots[]{
        {{-.16,.264,.094},{-.47,.106,.374},.193,.115},
        {{-.47,.106,.374},{-.872,.011,.35},.115,.052},
        {{-.5,.082,.372},{-.714,.016,.745},.088,.036},
        {{.152,.285,.12},{.371,.075,.456},.148,.123},
        {{.371,.075,.456},{.673,.017,.721},.123,.031},
        {{.387,.04,.485},{.322,.018,.854},.085,.02},
        {{.129,.273,-.039},{.629,.102,-.169},.178,.126},
        {{.629,.102,-.169},{1.028,.027,-.073},.126,.035},
        {{-.185,.3,-.05},{-.449,.113,-.46},.205,.087},
        {{-.449,.113,-.46},{-.857,.025,-.686},.087,.029},
        {{-.03,.12,-.143},{.188,.027,-.805},.212,.064}
    };
}
inline double tree(Vec p) {
    using namespace tree_form;
    if(p.y>.6 && (std::abs(p.z)>.5 || (std::abs(p.x)>.44 && p.y<1.11))) return .2;
    double f=5;
    for(auto &l:stem)f=join(f,l.distance(p),.072);
    if(p.y<.56)for(auto &l:roots)f=join(f,l.distance(p),.079);
    if(f<.05) {
        f+=.012*std::sin(41*p.x+24*p.z+2*p.y)*std::sin(15*p.x-32*p.z+.7*p.y)
          +.004*std::cos(98*p.x-48*p.z+7*p.y);
        // Helical bark and a broken, cut branch with a hollow knot.
        f=std::max(f,-(norm({p.x-.004,(p.y-1.026)*.73,p.z-.199})-.068));
        if(p.z>.165 && p.y>.85 && p.y<1.18)f=std::max(f,p.x+.68*p.y+p.z-1.191);
        if(p.y>1.96)f=std::max(f,p.y-.11*p.x-2.148);
        if(p.x<-.72)f=std::max(f,p.y-.37*p.x-2.257+.012*std::sin(105*p.z));
        if(p.x>.33)f=std::max(f,p.y+.5*p.x-2.291+.019*std::sin(76*p.z));
        if(p.x>.7)f=std::max(f,p.x-.766+.024*std::cos(103*p.y));
    }
    return f;
}
inline double masonry(Vec p) {
    double x=std::abs(p.x),y=p.y,z=p.z;
    double f=1.;
    if(y<1.183) {
        for(int i=0;i<5;i++) {
            Vec q{x-.781,y-.266-i*.183,z};
            auto a=brick(q,{.166,.090,.214+.005*((i+int(p.x>0))%3)},.015+.003*(i%3));
            if(i==3 && p.x>0)a=std::max(a,q.x+q.y+q.z-.389);
            f=std::min(f,a);
        }
        f=std::min(f,brick({x-.781,y-.07,z},{.237,.07,.305},.021));
        f=std::min(f,brick({x-.781,y-.15,z},{.205,.028,.272},.013));
        f=std::min(f,brick({x-.781,y-1.118,z},{.235,.041,.29},.013));
        f=std::min(f,brick({x-.781,y-1.157,z},{.254,.017,.309},.009));
    }
    if(y<1.137)return f;
    double v=y-1.176;
    double r=std::sqrt(x*x+v*v);
    double theta=std::atan2(x,v);
    // Eleven keyed voussoirs, with proud trim and a carved keystone.
    double a=pi/11;
    int key=std::clamp(int(theta/a+.5),0,5);
    double w=r*std::sin(std::abs(theta-key*a)-a/2)+.004;
    double inner=(key==0?.519:.574)-r,outer=r-(key==0?1.112:1.018+.017*(key%2));
    double d=std::abs(z)-(key==0?.298:.224+.008*(key%2));
    double side=max3(w,inner,outer);
    double ring=max3(side,d,side+d+.016);
    if(key) {
        double edge=std::min(std::abs(r-.61),std::abs(r-.956))-.034;
        ring=std::min(ring,max3(w+.008,edge,d-.032+std::max(0.,edge+.017)));
    } else {
        double groove=std::abs(x+.55*std::abs(v-.83)-.091)-.017;
        ring=std::max(ring,std::min(-groove,z-.262));
    }
    return std::min(f,ring);
}
inline double hill(Vec p) {
    auto [x,y,z]=p;
    double face=x-.38*z+.073*std::cos(6*z)+.039*std::sin(12*z-1.2)+.006*std::sin(32*z)-.065;
    double step=.6*std::clamp((face+.038)/.084,0.,1.)+.4*std::clamp((face-.146)/.044,0.,1.);
    double h=.425+.151*x-.159*z+.486*step+.053*std::cos(x*5-z*3)+.019*std::sin(11*z+6*x);
    double f=max3(y-h,std::abs(x)-1.046,std::abs(z)-.885);
    // Outcrops break through the turf, cut faces remain straight.
    for(Vec a: {Vec{-.456,.297,.345},Vec{-.285,.25,.546},Vec{-.631,.288,.49},Vec{.145,.824,-.662}}) {
        Vec q=p-a;
        f=std::min(f,max3(norm({q.x*.81,q.y,q.z})-.149,
                           q.y-.37*q.x-.07,q.z-.22*q.y+.126*q.x-.103));
    }
    f=std::max(f,-brick(p-Vec{.677,.831,.615},{.209,.487,.329},0));
    return f;
}
struct Sample {
    Form form;
    bool cut=false;
    // A scripted gouge common to both resolutions. Independent of the
    // shape, this edit only ever decreases local solid support.
    Vec centre() const {
        switch(form) {
        case Form::stone:return {-.26,.84,.57};
        case Form::trunk:return {.023,.97,.206};
        case Form::arch:return {.764,.632,.167};
        case Form::hill:return {.729,.846,.235};
        }
        throw std::invalid_argument("sculpt form");
    }
    double field(Vec p) const {
        double d=0;
        switch(form) {
        case Form::stone:d=boulder(p);break;
        case Form::trunk:d=tree(p);break;
        case Form::arch:d=masonry(p);break;
        case Form::hill:d=hill(p);break;
        default:throw std::invalid_argument("sculpt form");
        }
        // Common bedding plane. Offset avoids ambiguous all-zero samples.
        d=std::max(d,.0003-p.y);
        if(cut)d=std::max(d,.19-norm(p-centre()));
        return d==0 ? 1e-10 : d;
    }
    double density() const {
        constexpr double kg[]{2710,630,2300,1850};
        return kg[unsigned(form)];
    }
    spatial::save::Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(0x314c4353);w.put(unsigned(form));w.put(cut);
        spatial::records::seal(w);return w.data;
    }
    static Sample read(spatial::records::View bytes) {
        auto r=spatial::records::openChecked(bytes);
        valid(r.get()==0x314c4353);
        auto k=r.get(),c=r.get();
        valid(k<4 && c<2 && r.rest.empty());
        return {Form(k),bool(c)};
    }
};

constexpr Vec unit[3]{{1,0,0},{0,1,0},{0,0,1}};
inline double spacing(int count) {
    valid(count==16 || count==32 || count==64 || count==128);
    return 1024*spatial::pitch/count;
}
// Locate the simplex without a mesh or a dense lattice.
inline double value(Sample model,Vec p,int count) {
    double h=spacing(count);
    Vec lo{std::floor(p.x*count)*h,std::floor(p.y*count)*h,std::floor(p.z*count)*h};
    Vec d=(p-lo)*count;
    std::array<int,3> axes{0,1,2};
    std::sort(axes.begin(),axes.end(),[&](int i,int j){return d[i]>d[j];});
    double score=0,t=1;
    for(int axis:axes) {
        score+=(t-d[axis])*model.field(lo);
        t=d[axis];lo=lo+unit[axis]*h;
    }
    return score+t*model.field(lo);
}

struct Metrics {
    size_t triangles{},samples{},cells{},mixed{},scratch{};
    double volume{};
    Vec moments{},squares{},closure{};
    void add(Triangle face) {
        auto [a,b,c]=face;
        triangles++;
        double v=dot(a,cross(b,c))/6;
        volume+=v;
        moments=moments+(a+b+c)*(v*.25);
        auto sq=[](Vec p){return Vec{p.x*p.x,p.y*p.y,p.z*p.z};};
        squares=squares+(sq(a+b+c)+sq(a)+sq(b)+sq(c))*(v*.05);
        closure=closure+cross(b-a,c-a)*.5;
    }
    Vec centre() const {return moments*(1/volume);}
    double inertiaY(double density) const {
        Vec p=centre();
        return (squares.x+squares.z-(p.x*p.x+p.z*p.z)*volume)*density;
    }
};
struct Corner {Vec p; double d;};
inline Vec cutEdge(Corner a,Corner b) {
    // Every edge is evaluated solid to air, independent of incident face.
    return a.p+(b.p-a.p)*(a.d/(a.d-b.d));
}
inline void section(const std::array<Corner,4> &v,auto &emit) {
    Corner in[4],out[4];
    int i=0,j=0;
    for(auto a:v) {if(a.d<0) in[i++]=a;else out[j++]=a;}
    if(!i || !j)return;
    Vec outward=out[0].p-in[0].p;
    auto tri=[&](Vec a,Vec b,Vec c) {
        if(dot(cross(b-a,c-a),outward)<0)std::swap(b,c);
        emit(Triangle{a,b,c});
    };
    auto edge=[&](int a,int b){return cutEdge(in[a],out[b]);};
    if(i==1)tri(edge(0,0),edge(0,1),edge(0,2));
    else if(j==1)tri(edge(0,0),edge(1,0),edge(2,0));
    else {
        tri(edge(0,0),edge(1,0),edge(1,1));
        tri(edge(0,0),edge(1,1),edge(0,1));
    }
}
// Only two XZ slices live during extraction. Stream facets into accounting,
// Scene queries or the offline drawing device. A comparison uses half-open
// boxes centred at occupied lattice points with all interior faces removed.
inline Metrics sweep(Sample model,int count,bool boxes,auto draw) {
    double h=spacing(count);
    int xExtent=count*20/16,zExtent=count*16/16;
    int xCount=2*xExtent+1,zCount=2*zExtent+1;
    int height=count*(model.form==Form::arch || model.form==Form::trunk?40:24)/16;
    std::vector<double> planes[2];
    Metrics m;
    for(auto &p:planes) {
        p.resize(xCount*zCount);
        m.scratch+=p.capacity()*sizeof(double);
    }
    auto emit=[&](Triangle face){m.add(face);draw(face);};
    for(int y=-1;y<=height;y++) {
        auto *lo=planes[(y+1)&1].data(),*hi=planes[y&1].data();
        for(int z=-zExtent;z<=zExtent;z++)for(int x=-xExtent;x<=xExtent;x++) {
            auto d=model.field({x*h,y*h,z*h});
            if(y==-1 || y==height || std::abs(x)==xExtent || std::abs(z)==zExtent)valid(d>0);
            hi[x+xExtent+xCount*(z+zExtent)]=d;
            m.samples++;
        }
        if(y<0)continue;
        for(int z=-zExtent;z<zExtent;z++)for(int x=-xExtent;x<xExtent;x++) {
            m.cells++;
            int i=x+xExtent+xCount*(z+zExtent);
            Vec o{x*h,(y-1)*h,z*h};
            if(boxes) {
                for(int k=0;k<3;k++) {
                    bool solid=lo[i]<0,other=(k==0?lo[i+1]:k==1?hi[i]:lo[i+xCount])<0;
                    if(solid==other)continue;
                    Vec u=unit[(k+1)%3]*h,v=unit[(k+2)%3]*h;
                    if(!solid)std::swap(u,v);
                    Vec a=o+(unit[k]*h-u-v)*.5;
                    emit({a,a+u,a+u+v});
                    emit({a,a+u+v,a+v});
                }
                continue;
            }
            double d[8]{lo[i],lo[i+1],hi[i],hi[i+1],lo[i+xCount],lo[i+xCount+1],hi[i+xCount],hi[i+xCount+1]};
            unsigned bits=0;
            for(int j=0;j<8;j++) bits|=unsigned(d[j]<0)<<j;
            if(!bits || bits==255)continue;
            ++m.mixed;
            Corner c[8];
            for(int a=0;a<8;a++)c[a]={o+Vec{(a&1)*h,((a>>1)&1)*h,((a>>2)&1)*h},d[a]};
            for(int a:{1,2,4})for(int b:{1,2,4})if(a!=b)
                section({c[0],c[a],c[a|b],c[7]},emit);
        }
    }
    return m;
}
// Independent bounded shape study. Four 1 m² TerrainCaps meet at an
// interior low vertex. Every facet slopes inward or meets one that does.
// Lowering a single outside vertex changes both material and first spill.
struct Dish {
    bool cut{};
    double height(int x,int z) const {
        if(!x && !z)return 0.;
        return cut && x==0 && z==1?.5:1.;
    }
    spatial::TerrainCap patch(int x,int z) const {
        valid((x==-1 || x==0) && (z==-1 || z==0));
        return {{height(x,z),height(x+1,z),height(x,z+1),height(x+1,z+1)}};
    }
    double spill() const {
        double h=1;
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
            if(i || j) h=std::min(h,height(i,j));
        return h;
    }
    double below(double level) const {
        valid(level>=0 && level<=1);
        double volume=0;
        for(int i=-1;i<=0;i++)for(int j=-1;j<=0;j++)
            volume+=level-patch(i,j).volume(0,level);
        return volume;
    }
    double level(double cubicMetres) const {
        valid(cubicMetres>=0 && cubicMetres<=below(spill()));
        if(cubicMetres==0)return 0;
        double lo=0,hi=spill();
        for(int k=0;k<55;k++) {
            double mid=(lo+hi)/2;
            if(below(mid)<cubicMetres)lo=mid;
            else hi=mid;
        }
        return hi;
    }
};
inline Metrics stats(Sample m,int count,bool boxes=false) {
    return sweep(m,count,boxes,[](Triangle){});
}
} // namespace sculpt
