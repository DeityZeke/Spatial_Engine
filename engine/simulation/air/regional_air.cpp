#include "regional_air.hpp"
#include <chrono>

namespace spatial {
namespace {
using A=AirField;
constexpr int stride[]={0,1,16384,128,-1,-16384,-128};
constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr double weights[]={1.2,2,3,4,6,12,24};
uint32_t adjacent(uint32_t key,int lane) {
    int step=stride[lane];
    int coordinate=(key/std::abs(step))%128;
    if(coordinate==(step>0?127:0)) return UINT32_MAX;
    return key+step;
}
double volume(double h) {return h*h*h;}
void check(bool ok) {if(!ok) throw std::invalid_argument("Invalid regional air state");}
FieldReading reading(Gas g,double side) {
    return {A::ambient+g.joules/(A::capacity*g.air),g.oxygen/g.air,g.smoke/volume(side),g.air/volume(side)};
}
}
RegionalAir::RegionalAir(int w,int h):width(w),height(h) {
    check(w>=2 && w<=512 && h>=2 && h<=512);
}
void RegionalAir::validate(Vec v) const {
    check(v.x>=0 && v.y>=0 && v.z>=0 && v.x<width && v.y<height && v.z<width);
}
RegionalAir::Key RegionalAir::key(Vec v) {
    return (int(v.y)/4*128+int(v.z)/4)*128+int(v.x)/4;
}
int RegionalAir::Shape::index(Vec v) const {
    auto p=v-bounds.lo,d=bounds.hi-bounds.lo;
    int k=((int(p.y)/stride)*(int(d.z)/stride)+int(p.z)/stride)*(int(d.x)/stride)+int(p.x)/stride;
    auto b=blocks[k];
    return b.start+(b.count==1?0:(int(2*p.x)&1)+2*(int(2*p.y)&1)+4*(int(2*p.z)&1));
}
std::shared_ptr<RegionalAir::Shape> RegionalAir::shape(Box b,int side,Mask fine) {
    auto s=std::make_shared<Shape>();
    s->bounds=b;s->stride=side;s->fine=fine;
    auto d=b.hi-b.lo;
    int n=int(d.x*d.y*d.z)/int(volume(side));
    s->blocks.reserve(n);
    s->cells.reserve(n+7*std::popcount(fine));
    for(double y=b.lo.y;y<b.hi.y;y+=side) for(double z=b.lo.z;z<b.hi.z;z+=side)
      for(double x=b.lo.x;x<b.hi.x;x+=side) {
        int k=int(s->blocks.size()),count=(fine>>k&1)?8:1;
        s->blocks.push_back({int(s->cells.size()),count});
        Vec p{x+side*.5,y+side*.5,z+side*.5};
        if(count==1) s->cells.push_back({p,double(side),k});
        else for(int j=0;j<8;++j)
            s->cells.push_back({p+Vec{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25},.5,k});
    }
    return s;
}
std::optional<RegionalAir::Address> RegionalAir::address(Vec v) const {
    validate(v);
    auto k=key(v);
    auto p=pages.find(k);
    if(!p) return {};
    auto &s=*p->shape;
    auto &c=s.cells[s.index(v)];
    auto lo=(c.centre-s.bounds.lo)*2-Vec{c.size,c.size,c.size};
    return Address{k,uint8_t(lo.x),uint8_t(lo.y),uint8_t(lo.z),uint8_t(2*c.size)};
}
RegionalAir::Identity RegionalAir::identity(Vec v) const {
    validate(v);
    auto p=pages.find(key(v));
    return p?Identity{p->shape.get(),p->graph.get(),p->gas.get(),p->rates.get()}:Identity{};
}
FieldReading RegionalAir::at(Vec v) const {
    validate(v);
    auto p=pages.find(key(v));
    if(!p) return {A::ambient,A::oxygen,0,1};
    int i=p->shape->index(v);
    return reading((*p->gas)[i],p->shape->cells[i].size);
}
SummaryResult RegionalAir::thermal(Box q) const {
    validate(q.lo);
    check(q.hi.x<=width && q.hi.y<=height && q.hi.z<=width);
    return heat.query(q,[&](Box support,Box part) {
        Aggregate result;
        auto p=pages.find(key(support.lo));
        for(size_t i=0;i<p->gas->size();++i) {
            auto &c=p->shape->cells[i];
            A::clipHeat(result,part,c.centre,c.size,(*p->gas)[i]);
        }
        return result;
    });
}
void RegionalAir::classify(Page &p,std::vector<SummaryChange> &changes) const {
    auto &f=p.flags;
    bool previous=f.heated;
    f.changed=f.pressure=false;
    f.weak=true;
    p.pressure=p.transfer=false;
    Aggregate sum;
    for(size_t i=0;i<p.gas->size();++i) {
        auto &c=p.shape->cells[i];
        auto &g=(*p.gas)[i];
        A::observe(f,sum,c.centre,c.size,g);
        // Scheduling thresholds only. Never discard the underlying inventory.
        double v=volume(c.size);
        p.pressure|=std::abs(g.air-v)>v*1e-8 || std::abs(g.joules)>A::capacity*g.air*1e-5;
        p.transfer|=std::abs(g.joules)>A::capacity*g.air*1e-8 ||
                    std::abs(g.oxygen-A::oxygen*g.air)>g.air*1e-11 || g.smoke>v*1e-11;
    }
    f.heated=sum.records!=0;
    if(previous || f.heated) changes.push_back({p.shape->bounds,sum,true});
}
void RegionalAir::remesh(std::span<const Change> changes) {
    if(changes.empty()) return;
    A policy(width,height,A::Resolution::multiscale);
    std::vector<PageStore<Page>::Edit> edits;
    std::vector<Key> dirty;
    std::vector<SummaryChange> summaries;
    // Charge the final union, independent of insertion and removal order.
    for(auto [k,side,fine]:changes) {
        bool prior=bool(pages.find(k));
        if(prior==bool(side)) continue;
        auto b=policy.support(int(k));
        auto d=b.hi-b.lo;
        auto n=size_t(d.x*d.y*d.z);
        if(side) resident+=n;
        else resident-=n;
    }
    if(resident>524288) throw std::length_error("Regional transport workspace exhausted");
    for(auto [k,side,fine]:changes) {
        auto old=pages.find(k);
        dirty.push_back(k);
        for(int l=1;l<=6;++l) dirty.push_back(adjacent(k,l));
        if(!side) {
            check(old && !old->flags.changed);
            edits.push_back({k,{}});
            ++work.retired;
            continue;
        }
        auto p=std::make_shared<Page>();
        p->flags.key=int(k);
        p->flags.coarse=side==2;
        p->flags.heated=old && old->flags.heated;
        auto bounds=policy.support(int(k));
        p->shape=shape(bounds,side,fine);
        auto gas=std::make_shared<Contents>();
        gas->reserve(p->shape->cells.size());
        for(auto &c:p->shape->cells) {
            if(!old) {
                gas->push_back(Gas{1,0,A::oxygen,0}*volume(c.size));
                continue;
            }
            auto &s=*old->shape;
            int i=s.index(c.centre);
            double from=s.cells[i].size;
            if(from>=c.size) gas->push_back((*old->gas)[i]*(volume(c.size)/volume(from)));
            else {
                check(from*2==c.size);
                std::array<Gas,8> parts;
                for(int j=0;j<8;++j) {
                    auto q=c.centre+Vec{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25}*c.size;
                    parts[j]=(*old->gas)[s.index(q)];
                }
                gas->push_back(Gas::join(parts));
            }
        }
        p->gas=gas;
        classify(*p,summaries);
        edits.push_back({k,p});
        ++work.resized;
    }
    pages.publish(edits);
    if(!summaries.empty()) heat.publish(summaries);
    std::sort(dirty.begin(),dirty.end());
    dirty.erase(std::unique(dirty.begin(),dirty.end()),dirty.end());
    connect(dirty);
}
bool RegionalAir::refine(Vec v) {
    validate(v);
    Key k=key(v);
    auto old=pages.find(k);
    check(bool(old));
    auto &s=*old->shape;
    if(s.cells[s.index(v)].size==.5) return false;
    RegionalAir next=*this;
    next.work={};
    auto d=s.bounds.hi-s.bounds.lo;
    int i=((int(v.y)%4)*int(d.z)+int(v.z)%4)*int(d.x)+int(v.x)%4;
    Change c{k,1,s.fine|(Mask{1}<<i)};
    next.remesh({&c,1});
    *this=std::move(next);
    return true;
}
void RegionalAir::connect(const std::vector<Key> &dirty) {
    std::vector<PageStore<Page>::Edit> edits;
    std::vector<std::shared_ptr<Graph>> graphs;
    for(auto k:dirty) {
        auto old=pages.find(k);
        if(!old) continue;
        auto p=std::make_shared<Page>(*old);
        auto g=std::make_shared<Graph>();
        auto &s=*p->shape;
        g->faces.reserve(4*s.cells.size());
        const Page *neighbour[7]={p.get()};
        for(int l=1;l<=6;++l) neighbour[l]=pages.find(adjacent(k,l)).get();
        for(uint16_t i=0;i<s.cells.size();++i) for(uint8_t d=0;d<3;++d) {
            auto &c=s.cells[i];
            double r=c.size*.5;
            float area=float(c.size*c.size);
            if(c.centre[d]-r==s.bounds.lo[d] && !neighbour[d+4] && (d!=1 || c.centre.y>r))
                g->faces.push_back({i,0,7,d,-area,float(r)});
            auto plane=c.centre+axes[d]*r;
            uint8_t lane=plane[d]==s.bounds.hi[d]?d+1:0;
            if(!neighbour[lane]) {
                g->faces.push_back({i,0,7,d,area,float(r)});
                continue;
            }
            auto &target=*neighbour[lane]->shape;
            auto patch=[&](auto &self,Vec q,double size)->void {
                int j=target.index(q);
                double h=target.cells[j].size;
                if(h>=size) {
                    g->faces.push_back({i,uint16_t(j),lane,d,float(size*size),float(r+h*.5)});
                    return;
                }
                for(double u:{-.25,.25}) for(double v:{-.25,.25})
                    self(self,q+axes[(d+1)%3]*(u*size)+axes[(d+2)%3]*(v*size),size*.5);
            };
            patch(patch,plane,c.size);
        }
        auto rates=std::make_shared<Rates>(g->faces.size());
        if(old->graph) {
            size_t j=0;
            for(size_t i=0;i<g->faces.size();++i) {
                auto &e=g->faces[i];
                if(e.lane!=7 && e.lane && !neighbour[e.lane]->graph) continue;
                while(j<old->graph->faces.size()) {
                    auto &f=old->graph->faces[j];
                    if(f.a<e.a || (f.a==e.a && f.axis<e.axis)) {++j;continue;}
                    if(f.a==e.a && f.axis==e.axis && f.lane==e.lane && f.b==e.b && f.area==e.area)
                        (*rates)[i]=(*old->rates)[j++];
                    break;
                }
            }
        }
        work.faces+=g->faces.size();
        work.rows+=s.cells.size();
        ++work.interfaces;
        p->graph=g;
        p->flow=std::any_of(rates->begin(),rates->end(),[](double v){return v!=0;});
        p->rates=rates;
        edits.push_back({k,p});
        graphs.push_back(g);
    }
    pages.publish(edits);
    // Pressure gathers follow the packed reference's canonical face order.
    // Incoming owners have smaller keys, in Y, Z, X order.
    for(size_t j=0;j<edits.size();++j) {
        auto &g=*graphs[j];
        auto &edit=edits[j];
        auto visit=[&](auto emit) {
            for(uint8_t l:{5,6,4}) if(auto src=pages.find(adjacent(edit.key,l)))
                for(auto &e:src->graph->faces) if(e.lane==l-3) emit(e.b,e.a,l,e);
            for(auto &e:g.faces) {
                emit(e.a,e.b,e.lane,e);
                if(!e.lane) emit(e.b,e.a,0,e);
            }
        };
        g.ends.resize(edit.value->gas->size());
        visit([&](int i,int,int,const Face &){++g.ends[i];});
        unsigned count=0;
        for(auto &end:g.ends) {auto n=end;end=count;count+=n;}
        g.terms.resize(count);
        visit([&](int i,uint16_t b,uint8_t l,const Face &e) {
            double k=6.*std::abs(e.area)/e.distance;
            auto w=std::find(std::begin(weights),std::end(weights),k);
            check(w!=std::end(weights));
            g.terms[g.ends[i]++]={b,l,uint8_t(w-weights)};
        });
    }
}
struct RegionalAir::Frame {
    const Page *page{};
    int lane[8]{};
    bool pressure{},moving{},touch{};
    std::vector<double> front;
    Mask fine{};
    struct State {
        Gas next;
        double temperature,rhs,diagonal,outgoing;
    };
    std::vector<State> state;
    std::vector<double> density,acc;
    Rates rates;
};
std::vector<RegionalAir::Frame> RegionalAir::frames() const {
    std::vector<Frame> result;
    std::unordered_map<Key,int> indices;
    indices.reserve(pages.size());
    result.reserve(pages.size()+1);
    pages.each([&](Key k,const Page &p) {
        indices.emplace(k,int(result.size()));
        result.emplace_back().page=&p;
    });
    for(int i=0;i<int(result.size());++i) {
        auto &r=result[i];
        r.lane[0]=i;
        r.lane[7]=int(result.size());
        for(int l=1;l<=6;++l) {
            auto j=indices.find(adjacent(r.page->flags.key,l));
            r.lane[l]=j==indices.end()?r.lane[7]:j->second;
        }
    }
    result.emplace_back(); // prescribed reservoir
    return result;
}
void RegionalAir::refineSources() {
    auto all=frames();
    int sky=int(pages.size());
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        auto &p=*r.page;
        r.front.resize(p.shape->blocks.size());
        for(size_t j=0;j<p.gas->size();++j) {
            auto &c=p.shape->cells[j];
            auto a=reading((*p.gas)[j],c.size);
            double strength=std::max({a.smoke/.0006,std::abs(a.degrees-A::ambient)/1.5,
                                      std::abs(a.oxygen-A::oxygen)/.001});
            r.front[c.block]=std::max(r.front[c.block],strength);
            double h=c.size==1?1:.18;
            if(std::abs(a.degrees-A::ambient)>h*1.5 || a.smoke>h*.0006 ||
               std::abs(a.oxygen-A::oxygen)>h*.001 || std::abs(a.density-1)>h*.035)
                r.fine|=Mask{1}<<c.block;
        }
    }
    for(auto &f:fires) if(f.on && f.fuel) {
        auto k=int(key(f.position));
        auto &r=*std::lower_bound(all.begin(),all.begin()+sky,k,[](auto &r,int k){return r.page->flags.key<k;});
        auto &s=*r.page->shape;
        int b=s.cells[s.index(f.position)].block;
        r.fine|=Mask{1}<<b;
        if(react(f.model,at(f.position).oxygen,true,1).watts) r.front[b]=std::max(4.,r.front[b]);
    }
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        auto &p=*r.page;
        for(size_t j=0;j<p.graph->faces.size();++j) {
            auto &e=p.graph->faces[j];
            if(e.lane==7) continue;
            auto &other=all[r.lane[e.lane]];
            int a=p.shape->cells[e.a].block,b=other.page->shape->cells[e.b].block;
            if(!e.lane && a==b) continue;
            double speed=(*p.rates)[j]/e.area;
            if(r.front[a]*(.4+2*std::max(0.,speed))>1) other.fine|=Mask{1}<<b;
            if(other.front[b]*(.4+2*std::max(0.,-speed))>1) r.fine|=Mask{1}<<a;
        }
    }
    std::vector<Change> edits;
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        if(!r.page->flags.coarse && r.fine!=r.page->shape->fine)
            edits.push_back({Key(r.page->flags.key),1,r.fine});
    }
    remesh(edits);
}
void RegionalAir::pressure(std::vector<Frame> &all,bool local) {
    int sky=int(pages.size());
    auto &outside=all.back();
    // Reconsider faint disturbances on a staggered 16-tick schedule.
    // A source wakes its page immediately, even between refinement ticks.
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        auto &p=*r.page;
        unsigned phase=(unsigned(p.flags.key)*2654435761u)>>28;
        bool due=local && p.flags.changed && (ticks&15)==phase;
        if(due && !p.pressure) ++work.revisited;
        r.pressure=!local || p.pressure || (due && p.flags.pressure);
        r.moving=r.pressure || p.transfer || due;
    }
    if(local) for(auto &f:fires) if(f.on && f.fuel) {
        int k=int(key(f.position));
        auto &r=*std::lower_bound(all.begin(),all.begin()+sky,k,[](auto &r,int k){return r.page->flags.key<k;});
        r.pressure=r.moving=true;
    }
    // One ring of real receivers. A fixed pressure boundary on a resident
    // neighbour does not turn its gas into an infinite reservoir.
    for(int i=0;i<sky;++i) if(all[i].moving)
        for(int l=0;l<=6;++l) all[all[i].lane[l]].touch=true;
    outside.density={1};outside.acc={1};
    outside.state.push_back({{},A::ambient,0,0,0});
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        auto &p=*r.page;
        work.residentRows+=p.gas->size();
        work.residentFaces+=p.graph->faces.size();
        if(!r.touch) continue;
        work.scratchRows+=p.gas->size();
        if(r.pressure) work.pressureRows+=p.gas->size();
        r.state.reserve(p.gas->size());
        r.density.reserve(p.gas->size());
        if(r.pressure) r.acc.resize(p.gas->size());
        r.rates.reserve(p.graph->faces.size());
        for(size_t j=0;j<p.gas->size();++j) {
            auto g=(*p.gas)[j];
            double v=volume(p.shape->cells[j].size);
            r.state.push_back({g,A::ambient+g.joules/(A::capacity*g.air),g.air/A::dt,v/A::dt,0});
            r.density.push_back(r.pressure?g.air/v:1);
        }
    }
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        if(!r.touch) continue;
        for(auto &e:r.page->graph->faces) {
            auto &other=all[r.lane[e.lane]];
            if(!r.pressure && !other.pressure) {r.rates.push_back(0);continue;}
            auto &a=r.state[e.a],&b=other.state[e.b];
            double t=.5*(a.temperature+b.temperature)-A::ambient;
            double q=(e.axis==1?1.6*t/(50+std::abs(t)):e.axis==0?wind:0)*e.area;
            r.rates.push_back(q);
            double k=6.*std::abs(e.area)/e.distance;
            a.diagonal+=k;b.diagonal+=k;
            if(e.axis!=0) {a.rhs-=q;b.rhs+=q;}
        }
    }
    for(int sweep=0;sweep<8;++sweep) {
        for(int i=0;i<sky;++i) {
            auto &r=all[i];
            if(!r.pressure) continue;
            auto &g=*r.page->graph;
            const double *density[8];
            for(int j=0;j<8;++j) density[j]=all[r.lane[j]].density.data();
            unsigned term=0;
            for(size_t j=0;j<r.state.size();++j) {
                double sum=0;
                for(;term<g.ends[j];++term) {
                    auto t=g.terms[term];
                    sum+=weights[t.weight]*density[t.lane][t.cell];
                }
                auto &s=r.state[j];
                double d=r.density[j];
                r.acc[j]=d+.85*((s.rhs+sum)/s.diagonal-d);
            }
        }
        for(int i=0;i<sky;++i) if(all[i].pressure) all[i].density.swap(all[i].acc);
    }
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        for(size_t j=0;j<r.rates.size();++j) {
            auto &e=r.page->graph->faces[j];
            auto &b=all[r.lane[e.lane]];
            if(!r.pressure && !b.pressure) continue;
            double &rate=r.rates[j];
            rate+=6.*std::abs(e.area)/e.distance*(r.density[e.a]-b.density[e.b]);
            (rate>0?r.state[e.a]:b.state[e.b]).outgoing+=std::abs(rate);
        }
    }
}
template<RegionalAir::Kernel K,bool commit>
double RegionalAir::solve(Profile *profile,bool local) {
    using Clock=std::chrono::steady_clock;
    auto timer=profile?Clock::now():Clock::time_point{};
    auto mark=[&](double &ms) {
        auto now=Clock::now();
        ms=std::chrono::duration<double,std::milli>(now-timer).count();
        timer=now;
    };
    constexpr bool resolve=K==Kernel::pressureHeat || K==Kernel::coupled;
    auto all=frames();
    int sky=int(pages.size());
    const Gas ambient{1,0,A::oxygen,0};
    auto &outside=all.back();
    if constexpr(resolve) pressure(all,local);
    if(profile) mark(profile->pressure);
    if constexpr(K!=Kernel::coupled) {
        // Reuse the same face geometry, thermal diffusion and donor rule.
        // Scalar probes keep density fixed for this one transfer.
        for(int i=0;i<sky;++i) all[i].front.resize(all[i].page->gas->size());
        outside.front={0};
        for(int i=0;i<sky;++i) {
            auto &r=all[i];
            for(size_t j=0;j<r.page->graph->faces.size();++j) {
                auto &e=r.page->graph->faces[j];
                auto &b=all[r.lane[e.lane]];
                auto aGas=(*r.page->gas)[e.a],bGas=b.page?(*b.page->gas)[e.b]:ambient;
                double q=0;
                if constexpr(K==Kernel::pressureHeat) {
                    q=r.rates[j];
                    double out=(q>0?r.state[e.a]:b.state[e.b]).outgoing;
                    double mass=q>0?aGas.air:bGas.air;
                    if((q>0 || b.page) && out*A::dt>.55*mass) q*=.55*mass/(out*A::dt);
                } else if constexpr(K==Kernel::prescribed) q=(*r.page->rates)[j];
                double mix=std::min(.04*std::abs(e.area)*A::dt/e.distance,
                                    .018*std::min(aGas.air,bGas.air)*std::abs(e.area));
                double u=aGas.joules/aGas.air,v=bGas.joules/bGas.air;
                double joules=(q>0?u:v)*q*A::dt+(u-v)*mix*1.5;
                r.front[e.a]-=joules;
                b.front[e.b]+=joules;
            }
        }
        double norm=0;
        for(auto &r:all) for(double v:r.front) norm+=std::abs(v);
        return norm;
    }
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        for(size_t j=0;j<r.rates.size();++j) {
            auto &e=r.page->graph->faces[j];
            auto &b=all[r.lane[e.lane]];
            auto aGas=(*r.page->gas)[e.a],bGas=b.page?(*b.page->gas)[e.b]:ambient;
            if(!r.moving && !b.moving) continue;
            ++work.transfers;
            auto &u=r.state[e.a],&v=b.state[e.b];
            double &rate=r.rates[j];
            auto gas=rate>0?aGas:bGas;
            auto out=(rate>0?u:v).outgoing;
            if((rate>0 || b.page) && out*A::dt>.55*gas.air) rate*=.55*gas.air/(out*A::dt);
            Gas exchange=gas*(rate*A::dt/gas.air);
            if(!e.axis && wind) exchange=exchange+ambient*(-wind*e.area*A::dt);
            double mix=std::min(.04*std::abs(e.area)*A::dt/e.distance,
                                .018*std::min(aGas.air,bGas.air)*std::abs(e.area));
            auto gradient=aGas*(1/aGas.air)+bGas*(-1/bGas.air);
            exchange=exchange+gradient*mix;
            exchange.joules+=gradient.joules*mix*.5;
            u.next=u.next+exchange*(-1);
            v.next=v.next+exchange;
        }
    }
    if constexpr(!commit) {
        double norm=std::abs(outside.state.front().next.joules);
        for(int i=0;i<sky;++i) for(size_t j=0;j<all[i].state.size();++j)
            norm+=std::abs(all[i].state[j].next.joules-(*all[i].page->gas)[j].joules);
        return norm;
    }
    for(auto &f:fires) if(f.on && f.fuel) {
        auto k=int(key(f.position));
        auto &r=*std::lower_bound(all.begin(),all.begin()+sky,k,[](auto &r,int k){return r.page->flags.key<k;});
        int j=r.page->shape->index(f.position);
        auto &dest=r.state[j].next;
        auto fire=planBurn(f.model,at(f.position).oxygen,true,f.fuel,A::dt,.95*dest.oxygen/A::dt);
        f.fuel=fire.remainingJ;
        Gas products{0,A::dt*fire.rate.watts,-A::dt*fire.rate.oxygenRate,A::dt*fire.rate.smokeRate};
        dest=dest+products;
        generated=generated+products;
    }
    exported=exported+outside.state.front().next;
    if(profile) mark(profile->transfer);
    std::vector<PageStore<Page>::Edit> edits;
    std::vector<SummaryChange> summaries;
    for(int i=0;i<sky;++i) {
        auto &r=all[i];
        auto &p=*r.page;
        if(!r.touch) {
            if(p.flow) {
                auto next=std::make_shared<Page>(p);
                next->flow=false;
                next->rates=std::make_shared<const Rates>(p.rates->size());
                edits.push_back({Key(p.flags.key),next});
                ++work.rateWrites;
            }
            continue;
        }
        // Preserve R8e's tracer equivalence within refined metre blocks.
        for(auto b:p.shape->blocks) if(b.count==8) {
            double sum=0,lo=1e100,hi=0;
            for(int j=b.start;j<b.start+8;++j) {
                double q=r.state[j].next.smoke;
                check(q>=0);
                sum+=q;lo=std::min(lo,q);hi=std::max(hi,q);
            }
            if(lo!=hi && (hi-lo)*8<1e-6)
                for(int j=b.start;j<b.start+8;++j) r.state[j].next.smoke=sum*.125;
        }
        bool changed=false;
        for(size_t j=0;j<r.state.size();++j) {
            auto &g=r.state[j].next;
            check(g.air>0 && g.oxygen>=0 && g.oxygen<=g.air && g.smoke>=0 &&
                  std::isfinite(g.air+std::abs(g.joules)+g.smoke) && g.joules>=-285.15*A::capacity*g.air);
            changed|=g!=(*p.gas)[j];
        }
        bool flow=!std::equal(r.rates.begin(),r.rates.end(),p.rates->begin(),p.rates->end(),
            [](double a,double b){return std::bit_cast<uint64_t>(a)==std::bit_cast<uint64_t>(b);});
        if(!changed && !flow) continue;
        auto next=std::make_shared<Page>(p);
        if(changed) {
            auto gas=std::make_shared<Contents>();
            gas->reserve(r.state.size());
            for(auto &s:r.state) gas->push_back(s.next);
            next->gas=gas;
            classify(*next,summaries);
            ++work.gasWrites;
        }
        if(flow) {
            next->flow=std::any_of(r.rates.begin(),r.rates.end(),[](double v){return v!=0;});
            next->rates=std::make_shared<const Rates>(std::move(r.rates));
            ++work.rateWrites;
        }
        edits.push_back({Key(p.flags.key),next});
    }
    pages.publish(edits);
    if(profile) mark(profile->publish);
    if(!summaries.empty()) heat.publish(summaries);
    if(profile) mark(profile->summary);
    ++ticks;
    return 0;
}
double RegionalAir::probe(Kernel k) const {
    auto copy=*this;
    switch(k) {
        case Kernel::diffusion:return copy.solve<Kernel::diffusion>(nullptr);
        case Kernel::prescribed:return copy.solve<Kernel::prescribed>(nullptr);
        case Kernel::pressureHeat:return copy.solve<Kernel::pressureHeat>(nullptr);
        case Kernel::coupled:return copy.solve<Kernel::coupled>(nullptr);
    }
    throw std::invalid_argument("Unknown air probe");
}
void RegionalAir::advance(Profile *profile,bool local) {
    using Clock=std::chrono::steady_clock;
    auto start=profile?Clock::now():Clock::time_point{};
    work={};
    A policy(width,height,A::Resolution::multiscale);
    policy.ticks=ticks;policy.fires=fires;policy.wind=wind;
    policy.pages.reserve(pages.size());policy.locations.reserve(pages.size());
    pages.each([&](Key k,const Page &p){
        policy.locations.emplace(int(k),int(policy.pages.size()));
        policy.pages.push_back(p.flags);
    });
    auto requests=policy.schedule({},local);
    if(!requests.empty()) {
        std::vector<Change> changes;
        auto cursor=policy.pages.begin();
        for(auto [k,coarse]:requests) if(k>=0) {
            while(cursor!=policy.pages.end() && cursor->key<k)
                changes.push_back({Key((cursor++)->key),0,0});
            bool prior=cursor!=policy.pages.end() && cursor->key==k;
            if(!prior || cursor->coarse!=coarse) changes.push_back({Key(k),coarse?2:1,0});
            if(prior) ++cursor;
        }
        while(cursor!=policy.pages.end()) changes.push_back({Key((cursor++)->key),0,0});
        remesh(changes);
    }
    bool prepare=ticks%10==0;
    for(auto &f:fires) if(f.on && f.fuel) {
        auto p=pages.find(key(f.position));
        check(bool(p));
        prepare|=p->shape->cells[p->shape->index(f.position)].size==1;
    }
    if(prepare) refineSources();
    if(profile) profile->preparation=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    solve<Kernel::coupled,true>(profile,local);
}
void RegionalAir::step(Policy policy,Profile *profile) {
    check(fires.size()<=A::maxFires && std::abs(wind)<=1);
    for(auto &f:fires) {
        validate(f.position);
        planBurn(f.model,A::oxygen,f.on,f.fuel,A::dt);
    }
    RegionalAir next=*this;
    next.advance(profile,policy==Policy::local && wind==0);
    *this=std::move(next);
}
RegionalAir::Population RegionalAir::population() const {
    Population n;
    pages.each([&](Key,const Page &p) {
        bool density=false,energy=false,oxygen=false,smoke=false;
        for(size_t i=0;i<p.gas->size();++i) {
            auto &g=(*p.gas)[i];
            double h=p.shape->cells[i].size;
            n.fine+=h==.5;n.unit+=h==1;n.coarse+=h==2;
            density|=g.air!=volume(h);
            energy|=g.joules!=0;
            oxygen|=g.oxygen!=A::oxygen*g.air;
            smoke|=g.smoke!=0;
        }
        n.guard+=!p.flags.changed;
        n.density+=density;n.heat+=energy;n.oxygen+=oxygen;n.smoke+=smoke;
        n.densityOnly+=density && !energy && !oxygen && !smoke;
        n.pressureOnly+=p.pressure && !p.transfer;
        n.below+=p.flags.changed && !p.pressure && !p.transfer;
    });
    return n;
}
size_t RegionalAir::cellCount() const {
    size_t n=0;
    pages.each([&](Key,const Page &p){n+=p.gas->size();});
    return n;
}
size_t RegionalAir::bytes() const {
    size_t n=sizeof(*this)+pages.indexBytes()+heat.bytes()+fires.capacity()*sizeof(Burner);
    pages.each([&](Key,const Page &p) {
        n+=sizeof(Page)+sizeof(Shape)+sizeof(Graph)+sizeof(Contents)+sizeof(Rates)
            +p.gas->capacity()*sizeof(Gas)+p.rates->capacity()*sizeof(double)
            +p.shape->blocks.capacity()*sizeof(A::Block)+p.shape->cells.capacity()*sizeof(Cell)
            +p.graph->faces.capacity()*sizeof(Face)+p.graph->ends.capacity()*sizeof(unsigned)
            +p.graph->terms.capacity()*sizeof(Term);
    });
    return n;
}
Gas RegionalAir::residual() const {
    Gas sum{};
    pages.each([&](Key,const Page &p) {
        for(size_t j=0;j<p.gas->size();++j) {
            double v=volume(p.shape->cells[j].size);
            sum=sum+((*p.gas)[j]+Gas{-v,0,-v*A::oxygen,0});
        }
    });
    return sum+exported+generated*(-1);
}
save::Bytes RegionalAir::save() const {
    // Stream directly in AIR2 key order. No flat geometry or face copy.
    A a(width,height,A::Resolution::multiscale);
    a.fires=fires;a.ticks=ticks;a.wind=wind;a.generated=generated;a.exported=exported;
    records::Writer w;
    a.checkpointHeader(w);
    w.put(unsigned(pages.size()));
    pages.each([&](Key k,const Page &p){w.put(k*2+p.flags.coarse);});
    pages.each([&](Key,const Page &p){
        for(auto b:p.shape->blocks) {
            w.put(b.count);
            for(int j=b.start;j<b.start+b.count;++j) {
                auto g=(*p.gas)[j];
                for(double v:{g.air,g.joules,g.oxygen,g.smoke}) w.real(v);
            }
        }
    });
    pages.each([&](Key,const Page &p){for(auto rate:*p.rates) w.real(rate);});
    return a.checkpointFile(w);
}
RegionalAir RegionalAir::load(records::View data) {
    auto a=A::load(data);
    check(a.multiscale() && a.sheets.empty());
    RegionalAir result(a.width,a.height);
    result.ticks=a.ticks;result.fires=a.fires;result.wind=a.wind;
    result.generated=a.generated;result.exported=a.exported;result.heat=a.heat;
    std::vector<PageStore<Page>::Edit> edits;
    std::vector<Key> keys;
    for(auto &src:a.pages) {
        auto p=std::make_shared<Page>();
        p->flags=src;
        p->flags.first=p->flags.count=p->flags.faceBegin=p->flags.faceEnd=0;
        p->flags.topology=0;
        Mask fine=0;
        for(int j=0;j<src.count;++j) if(a.blocks[src.first+j].count==8) fine|=Mask{1}<<j;
        p->shape=shape(a.support(src.key),src.coarse?2:1,fine);
        result.resident+=src.count*(src.coarse?8:1);
        auto gas=std::make_shared<Contents>();
        gas->reserve(p->shape->cells.size());
        int start=a.blocks[src.first].start;
        for(size_t j=0;j<p->shape->cells.size();++j) {
            auto &c=a.cells[start+j];
            auto g=c.gas;
            g.smoke=a.read(c).smoke*volume(c.size);
            gas->push_back(g);
        }
        p->gas=gas;
        keys.push_back(src.key);
        edits.push_back({Key(src.key),p});
    }
    result.pages.publish(edits);
    result.connect(keys);
    edits.clear();
    std::vector<SummaryChange> ignored;
    for(auto &src:a.pages) {
        auto p=std::make_shared<Page>(*result.pages.find(src.key));
        ignored.clear();
        result.classify(*p,ignored);
        check(int(p->graph->faces.size())==src.faceEnd-src.faceBegin);
        auto rates=std::make_shared<Rates>();
        for(int j=src.faceBegin;j<src.faceEnd;++j) rates->push_back(a.links[j].rate);
        p->flow=std::any_of(rates->begin(),rates->end(),[](double v){return v!=0;});
        p->rates=rates;
        edits.push_back({Key(src.key),p});
    }
    result.pages.publish(edits);
    result.work={};
    return result;
}
} // namespace spatial
