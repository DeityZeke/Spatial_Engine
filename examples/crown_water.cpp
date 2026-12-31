#include "crown_water.hpp"
#include "channel_flux.hpp"
#include <queue>

namespace formations {
using namespace spatial;
using records::valid;
namespace {
using W=CrownWater;
constexpr int n=W::n,w=W::width;
constexpr int directions[]={-1,-n,-n-1,1,n,n+1};
constexpr std::array<int,3> corners(int k) {
    int v=k/2%w+n*(k/2/w);
    return {v,v+(k%2?n:1),v+n+1};
}
constexpr int region(int v) {
    return W::owner(2*(std::min(w-1,v%n)+w*std::min(w-1,v/n)));
}
constexpr int localVertex(int id,int v) {
    return v%n-id%W::across*W::span+(v/n-id/W::across*W::span)*(W::span+1);
}
constexpr bool touches(int id,int v) {
    int x=v%n-id%W::across*W::span,z=v/n-id/W::across*W::span;
    return x>=0 && x<=W::span && z>=0 && z<=W::span;
}
constexpr std::array<int,6> incident(int v) {
    int k=2*(v%n+w*(v/n));
    return {k,k+1,k-2,k+1-2*w,k-2*w-2,k-2*w-1};
}

// WQ5's linear triangular prism, with the two cubic branches evaluated
// relative to a local elevation to retain precision on steep facets.
struct Profile {
    double a,b,c;
    Profile(int u,int v,int t) {
        if(u>v)std::swap(u,v);
        if(v>t)std::swap(v,t);
        if(u>v)std::swap(u,v);
        a=u/16.;b=v/16.;c=t/16.;
    }
    static double cube(double d){return d*d*d;}
    double volume(double y) const {
        if(y<=a)return 0.;
        if(y<b)return (8./3.)*cube(y-a)/((b-a)*(c-a));
        double v=(8./3.)*((y-a)+(y-b)+(y-c));
        if(y<c)v+=(8./3.)*cube(c-y)/((c-a)*(c-b));
        return std::max(0.,v);
    }
    double level(double kg) const {
        if(!kg)return -1000.;
        double v=kg*.001;
        if(v>=volume(c))return (a+b+c)/3.+v/8.;
        if(v<=volume(b))return a+std::cbrt(.375*v*(b-a)*(c-a));
        double lo=b,hi=c;
        for(int i=0;i<38;++i) {
            double mid=(lo+hi)*.5;
            if(volume(mid)<v)lo=mid;else hi=mid;
        }
        return .5*(hi+lo);
    }
};
// Integral of the shared zero-momentum shallow flux across a sloping
// opening. The lower and upper wet limits need not share a wet receiver.
double demand(double l,double r,double low,double high,bool diagonal) {
    if(l<=low || l<=r)return 0.;
    double h=l-low,d=l-r;
    double q;
    if(low==high)q=shallow::interfaceFlux(h,std::max(0.,r-low),0.,0.,0.,1.).q;
    else {
        auto integral=[d](double a) {
            double f=std::min(d,a);
            return .4*f*f*std::sqrt(f)+(2./3.)*d*(a*std::sqrt(a)-f*std::sqrt(f));
        };
        q=.5*std::sqrt(shallow::g)*(integral(h)-integral(std::max(0.,l-high)))/(high-low);
    }
    return q*(diagonal?4.*std::sqrt(2.):4.)*.1*1000.;
}
}

// Trace steepest descent only on actual triangle edges. The authoring D8
// grid has a different pitch, diagonals and bed, so cannot certify a pass.
// Rank a long feeder ending at a strict pocket with a unique one-station
// outlet. Put a provider seam through that station when fitting the window.
void CrownWater::survey(const Landscape &land) {
    constexpr int step=Landscape::n,limit=122,depth=Landscape::n-1;
    auto h=[&](int k){return int(land.station(k%step,k/step).elevation);};
    auto inner=[](int k){return k%step>=4 && k%step<=limit-4 && k/step>=4 && k/step<=depth-4;};
    constexpr int links[]={-1,-step,-step-1,1,step,step+1};
    auto steepest=[&](int k) {
        int next=k;
        double score=0.;
        for(int d:links) {
            double slope=(h(k)-h(k+d))/(std::abs(d)>step?std::sqrt(2.):1.);
            if(slope>score){score=slope;next=k+d;}
        }
        return next;
    };
    // Short-lived broad discovery hints. No path or flow direction is
    // consumed by the hydraulic step. Limit the trace to the survey size.
    std::vector<int> to((limit+1)*step);
    auto index=[](int k){return k%step+(limit+1)*(k/step);};
    for(int j=4;j<=depth-4;++j)for(int i=4;i<=limit-4;++i)
        to[index(i+j*step)]=steepest(i+j*step);
    int best=INT_MIN;
    for(int j=8;j<=depth-8;++j)for(int i=8;i<=limit-8;++i) {
        int head=i+j*step,pocket=head,len=0,middle=head;
        int left=i,right=i,top=j,bottom=j;
        auto include=[&](int k){
            left=std::min(left,k%step);right=std::max(right,k%step);
            top=std::min(top,k/step);bottom=std::max(bottom,k/step);
        };
        while(inner(pocket) && to[index(pocket)]!=pocket && len<38) {
            pocket=to[index(pocket)];include(pocket);++len;
            if(len==8)middle=pocket;
        }
        if(len<9 || !inner(pocket))continue;
        int lip=pocket+links[0];
        for(int d:links)if(h(pocket+d)<h(lip))lip=pocket+d;
        int out=steepest(lip);
        bool sink=h(lip)>h(pocket) && h(lip)-h(pocket)<=48 && h(out)<h(pocket);
        int gap=INT_MAX;
        for(int d:links)if(pocket+d!=lip)gap=std::min(gap,h(pocket+d)-h(lip));
        // Seeds with no qualifying saddle can still exercise descending
        // transfer. The fallback is flagged by a missing pocket guarantee.
        if(!sink || gap<=0) {
            sink=false;
            if(best>=0)continue;
            lip=middle;out=pocket;
        }
        include(lip);include(out);
        auto fit=[](int lo,int hi,int at,int end) {
            int a=std::max(1,hi+3-width),b=std::min(end-width,lo-3);
            if(a>b)return -1;
            for(int s:{2,1,3})if(at-span*s>=a && at-span*s<=b)return at-span*s;
            return (a+b)/2;
        };
        int ox=fit(left,right,lip%step,limit),oz=fit(top,bottom,lip/step,depth);
        if(ox<0 || oz<0)continue;
        bool seam=(lip%step-ox)%span==0 || (lip/step-oz)%span==0;
        int score=4*len+(h(head)-h(pocket))/32;
        score+=sink?200+std::min(gap,24)*3-3*std::abs(h(lip)-h(pocket)-16):-10000;
        if(seam)score+=500;
        if(score<=best)continue;
        best=score;i0=ox;j0=oz;
        auto local=[&](int k){return vertex(k%step,k/step);};
        source=local(head);receiver=local(pocket);pass=local(lip);downstream=local(out);
    }
    // No suitable descending chain on this recipe. Leave the trial dry.
    if(best==INT_MIN) {
        i0=22;j0=160;
        source=receiver=pass=downstream=n*32+32;
    }
    // Choose the lowest incident facet for the finite spring nozzle.
    int low=INT_MAX;
    for(int k:incident(source)) {
        auto [a,b,c]=corners(k);
        auto y=[&](int v){return land.station(i0+v%n,j0+v/n).elevation;};
        int sum=y(a)+y(b)+y(c);
        if(sum<low){nozzle=k;low=sum;}
    }
}

CrownWater::CrownWater(const Landscape &land,unsigned seed,Layout mode):layout(mode),key(seed) {
    survey(land);
    if(layout==Layout::joined) {
        dense.resize(triangles);
        joined.reserve(n*n);
        for(int j=0;j<n;++j)for(int i=0;i<n;++i)joined.push_back(land.station(i0+i,j0+j));
    }
    // Freeze separate local source records including the shared rim. The
    // Landscape can now be destroyed. Duplicated rim samples describe the
    // same vertex, while every triangle is owned by exactly one sheet.
    for(int id=0;id<regions;++id) {
        auto &s=sheets[id];
        records::Writer bytes;
        bytes.put(key);bytes.put(i0+id%across*span);bytes.put(j0+id/across*span);
        if(layout==Layout::regions)s.source.reserve(stride*stride);
        for(int j=0;j<stride;++j)for(int i=0;i<stride;++i) {
            auto a=land.station(i0+id%across*span+i,j0+id/across*span+j);
            if(layout==Layout::regions)s.source.push_back(a);
            bytes.put(std::uint16_t(a.elevation)|(unsigned(a.cover)<<16)|(unsigned(a.province)<<24));
        }
        s.stamp=records::checksum(bytes.data);
        admit(id);
    }
}
void CrownWater::admit(int id) {
    valid(id>=0 && id<regions && sheets[id].available);
    auto &s=sheets[id];
    if(layout==Layout::joined || !s.decoded.empty())return;
    auto decoded=s.source;
    if(touches(id,pass))decoded[localVertex(id,pass)].elevation+=change;
    s.decoded=std::move(decoded);
}
void CrownWater::retire(int id) {
    valid(id>=0 && id<regions);
    std::vector<Station>{}.swap(sheets[id].decoded);
}
bool CrownWater::resident(int id) const {
    valid(id>=0 && id<regions);
    return sheets[id].available && (layout==Layout::joined || !sheets[id].decoded.empty());
}
void CrownWater::available(int id,bool on) {
    valid(id>=0 && id<regions);
    auto &s=sheets[id];
    if(s.available==on)return;
    s.available=on;
    cachedSpill.reset();
    if(!on) {
        retire(id);
        std::vector<std::int16_t>{}.swap(s.hydraulic);
        s.prepared=0;
    }
}
bool CrownWater::available(int id) const {valid(id>=0 && id<regions);return sheets[id].available;}
std::uint64_t CrownWater::revision(int id) const {valid(id>=0 && id<regions);return sheets[id].revision;}
std::optional<CrownWater::Station> CrownWater::station(int id,int x,int z) const {
    valid(x>=0 && x<=span && z>=0 && z<=span);
    if(!resident(id))return {};
    if(layout==Layout::regions)return sheets[id].decoded[x+stride*z];
    int v=x+id%across*span+n*(z+id/across*span);
    auto s=joined[v];if(v==pass)s.elevation+=change;
    return s;
}
int CrownWater::elevation(int v) const {
    int id=region(v);
    auto &s=layout==Layout::joined?joined[v]:sheets[id].source[localVertex(id,v)];
    return int(s.elevation)+(v==pass?change:0);
}
Vec CrownWater::point(int v) const {
    valid(v>=0 && v<n*n);
    return {double(Landscape::x0+4*(i0+v%n)),elevation(v)/16.,double(Landscape::z0+4*(j0+v/n))};
}
void CrownWater::prepare(int id) {
    auto &s=sheets[id];
    valid(s.available);
    if(layout==Layout::joined || s.revision==s.prepared)return;
    // Exact per-provider stamp. A shared-knot transaction advances all
    // incident stamps together. Unchanged sheets need no history scan.
    s.hydraulic.resize(stride*stride);
    const auto &base=s.decoded.empty()?s.source:s.decoded;
    for(int k=0;k<stride*stride;++k)s.hydraulic[k]=base[k].elevation;
    if(s.decoded.empty() && touches(id,pass))s.hydraulic[localVertex(id,pass)]+=change;
    s.prepared=s.revision;++builds;
}
int CrownWater::sample(int id,int v) const {
    if(layout==Layout::joined)return elevation(v);
    auto &s=sheets[id];
    valid(s.available && s.revision==s.prepared);
    return s.hydraulic[localVertex(id,v)];
}

std::optional<double> CrownWater::spill() {
    if(cachedSpill)return cachedSpill;
    if(receiver==downstream)return {};
    for(auto &s:sheets)if(!s.available)return {};
    using Node=std::pair<int,int>;
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> queue;
    std::vector<int> denseLevels;
    std::array<std::vector<int>,regions> levels;
    if(layout==Layout::joined)denseLevels.assign(n*n,INT_MAX);
    auto level=[&](int v)->int &{
        if(layout==Layout::joined)return denseLevels[v];
        int id=region(v);
        if(levels[id].empty()) {
            prepare(id);
            levels[id].assign(stride*stride,INT_MAX);
        }
        return levels[id][localVertex(id,v)];
    };
    int &initial=level(receiver);
    initial=sample(region(receiver),receiver);
    queue.emplace(initial,receiver);
    while(!queue.empty()) {
        auto [y,v]=queue.top();queue.pop();
        if(y!=level(v))continue;
        if(v==downstream)break;
        for(int d:directions) {
            int t=v+d;
            if(t<0 || t>=n*n || std::abs(v%n-t%n)>1)continue;
            int &old=level(t);
            int next=std::max(y,sample(region(t),t));
            if(next>=old)continue;
            queue.emplace(next,t);old=next;
        }
    }
    ++discoveries;
    return cachedSpill=level(downstream)/16.;
}

Inventory CrownWater::stock() const {
    // A finite earthwork kit matches the local material on each facet.
    // Each incident 8 m? facet contributes a third of its plan area.
    Inventory total{};
    for(int k:incident(pass)) {
        int v=corners(k)[0],id=owner(k);
        auto &s=layout==Layout::joined?joined[v]:sheets[id].source[localVertex(id,v)];
        auto part=Geology::inventory(s.cover,(64.-change)/6.);
        total.volume+=part.volume;total.mass+=part.mass;
        total.capacity+=part.capacity;total.energy+=part.energy;
    }
    total.volume=64.-change;
    return total;
}
bool CrownWater::barrier(bool build) {
    if(excavated() || placed()==build)return false;
    return edit(build?64:0);
}
bool CrownWater::cut(bool excavate) {
    if(placed() || excavated()==excavate)return false;
    return edit(excavate?-64:0);
}
bool CrownWater::edit(int delta) {
    if(source==receiver)return false;
    auto cells=incident(pass);
    std::array<double,6> levels{};
    for(int i=0;i<6;++i) {
        int k=cells[i],id=owner(k);
        if(!sheets[id].available || sheets[id].revision==UINT64_MAX)return false;
        auto c=find(k);
        if(!c || !c->batch.kg)continue;
        auto [a,b,t]=corners(k);
        auto trial=[&](int v){return elevation(v)+(v==pass?delta-change:0);};
        Profile bed(trial(a),trial(b),trial(t));
        levels[i]=bed.level(c->batch.kg);
        if(levels[i]>bed.a+6.)return false;
    }
    // No allocation or withdrawal after validation. Displaced water
    // stays in its own facet at the newly inverted level.
    change=delta;
    for(int id=0;id<regions;++id)if(touches(id,pass)) {
        auto &s=sheets[id];
        ++s.revision;
        if(!s.decoded.empty())s.decoded[localVertex(id,pass)].elevation=std::int16_t(elevation(pass));
    }
    for(int i=0;i<6;++i)if(levels[i])access(cells[i]).level=levels[i];
    cachedSpill.reset();
    return true;
}

const CrownWater::Cell *CrownWater::find(int k) const {
    if(layout==Layout::joined)return &dense[k];
    const auto &p=pages[page(k)];
    return p.cells.empty()?nullptr:&p.cells[local(k)];
}
CrownWater::Cell &CrownWater::access(int k) {
    if(layout==Layout::joined)return dense[k];
    auto &p=pages[page(k)];
    if(p.cells.empty())p.cells.resize(2*side*side);
    return p.cells[local(k)];
}
void CrownWater::mark(int k,bool wet) {
    auto &p=pages[page(k)];
    auto &row=p.rows[k/(2*width)%side];
    auto mask=std::uint64_t(1)<<(k%(2*side));
    if(bool(row&mask)==wet)return;
    row^=mask;p.count+=wet?1:-1;
}
double CrownWater::stage(int k) const {
    valid(k>=0 && k<triangles);auto c=find(k);return c?c->level:-1000.;
}
double CrownWater::volume(int k) const {
    valid(k>=0 && k<triangles);auto c=find(k);return c?c->batch.kg*.001:0.;
}
double CrownWater::capacity(int k,double head) const {
    valid(k>=0 && k<triangles && available(owner(k)) && std::isfinite(head));
    auto [a,b,c]=corners(k);
    return Profile(elevation(a),elevation(b),elevation(c)).volume(head);
}
int CrownWater::wetCount() const {int sum=0;for(auto &p:pages)sum+=p.count;return sum;}
int CrownWater::wetPages() const {int sum=0;for(auto &p:pages)sum+=p.count>0;return sum;}
double CrownWater::around(int v) const {
    valid(v%n>0 && v%n<w && v/n>0 && v/n<w);
    double sum=0;
    for(int k:incident(v))sum+=volume(k);
    return sum;
}
double CrownWater::owned(int id) const {
    valid(id>=0 && id<regions);
    double sum=0;
    visitWet([&](int k,double){if(owner(k)==id)sum+=volume(k);});
    return sum;
}
Liquid CrownWater::inventory() const {
    Liquid sum=tank;
    visitWet([&](int k,double){sum.add(find(k)->batch);});
    return sum;
}
void CrownWater::clear() {
    for(auto &p:pages)p=Page{};
    std::fill(dense.begin(),dense.end(),Cell{});
    feeding=false;tick=0;last={};crossed=0;sweeps=0;
    std::vector<Entry>{}.swap(ledger);
    std::vector<Move>{}.swap(moves);
}
bool CrownWater::recover() {
    for(auto &s:sheets)if(!s.available)return false;
    tank=inventory();clear();return true;
}
void CrownWater::advance() {
    if(source==receiver || (!feeding && !wetCount()))return;
    if(tick<5){++tick;return;}
    try {step();}
    catch(...) {
        // Receiver admission can fail. Pages allocated speculatively
        // carry no inventory. Keep the sweep due for a retry.
        for(auto &p:pages)if(!p.count)p=Page{};
        throw;
    }
    tick=0;
}
void CrownWater::step() {
    Work work;
    ledger.clear();moves.clear();
    auto touch=[&](int k) {
        auto &c=access(k);
        int i=c.index;
        if(i>=0 && size_t(i)<ledger.size() && ledger[i].k==k)return i;
        c.index=int(ledger.size());
        ledger.push_back({k,c.batch,{}});
        return c.index;
    };
    auto face=[&](int square,int slot) {
        int a=2*square,b=slot==0?a+1:slot==1?a+1-2*w:a+3;
        auto ca=find(a),cb=find(b);
        double l=ca?ca->level:-1000.,r=cb?cb->level:-1000.;
        if(l==r)return;
        int ia=owner(a),ib=owner(b);
        if(!sheets[ia].available || !sheets[ib].available){++work.blocked;return;}
        ++work.faces;
        if(ia!=ib)++work.seams;
        prepare(ia);
        int origin=square%w+n*(square/w);
        int u=origin+(slot==2),v=origin+(slot==1?1:n+1);
        int low=sample(ia,u),high=sample(ia,v);
        if(ia!=ib) {
            prepare(ib);
            valid(low==sample(ib,u) && high==sample(ib,v));
        }
        if(low>high)std::swap(low,high);
        if(r>l){std::swap(l,r);std::swap(a,b);}
        double kg=demand(l,r,low/16.,high/16.,slot==0);
        if(kg<=0.)return;
        int from=touch(a),to=touch(b);
        moves.push_back({from,to,kg});
        ledger[from].out+=kg;ledger[to].in+=kg;
        if(++ledger[from].receivers==2)++work.branches;
        if(++ledger[to].donors==2)++work.merges;
    };
    for(int p=0;p<pageCount;++p) {
        int start=first(p,0)/2;
        if(layout==Layout::joined) {
            // Dense control. Scan every internal face of this rectangle
            // in the same arithmetic order as the sparse reconstruction.
            for(int z=0;z<side;++z)for(int x=0;x<side;++x) {
                int s=start+z*w+x;
                face(s,0);
                if(z)face(s,1);
                if(x<side-1)face(s,2);
            }
        } else if(pages[p].count) {
            triangleFrontier<side>(pages[p].rows,[&](int local,int slot){
                face(start+local/side*w+local%side,slot);
            });
        }
        // Cross-page faces use explicit peers. The even half owns north
        // and east, even if the odd half is the only wet participant.
        if(p>=cols && (layout==Layout::joined || pages[p].count || pages[p-cols].count))
            for(int x=0;x<side;++x)face(start+x,1);
        if(p%cols!=cols-1 && (layout==Layout::joined || pages[p].count || pages[p+1].count))
            for(int z=0;z<side;++z)face(start+side-1+z*w,2);
    }
    auto profile=[&](int k) {
        auto [a,b,c]=corners(k);
        int id=owner(k);
        prepare(id);
        return Profile(sample(id,a),sample(id,b),sample(id,c));
    };
    // Finite supply competes for the same receiving capacity as run-off.
    int inlet=-1;
    auto reserve=tank;
    double input=std::min(reserve.kg,flow*100.);
    if(feeding && sheets[owner(nozzle)].available && input) {
        inlet=touch(nozzle);ledger[inlet].in+=input;
    }
    // Freeze donor, receiver and source limits before any parcel moves.
    // Limit each operating column to a head of 6 m above its lowest knot.
    for(auto &e:ledger) {
        if(e.out)e.out=std::min(1.,e.remaining.kg/e.out);
        if(e.in) {
            auto c=profile(e.k);
            e.in=std::clamp((c.volume(c.a+6.)*1000.-e.remaining.kg)/e.in,0.,1.);
        }
    }
    for(auto [a,b,kg]:moves) {
        auto &u=ledger[a],&v=ledger[b];
        auto parcel=u.remaining.take(std::min(kg*std::min(u.out,v.in),u.remaining.kg));
        v.incoming.add(parcel);
        if(owner(u.k)!=owner(v.k))work.acrossKg+=parcel.kg;
    }
    if(inlet>=0)ledger[inlet].incoming.add(reserve.take(input*ledger[inlet].in));
    for(auto &e:ledger) {
        e.remaining.add(e.incoming);
        e.level=profile(e.k).level(e.remaining.kg);
    }
    // Commit cannot allocate. New receivers never act as donors this sweep.
    for(auto &e:ledger) {
        auto &c=access(e.k);
        c.batch=e.remaining;c.level=e.level;
        mark(e.k,c.batch.kg>0.);
    }
    tank=reserve;
    if(!tank.kg)feeding=false;
    for(auto &p:pages)if(!p.count && !p.cells.empty())p=Page{};
    work.participants=int(ledger.size());work.moves=int(moves.size());
    last=work;crossed+=work.acrossKg;++sweeps;
}
size_t CrownWater::scratchBytes() const {
    return ledger.capacity()*sizeof(Entry)+moves.capacity()*sizeof(Move);
}
size_t CrownWater::storageBytes() const {
    auto bytes=sizeof(*this)+scratchBytes()+dense.capacity()*sizeof(Cell)+joined.capacity()*sizeof(Station);
    for(auto &s:sheets)bytes+=(s.source.capacity()+s.decoded.capacity())*sizeof(Station)+
                               s.hydraulic.capacity()*sizeof(std::int16_t);
    for(auto &p:pages)bytes+=p.cells.capacity()*sizeof(Cell);
    return bytes;
}
save::Bytes CrownWater::checkpoint() const {
    records::Writer b;
    b.put(1);b.put(key);b.put(i0);b.put(j0);b.put(source);b.put(receiver);b.put(pass);b.put(downstream);
    b.put(change+64);b.put(tick);b.put(feeding);b.wide(sweeps);b.real(crossed);
    b.real(tank.kg);b.real(tank.joules);
    for(auto &s:sheets){b.put(s.stamp);b.wide(s.revision);b.put(s.available);}
    b.put(wetCount());
    visitWet([&](int k,double){
        auto &batch=find(k)->batch;
        b.put(k);b.real(batch.kg);b.real(batch.joules);
    });
    records::seal(b);
    return std::move(b.data);
}
void CrownWater::load(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==1 && r.get()==key && r.get()==unsigned(i0) && r.get()==unsigned(j0) &&
          r.get()==unsigned(source) && r.get()==unsigned(receiver) && r.get()==unsigned(pass) &&
          r.get()==unsigned(downstream));
    auto t=*this;
    t.clear();t.cachedSpill.reset();
    unsigned delta=r.get();
    valid(delta==0 || delta==64 || delta==128);t.change=int(delta)-64;
    auto tick=r.get(),on=r.get();
    valid(tick<6 && on<=1);t.tick=int(tick);t.feeding=on;
    t.sweeps=r.wide();t.crossed=r.real();valid(t.crossed>=0.);
    t.tank={r.real(),r.real()};t.tank.validate();
    std::uint64_t joint=0;
    for(int id=0;id<regions;++id) {
        auto &s=t.sheets[id];
        valid(r.get()==s.stamp);s.revision=r.wide();s.prepared=0;
        if(touches(id,pass)) {
            valid(s.revision && (s.revision%2==unsigned(!t.change)) && (!joint || joint==s.revision));
            joint=s.revision;
            if(!s.decoded.empty())s.decoded[localVertex(id,pass)].elevation=std::int16_t(t.elevation(pass));
        } else valid(s.revision==1);
        unsigned a=r.get();valid(a<=1);t.available(id,bool(a));
    }
    unsigned count=r.get();valid(count<=triangles);
    int previous=-1;
    for(unsigned i=0;i<count;++i) {
        unsigned k=r.get();valid(k<triangles);
        int ordinal=page(k)*side*side*2+local(k);
        valid(ordinal>previous);previous=ordinal;
        auto &c=t.access(k);
        c.batch={r.real(),r.real()};c.batch.validate();
        auto [a,b,d]=corners(k);
        Profile p(t.elevation(a),t.elevation(b),t.elevation(d));
        valid(c.batch.kg>0. && c.batch.kg<=p.volume(p.a+6.)*1000.+1.e-8);
        c.level=p.level(c.batch.kg);t.mark(k,true);
    }
    auto sum=t.inventory();
    valid(r.rest.empty() && std::abs(sum.kg-supply*1000.)<1.e-5 &&
          std::abs(sum.joules-supply*1000.*heat)<.05);
    *this=std::move(t);
}
} // namespace formations
