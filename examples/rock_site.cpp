#include "rock_site.hpp"

namespace spatial::examples {
namespace {
using records::valid;
using Face=RockSite::Facet;
using Faces=std::vector<Face>;
constexpr double density=2600, heat=860, initialC=12; // GEO1 limestone, illustrative SI
constexpr unsigned chalk=0xb6a184,grey=0x82766c,ochre=0xa3805d,deep=0x655953;
Inventory limestone(double volume) {
    double mass=density*volume;
    return {volume,mass,mass*heat,mass*heat*initialC};
}
Liquid batch(double kg){return {kg,kg*WaterPool::specificHeat*initialC};}
unsigned shade(unsigned rgb,int amount) {
    return unsigned(int(rgb)+amount*0x010101);
}
void emit(Faces &faces,Vec a,Vec b,Vec c,unsigned rgb,bool reverse=false) {
    if(reverse)std::swap(b,c);
    faces.push_back({{a,b,c},rgb});
}
void quad(Faces &f,Vec a,Vec b,Vec c,Vec d,unsigned rgb,bool reverse=false) {
    emit(f,a,b,c,rgb,reverse);
    emit(f,a,c,d,rgb,reverse);
}

// Ordered limestone cross-sections, in metres. Cross-bedding moves the
// courses together. A pair of closely spaced sections describes each
// major break. Spend no samples in the homogeneous mass behind the face.
struct Station {double z,west,east,tilt,bed;};
constexpr Station stations[]{
    {-5., .63,.25,-.3,1.15},{-2.5,.41,.09,-.17,1.08},{-1.,-.14,.42,-.2,1.},
    {0.,-.11,.38,0.,0.},{1.,.34,-.24,.18,1.},{2.,.21,-.37,.31,1.},
    {3.,.18,-.16,.4,1.},{3.75,-.32,.05,.35,1.13},{4.1,-.37,.01,.14,1.11},
    {5.2,-.4,.15,-.16,1.24},{6.3,.24,.08,-.23,1.35},{7.8,.45,.4,-.31,1.26},
    {9.5,.49,.45,-.2,1.3},{13.,.07,-.25,.2,1.55}
};
struct Section {
    std::array<Vec,12> flank[2];
    Vec centre,soffit,crown;
    Section(const Station &s,const sculpt::Dish &dish) {
        auto [z,west,east,tilt,bed]=s;
        centre={0,z==1?dish.spill():bed,z};
        soffit={.38+east*.5,4.33+.53*tilt-west*.3,z};
        crown={.12-west*.66,5.48+tilt+east*.4,z};
        for(int i=0;i<2;++i) {
            double side=i?1:-1;
            double r=i?east:west;
            double fold=tilt+side*.26+r*.42;
            double toe=(z>=-1 && z<=3)?1.:bed+.22*r;
            auto v=[&](double x,double y) {return Vec{side*x,y,z};};
            flank[i]={v(1,toe),v(1.69+.77*r,toe+.12+.16*r),
                    v(2.10+1.35*r,1.85+.36*fold),v(1.77+1.22*r,1.97+.36*fold),
                    v(1.74+.77*r,2.1+.42*fold),v(2.12+1.38*r,2.66+.67*fold),
                    v(1.56+1.11*r,2.98+.52*fold),v(1.54+1.31*r,3.65+.91*fold),
                    v(1.12+.86*r,3.78+.88*fold),v(1.47+1.41*r,5.15+fold),
                    v(4.5,5.82+.56*fold+r),v(4.5,-1.)};
        }
    }
};

// Close the cut ends of the specimen. Each end is a simple clockwise
// polygon in XY. Winding on the south end points along -Z.
void closeEnd(Faces &faces,const Section &s,bool north) {
    std::vector<Vec> outline(s.flank[0].rbegin(),s.flank[0].rend());
    outline.push_back(s.centre);
    outline.insert(outline.end(),s.flank[1].begin(),s.flank[1].end());
    auto orient=[](Vec a,Vec b,Vec p){return cross(b-a,p-a).z;};
    while(outline.size()>2) {
        size_t n=outline.size();
        for(size_t i=0;i<n;++i) {
            Vec a=outline[(i+n-1)%n],b=outline[i],c=outline[(i+1)%n];
            if(orient(a,b,c)>=0)continue;
            if(std::any_of(outline.begin(),outline.end(),[&](Vec p){
                return p!=a && p!=b && p!=c &&
                       orient(a,b,p)<=0 && orient(b,c,p)<=0 && orient(c,a,p)<=0;
            }))continue;
            emit(faces,a,b,c,grey,north);
            outline.erase(outline.begin()+i);
            break;
        }
        valid(outline.size()<n);
    }
}
Faces formation(const sculpt::Dish &dish) {
    Faces f;
    f.reserve(RockSite::maxStone);
    // Use the exact physical diagonal and aperture vertices even at the
    // two facets which slope in opposite directions toward the notch.
    for(int z:{-1,0})for(int x:{-1,0})
        for(auto t:dish.patch(x,z).facets(x,z))f.push_back({t,ochre});
    constexpr unsigned course[]{chalk,grey,deep,ochre,chalk,deep,grey,deep,chalk,grey,ochre};
    Section a(stations[0],dish);
    closeEnd(f,a,false);
    for(size_t k=1;k<std::size(stations);++k) {
        Section b(stations[k],dish);
        double z=a.centre.z,w=b.centre.z;
        bool arch=z>=4.1 && w<=9.5;
        for(int side:{0,1}) {
            auto &u=a.flank[side],&v=b.flank[side];
            bool flip=side==0;
            for(int j=0;j<11;++j) {
                if(j==8 && arch) {
                    quad(f,u[j],v[j],b.soffit,a.soffit,grey,flip);
                    quad(f,a.crown,b.crown,v[j+1],u[j+1],chalk,flip);
                    continue;
                }
                int value=6*((int(k)+2*side+j)%4)-9;
                auto rock=shade(course[j],value);
                if(k<13 && (j==1 || j==4 || j==6) && (3*k+side+j)%5==0) {
                    // A spall changes only the interior of one face.
                    // All three shared edges keep their original endpoints.
                    Vec p=u[j]*.22+v[j]*.42+v[j+1]*.36;
                    p.x+=flip?.21:-.21;
                    emit(f,u[j],v[j],p,rock,flip);
                    emit(f,v[j],v[j+1],p,shade(rock,-12),flip);
                    emit(f,v[j+1],u[j],p,shade(rock,10),flip);
                    emit(f,u[j],v[j+1],u[j+1],rock,flip);
                } else quad(f,u[j],v[j],v[j+1],u[j+1],rock,flip);
            }
            if(w==4.1 || w==9.5) {
                quad(f,b.soffit,v[8],v[9],b.crown,chalk,(w==4.1)!=flip);
            }
            if(z< -1 || z>=3) {
                // Dry approach ramp, then a folded floor beyond the water.
                quad(f,a.centre,b.centre,v[0],u[0],ochre,flip);
            } else if(z>=1) {
                // Four square metre receiving hollow. Only its front wall
                // touches the outlet. Drop its upper edge with the lip.
                Vec lo{u[0].x,0,z},hi{v[0].x,0,w},c{0,0,z},d{0,0,w};
                quad(f,c,d,hi,lo,grey,flip);
                quad(f,lo,hi,v[0],u[0],ochre,flip);
                if(z==1)quad(f,c,lo,u[0],a.centre,deep,flip);
                if(w==3)quad(f,d,hi,v[0],b.centre,grey,!flip);
            }
        }
        quad(f,a.flank[1][11],b.flank[1][11],b.flank[0][11],a.flank[0][11],deep);
        a=b;
    }
    closeEnd(f,a,true);
    valid(f.size()<=RockSite::maxStone);
    return f;
}
struct Geometry {
    Faces faces;
    Scene scene;
    Inventory solid{};
    explicit Geometry(bool cut):faces(formation({cut})) {
        double volume=0;
        scene.items.reserve(faces.size());
        for(auto &[t,rgb]:faces) {
            scene.items.push_back({unsigned(scene.items.size()+1),t,rgb});
            volume+=dot(t.a,cross(t.b,t.c))/6;
        }
        solid=limestone(volume);
    }
};
const Geometry &geometry(bool cut) {
    static const Geometry original(false),open(true);
    return cut?open:original;
}
} // namespace

RockSite::RockSite(bool highTail)
    :high(highTail),pool(4,batch(high?180.:940.),batch(high?3600.:400.)) {
    auto full=geometry(false).solid.volume,opened=geometry(true).solid.volume;
    valid(std::abs(full-opened-.25)<1.e-9);
}
bool RockSite::edit(Revision expected,bool remove) {
    if(revision()!=expected || cut()==remove)return false;
    if(!remove && receipt.volume!=pool.cutM3())return false;
    if(!pool.edit(expected,remove))return false;
    receipt=limestone(pool.cutM3());
    rate=0;
    return true;
}
void RockSite::advance() {rate=pool.advance()/dt;}
Inventory RockSite::retained() const {return geometry(cut()).solid;}
const std::vector<RockSite::Facet> &RockSite::surface() const {return geometry(cut()).faces;}
const Scene &RockSite::scene() const {return geometry(cut()).scene;}
Rock RockSite::sample(Vec p) const {
    valid(std::isfinite(length(p)));
    if(p.x< -4.5 || p.x>=4.5 || p.z< -5 || p.z>=13 || p.y< -1 || p.y>=7)
        return Rock::air;
    // Use the bed's half-open support for points in the two wet cells.
    if(p.x>=-1 && p.x<1 && p.z>=-1 && p.z<3 && p.y<1)
        return p.y>=0 && pool.sample(p)?Rock::air:material;
    // Closed, consistently wound solid. The first outward crossing
    // leaves rock. An oblique ray avoids common axial edge ties.
    Vec ray{.297153,1,.532187};
    auto h=scene().first(p,ray,32).closestKnown;
    if(!h)return Rock::air;
    auto &t=surface()[h->id-1].triangle;
    return dot(ray,cross(t.b-t.a,t.c-t.a))>0?material:Rock::air;
}
double RockSite::depth(Vec point) const {
    auto state=pool.sample(point);
    return state?state->depth:0.;
}

std::vector<RockSite::Facet> RockSite::waterSurface() const {
    Faces f;
    f.reserve(maxWater);
    double h=level(),tailH=tailLevel();
    // Clip the horizontal cross-section to the same cap triangles used
    // by the volume integral. The remaining part of the shore is dry.
    if(h>0)for(int z:{-1,0})for(int x:{-1,0}) {
        for(auto t:pool.bed().patch(x,z).facets(x,z)) {
            Vec previous=t.c;
            std::array<Vec,4> polygon;
            unsigned n=0;
            for(Vec v:{t.a,t.b,t.c}) {
                if((v.y<h)!=(previous.y<h)) {
                    Vec p=previous+(v-previous)*((h-previous.y)/(v.y-previous.y));
                    polygon[n++]={p.x,h,p.z};
                }
                if(v.y<h) polygon[n++]={v.x,h,v.z};
                previous=v;
            }
            for(unsigned j=2;j<n;++j) {
                Vec a=polygon[0],b=polygon[j-1],c=polygon[j];
                if(cross(b-a,c-a).y>0)emit(f,a,b,c,0x339896);
            }
        }
    }
    if(tailH>0)
        quad(f,{-1,tailH,1},{-1,tailH,3},{1,tailH,3},{1,tailH,1},0x36848d);
    // Exposed vertical liquid face across the opening only. The G2
    // aperture exchanges immediately and has no in-flight inventory.
    double upper=std::max(h,tailH),lower=std::max(sill(),std::min(h,tailH));
    if(upper>lower) {
        double a=(upper-sill())/(1-sill()),b=(lower-sill())/(1-sill());
        emit(f,{-a,upper,1},{-b,lower,1},{a,upper,1},0x56b6b0,tailH>h);
        if(b>0)emit(f,{-b,lower,1},{b,lower,1},{a,upper,1},0x56b6b0,tailH>h);
    }
    valid(f.size()<=maxWater);
    return f;
}

save::Bytes RockSite::checkpoint() const {
    records::Writer w;
    w.put(0x314b4352); // RCK1 binds this specimen, its tool and limestone policy.
    w.put(high);
    w.put(unsigned(material));
    w.real(receipt.volume);
    w.real(rate);
    auto liquid=pool.checkpoint();
    w.data.insert(w.data.end(),liquid.begin(),liquid.end());
    records::seal(w);
    return std::move(w.data);
}
RockSite RockSite::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x314b4352);
    auto highTail=r.get();
    valid(highTail<=1 && r.get()==unsigned(material));
    auto volume=r.real(),rate=r.real();
    RockSite result(highTail!=0);
    auto w=sculpt::CapWater::restore(r.rest);
    valid(volume==w.cutM3() && (!rate || w.bed().cut));
    valid(std::abs(rate)<=sculpt::CapWater::coefficient*std::sqrt(2*sculpt::CapWater::gravity));
    // CPW1 also supports other areas and temperatures. Only this
    // receiver and original finite water supply belong to RCK1.
    valid(std::abs(w.stock().kg+w.tail().kg-result.water().kg-result.tail().kg)<1.e-7);
    for(auto liquid:{w.stock(),w.tail()}) {
        valid(std::abs(batch(liquid.kg).joules-liquid.joules)<.001);
    }
    valid(w.tail().kg>0 && std::abs(w.tailLevel()*4000-w.tail().kg)<1.e-7);
    result.receipt=limestone(volume);
    result.pool=std::move(w);
    result.rate=rate;
    return result;
}
} // namespace spatial::examples
