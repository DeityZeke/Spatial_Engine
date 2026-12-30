#include "lakes.hpp"

namespace formations {
using namespace spatial;
namespace {
constexpr int cells=Lakes::cells,n=cells+1;
constexpr int pitch=Landscape::pitch;
constexpr double ceiling=Landscape::lakeY+3.;
constexpr int x0=Landscape::x0+pitch*Lakes::i0,z0=Landscape::z0+pitch*Lakes::j0;
constexpr std::array<int,6> directions{-n-1,-n,-1,1,n,n+1};
using Grid=std::array<double,n*n>;

uint32_t signatureOf(const Landscape &land) {
    records::Writer w;
    w.put(Landscape::version);
    for(int j=Lakes::j0;j<=Lakes::j0+cells;++j)for(int i=Lakes::i0;i<=Lakes::i0+cells;++i) {
        auto &a=land.station(i,j);
        w.put(uint16_t(a.elevation)|(unsigned(a.cover)<<16));
    }
    return records::checksum(w.data);
}

bool boundary(int k) {return k%n==0 || k%n==cells || k/n==0 || k/n==cells;}

// Traverse the lower stars of the actual triangular mesh. Equal-height
// neighbouring stations form a single plateau before choosing a descent.
// The square's anti-diagonal is not part of this terrain.
bool discover(const Grid &h,std::vector<int8_t> &owners) {
    std::vector<int> ordered,plateau,minima;
    for(int k=0;k<n*n;++k)if(h[k]<ceiling) {
        if(boundary(k))return false;
        ordered.push_back(k);
    }
    std::sort(ordered.begin(),ordered.end(),[&](int a,int b){return h[a]==h[b]?a<b:h[a]<h[b];});
    std::array<int,n*n> basin;
    basin.fill(-1);
    for(int k:ordered)if(basin[k]==-1) {
        basin[k]=-2;
        plateau.assign(1,k);
        int best=k;
        for(size_t q=0;q<plateau.size();++q)for(int d:directions) {
            int other=plateau[q]+d;
            if(h[other]==h[k] && basin[other]==-1) {
                basin[other]=-2;
                plateau.push_back(other);
            } else if(h[other]<h[best] || (h[other]==h[best] && other<best))
                best=other;
        }
        if(h[best]==h[k])minima.push_back(k);
        int root=h[best]==h[k]?k:basin[best];
        for(int m:plateau)basin[m]=root;
    }
    if(minima.size()!=3)return false;
    // Assign HUD names only after discovery. The southernmost pocket
    // must be isolated throughout the qualified elevation range.
    std::sort(minima.begin(),minima.end());
    if(minima[0]%n>minima[1]%n)std::swap(minima[0],minima[1]);
    owners.assign(2*cells*cells,-1);
    for(int j=0;j<cells;++j)for(int i=0;i<cells;++i)for(int r=0;r<2;++r) {
        int a=i+n*j,b=a+(r?n:1),c=a+n+1;
        int k=h[a]<h[b]?a:b;
        if(h[c]<h[k])k=c;
        if(h[k]<ceiling) {
            auto it=std::find(minima.begin(),minima.end(),basin[k]);
            if(it==minima.end())return false;
            owners[2*(j*cells+i)+r]=int8_t(it-minima.begin());
        }
    }
    return true;
}

Vec vertex(int k,const Grid &h) {
    return {double(x0+pitch*(k%n)),h[k],double(z0+pitch*(k/n))};
}

// Cut each square prism into two and clip on its two actual support
// triangles. A neighbouring owner's volume is excluded only in this
// local measurement. No solid material is charged for that exclusion.
std::optional<CapacityCurve> measure(const Grid &h,std::span<const int8_t> owners,int side) {
    std::vector<SpaceRegion> parts;
    for(int j=0;j<cells;++j)for(int i=0;i<cells;++i) {
        auto id=2*(j*cells+i);
        if(owners[id]!=side && owners[id+1]!=side)continue;
        int k=j*n+i;
        auto a=vertex(k,h),c=vertex(k+n+1,h);
        double low=std::min({h[k],h[k+1],h[k+n],h[k+n+1]})-1.;
        SpaceRegion region{{{a.x,low,a.z},{c.x,ceiling,c.z}},{},SpaceStatus::known,{},{}};
        for(int r=0;r<2;++r) {
            auto prism=ConvexSpace::box(region.region);
            if(!prism.clip(r?Vec{1,0,-1}:Vec{-1,0,1},a))return {};
            if(owners[id+r]==side) {
                Vec b=vertex(k+(r?n:1),h);
                auto normal=cross(b-a,c-a);
                if(normal.y<0)normal=normal*(-1.);
                auto air=prism;
                if(!air.clip(normal*(-1.),a) || !prism.clip(normal,a))return {};
                region.free.push_back(std::move(air));
            }
            region.solids.push_back({std::move(prism),1});
        }
        parts.push_back(std::move(region));
    }
    return CapacityCurve::make(parts);
}

SpaceFace curtain(Vec a,Vec b) {
    if(a.y>b.y)std::swap(a,b);
    if(b.y>ceiling) {
        b=a+(b-a)*((ceiling-a.y)/(b.y-a.y));
        b.y=ceiling;
    }
    Vec up{0,1,0},normal=cross(b-a,up);
    SpaceFace f{normal*(1./length(normal)),{a,b}};
    if(b.y<ceiling)f.vertices.push_back({b.x,ceiling,b.z});
    f.vertices.push_back({a.x,ceiling,a.z});
    return f;
}
}

int Lakes::owner(int i,int j,bool lower) const {
    if(i<i0 || i>=i0+cells || j<j0 || j>=j0+cells)return -1;
    return owners[2*((j-j0)*cells+(i-i0))+!lower];
}
double Lakes::water(int i,int j,bool lower) const {
    int side=owner(i,j,lower);
    return side<0 || s.pools[side].kg==0?-1000.:level(side);
}
double Lakes::height(const Landscape &land,int i,int j) const {
    double y=land.height(i,j);
    if(!s.cuts)return y;
    double dx=std::abs(Landscape::x0+pitch*i-pass.x);
    double dz=std::abs(Landscape::z0+pitch*j-pass.z);
    if(dx>=4*pitch || dz>pitch)return y;
    return y-s.cuts*TerrainScales::small*(4-dx/pitch);
}

bool Lakes::qualify(const Landscape &land,bool initial) {
    Grid h;
    for(int k=0;k<n*n;++k)h[k]=height(land,i0+k%n,j0+k/n);
    if(initial && !discover(h,owners))return false;
    std::vector<SpaceFace> faces;
    double moved=0;
    Vec lowest{0,ceiling,0};
    for(int j=0;j<cells;++j)for(int i=0;i<cells;++i) {
        const int a=j*n+i,b=a+1,c=a+n+1,d=a+n;
        const int t=2*(j*cells+i);
        // The owner partition is persistent. Refuse new disconnected
        // branches, third-pool connections or a wet uncontrolled face.
        for(int r=0;r<2;++r) {
            const int mid=r?d:b;
            if(std::min({h[a],h[mid],h[c]})<ceiling && owners[t+r]<0)return false;
            if(!initial) {
                double sum=0.;
                for(int q:{a,mid,c})sum+=land.height(i0+q%n,j0+q/n)-h[q];
                if(sum>0) {
                    if(land.rock(i0+i,j0+j)!=Rock::soil)return false;
                    moved+=sum*pitch*pitch/6.;
                }
            }
        }
        // Only these three edges of each lower triangle are needed.
        // Every shared edge borders exactly one lower triangle.
        for(auto [from,to,other]:{std::array{a,b,t-2*cells+1},std::array{b,c,t+3},std::array{a,c,t+1}}) {
            int k=h[from]<h[to]?from:to;
            if(h[k]>=ceiling)continue;
            if(boundary(k) || other<0 || other>=int(owners.size()))return false;
            int l=owners[t],r=owners[other];
            if(l==r)continue;
            if(l<0 || r<0 || l==2 || r==2)return false;
            faces.push_back(curtain(vertex(from,h),vertex(to,h)));
            if(h[k]<lowest.y)lowest=vertex(k,h);
        }
    }
    auto flow=SpaceFlow::make(faces);
    if(!flow || faces.empty())return false;
    if(initial)pass=lowest;
    if(lowest!=saddle())return false;
    port=std::move(*flow);
    soil=Geology::inventory(Rock::soil,moved);
    for(int p=0;p<3;++p) {
        if(p==2 && !initial)continue;
        auto trial=measure(h,owners,p);
        if(!trial || trial->capacity()*density<s.pools[p].kg)return false;
        curves[p]=std::move(*trial);
    }
    return true;
}

Lakes::Lakes(const Landscape &land):stamp(signatureOf(land)) {
    if(!qualify(land,true))throw std::invalid_argument("unqualified landscape hollows");
    for(unsigned p=0;p<3;++p) {
        double y=p==0?sill()-.2:p==1?sill()-1.25:bottom(2)+1.25;
        double kg=curves[p].capacity(y)*density;
        if(kg<=0 || s.reserve.kg<kg)throw std::invalid_argument("unfunded landscape water");
        s.pools[p]=s.reserve.take(kg);
    }
    settle();
}
void Lakes::settle() {
    for(unsigned p=0;p<3;++p)stages[p]=curves[p].level(s.pools[p].kg/density);
    resting=false;
    resting=discharge()==0.;
}
double Lakes::area() const {return port.area(std::max(stages[0],stages[1]));}
double Lakes::discharge() const {
    if(resting)return 0.;
    double rate=port.rate(stages[0],stages[1]);
    unsigned to=rate>0?1:0;
    return s.pools[to].kg<limitKg(to)?rate:0.;
}
bool Lakes::edit(const Landscape &land,unsigned cuts) {
    if(cuts>cutLimit || stamp!=signatureOf(land))return false;
    auto trial=*this;
    trial.s.cuts=cuts;
    if(!trial.qualify(land,false))return false;
    trial.s.displaced=0;
    if(cuts<s.cuts)for(unsigned p=0;p<2;++p)
        trial.s.displaced+=std::max(0.,s.pools[p].kg-density*trial.curves[p].capacity(stages[p]));
    trial.settle();
    *this=std::move(trial);
    return true;
}
bool Lakes::cut(const Landscape &land){return edit(land,s.cuts+1);}
bool Lakes::restoreCut(const Landscape &land){return s.cuts && edit(land,s.cuts-1);}
bool Lakes::pump(unsigned side,double kg) {
    if(side>=3 || !std::isfinite(kg))return false;
    auto &p=s.pools[side];
    if(kg>0) {
        double take=std::min({s.reserve.kg,kg,limitKg(side)-p.kg});
        if(p.kg+take>limitKg(side))take=std::nextafter(take,0.);
        if(take<=0 || p.kg+take==p.kg || s.reserve.kg-take==s.reserve.kg)return false;
        p.add(s.reserve.take(take));
    } else {
        double take=std::min(-kg,p.kg);
        if(take<=0 || p.kg-take==p.kg || s.reserve.kg+take==s.reserve.kg)return false;
        s.reserve.add(p.take(take));
    }
    settle();
    return true;
}
void Lakes::advance() {
    if(s.ticks==UINT64_MAX)return;
    ++s.ticks;
    if(resting)return;
    double kg=port.advance(curves[0],curves[1],s.pools[0],s.pools[1],1./60)*density;
    if(kg>0)s.forward+=kg;else s.reverse-=kg;
    if(!kg)resting=true;
    else settle();
}
size_t Lakes::storageBytes() const {
    size_t bytes=sizeof(*this)+owners.capacity()+port.storageBytes()-sizeof(port);
    for(auto &c:curves)bytes+=c.storageBytes()-sizeof(c);
    return bytes;
}
save::Bytes Lakes::checkpoint() const {
    records::Writer w;
    w.put(1);w.put(stamp);w.put(s.cuts);
    w.wide(s.ticks);
    for(auto v:{s.pools[0],s.pools[1],s.pools[2],s.reserve}) {
        w.real(v.kg);w.real(v.joules);
    }
    w.real(s.forward);w.real(s.reverse);w.real(s.displaced);
    records::seal(w);
    return std::move(w.data);
}
Lakes Lakes::restore(const Landscape &land,records::View data) {
    auto r=records::openChecked(data);
    records::valid(r.get()==1 && r.get()==signatureOf(land));
    auto cuts=r.get();
    records::valid(cuts<=cutLimit);
    Lakes next(land);
    if(cuts)records::valid(next.edit(land,cuts));
    auto &s=next.s;
    s.ticks=r.wide();
    Liquid all;
    for(auto p:{&s.pools[0],&s.pools[1],&s.pools[2],&s.reserve}) {
        *p={r.real(),r.real()};
        p->validate();
        all.add(*p);
    }
    for(int i=0;i<3;++i)records::valid(s.pools[i].kg<=next.limitKg(i));
    s.forward=r.real();s.reverse=r.real();s.displaced=r.real();
    records::valid(r.rest.empty() && s.forward>=0 && s.reverse>=0 && s.displaced>=0 &&
                   s.displaced<=supplyKg && s.ticks<UINT64_MAX &&
                   std::abs(all.kg-supplyKg)<1.e-5 && std::abs(all.joules-initialJ)<1.);
    next.settle();
    return next;
}
} // namespace formations
