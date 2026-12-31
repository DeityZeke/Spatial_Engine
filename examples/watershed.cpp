#include "watershed.hpp"
#include "channel_flux.hpp"
#include <queue>
#include <tuple>

namespace formations {
using namespace spatial;
using records::valid;
namespace {
using W=Watershed;
constexpr int n=W::n;
template<class Visit> void adjacent(int k,Visit visit) {
    // Axial directions and only the sheet's min/min to max/max diagonal.
    int x=k%n,z=k/n;
    if(x)visit(k-1);
    if(z)visit(k-n);
    if(x && z)visit(k-n-1);
    if(x<n-1)visit(k+1);
    if(z<n-1)visit(k+n);
    if(x<n-1 && z<n-1)visit(k+n+1);
}
std::array<int,3> corners(int k) {
    int a=k/2%W::width+n*(k/2/W::width);
    return {a,a+(k%2?n:1),a+n+1};
}
// Upper bound on the minimum head required to reach each vertex.
// Linear facets cannot introduce a lower interior pass.
struct Flood {
    std::vector<int> head,previous;
    Flood(const std::vector<int> &h,int root,int edit=-1,
          std::vector<int> levels={},std::vector<int> parents={})
        :head(std::move(levels)),previous(std::move(parents)) {
        using Node=std::pair<int,int>;
        std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
        if(edit<0) {
            head.assign(W::count,INT_MAX);
            previous.assign(W::count,-1);
            head[root]=h[root];
            open.emplace(h[root],root);
        } else if(edit==root) {
            head[root]=h[root];
            open.emplace(h[root],root);
        } else {
            // A lower vertex can only improve paths that pass through it.
            // Seed from its old neighbours and propagate strict decreases.
            adjacent(edit,[&](int k){
                if(head[k]!=INT_MAX)open.emplace(head[k],k);
            });
        }
        while(!open.empty()) {
            auto [y,i]=open.top();open.pop();
            if(head[i]!=y)continue;
            adjacent(i,[&](int j){
                int next=std::max(y,h[j]);
                if(next>=head[j] || next>=16*W::ceiling)return;
                head[j]=next;previous[j]=i;
                open.emplace(next,j);
            });
        }
    }
    int pass(const std::vector<int> &h,int i) const {
        for(int k=i;k>=0;k=previous[k])if(h[k]==head[i])return k;
        return -1;
    }
};
std::vector<W::Outlet> routes(const std::vector<int> &h,const std::vector<int> &sinks,int source,const Flood &water) {
    std::vector<W::Outlet> out;
    for(int i:sinks)if(i!=source && water.head[i]!=INT_MAX && water.head[i]-h[i]>=6)
        out.push_back({i,water.pass(h,i),water.head[i]});
    std::sort(out.begin(),out.end(),[&](auto a,auto b){
        return std::tie(a.level,h[a.sink],a.sink)<std::tie(b.level,h[b.sink],b.sink);
    });
    return out;
}
}
int Watershed::spill(int from,int to) const {return Flood(heights,from).head[to];}
std::vector<int> Watershed::path(int target) const {
    std::vector<int> out;
    if(target<0)return out;
    if(heads.at(target)!=INT_MAX)for(int k=target;k>=0;k=parents[k])out.push_back(k);
    std::reverse(out.begin(),out.end());
    return out;
}
Watershed::Watershed(const Landscape &land):cells(triangles) {
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        auto s=land.station(i0+i,j0+j);
        if(!i || !j || i==width || j==width)valid(s.elevation>=16*ceiling);
        heights.push_back(s.elevation);
    }
    for(int k=0;k<triangles;++k) {
        auto [a,b,c]=corners(k);
        if(k%2==0) {
            faces.push_back({k,k+1,a,c,4*std::sqrt(2.)});
            if(a/n)faces.push_back({k,k-2*width+1,a,b,4.});
            if(a%n<width-1)faces.push_back({k,k+3,b,c,4.});
        }
    }
    rebuild(-1);
}
void Watershed::rebuild(int edit,bool propagate,bool full) {
    sinks.clear();
    std::array<bool,count> seen{};
    for(int i=0;i<count;++i)if(!seen[i] && heights[i]<16*ceiling) {
        // A connected flat has one sink only if none of it drains.
        std::vector<int> flat{i};seen[i]=true;bool drains=false;
        for(size_t q=0;q<flat.size();++q)adjacent(flat[q],[&](int v){
            if(heights[v]<heights[i])drains=true;
            if(heights[i]==heights[v] && !seen[v]){seen[v]=true;flat.push_back(v);}
        });
        if(!drains)sinks.push_back(i);
    }
    if(edit<0) {
        valid(!sinks.empty());
        source=sinks.front();
        // Prefer an elevated pocket with two distinct exits. Trial cuts
        // only rank survey locations. They never direct a water transfer.
        double best=-1.e9;
        for(int i:sinks) {
            auto r=routes(heights,sinks,i,Flood(heights,i));
            if(r.empty())continue;
            double depth=(r[0].level-heights[i])/16.;
            if(depth<.5)continue;
            double score=-std::abs(depth-.8)+.06*(heights[i]-heights[r[0].sink]);
            if(score>best){source=i;trench.clear();best=score;}
            // Find the least excavation to reach a different depression
            // below the first spill. Resolve equal-cost paths by length.
            int target=std::max(heights[i]+1,r[0].level-16);
            using Node=std::pair<int,int>;
            std::priority_queue<Node,std::vector<Node>,std::greater<Node>> q;
            std::array<int,count> cost,prev;
            cost.fill(INT_MAX);cost[i]=0;q.emplace(0,i);
            auto strokes=[&](int k){return std::max(0,(heights[k]-target+3)/4);};
            while(!q.empty()) {
                auto [price,k]=q.top();q.pop();
                if(price!=cost[k])continue;
                adjacent(k,[&](int v){
                    int cuts=strokes(v),next=price+cuts*256+1;
                    if(cuts>12 || next>=cost[v] || next>256*112)return;
                    cost[v]=next;prev[v]=k;q.emplace(next,v);
                });
            }
            for(auto &b:r) {
                if(b.level<=r[0].level || cost[b.sink]==INT_MAX || heights[b.sink]>target-6)continue;
                auto trial=heights;
                std::vector<int> plan;
                for(int k=b.sink;k!=i;k=prev[k]) {
                    plan.insert(plan.end(),strokes(k),k);
                    trial[k]-=4*strokes(k);
                }
                auto f=routes(trial,sinks,i,Flood(trial,i));
                if(f.empty() || f[0].level>=r[0].level || f[0].sink!=b.sink ||
                   Flood(trial,i).head[r[0].sink]<r[0].level)continue;
                double rank=score+100+(r[0].level-f[0].level)*.6-.035*plan.size();
                if(rank>best){source=i;trench=std::move(plan);best=rank;}
            }
        }
    }
    Flood f(heights,source,propagate && !full?edit:-1,std::move(heads),std::move(parents));
    outlets=routes(heights,sinks,source,f);
    heads=std::move(f.head);
    parents=std::move(f.previous);
    auto refresh=[&](int k) {
        auto a=corners(k);
        if(nozzle<0 && std::find(a.begin(),a.end(),source)!=a.end())nozzle=k;
        for(int &v:a)v=heights[v];
        std::sort(a.begin(),a.end());
        auto &c=cells[k];c.a=a[0]/16.;c.b=a[1]/16.;c.c=a[2]/16.;
        c.stage=level(k);
    };
    if(edit<0 || full) {
        for(int k=0;k<triangles;++k)refresh(k);
    } else {
        // An interior station touches the two diagonals and one half
        // of each remaining adjacent square.
        int k=2*(edit%n+width*(edit/n));
        for(int d:{0,1,-2,1-2*width,-2*width-2,-2*width-1})refresh(k+d);
    }
}
bool Watershed::change(int v,int delta,bool full) {
    if(v<0 || v>=count || !delta || v%n==0 || v/n==0 || v%n==width || v/n==width)return false;
    int prior=heights[v];
    if(delta!=4 && delta!=-4)return false;
    heights[v]+=delta;
    rebuild(v,delta<0,full);
    for(auto &c:cells)if(c.batch.kg && c.stage>ceiling) {
        heights[v]=prior;rebuild(v);return false;
    }
    return true;
}
// Exact volume under a horizontal plane over an 8 m² inclined triangle.
// Below the middle vertex the wetted wedge scales cubically. Above it
// subtract the dry corner from the full prism integral.
double Watershed::capacity(int k,double y) const {
    auto &[a,b,c,stage,batch]=cells[k];
    if(y<=a)return 0.;
    if(y<b)return (8./3.)*(y-a)*(y-a)*(y-a)/((b-a)*(c-a));
    double v=8.*(y-(a+b+c)/3.);
    if(y<c)v+=(8./3.)*(c-y)*(c-y)*(c-y)/((c-a)*(c-b));
    return std::max(0.,v);
}
double Watershed::level(int k) const {
    auto &[a,b,c,stage,batch]=cells[k];
    double v=volume(k),full=v/8.+(a+b+c)/3.;
    if(!v)return a;
    if(full>=c)return full;
    if(v<=capacity(k,b))return a+std::cbrt(.375*v*(b-a)*(c-a));
    double lo=b,hi=c;
    for(int i=0;i<32;++i) {
        double mid=(lo+hi)*.5;
        if(capacity(k,mid)<v)lo=mid;else hi=mid;
    }
    return .5*(hi+lo);
}
double Watershed::around(int v) const {
    double m=0;
    for(int k=0;k<triangles;++k)if(volume(k)) {
        auto a=corners(k);
        if(std::find(a.begin(),a.end(),v)!=a.end())m+=volume(k);
    }
    return m;
}
Liquid Watershed::inventory() const {
    auto sum=tank;
    for(auto &c:cells)sum.add(c.batch);
    return sum;
}
void Watershed::recover() {
    tank=inventory();feeding=false;
    for(auto &c:cells){c.stage=c.a;c.batch={};}
}
void Watershed::advance(bool halfStep) {
    if(!feeding && tank.kg>=supply*1000-1.e-7)return;
    if(++tick<6)return;
    tick=0;
    if(halfStep){step(.05);step(.05);}
    else step(.1);
}
void Watershed::step(double dt) {
    // Integrate the diffusive (zero retained momentum) shallow flux
    // along each inclined shared edge. The stage difference is constant
    // over the doubly wet segment. Integrate the free fall part separately.
    std::array<double,triangles> in{},out{};
    struct Request {int a,b;double kg;};
    std::array<Request,3*width*width> moves;
    int size=0;
    for(auto &edge:faces) {
        auto [a,b,u,v,w]=edge;
        if(!cells[a].batch.kg && !cells[b].batch.kg)continue;
        if(cells[b].stage>cells[a].stage)std::swap(a,b);
        double l=cells[a].stage,r=cells[b].stage;
        double y=heights[u]/16.,z=heights[v]/16.;
        if(y>z)std::swap(y,z);
        if(l<=y || l<=r)continue;
        double h=l-y,d=l-r;
        double q;
        if(z==y)q=shallow::interfaceFlux(h,std::max(0.,r-y),0.,0.,0.,1.).q;
        else {
            auto integral=[d](double a){
                double dry=std::min(d,a);
                return .4*dry*dry*std::sqrt(dry)+(2./3.)*d*(a*std::sqrt(a)-dry*std::sqrt(dry));
            };
            q=.5*std::sqrt(shallow::g)*(integral(h)-integral(std::max(0.,l-z)))/(z-y);
        }
        double kg=q*w*dt*1000.;
        if(kg<=0)continue;
        moves[size++]={a,b,kg};out[a]+=kg;in[b]+=kg;
    }
    std::array<Liquid,triangles> incoming{};
    // Freeze donor and receiver limits before taking any parcels.
    for(int k=0;k<triangles;++k) {
        if(out[k])out[k]=std::min(1.,cells[k].batch.kg/out[k]);
        if(in[k])in[k]=std::clamp((capacity(k,ceiling)*1000.-cells[k].batch.kg)/in[k],0.,1.);
    }
    for(int j=0;j<size;++j) {
        auto [a,b,m]=moves[j];
        double allowed=m*std::min(out[a],in[b]);
        incoming[b].add(cells[a].batch.take(std::min(allowed,cells[a].batch.kg)));
    }
    if(feeding) {
        auto &c=cells[nozzle];
        double room=capacity(nozzle,ceiling)*1000.-c.batch.kg-incoming[nozzle].kg;
        incoming[nozzle].add(tank.take(std::max(0.,std::min({room,dt*650.,tank.kg}))));
        if(!tank.kg)feeding=false;
    }
    for(int k=0;k<triangles;++k)if(incoming[k].kg || in[k] || cells[k].stage!=cells[k].a) {
        auto &c=cells[k];
        c.batch.add(incoming[k]);c.stage=level(k);
    }
}
size_t Watershed::storageBytes() const {
    return sizeof(*this)+cells.capacity()*sizeof(Cell)+faces.capacity()*sizeof(Face)+
           (heights.capacity()+heads.capacity()+parents.capacity()+sinks.capacity()+trench.capacity())*sizeof(int)+
           outlets.capacity()*sizeof(Outlet);
}
static unsigned bedStamp(const std::vector<int> &heights) {
    records::Writer w;
    for(int y:heights)w.put(y);
    return records::checksum(w.data);
}
save::Bytes Watershed::checkpoint() const {
    records::Writer w;
    w.put(source);w.put(tick);w.put(feeding);
    w.put(bedStamp(heights));
    for(int k=0;k<triangles;++k)if(volume(k)){
        w.put(k);w.real(cells[k].batch.kg);w.real(cells[k].batch.joules);
    }
    w.put(triangles);w.real(tank.kg);w.real(tank.joules);
    records::seal(w);
    return std::move(w.data);
}
void Watershed::load(records::View bytes) {
    auto r=records::openChecked(bytes);
    auto t=*this;t.recover();
    valid(r.get()==unsigned(source));
    t.tick=r.get();auto on=r.get();valid(t.tick>=0 && t.tick<6 && on<=1);
    t.feeding=on;
    valid(r.get()==bedStamp(heights));
    int last=-1;
    for(;;) {
        auto k=r.get();if(k==triangles)break;
        valid(k<triangles && int(k)>last);last=int(k);
        auto &c=t.cells[k];c.batch={r.real(),r.real()};c.batch.validate();
        valid(c.batch.kg>0 && c.batch.kg<=capacity(k,ceiling)*1000.+1.e-8);
        c.stage=t.level(k);
    }
    t.tank={r.real(),r.real()};t.tank.validate();
    auto sum=t.inventory();
    valid(r.rest.empty() && std::abs(sum.kg-supply*1000)<1.e-5 && std::abs(sum.joules-supply*1000*heat)<.01);
    *this=std::move(t);
}
} // namespace formations
