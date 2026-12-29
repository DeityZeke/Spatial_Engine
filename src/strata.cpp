#include "strata.hpp"
#include <queue>

namespace spatial {
namespace {
using records::valid;
unsigned interval(const std::vector<double> &axis,double p) {
    return unsigned(std::upper_bound(axis.begin(),axis.end(),p)-axis.begin()-1);
}
// A transverse cut through two ordered rows is itself ordered. Search
// their interpolated edge positions without materializing a new axis.
template<class Before> unsigned partitionX(unsigned nx,Before before) {
    unsigned lo=0,hi=nx;
    while(lo<hi) {
        unsigned i=(lo+hi)/2;
        if(before(i))lo=i+1;
        else hi=i;
    }
    return lo;
}
// Each triangle has one edge parallel to X. Its base length can differ
// from its mate's, while both share the separation between the two rows.
double projectedArea(const Strata::Layout &l,unsigned root,bool second) {
    unsigned nx=unsigned(l.x.size()),j=root/nx;
    unsigned i=second?root:root+nx;
    return .5*(l.stationX(i+1)-l.stationX(i))*(l.z[j+1]-l.z[j]);
}
// Connectivity follows the selected diagonal of each incident cell.
// The caller supplies an interior vertex, so all four cells exist.
template<class Visit> void neighbours(const Strata::Layout &l,unsigned i,Visit visit) {
    unsigned nx=unsigned(l.x.size());
    for(unsigned n:{i-1,i+1,i-nx,i+nx})visit(n);
    if(!l.reversed(i-nx-1))visit(i-nx-1);
    if(!l.reversed(i))visit(i+nx+1);
    if(l.reversed(i-nx))visit(i-nx+1);
    if(l.reversed(i-1))visit(i+nx-1);
}
double height(const Strata::Knot &k,Strata::Part face) {
    return face==Strata::floor?k.ground:face==Strata::ceiling?k.soffit:k.crest;
}
double area(Triangle t) {return std::abs(cross(t.b-t.a,t.c-t.a).y)*.5;}
using Levels=std::array<double,3>;
// On a crossing edge the two candidates agree once. Always evaluate
// from the positive end so both adjacent triangles produce the same
// vertex, even when visited in the opposite direction.
bool crossing(double a,double b) {return (a>0 && b<0) || (a<0 && b>0);}
Vec junction(Vec a,Vec b,double da,double db,bool lower) {
    if(da<0) {std::swap(a,b);std::swap(da,db);}
    double t=da/(da-db);
    double y=std::lerp(a.y,b.y,t)+(lower?1.:-1.)*(-db*t);
    return {std::lerp(a.x,b.x,t),y,std::lerp(a.z,b.z,t)};
}
using Corners=std::array<unsigned,3>;
Levels gaps(const Strata::Layout &l,Corners ids) {
    return {l.delta(ids[0]),l.delta(ids[1]),l.delta(ids[2])};
}
// Partition the projected footprint, keeping one exposed plane on
// either side of A=B. Each polygon has at most four vertices. No
// internal face or overlapping column is needed at the crease.
template<class Emit>
void pieces(const Strata::Layout &l,Corners ids,Triangle support,Emit emit) {
    auto d=gaps(l,ids);
    auto [lo,hi]=std::minmax_element(d.begin(),d.end());
    if(!crossing(*lo,*hi))return emit(support,0u);
    Vec points[]{support.a,support.b,support.c};
    for(int sign:{1,-1}) {
        Vec poly[4];
        unsigned n=0;
        for(unsigned i=0;i<3;++i) {
            unsigned j=(i+1)%3;
            if(sign*d[i]>=0.)poly[n++]=points[i];
            if(crossing(d[i],d[j]))
                poly[n++]=junction(points[i],points[j],d[i],d[j],l.lowerEnvelope);
        }
        unsigned plane=(sign>0)!=l.lowerEnvelope?1:2;
        for(unsigned k=2;k<n;++k)emit(Triangle{poly[0],poly[k-1],poly[k]},plane);
    }
}
Levels weights(Triangle support,Vec p) {
    auto a=support.b-support.a,b=support.c-support.a,u=p-support.a;
    double inv=1./cross(a,b).y;
    double v=cross(u,b).y*inv,w=cross(a,u).y*inv;
    return {1.-v-w,v,w};
}
// Mean of max(height - y, 0) on a planar triangle. On either side of
// the middle vertex the clip leaves (or removes) one similar triangle.
// Its two edge ratios scale the area, and its mean height is one third
// of the remaining extreme. Flat edges never reach a zero divisor.
double above(const Levels &sorted,double y) {
    auto [lo,mid,hi]=sorted;
    if(y>=hi)return 0.;
    if(y>=mid) {
        double d=hi-y;
        return d/3*(d/(hi-lo))*(d/(hi-mid));
    }
    double full=((lo-y)+(mid-y)+(hi-y))/3;
    if(y<=lo)return full;
    double d=y-lo;
    return full+d/3*(d/(hi-lo))*(d/(mid-lo));
}
double rise(const Strata::Layout &chart,Vec p) {
    return chart.dipX*p.x+chart.dipZ*p.z;
}
auto after(std::span<const Strata::Bed> beds,double y,double shift=0.) {
    // A tilted interface can leave the chart through its bottom.
    // The first material always extends down to the physical base.
    return std::upper_bound(beds.begin()+1,beds.end(),y,
        [shift](double y,const Strata::Bed &b){return y<b.base+shift;});
}
// Split the prism between two linear triangles by the bed planes. The
// final bed receives the unsplit remainder, including any roundoff.
void deposit(Strata::Ledger &ledger,std::span<const Strata::Bed> beds,
             Levels bottom,Levels top,double area) {
    double thickness=0;
    for(unsigned i=0;i<3;++i)thickness+=top[i]-bottom[i];
    if(thickness==0.)return;
    thickness/=3;
    std::sort(bottom.begin(),bottom.end());
    std::sort(top.begin(),top.end());
    auto next=after(beds,bottom.front());
    while(next!=beds.end() && next->base<top.back()) {
        double y=next->base;
        double rest=std::clamp(above(top,y)-above(bottom,y),0.,thickness);
        ledger[unsigned(next[-1].rock)].volume+=area*(thickness-rest);
        thickness=rest;
        ++next;
    }
    ledger[unsigned(next[-1].rock)].volume+=area*thickness;
}
Levels bedLevels(const Strata::Layout &chart,const Triangle &t) {
    // Interpolate in the bed frame. A face coincident with an interface
    // has constant bed height even at non-dyadic barycentric samples.
    auto level=[&](Vec p){return p.y-rise(chart,p);};
    return {level(t.a),level(t.b),level(t.c)};
}
Rock contact(const Strata::Layout &chart,double y,Strata::Part part) {
    if(part==Strata::floor || part==Strata::top)
        y=std::nextafter(y,-std::numeric_limits<double>::infinity());
    return after(chart.beds,y)[-1].rock;
}
Vec centroid(Vec a,Vec b,Vec c) {
    auto v=a+b+c;
    return {v.x/3,v.y/3,v.z/3};
}
}

Strata::Strata(Layout input):chart(std::move(input)) {
    records::Writer w;
    w.put(version);
    w.real(chart.bottom);
    for(auto &axis:{&chart.x,&chart.z}) {
        valid(axis->size()>=2 && axis->size()<=1024);
        w.put(unsigned(axis->size()));
        for(size_t i=0;i<axis->size();++i) {
            valid(std::abs((*axis)[i])<=1.e6 && (!i || (*axis)[i]-(*axis)[i-1]>=pitch));
            w.real((*axis)[i]);
        }
    }
    auto nx=chart.x.size();
    valid(chart.nodes.size()==nx*chart.z.size() && std::abs(chart.bottom)<=1.e6);
    valid(chart.openZ<=3 && chart.owner && chart.beds.size()<=UINT32_MAX);
    for(size_t i=0;i<chart.nodes.size();++i) {
        auto &k=chart.nodes[i];
        valid(k.ground>chart.bottom && k.ground<=k.soffit && k.soffit<=k.crest && k.crest<=1.e6);
        valid(!chart.joinedFloor || k.ground==k.crest);
        valid(Geology::solid(k.base) && Geology::solid(k.cap));
        if((i<nx && !(chart.openZ&1)) || (i+nx>=chart.nodes.size() && !(chart.openZ&2)) ||
           i%nx==0 || i%nx==nx-1)
            valid(k.ground==k.crest);
        w.vec({k.ground,k.soffit,k.crest});
        w.put(unsigned(k.base));w.put(unsigned(k.cap));
        w.put(k.baseGroup);w.put(k.capGroup);
    }
    // Preserve the exact GEO2 recipe signature for historical layouts.
    if(chart.openZ || !chart.beds.empty() || chart.owner!=domain) {
        w.put(chart.openZ);
        w.wide(chart.owner);
        w.put(unsigned(chart.beds.size()));
        for(size_t i=0;i<chart.beds.size();++i) {
            auto &b=chart.beds[i];
            valid(Geology::solid(b.rock) && (i?chart.beds[i-1].base<b.base:b.base<=chart.bottom));
            w.real(b.base);
            w.put(unsigned(b.rock));
        }
    }
    if(chart.dipX!=0 || chart.dipZ!=0) {
        valid(!chart.beds.empty());
        // Bound both terms as well as their sum to avoid large cancelling
        // offsets. An affine displacement has its extrema at the corners.
        for(double x:{chart.x.front(),chart.x.back()})
            for(double z:{chart.z.front(),chart.z.back()})
                valid(std::abs(x*chart.dipX)<=1.e6 && std::abs(z*chart.dipZ)<=1.e6 &&
                      std::abs(rise(chart,{x,0,z}))<=1.e6);
        w.real(chart.dipX);
        w.real(chart.dipZ);
    }
    if(chart.joinedFloor) {
        valid(chart.openZ && !chart.beds.empty());
        w.put(0x314e4f4a);
    }
    auto &p=chart.warp;
    valid(p.diagonals.empty() || (p.reverse && p.diagonals.size()==p.positions.size()));
    if(p.positions.empty())valid(!p.x && !p.z && !p.width && !p.reverse);
    else {
        valid(p.x && p.x<nx && p.width && p.width<nx-p.x);
        valid(p.z && p.z<chart.z.size() && p.positions.size()%p.width==0 &&
              p.positions.size()/p.width<chart.z.size()-p.z);
        w.put(0x31505257);
        w.put(p.x);w.put(p.z);w.put(p.width);w.put(p.reverse);w.put(unsigned(p.positions.size()));
        for(size_t j=0;j<p.positions.size();j+=p.width) {
            double prior=chart.x[p.x-1];
            for(unsigned i=0;i<p.width;++i) {
                double x=p.positions[j+i];
                valid(std::isfinite(x) && x-prior>=pitch);
                w.real(x);
                prior=x;
            }
            valid(chart.x[p.x+p.width]-prior>=pitch);
        }
        for(auto bit:p.diagonals)valid(bit<=1);
        w.data.insert(w.data.end(),p.diagonals.begin(),p.diagonals.end());
    }
    if(chart.folds.empty())valid(!chart.lowerEnvelope && !chart.localFolds);
    else {
        if(chart.localFolds) {
            valid(!chart.joinedFloor && !chart.beds.empty());
            w.put(0x31434f4c);
        } else valid(chart.joinedFloor && p.positions.empty());
        w.put(0x31444c46);w.put(chart.lowerEnvelope);w.put(unsigned(chart.folds.size()));
        unsigned next=0;
        for(auto f:chart.folds) {
            valid(f.knot>=next && f.knot<chart.nodes.size() && f.delta!=0. && std::abs(f.delta)<=2.e6);
            next=f.knot+1;
            w.put(f.knot);w.real(f.delta);
        }
        // Check the new extrema on the intersections, including the rim.
        for(auto [i,d]:chart.folds) {
            if(chart.localFolds) {
                // Leave the boundary unchanged. Neither a roof nor a
                // displaced station can share a composed cell.
                valid(i%nx>=2 && i%nx+2<nx && i/nx>=2 && i/nx+2<chart.z.size());
                for(auto row:{i-unsigned(nx),i,i+unsigned(nx)})
                    for(unsigned j=row-1;j<=row+1;++j)
                        valid(!chart.warped(j) && chart.nodes[j].ground==chart.nodes[j].crest);
            }
            auto check=[&](unsigned j){
                double q=chart.delta(j);
                if(crossing(d,q)) {
                    auto y=junction(vertex(i,floor),vertex(j,floor),d,q,chart.lowerEnvelope).y;
                    valid(y>chart.bottom && y<=1.e6);
                }
            };
            if(i%nx+1<nx)check(i+1);
            if(i+nx<chart.nodes.size()) {
                check(unsigned(i+nx));
                if(i%nx+1<nx)check(unsigned(i+nx+1));
            }
        }
    }
    signature=records::checksum(w.data);
}
Box Strata::bounds() const {
    double high=chart.bottom;
    for(auto &k:chart.nodes)high=std::max(high,k.crest);
    if(chart.lowerEnvelope)
        visitProjected({chart.x.front(),0,chart.z.front()},{chart.x.back(),0,chart.z.back()},
            [&](const Face &f){auto [a,b,c]=f.triangle;high=std::max({high,a.y,b.y,c.y});});
    return {{chart.x.front(),chart.bottom,chart.z.front()},{chart.x.back(),high,chart.z.back()}};
}
Strata::Ids Strata::ids(unsigned root,bool second) const {
    auto row=unsigned(chart.x.size());
    // Counterclockwise seen from +Y. Reflect about X and swap the
    // last two corners to preserve winding and the same horizontal base.
    if(chart.reversed(root))return {root+1,second?root:root+row,second?root+row:root+row+1};
    return {root,second?root+row+1:root+row,second?root+1:root+row+1};
}
Vec Strata::vertex(unsigned i,Part part) const {
    return {chart.stationX(i),part==underside?chart.bottom:height(chart.nodes[i],part),chart.z[i/chart.x.size()]};
}
std::optional<Strata::Column> Strata::column(double x,double z) const {
    if(!(x>=chart.x.front() && x<chart.x.back() && z>=chart.z.front() && z<chart.z.back()))return {};
    unsigned nx=unsigned(chart.x.size()),j=interval(chart.z,z);
    double v=(z-chart.z[j])/(chart.z[j+1]-chart.z[j]);
    unsigned root;
    double u;
    bool reverse=false;
    auto &p=chart.warp;
    if(!p.positions.empty() && (p.row(j) || p.row(j+1)) &&
       x>=chart.x[p.x-1] && x<chart.x[p.x+p.width]) {
        auto edge=[&](unsigned i){return std::lerp(chart.stationX(i),chart.stationX(i+nx),v);};
        unsigned row=j*nx;
        root=row+partitionX(nx,[&](unsigned i){return edge(row+i)<=x;})-1;
        // Distance to the diagonal gives the third barycentric weight
        // once divided by the width of that triangle's horizontal edge.
        reverse=chart.reversed(root);
        unsigned start=reverse?root+1:root,end=reverse?root+nx:root+nx+1;
        double diagonal=std::lerp(chart.stationX(start),chart.stationX(end),v);
        double distance=reverse?diagonal-x:x-diagonal;
        auto base=distance>0?root:root+nx;
        u=std::clamp(v+distance/(chart.stationX(base+1)-chart.stationX(base)),0.,1.);
    } else {
        unsigned i=interval(chart.x,x);
        u=(x-chart.x[i])/(chart.x[i+1]-chart.x[i]);
        root=j*nx+i;
    }
    auto tri=ids(root,u>v);
    auto &a=chart.nodes[tri[0]],&b=chart.nodes[tri[1]],&c=chart.nodes[tri[2]];
    double wb=v>=u?v-u:v,wc=v>=u?u:u-v;
    if(reverse)std::swap(wb,wc);
    auto level=[&](Part part) {
        double l=height(a,part),m=height(b,part),h=height(c,part);
        return l+(m-l)*wb+(h-l)*wc;
    };
    if(chart.foldCell(root)) {
        // The loss from interpolating the selected heights is the
        // smaller of the two interpolated, nonnegative deficits.
        auto [x0,x1,x2]=gaps(chart,tri);
        auto deficit=[&](double sign) {
            return (1.-wb-wc)*std::max(0.,sign*x0)+wb*std::max(0.,sign*x1)+wc*std::max(0.,sign*x2);
        };
        double y=level(floor)+(chart.lowerEnvelope?1.:-1.)*std::min(deficit(1.),deficit(-1.));
        return Column{y,y,y,a.base,a.cap};
    }
    return Column{level(floor),level(ceiling),level(top),chart.nodes[root].base,chart.nodes[root].cap};
}
Rock Strata::rockAt(double y,Rock fallback) const {
    if(chart.dipX!=0 || chart.dipZ!=0)return Rock::unknown;
    return rockAt({0,y,0},fallback);
}
Rock Strata::rockAt(Vec p,Rock fallback) const {
    if(chart.beds.empty())return fallback;
    double shift=rise(chart,p);
    if(!std::isfinite(shift) || !std::isfinite(p.y) || p.y<chart.bottom)return Rock::unknown;
    return after(chart.beds,p.y,shift)[-1].rock;
}
Rock Strata::sample(Vec p) const {
    auto c=column(p.x,p.z);
    if(!c || !(p.y>=chart.bottom) || !std::isfinite(p.y))return Rock::unknown;
    if(p.y<c->ground)return rockAt(p,c->base);
    if(p.y>=c->soffit && p.y<c->crest)return rockAt(p,c->cap);
    return Rock::air;
}
std::optional<Strata::Pocket> Strata::pocket(double x,double z) const {
    if(!chart.folds.empty())return {};
    auto iz=std::lower_bound(chart.z.begin(),chart.z.end(),z);
    if(iz==chart.z.end() || *iz!=z)return {};
    unsigned nx=unsigned(chart.x.size()),nz=unsigned(chart.z.size());
    unsigned rowStart=unsigned(iz-chart.z.begin())*nx;
    unsigned ix=partitionX(nx,[&](unsigned i){return chart.stationX(rowStart+i)<x;});
    if(ix==nx || chart.stationX(rowStart+ix)!=x)return {};
    unsigned seed=rowStart+ix;
    auto y=[&](unsigned i){return chart.nodes[i].ground;};
    // A linear triangle connects its submerged vertices along its edges.
    using Entry=std::pair<double,unsigned>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<>> queue;
    std::vector<double> cost(chart.nodes.size(),std::numeric_limits<double>::infinity());
    queue.emplace(cost[seed]=y(seed),seed);
    double spill=y(seed);
    while(!queue.empty()) {
        auto [level,i]=queue.top();
        queue.pop();
        if(level!=cost[i])continue;
        if(i%nx==0 || i/nx==0 || i%nx==nx-1 || i/nx==nz-1) {spill=level;break;}
        neighbours(chart,i,[&](unsigned n) {
            double candidate=std::max(level,y(n));
            if(candidate<cost[n])queue.emplace(cost[n]=candidate,n);
        });
    }
    if(spill<=y(seed))return {};
    double volume=0;
    for(unsigned row=0;row+1<nz;++row)for(unsigned col=0;col+1<nx;++col) {
        for(bool second:{false,true}) {
            auto [a,b,c]=ids(row*nx+col,second);
            if(std::min({cost[a],cost[b],cost[c]})>=spill)continue;
            for(auto i:{a,b,c})if(chart.nodes[i].soffit<chart.nodes[i].crest)return {};
            Levels inverted{-y(a),-y(b),-y(c)};
            std::sort(inverted.begin(),inverted.end());
            volume+=projectedArea(chart,row*nx+col,second)*above(inverted,-spill);
        }
    }
    return Pocket{spill,volume};
}
template<class F> void Strata::emit(unsigned root,Ids tri,F add) const {
    bool gap=false,roof=false;
    for(auto i:tri) {
        auto &k=chart.nodes[i];
        gap|=k.ground<k.soffit;
        roof|=k.soffit<k.crest;
    }
    auto &a=chart.nodes[root];
    auto push=[&](Part p,Ids ids) {
        Triangle t{vertex(ids[0],p),vertex(ids[1],p),vertex(ids[2],p)};
        if(chart.foldCell(root)) {
            pieces(chart,ids,t,[&](Triangle part,unsigned plane) {
                auto [u,v,w]=bedLevels(chart,part);
                add(Face{part,contact(chart,(u+v+w)/3,floor),a.baseGroup,floor,ids,plane});
            });
            return;
        }
        Rock r=p==floor?a.base:a.cap;
        if(!chart.beds.empty()) {
            auto [u,v,w]=bedLevels(chart,t);
            r=contact(chart,(u+v+w)/3,p);
        }
        add(Face{t,r,p==floor?a.baseGroup:a.capGroup,p,ids});
    };
    if(!roof || gap)push(floor,tri);
    if(roof) {
        push(top,tri);
        if(gap)push(ceiling,{tri[0],tri[2],tri[1]});
    }
}
std::vector<Strata::Face> Strata::surface(bool closed) const {
    std::vector<Face> out;
    out.reserve(chart.nodes.size()*(closed?5:3));
    unsigned nx=unsigned(chart.x.size()),nz=unsigned(chart.z.size());
    auto wall=[&](unsigned a,unsigned b){
        if(!chart.folds.empty() && crossing(chart.delta(a),chart.delta(b))) {
            Vec u=vertex(a,floor),v=vertex(b,floor),w=vertex(a,underside),q=vertex(b,underside);
            auto p=junction(u,v,chart.delta(a),chart.delta(b),chart.lowerEnvelope);
            for(Triangle t:{Triangle{v,p,q},Triangle{p,w,q},Triangle{p,u,w}})
                out.push_back({t,rockAt(centroid(t.a,t.b,t.c),chart.nodes[a].base),0,edge,{b,a,a}});
            return;
        }
        auto span=[&](Part lower,Part upper,Rock fallback){
            Vec u=vertex(a,upper),v=vertex(b,upper),w=vertex(a,lower),q=vertex(b,lower);
            if(u.y>w.y)out.push_back({{v,u,w},rockAt(centroid(v,u,w),fallback),0,edge,{b,a,a}});
            if(v.y>q.y)out.push_back({{v,w,q},rockAt(centroid(v,w,q),fallback),0,edge,{b,a,b}});
        };
        span(underside,floor,chart.nodes[a].base);
        if(chart.openZ)span(ceiling,top,chart.nodes[a].cap);
    };
    for(unsigned z=0;z+1<nz;++z)for(unsigned x=0;x+1<nx;++x) {
        unsigned i=z*nx+x;
        for(bool second:{false,true}) {
            auto tri=ids(i,second);
            emit(i,tri,[&](Face f){out.push_back(f);});
            if(closed) {
                auto [a,b,c]=tri;
                Triangle t{vertex(a,underside),vertex(c,underside),vertex(b,underside)};
                auto centre=centroid(t.a,t.b,t.c);
                centre.y=chart.bottom;
                out.push_back({t,rockAt(centre,chart.nodes[i].base),0,underside,{a,c,b}});
            }
        }
        if(!closed)continue;
        if(!x)wall(i,i+nx);
        if(!z)wall(i+1,i);
        if(x+2==nx)wall(i+nx+1,i+1);
        if(z+2==nz)wall(i+nx,i+nx+1);
    }
    return out;
}
std::vector<Strata::Face> Strata::patch(unsigned i) const {
    valid(i<chart.nodes.size());
    unsigned nx=unsigned(chart.x.size()),nz=unsigned(chart.z.size()),x=i%nx,z=i/nx;
    std::vector<Face> faces;
    faces.reserve(4*4*6);
    for(unsigned j=z>1?z-2:0;j<std::min(z+2,nz-1);++j)
        for(unsigned k=x>1?x-2:0;k<std::min(x+2,nx-1);++k)
            for(bool second:{false,true})emit(j*nx+k,ids(j*nx+k,second),[&](Face f){faces.push_back(f);});
    return faces;
}
void Strata::visitProjected(Vec o,Vec end,const std::function<void(const Face &)> &visit) const {
    // The chart itself bounds the search. Include neighbours on exact ties.
    auto range=[](double a,double b,const std::vector<double> &axis){
        auto start=std::lower_bound(axis.begin(),axis.end(),std::min(a,b)-1.e-10);
        auto stop=std::upper_bound(axis.begin(),axis.end(),std::max(a,b)+1.e-10);
        return std::pair{unsigned(std::max<ptrdiff_t>(0,start-axis.begin()-1)),
                         unsigned(std::min<ptrdiff_t>(axis.size()-1,stop-axis.begin()))};
    };
    auto [first,last]=range(o.x,end.x,chart.x);
    auto [z0,z1]=range(o.z,end.z,chart.z);
    unsigned nx=unsigned(chart.x.size());
    auto &p=chart.warp;
    bool local=!p.positions.empty() && last>=p.x && first<p.x+p.width;
    for(unsigned z=z0;z<z1;++z) {
        unsigned x0=first,x1=last;
        if(local && (p.row(z) || p.row(z+1))) {
            // The left and right extremes of a leaning edge are at its
            // endpoints. Search both envelopes to include every candidate.
            auto lower=[&](unsigned i){return chart.stationX(z*nx+i);};
            auto upper=[&](unsigned i){return chart.stationX((z+1)*nx+i);};
            double low=std::min(o.x,end.x)-1.e-10,high=std::max(o.x,end.x)+1.e-10;
            x0=partitionX(nx,[&](unsigned i){return std::max(lower(i),upper(i))<low;});
            if(x0)--x0;
            x1=std::min(nx-1,partitionX(nx,[&](unsigned i){return std::min(lower(i),upper(i))<=high;}));
        }
        for(unsigned x=x0;x<x1;++x)
            for(bool second:{false,true})emit(z*nx+x,ids(z*nx+x,second),std::cref(visit));
    }
}
std::optional<Strata::Pick> Strata::first(Vec o,Vec d,double reach,
                                         const std::function<bool(Vec)> &accept) const {
    double norm=length(d);
    valid(norm>0 && std::isfinite(norm+length(o)+reach) && reach>=0);
    d=d*(1/norm);
    std::optional<Pick> hit;
    auto test=[&](Face face) {
        auto [a,b,c]=face.triangle;
        Vec u=b-a,v=c-a,w=o-a,p=cross(d,v),q=cross(w,u);
        double det=dot(u,p);
        if(std::abs(det)<1.e-15)return;
        double s=dot(w,p)/det,t=dot(d,q)/det,m=dot(v,q)/det;
        constexpr double eps=1.e-10;
        if(s< -eps || t< -eps || s+t>1+eps || m< -eps || m>reach+eps ||
            (hit && m>=hit->metres-eps))return;
        if(accept && !accept(o+d*m))return;
        unsigned corner=1-s-t>=std::max(s,t)?0:s>=t?1:2;
        if(face.plane) {
            // Excavation acts on an original station. Clipping vertices
            // have no independent identity or inventory.
            auto [i,j,k]=face.knots;
            auto bary=weights({vertex(i,floor),vertex(j,floor),vertex(k,floor)},o+d*m);
            corner=unsigned(std::max_element(bary.begin(),bary.end())-bary.begin());
        }
        if(!chart.beds.empty()) {
            auto [l,h,k]=bedLevels(chart,face.triangle);
            face.rock=contact(chart,l+s*(h-l)+t*(k-l),face.part);
        }
        hit=Pick{std::clamp(m,0.,reach),face,face.knots[corner]};
    };
    visitProjected(o,o+d*reach,std::cref(test));
    return hit;
}
Strata::Ledger Strata::retained() const {
    Ledger result{};
    unsigned nx=unsigned(chart.x.size()),nz=unsigned(chart.z.size());
    for(unsigned z=0;z+1<nz;++z)for(unsigned x=0;x+1<nx;++x) {
        unsigned root=z*nx+x;
        auto &k=chart.nodes[root];
        for(bool second:{false,true}) {
            auto tri=ids(root,second);
            if(chart.foldCell(root)) {
                auto [a,b,c]=tri;
                pieces(chart,tri,{vertex(a,floor),vertex(b,floor),vertex(c,floor)},[&](Triangle t,unsigned){
                    auto base=t;
                    base.a.y=base.b.y=base.c.y=chart.bottom;
                    deposit(result,chart.beds,bedLevels(chart,base),bedLevels(chart,t),area(t));
                });
                continue;
            }
            double weight=projectedArea(chart,root,second)/3.;
            if(!chart.beds.empty()) {
                auto [a,b,c]=tri;
                // Subtract the same linear rise from both surfaces.
                // This shear preserves thickness and projected area.
                auto levels=[&](Part p) {
                    auto level=[&](unsigned i){auto v=vertex(i,p);return v.y-rise(chart,v);};
                    return Levels{level(a),level(b),level(c)};
                };
                deposit(result,chart.beds,levels(underside),levels(floor),weight*3);
                deposit(result,chart.beds,levels(ceiling),levels(top),weight*3);
            } else for(auto i:tri) {
                auto &v=chart.nodes[i];
                result[unsigned(k.base)].volume+=(v.ground-chart.bottom)*weight;
                result[unsigned(k.cap)].volume+=(v.crest-v.soffit)*weight;
            }
        }
    }
    for(unsigned i=1;i<result.size();++i)result[i]=Geology::inventory(Rock(i),result[i].volume);
    return result;
}
Inventory Strata::total(const Ledger &bins) {
    Inventory all{};
    for(auto q:bins) {
        all.mass+=q.mass;all.volume+=q.volume;
        all.energy+=q.energy;all.capacity+=q.capacity;
    }
    return all;
}
bool Strata::dig(Revision expected,unsigned i,Part part,double depth) {
    if(i>=chart.nodes.size() || part>top || !(depth>=pitch && depth<=4) ||
       expected!=revision() || edits.size()>=maxEdits)return false;
    return change(i,part,height(chart.nodes[i],part)+(part==ceiling?depth:-depth),false);
}
bool Strata::replace(Revision expected) {
    if(expected!=revision() || edits.empty())return false;
    auto &c=edits.back();
    return change(c.knot,c.part,c.previous,true);
}
bool Strata::change(unsigned i,Part part,double value,bool returning) {
    unsigned nx=unsigned(chart.x.size()),nz=unsigned(chart.z.size()),x=i%nx,z=i/nx;
    if(!x || x+1==nx || revision()==UINT64_MAX)return false;
    if(chart.joinedFloor && part!=floor)return false;
    if((!z && !(chart.joinedFloor && (chart.openZ&1))) ||
       (z+1==nz && !(chart.joinedFloor && (chart.openZ&2))))return false;
    auto &old=chart.nodes[i];
    double prior=height(old,part);
    auto next=old;
    if(part==floor) {
        // In a bedded chart moving a collapsed roof vertex would shift
        // adjoining rock across bed planes without removing any volume.
        if(old.ground==old.crest) {
            bool shaped=chart.warped(i) || (chart.localFolds && (chart.foldCell(i-nx-1) ||
                        chart.foldCell(i-nx) || chart.foldCell(i-1) || chart.foldCell(i)));
            if(!chart.beds.empty() && shaped) {
                // Explicitly aligned interior floors may descend as one
                // surface only if their whole incident fan is roofless.
                bool roof=false;
                neighbours(chart,i,[&](unsigned j){roof|=chart.nodes[j].crest>chart.nodes[j].soffit;});
                if(roof)return false;
            }
            if(chart.beds.empty() || chart.joinedFloor || shaped)next.soffit=next.crest=value;
        }
        else if(old.ground==old.soffit)return false;
        next.ground=value;
    } else if(part==ceiling) {
        if(old.soffit==old.ground)return false;
        next.soffit=value;
    } else next.crest=value;
    if(next.ground<=chart.bottom || (part!=floor && next.crest<=next.soffit) ||
       (!returning && (std::abs(value-prior)<pitch || std::abs(value-prior)>4)))return false;
    // The integral of one planar hat function equals one third of the
    // projected area of each incident triangle. Credit its own material.
    Ledger displaced{};
    Box affected{vertex(i,part),vertex(i,part)};
    auto include=[&](Vec p) {
        auto &[a,b]=affected;
        a={std::min(a.x,p.x),std::min(a.y,p.y),std::min(a.z,p.z)};
        b={std::max(b.x,p.x),std::max(b.y,p.y),std::max(b.z,p.z)};
    };
    include({affected.lo.x,value,affected.lo.z});
    for(unsigned row=z?z-1:0;row<=z && row+1<nz;++row)
    for(unsigned root:{row*nx+x-1,row*nx+x})for(bool second:{false,true}) {
        auto tri=ids(root,second);
        if(std::find(tri.begin(),tri.end(),i)==tri.end())continue;
        auto &k=chart.nodes[root];
        unsigned r=unsigned(part==floor?k.base:k.cap);
        auto [a,b,c]=tri;
        Triangle t{vertex(a,part),vertex(b,part),vertex(c,part)};
        if(chart.foldCell(root)) {
            // Relative plane offsets are fixed. Interpolate the edit
            // onto each clipped vertex, then split by the inclined beds.
            unsigned corner=a==i?0:b==i?1:2;
            bool allowed=true;
            pieces(chart,tri,t,[&](Triangle before,unsigned) {
                auto after=before;
                for(auto p:{&after.a,&after.b,&after.c}) {
                    include(*p);
                    p->y+=(value-prior)*std::clamp(weights(t,*p)[corner],0.,1.);
                    include(*p);
                    if(p->y<=chart.bottom || p->y>1.e6)allowed=false;
                }
                auto lo=bedLevels(chart,before),hi=bedLevels(chart,after);
                if(!returning)std::swap(lo,hi);
                deposit(displaced,chart.beds,lo,hi,area(before));
            });
            if(!allowed)return false;
        }
        else if(chart.beds.empty())displaced[r].volume+=area(t)*std::abs(value-prior)/3.;
        else {
            Levels low=bedLevels(chart,t),high=low;
            auto corner=a==i?0:b==i?1:2;
            double shift=rise(chart,vertex(i,part));
            low[corner]=std::min(prior,value)-shift;
            high[corner]=std::max(prior,value)-shift;
            deposit(displaced,chart.beds,low,high,area(t));
        }
        for(auto j:tri)include(vertex(j,part));
    }
    auto stock=removed;
    for(unsigned r=1;r<stock.size();++r)if(displaced[r].volume>0.) {
        double volume=stock[r].volume+(returning?-1.:1.)*displaced[r].volume;
        stock[r]=Geology::inventory(Rock(r),std::max(0.,volume));
    }
    auto support=Support(affected,{});
    auto staged=history.stage(revision(),chart.owner,{{chart.owner,Channel::geometry,support,support}});
    if(returning)edits.pop_back();
    else edits.push_back({i,part,prior,value});
    old=next;
    removed=edits.empty()?Ledger{}:stock;
    history=std::move(staged);
    return true;
}
size_t Strata::storageBytes() const {
    size_t bytes=sizeof(*this)+(chart.x.capacity()+chart.z.capacity()+chart.warp.positions.capacity())*sizeof(double)
        +chart.warp.diagonals.capacity()+chart.nodes.capacity()*sizeof(Knot)+chart.folds.capacity()*sizeof(Fold)
        +chart.beds.capacity()*sizeof(Bed)+edits.capacity()*sizeof(Cut);
    for(auto &r:history.records())bytes+=sizeof(r)+r.changes.capacity()*sizeof(Change);
    return bytes;
}
save::Bytes Strata::checkpoint() const {
    records::Writer w;
    w.put(0x324f4547);w.put(version);w.put(signature);w.wide(revision());w.put(unsigned(edits.size()));
    for(auto &c:edits){w.put(c.knot);w.put(c.part);w.real(c.value);}
    records::seal(w);
    return std::move(w.data);
}
Strata Strata::restore(Layout original,records::View bytes) {
    auto r=records::openChecked(bytes);
    Strata out(std::move(original));
    valid(r.get()==0x324f4547 && r.get()==version && r.get()==out.signature);
    auto revision=r.wide();
    unsigned n=r.get();
    valid(n<=maxEdits && revision>n && (revision-1-n)%2==0);
    for(unsigned j=0;j<n;++j) {
        unsigned i=r.get(),part=r.get();
        double v=r.real();
        valid(i<out.chart.nodes.size() && part<=top);
        auto kind=Part(part);
        double amount=(height(out.chart.nodes[i],kind)-v)*(kind==ceiling?-1:1);
        valid(amount>=pitch && amount<=4 && out.change(i,kind,v,false));
    }
    valid(r.rest.empty());
    out.history=Journal(revision);
    return out;
}
} // namespace spatial
