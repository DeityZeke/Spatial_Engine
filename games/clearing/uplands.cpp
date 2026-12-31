#include "uplands.hpp"
#include "activity_mask.hpp"
#include <bit>

namespace clearing {
using namespace spatial;

Uplands::Uplands(const Geology &g,bool regional,bool connected,Recipe mode)
    :recipe(mode),map(std::in_place,g,regional,connected,mode),bodies(*map) {
    records::valid(!connected || regional);
    if(regional)channel.emplace(*map,connected);
    if(g.organic()){
        records::valid(connected);
        if(mode==Recipe::wild)crown.emplace(*map,g.regionSeed());
        hollow.emplace(*map,divided()?Basin::Layout::regions:Basin::Layout::whole);
    }
}
void Uplands::admit(const Geology &g) {
    if(map)return;
    if(crown)for(int id=0;id<Crown::regions;++id)crown->admit(id);
    // Retirement keeps a CPU copy of the exact base stations. This is
    // never read back from a device. A fresh load regenerates from seed.
    if(packet.empty())map.emplace(g,channel.has_value(),connected(),recipe);
    else map=Map::readmit(std::span(packet).subspan(4,Map::count));
}
void Uplands::retire() {
    // Publish the last geometry change before its source leaves memory.
    if(map && !packet.empty() && zmin>zmax) {
        map.reset();
        if(crown)for(int id=0;id<Crown::regions;++id)crown->retire(id);
    }
}
size_t Uplands::storageBytes() const {
    return (map?map->storageBytes():0)+bodies.storageBytes()+history.capacity()*sizeof(unsigned)+
           cuts.size()*sizeof(decltype(cuts)::value_type)+packet.capacity()*4+
           (channel?channel->storageBytes():0)+(hollow?hollow->storageBytes():0)+
           (crown?crown->storageBytes():0)+crownStage.capacity()*4;
}

double Uplands::overview(int i,int j) const {
    records::valid(!packet.empty() && i>=0 && i<Map::n && j>=0 && j<Map::n);
    auto word=packet[4+j*Map::n+i];
    return (int(int16_t(word))-int(int8_t(word>>24)))/16.;
}
double Uplands::elevation(int i,int j) const {
    if(connected() && i==(Delta::bankX-Map::x0)/Map::pitch && j==(Delta::center-Map::z0)/Map::pitch)
        return channel->delta()->height(land(),i,j);
    double y=bodies.height(land(),i,j);
    if(crown)y+=crown->offset(i,j)/16.;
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
    auto h=[&](int i,int j){return !live()?overview(i,j):original?land().height(i,j):elevation(i,j);};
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
    ++bedChanges;
    xmin=std::min(i,xmin);xmax=std::max(i,xmax);
    zmin=std::min(j,zmin);zmax=std::max(j,zmax);
}
bool Uplands::change(int i,int j,bool undo) {
    if(!live() || i<=0 || j<=0 || i>=Map::n-1 || j>=Map::n-1 ||
       (i>=Water::i0-1 && j>=Water::j0-1 && i<=Water::i0+Water::cells+1 && j<=Water::j0+Water::cells+1))return false;
    if(crown && crown->contains(i,j))return false;
    // Protect the accepted bed and one station around each bank.
    int px=Map::x0+i*Map::pitch,pz=Map::z0+j*Map::pitch;
    if(channel && px>=Fork::x0-Map::pitch && px<=Fork::x1+Map::pitch &&
       pz>=Fork::z0-Map::pitch && pz<=Fork::z1+Map::pitch)return false;
    if(connected() && px>=Delta::x0-Map::pitch && px<=Delta::x2+Map::pitch &&
       pz>=Delta::z0-Map::pitch && pz<=Delta::z1+Map::pitch)return false;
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
    if(undo && (history.empty() || history.back()!=k))return false;
    if(hollow && Basin::contains(i,j) && !hollow->change(Basin::vertex(i,j),undo?4:-4))return false;
    if(undo) {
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

const char *Uplands::deltaKey(int key,Vec eye,std::optional<Vec> lamp) {
    if(!live() || !connected())return "Return to Dry Fork";
    if(key=='U')return channel->backfill()?"Water added to bowl":"Check supply and bowl capacity";
    if(key=='Y')return channel->withdraw()?"Water returned to supply":"Floodplain empty";
    records::valid(key=='B');
    bool undo=channel->delta()->cut();
    // A returning station lifts six triangles. Include both the observer
    // and any placed beacon in the clearance test before changing owners.
    auto blocked=[&](Vec p) {
        return std::abs(p.x-Delta::bankX)<=Map::pitch && std::abs(p.z-Delta::center)<=Map::pitch &&
               p.y<=bed(p.x,p.z,true)+.25;
    };
    if(undo && (blocked(eye) || (lamp && blocked(*lamp))))return "Move clear of the bank";
    if(!channel->bank(*map,undo))return "Bank unchanged    Check water capacity";
    dirty((Delta::bankX-Map::x0)/Map::pitch,(Delta::center-Map::z0)/Map::pitch);
    return undo?"Bank restored":"Spill crest lowered 500 mm    Recovered 8 m3";
}

uint32_t Uplands::pack(int i,int j) const {
    auto &s=land().station(i,j);
    int original=s.elevation,steps=int(std::round((original/16.-elevation(i,j))*16));
    auto zone=[&](bool lower) {return unsigned(bodies.owner(i,j,lower)+1);};
    records::valid(steps>=-64 && steps<=64);
    static_assert(Map::wetFirst==Water::i0 && Map::wetFirst==Water::j0 &&
                  Map::wetLast==Water::i0+Water::cells);
    auto labels=Map::wetStation(i,j)?(zone(true)<<20)|(zone(false)<<22):0u;
    return land().cacheWord(i,j) | labels | (unsigned(steps)<<24);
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
std::array<uint32_t,Uplands::forkWords> Uplands::forkSurface() const {
    std::array<uint32_t,forkWords> out{};
    auto &s=channel->state();
    out[0]=unsigned(s.closed) | (unsigned(s.branch)<<1);
    auto encode=[](double x){return std::bit_cast<uint32_t>(float(x));};
    for(unsigned i=0;i<Fork::rows;++i) {
        auto stage=channel->level(i);
        unsigned k=1+4*i;
        out[k]=encode(stage);
        out[k+1]=encode(channel->velocity(i));
        if(stage<0.)continue;
        out[0]|=4u;
        // Render a continuous ribbon between measured sections. Average
        // submerged depth along the sloping thalweg, integrating only the
        // wet part of a shallow front. A dry row gets no surface at all.
        double a=i?channel->bottom(i-1):channel->inletBottom(),b=channel->bottom(i);
        double d=stage-b,drop=a-b;
        double depth=d<drop?.5*d*d/drop:d-.5*drop;
        out[k+2]=encode(a+depth);
        out[k+3]=encode(b+depth);
        if(i && channel->level(i-1)>0 && (i!=Fork::gate || !s.closed)) {
            double edge=.5*(a+depth+std::bit_cast<float>(out[k-1]));
            out[k-1]=out[k+2]=encode(edge);
        }
    }
    return out;
}
std::array<uint32_t,Uplands::deltaWords> Uplands::deltaSurface() const {
    auto &d=*channel->delta();
    std::array<uint32_t,deltaWords> out{};
    auto encode=[](double y){return std::bit_cast<uint32_t>(float(y));};
    out[0]=unsigned(d.cut());
    for(unsigned i=0;i<Delta::count;++i) {
        auto y=d.level(i);
        auto k=1+4*i;
        out[k]=encode(y);
        out[k+1]=encode(d.speed(i));
        if(y<0)continue;
        out[0]|=4u;
        if(i<Delta::rows) {
            // Join centre stages in presentation only. Never interpolate
            // across a dry section, the closed intake or the bank.
            auto prev=i?d.level(i-1):-1000.;
            auto next=i+1<Delta::rows?d.level(i+1):-1000.;
            out[k+2]=encode(prev>0?.5*(prev+y):y);
            out[k+3]=encode(next>0?.5*(y+next):y);
        }
    }
    out[1+4*Delta::bowl+2]=encode(d.inlet());
    out[1+4*Delta::plain+2]=encode(d.spill());
    out[1+4*Delta::plain+3]=encode(channel->state().diversion);
    return out;
}
std::pair<unsigned,unsigned> Uplands::packHollow() {
    unsigned first=hollowStart+hollowWords,last=0;
    auto publishOne=[&](unsigned k) {
        auto y=std::bit_cast<uint32_t>(float(hollow->stage(k)));
        unsigned i=hollowStart+k;
        if(packet[i]!=y){packet[i]=y;first=std::min(first,i);last=i+1;}
    };
    if(divided()) {
        // A disappearing wet level needs one final dry publication.
        const auto &wet=hollow->wetMask();
        for(unsigned j=0;j<wet.size();++j)
            spatial::eachSetBit(publishedWet[j]|wet[j],[&](int bit){publishOne(64*j+bit);});
        publishedWet=wet;
    } else {
        for(unsigned k=0;k<hollowWords;++k)publishOne(k);
    }
    return {first,last};
}
const char *Uplands::trench(bool undo,Vec eye,std::optional<Vec> lamp) {
    if(!live() || !hollow || hollow->trench.empty())return "No alternate cut qualified";
    auto &plan=hollow->trench;
    if(!undo)for(int v:plan) {
        unsigned k=(Basin::j0+v/Basin::n)*Map::n+Basin::i0+v%Basin::n;
        if(cuts.contains(k))return "Restore existing cuts first";
    }
    auto trial=*this;
    for(size_t k=0;k<plan.size();++k) {
        int v=plan[undo?plan.size()-1-k:k];
        auto p=Basin::point(v);
        if(!trial.change(Basin::i0+v%Basin::n,Basin::j0+v/Basin::n,undo))
            return "No change    Check cut history and capacity";
        auto blocked=[&](Vec a){return std::abs(a.x-p.x)<=4 && std::abs(a.z-p.z)<=4 &&
                                      a.y<trial.top(a.x,a.z)+.25;};
        if(undo && (blocked(eye) || (lamp && blocked(*lamp))))return "Move clear of the excavation";
    }
    *this=std::move(trial);
    return undo?"Returned soil    Drainage measured again":"Excavated alternate pass    Soil in stock";
}
bool Uplands::atCrown(Vec p) const {
    if(!crown)return false;
    double x=p.x-Map::x0-4*crown->i0,z=p.z-Map::z0-4*crown->j0;
    return x>=0 && z>=0 && x<256 && z<256;
}
const char *Uplands::earthwork(bool cut,Vec eye,std::optional<Vec> lamp) {
    if(!map || !crown)return "Crown survey unavailable";
    auto &s=*crown;
    if((cut && s.placed()) || (!cut && s.excavated()))return "Return existing work first";
    auto safe=[&](Vec q){
        auto p=s.point(s.pass);
        return std::abs(q.x-p.x)>4 || std::abs(q.z-p.z)>4 || q.y>top(q.x,q.z)+4.3;
    };
    if((cut?s.excavated():!s.placed()) && (!safe(eye) || (lamp && !safe(*lamp))))
        return "Move clear of the pass first";
    if(!(cut?s.cut(!s.excavated()):s.barrier(!s.placed())))return "Cannot displace this water";
    dirty(s.i0+s.pass%Crown::n,s.j0+s.pass/Crown::n);
    return s.placed()?"Raised pass    Used 64 m3":s.excavated()?"Lowered pass    Recovered 64 m3":"Original saddle restored";
}
std::pair<unsigned,std::span<const uint32_t>> Uplands::publishCrown() {
    if(!crown)return {};
    auto &s=*crown;
    int change=int(s.placed())-int(s.excavated());
    bool first=crownStage.empty();
    if(!first && s.steps()==crownStep && change==crownChange && s.wetCount()==crownWet)return {};
    if(first)crownStage.resize(crownWords);
    std::array<uint32_t,crownWords> current;
    current.fill(std::bit_cast<uint32_t>(-1000.f));
    current[0]=Map::x0+4*s.i0;current[1]=Map::z0+4*s.j0;
    current[2]=s.wetCount();current[3]=0;
    s.visitWet([&](int k,double y){current[4+k]=std::bit_cast<uint32_t>(float(y));});
    unsigned start=0,end=crownWords;
    if(!first) {
        while(start<end && current[start]==crownStage[start])++start;
        while(end>start && current[end-1]==crownStage[end-1])--end;
    }
    crownStep=s.steps();crownChange=change;crownWet=s.wetCount();
    std::copy(current.begin()+start,current.begin()+end,crownStage.begin()+start);
    return {start,std::span(crownStage).subspan(start,end-start)};
}

save::Bytes Uplands::checkpoint() const {
    records::Writer r;
    r.put(Map::version);
    r.put(unsigned(history.size()));
    for(auto k:history)r.put(k);
    if(channel) {
        auto reach=channel->checkpoint();
        r.put(unsigned(reach.size()));
        r.data.insert(r.data.end(),reach.begin(),reach.end());
    }
    if(hollow) {
        auto state=hollow->checkpoint();
        r.put(unsigned(state.size()));
        r.data.insert(r.data.end(),state.begin(),state.end());
    }
    if(crown) {
        auto state=crown->checkpoint();
        r.put(unsigned(state.size()));
        r.data.insert(r.data.end(),state.begin(),state.end());
    }
    auto wet=bodies.checkpoint();
    r.data.insert(r.data.end(),wet.begin(),wet.end());
    records::seal(r);
    return std::move(r.data);
}
Uplands Uplands::restore(const Geology &g,records::View bytes,bool regional,bool connected,Recipe recipe) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==Map::version);
    unsigned n=r.get();
    records::valid(n<=historyLimit);
    Uplands out(g,regional,connected,recipe);
    for(unsigned i=0;i<n;++i) {
        auto k=r.get();
        records::valid(k<Map::count && out.change(k%Map::n,k/Map::n,false));
    }
    if(regional)out.channel=Fork::restore(*out.map,r.take(r.get()),connected);
    if(out.hollow)out.hollow->load(r.take(r.get()));
    if(out.crown)out.crown->load(r.take(r.get()));
    out.bodies=Water::restore(*out.map,r.rest);
    return out;
}
} // namespace clearing
