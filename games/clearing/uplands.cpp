#include "uplands.hpp"
#include <bit>

namespace clearing {
using namespace spatial;

Uplands::Uplands(const Geology &g):map(std::in_place,g),bodies(*map) {}
void Uplands::admit(const Geology &g) {
    if(!map)map.emplace(g);
}
void Uplands::retire() {
    // Publish the last geometry change before its source leaves memory.
    if(!packet.empty() && zmin>zmax)map.reset();
}
size_t Uplands::storageBytes() const {
    return (map?map->storageBytes():0)+bodies.storageBytes()+history.capacity()*sizeof(unsigned)+
           cuts.size()*sizeof(decltype(cuts)::value_type)+packet.capacity()*4;
}

double Uplands::elevation(int i,int j) const {
    double y=bodies.height(land(),i,j);
    if(!cuts.empty()) {
        auto it=cuts.find(j*Map::n+i);
        if(it!=cuts.end())y-=.25*it->second;
    }
    return y;
}
double Uplands::bed(double x,double z,bool original) const {
    double u=(x-Map::x0)/Map::pitch,v=(z-Map::z0)/Map::pitch;
    int i=std::clamp(int(std::floor(u)),0,Map::n-2),j=std::clamp(int(std::floor(v)),0,Map::n-2);
    double a=std::clamp(u-i,0.,1.),b=std::clamp(v-j,0.,1.);
    auto h=[&](int i,int j){return original?land().height(i,j):elevation(i,j);};
    return (1-std::max(a,b))*h(i,j)+std::min(a,b)*h(i+1,j+1)+
           std::abs(a-b)*(a>=b?h(i+1,j):h(i,j+1));
}
double Uplands::top(double x,double z) const {return bed(x,z,false);}
Rock Uplands::material(Vec p) const {
    if(!map || !contains(p))return Rock::unknown;
    if(p.y>=top(p.x,p.z))return Rock::air;
    if(p.y<bed(p.x,p.z,true)-4.)return Rock::granite;
    return land().rock(int(p.x-Map::x0)/Map::pitch,int(p.z-Map::z0)/Map::pitch);
}

// Split the ray at cell boundaries and the common diagonal. Inside
// each span the signed vertical separation is linear.
std::optional<double> Uplands::first(Vec eye,Vec d,double reach) const {
    if(!map || reach<=0 || !contains(eye,reach))return {};
    double a=0,b=reach;
    auto clip=[&](double p,double dir,double low){
        if(!dir)return p>=low && p<low+Map::edge;
        auto u=(low-p)/dir,v=(low+Map::edge-p)/dir;
        a=std::max(a,std::min(u,v));
        b=std::min(b,std::max(u,v));
        return a<b;
    };
    if(!clip(eye.x,d.x,Map::x0) || !clip(eye.z,d.z,Map::z0))return {};
    auto gap=[&](double t) {auto p=eye+d*t;return p.y-top(p.x,p.z);};
    double before=gap(a);
    if(before<=0)return a;
    auto crossing=[](double p,double dir) {
        if(std::abs(dir)<1.e-15)return 1.e30;
        double k=dir>0?std::floor(p/Map::pitch+1.e-10)+1:std::ceil(p/Map::pitch-1.e-10)-1;
        return (k*Map::pitch-p)/dir;
    };
    while(a<b) {
        auto p=eye+d*a;
        double t=std::min({b,a+crossing(p.x,d.x),a+crossing(p.z,d.z),a+crossing(p.x-p.z,d.x-d.z)});
        if(t<=a)break;
        double after=gap(t);
        if(after<=0)return std::lerp(a,t,before/(before-after));
        before=after;a=t;
    }
    return {};
}

void Uplands::dirty(int i,int j) {
    xmin=std::min(i,xmin);xmax=std::max(i,xmax);
    zmin=std::min(j,zmin);zmax=std::max(j,zmax);
}
bool Uplands::change(int i,int j,bool undo) {
    if(!live() || i<=0 || j<=0 || i>=Map::n-1 || j>=Map::n-1 ||
       (i>=Water::i0-1 && j>=Water::j0-1 && i<=Water::i0+Water::cells+1 && j<=Water::j0+Water::cells+1))return false;
    unsigned k=j*Map::n+i;
    if(!undo && (history.size()>=historyLimit || (cuts.contains(k) && cuts.at(k)>=16)))return false;
    // A knot belongs to six triangles. Integrating its linear basis
    // over each yields one third the plan area, for 4 m³ per stroke.
    Inventory parcel{};
    for(int z=j-1;z<=j;++z)for(int x=i-1;x<=i;++x) {
        int triangles=(x==i)==(z==j)?2:1;
        auto v=Geology::inventory(land().rock(x,z),triangles*Map::pitch*Map::pitch*.25/6.);
        parcel.mass+=v.mass;parcel.energy+=v.energy;parcel.capacity+=v.capacity;
    }
    if(undo) {
        if(history.empty() || history.back()!=k)return false;
        history.pop_back();
        if(!--cuts.at(k))cuts.erase(k);
    } else {
        history.push_back(k);
        ++cuts[k];
    }
    int sign=undo?-1:1;
    receipts.volume+=sign*4;
    receipts.mass+=sign*parcel.mass;receipts.energy+=sign*parcel.energy;receipts.capacity+=sign*parcel.capacity;
    if(history.empty())receipts={};
    dirty(i,j);
    return true;
}
std::optional<Vec> Uplands::last() const {
    if(history.empty())return {};
    auto k=history.back();
    int i=k%Map::n,j=k/Map::n;
    return Vec{double(Map::x0+i*Map::pitch),elevation(i,j),double(Map::z0+j*Map::pitch)};
}
const char *Uplands::grade(Vec p,bool undo) {
    int i=int(std::round((p.x-Map::x0)/Map::pitch)),j=int(std::round((p.z-Map::z0)/Map::pitch));
    if(!change(i,j,undo))return "Protected edge, catchment or cut limit";
    return undo?"Grade restored":"Lowered 250 mm    Recovered 4 m3";
}
bool Uplands::outlet(bool undo,Vec eye,std::optional<Vec> lamp) {
    if(!map)return false;
    if(undo) {
        auto blocked=[&](Vec p){
            auto s=bodies.saddle();
            return std::abs(s.x-p.x)<=24 && std::abs(s.z-p.z)<=20 && p.y<=top(p.x,p.z)+1.;
        };
        if(blocked(eye) || (lamp && blocked(*lamp)))return false;
    }
    if(!(undo?bodies.restoreCut(*map):bodies.cut(*map)))return false;
    dirty(Water::i0,Water::j0);dirty(Water::i0+Water::cells,Water::j0+Water::cells);
    return true;
}

uint32_t Uplands::pack(int i,int j) const {
    auto &s=land().station(i,j);
    int original=s.elevation,steps=int(std::round((original/16.-elevation(i,j))*16));
    auto zone=[&](bool lower) {return unsigned(bodies.owner(i,j,lower)+1);};
    records::valid(steps>=0 && steps<=64);
    // 16 bits of height, 4 cover, 4 for two owners, 7 of lowering
    // in sixteenths of a metre. Keep the original rock interface in place.
    return uint16_t(original) | (unsigned(s.cover)<<16) | (zone(true)<<20) |
           (zone(false)<<22) | (unsigned(steps)<<24);
}
void Uplands::packEdges() {
    // Each lower triangle owns the publication of its three interfaces.
    // The endpoints remain fixed through edits. The shader clips the
    // vertical span to the current bed and the two current surfaces.
    unsigned n=0;
    for(int j=0;j<Water::cells;++j)for(int i=0;i<Water::cells;++i) {
        int a=bodies.owner(i+Water::i0,j+Water::j0,true);
        if(a<0 || a==2)continue;
        auto edge=[&](int x,int z,int ax,int az,int bx,int bz) {
            if(bodies.owner(x+Water::i0,z+Water::j0,false)!=1-a)return;
            records::valid(edges+n+1<words);
            packet[edges+(++n)]=unsigned(ax|(az<<8)|(bx<<16)|(bz<<24));
        };
        edge(i,j-1,i,j,i+1,j);
        edge(i+1,j,i+1,j,i+1,j+1);
        edge(i,j,i,j,i+1,j+1);
    }
    packet[edges]=n;
}
std::array<uint32_t,4> Uplands::surfaceWords() const {
    std::array<uint32_t,4> out{};
    for(unsigned i=0;i<3;++i)
        out[i]=std::bit_cast<uint32_t>(bodies.state().pools[i].kg?float(bodies.level(i)):-1000.f);
    out[3]=std::bit_cast<uint32_t>(float(bodies.discharge()));
    return out;
}
save::Bytes Uplands::checkpoint() const {
    records::Writer r;
    r.put(Map::version);
    r.put(unsigned(history.size()));
    for(auto k:history)r.put(k);
    auto wet=bodies.checkpoint();
    r.data.insert(r.data.end(),wet.begin(),wet.end());
    records::seal(r);
    return std::move(r.data);
}
Uplands Uplands::restore(const Geology &g,records::View bytes) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==Map::version);
    unsigned n=r.get();
    records::valid(n<=historyLimit);
    Uplands out(g);
    for(unsigned i=0;i<n;++i) {
        auto k=r.get();
        records::valid(k<Map::count && out.change(k%Map::n,k/Map::n,false));
    }
    out.bodies=Water::restore(*out.map,r.rest);
    return out;
}
} // namespace clearing
