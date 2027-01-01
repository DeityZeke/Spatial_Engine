#include "space_query.hpp"

namespace spatial {
namespace {
using Ring=std::vector<Vec>;

bool finite(Vec v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Work relative to a point on the plane. A shared edge interpolated in
// another piece may be a few ulps off the plane in world coordinates.
struct HalfSpace {
    Vec n,p;
    double epsilon=8*std::numeric_limits<double>::epsilon()
                    *(1.+std::abs(n.x*p.x)+std::abs(n.y*p.y)+std::abs(n.z*p.z));
    double side(Vec v) const {
        const double d=dot(n,v-p);
        return std::abs(d)<=epsilon?0.:d;
    }
    // Clip the whole boundary, optionally collecting its intersection
    // with this plane to close the new solid. Keep on-plane vertices once.
    void cut(Ring &vertices,Ring *section=nullptr) const {
        bool inside=false,outside=false;
        for(auto p:vertices) {
            double d=side(p);
            inside|=d<0;
            outside|=d>0;
            if(d==0 && section)section->push_back(p);
        }
        if(!inside){vertices.clear();return;}
        if(!outside)return;
        Vec a=vertices.back();
        double u=side(a);
        Ring result;
        result.reserve(vertices.size()+1);
        for(Vec b:vertices) {
            double v=side(b);
            if((u<0 && v>0) || (u>0 && v<0)) {
                // Visit shared edges from the nearer endpoint, independent
                // of polygon winding or which half of the split is kept.
                bool first=std::abs(u)<std::abs(v) ||
                    (std::abs(u)==std::abs(v) && std::array{a.x,a.y,a.z}<std::array{b.x,b.y,b.z});
                auto q=first?a+(b-a)*(u/(u-v)):b+(a-b)*(v/(v-u));
                if(std::abs(n.x)==1 && n.y==0 && n.z==0)q.x=p.x;
                if(std::abs(n.y)==1 && n.z==0 && n.x==0)q.y=p.y;
                if(std::abs(n.z)==1 && n.x==0 && n.y==0)q.z=p.z;
                result.push_back(q);
                if(section)section->push_back(q);
            }
            if(v<=0)result.push_back(b);
            a=b;
            u=v;
        }
        vertices.swap(result);
    }
};

void orderCap(SpaceFace &cap) {
    auto &ring=cap.vertices;
    // Repeated vertices come from incident faces. Each shared crossing
    // uses the same arithmetic so no world-space weld radius is needed.
    auto end=ring.begin();
    for(auto v:ring)if(std::find(ring.begin(),end,v)==end)*end++=v;
    ring.erase(end,ring.end());
    if(ring.size()<3)return;
    Vec origin=ring.front(),offset{};
    for(auto p:ring)offset=offset+(p-origin);
    offset=offset*(1./ring.size());
    Vec n=cap.normal;
    Vec u=cross(n,std::abs(n.x)<.8?Vec{1,0,0}:Vec{0,1,0});
    Vec v=cross(n,u);
    auto angle=[&](Vec x) {
        auto r=(x-origin)-offset;
        return std::atan2(dot(v,r),dot(u,r));
    };
    std::sort(ring.begin(),ring.end(),[&](Vec a,Vec b){return angle(a)<angle(b);});
}
} // namespace

double SpaceFace::area() const {
    double twice=0;
    for(size_t i=2;i<vertices.size();++i)
        twice+=dot(normal,cross(vertices[i-1]-vertices[0],vertices[i]-vertices[0]));
    return .5*std::abs(twice);
}

double SpaceFace::below(double y) const {
    if(std::isnan(y))throw std::invalid_argument("invalid stage");
    if(std::none_of(vertices.begin(),vertices.end(),[&](Vec p){return p.y<y;}))return 0.;
    if(std::all_of(vertices.begin(),vertices.end(),[&](Vec p){return p.y<=y;}))return area();
    auto part=*this;
    HalfSpace{{0,1,0},{0,y,0}}.cut(part.vertices);
    return part.area();
}

Vec SpaceFace::centre() const {
    double weight=0;
    Vec offset{};
    for(size_t i=2;i<vertices.size();++i) {
        auto a=vertices[i-1]-vertices[0],b=vertices[i]-vertices[0];
        auto w=dot(normal,cross(a,b));
        offset=offset+(a+b)*w;
        weight+=w;
    }
    return weight?vertices[0]+offset*(1./(3*weight)):Vec{};
}

SpaceFace SpaceFace::overlap(const SpaceFace &other) const {
    if(vertices.size()<3 || other.vertices.size()<3 || dot(normal,other.normal)>-1.+1.e-12)return {};
    HalfSpace own{normal,vertices.front()},opposite{other.normal,other.vertices.front()};
    for(auto p:vertices)if(opposite.side(p)!=0)return {};
    for(auto p:other.vertices)if(own.side(p)!=0)return {};
    SpaceFace result=*this;
    auto a=other.vertices.back();
    for(auto b:other.vertices) {
        auto edge=cross(b-a,other.normal);
        auto size=length(edge);
        if(size>0) {
            HalfSpace{edge*(1./size),a}.cut(result.vertices);
            if(result.vertices.size()<3)return {};
        }
        a=b;
    }
    if(result.area()==0.)return {};
    return result;
}

ConvexSpace ConvexSpace::box(Box b) {
    if(!finite(b.lo) || !finite(b.hi))throw std::invalid_argument("non-finite space bounds");
    for(int i=0;i<3;++i)
        if(b.lo[i]>b.hi[i])throw std::invalid_argument("inverted space bounds");
    if(b.lo.x==b.hi.x || b.lo.y==b.hi.y || b.lo.z==b.hi.z)return {};
    Vec p[8];
    for(unsigned i=0;i<8;++i)p[i]={i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z};
    ConvexSpace result;
    result.faces.reserve(6);
    auto face=[&](Vec n,int a,int b,int c,int d){result.faces.push_back({n,{p[a],p[b],p[c],p[d]}});};
    face({-1,0,0},0,4,6,2);face({1,0,0},1,3,7,5);
    face({0,-1,0},0,1,5,4);face({0,1,0},2,6,7,3);
    face({0,0,-1},0,2,3,1);face({0,0,1},4,5,7,6);
    return result;
}

bool ConvexSpace::clip(Vec normal,Vec point) {
    double size=length(normal);
    if(!(size>0 && std::isfinite(size)) || !finite(point))
        throw std::invalid_argument("invalid clipping plane");
    HalfSpace plane{{normal.x/size,normal.y/size,normal.z/size},point};
    bool inside=false,outside=false;
    for(auto &face:faces)for(auto p:face.vertices) {
        auto d=plane.side(p);
        inside|=d<0;
        outside|=d>0;
    }
    if(!inside){faces.clear();return false;}
    if(!outside)return true;
    SpaceFace cap{plane.n,{}};
    for(auto &face:faces)plane.cut(face.vertices,&cap.vertices);
    std::erase_if(faces,[](const SpaceFace &face){return face.area()==0.;});
    orderCap(cap);
    if(cap.area()==0.){faces.clear();return false;}
    faces.push_back(std::move(cap));
    return true;
}

double ConvexSpace::volume() const {
    if(faces.empty())return 0;
    // Fan each oriented face into tetrahedra about a shared local origin.
    Vec origin=faces.front().vertices.front();
    double six=0;
    for(const auto &face:faces) {
        const auto &v=face.vertices;
        for(size_t i=2;i<v.size();++i)
            six+=dot(v[0]-origin,cross(v[i-1]-v[0],v[i]-v[0]));
    }
    return std::abs(six)/6.;
}

Box ConvexSpace::bounds() const {
    if(faces.empty())return {};
    Vec a=faces.front().vertices.front(),b=a;
    for(auto &face:faces)for(auto p:face.vertices) {
        a={std::min(a.x,p.x),std::min(a.y,p.y),std::min(a.z,p.z)};
        b={std::max(b.x,p.x),std::max(b.y,p.y),std::max(b.z,p.z)};
    }
    return {a,b};
}

bool ConvexSpace::contains(Vec p) const {
    if(!finite(p) || faces.empty())return false;
    for(auto &face:faces)if(HalfSpace{face.normal,face.vertices.front()}.side(p)>0)return false;
    return true;
}
} // namespace spatial
