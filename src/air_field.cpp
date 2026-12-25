#include "air_field.hpp"


namespace spatial {
namespace {
void check(bool ok) { if(!ok) throw std::invalid_argument("Invalid air field"); }
constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr Box slab{{0,0,-1./32},{1,1,1./32}};
constexpr ThermalMaterial timber{slab,600,1600,.15,AirField::ambient};
MaterialAssembly make(size_t i) {
    MaterialAssembly m(SolidGeometry::boxes,100+i,{}, {timber},AirField::ambient);
    m.layers(2,1./128);
    return m;
}
const ThermalStencil &stencil() {
    static const ThermalStencil s(make(0).solid().body);
    return s;
}
// Geometry support is deliberately narrow. Reject partial faces rather
// than classifying them by a point sample and allowing a leak.
Rigid placement(Box b,int w,int h) {
    for(int axis=0;axis<3;++axis) {
        Vec p=b.lo+axes[axis]*(1./32);
        if(b.hi!=p+Vec{1,1,1}-axes[axis]*(31./32)) continue;
        for(int j=0;j<3;++j)
            check(std::floor(p[j])==p[j] && p[j]>=(axis==j) && p[j]<(j==1?h:w));
        return {p,axes[(axis+1)%3],axes[(axis+2)%3],axes[axis]};
    }
    throw std::invalid_argument("Unsupported barrier");
}
double volume(double h) {return h*h*h;}
bool physical(Gas g) {
    return g.air>0 && g.oxygen>=0 && g.oxygen<=g.air && g.smoke>=0 &&
           std::isfinite(g.air+std::abs(g.joules)+g.smoke) &&
           g.joules>=-285.15*AirField::capacity*g.air;
}
}
AirField::AirField(int w,int h,Resolution mode):width(w),height(h),resolution(mode) {
    check(w>=2 && h>=2 && w<=24 && h<=24 && mode<=Resolution::coarse);
    for(int y=0;y<h;++y) for(int z=0;z<w;++z) for(int x=0;x<w;++x) {
        int i=int(cells.size());
        blocks.push_back({i,1});
        cells.push_back({{x+.5,y+.5,z+.5},1,{1,0,oxygen,0},i});
        smoke.push_back({0,1});
    }
    if(mode==Resolution::fine) adapt();
    else rebuild();
}
int AirField::index(Vec p) const {
    check(p.x>=0 && p.y>=0 && p.z>=0 && p.x<width && p.y<height && p.z<width);
    auto b=blocks[block(int(p.x),int(p.y),int(p.z))];
    return b.start+(b.count==1 ? 0 : (int(2*p.x)&1)+2*(int(2*p.y)&1)+4*(int(2*p.z)&1));
}
FieldReading AirField::read(const Leaf &c) const {
    auto g=c.gas;
    auto s=smoke[c.tracer];
    return {ambient+g.joules/(capacity*g.air),g.oxygen/g.air,s.amount/s.volume,g.air/volume(c.size)};
}
FieldReading AirField::at(Vec p) const {return read(cells[index(p)]);}
void AirField::layout(std::span<const std::optional<Box>> shapes) {
    check(shapes.size()<=96 && shapes.size()>=sheets.size());
    auto next=*this;
    for(size_t i=0;i<shapes.size();++i) {
        if(i>=next.sheets.size()) next.sheets.push_back({make(i),{},{}});
        auto &sheet=next.sheets[i];
        if(shapes[i] && shapes[i]!=sheet.shape)
            sheet.owner.place(100+i,placement(*shapes[i],width,height));
        sheet.shape=shapes[i];
    }
    next.rebuild();
    *this=std::move(next);
}
void AirField::rebuild() {
    links.clear();
    std::vector<int> walls(3*blocks.size(),-1);
    for(size_t i=0;i<sheets.size();++i) {
        auto &s=sheets[i];
        s.contacts.clear();
        if(!s.shape) continue;
        auto pose=placement(*s.shape,width,height);
        auto p=pose.origin;
        int axis=pose.z.x?0:pose.z.y?1:2;
        int &slot=walls[3*block(int(p.x),int(p.y),int(p.z))+axis];
        check(slot==-1);
        slot=int(i);
    }
    for(int i=0;i<int(cells.size());++i) {
        auto &c=cells[i];
        for(int d=0;d<3;++d) {
            if(c.centre[d]==c.size*.5 && d!=1)
                links.push_back({i,-1,d,-c.size*c.size,c.size*.5,0});
            Vec plane=c.centre+axes[d]*(c.size*.5);
            if(plane[d]==(d==1?height:width)) {
                links.push_back({i,-1,d,c.size*c.size,c.size*.5,0});
                continue;
            }
            int wall=std::floor(plane[d])==plane[d] ?
                walls[3*block(int(plane.x),int(plane.y),int(plane.z))+d] : -1;
            auto pair=[&](int j,double area) {
                if(wall<0) links.push_back({i,j,d,area,.5*(c.size+cells[j].size),0});
                else {
                    auto &film=sheets[wall].contacts;
                    film.push_back({i,false,area});
                    film.push_back({j,true,area});
                }
            };
            int j=index(plane);
            if(c.size<=cells[j].size) pair(j,c.size*c.size);
            else for(double a:{-.25,.25}) for(double b:{-.25,.25})
                pair(index(plane+axes[(d+1)%3]*a+axes[(d+2)%3]*b),.25);
        }
    }
}
void AirField::condense() {
    // Each block has one smoke record or one per flow leaf. Unequal
    // concentrations may merge within tolerance. Keep every tracer unit.
    smoke.clear();
    for(auto b:blocks) {
        double sum=0,lo=1e100,hi=0;
        for(int i=b.start;i<b.start+b.count;++i) {
            double q=cells[i].gas.smoke;
            sum+=q; lo=std::min(lo,q); hi=std::max(hi,q);
        }
        bool merge=b.count==1 || (resolution!=Resolution::fine && (hi-lo)*b.count<1e-6);
        int first=int(smoke.size());
        if(merge) smoke.push_back({lo==hi?lo*b.count:sum,1});
        for(int i=b.start;i<b.start+b.count;++i) {
            auto &c=cells[i];
            c.tracer=merge?first:int(smoke.size());
            if(!merge) smoke.push_back({c.gas.smoke,volume(c.size)});
            c.gas.smoke=0;
        }
    }
}
void AirField::adapt() {
    if(resolution==Resolution::coarse) return;
    std::vector<unsigned char> wanted(blocks.size(),resolution==Resolution::fine);
    auto mark=[&](Vec p) {wanted[block(int(p.x),int(p.y),int(p.z))]=1;};
    for(auto &s:sheets) for(auto a:s.contacts) mark(cells[a.cell].centre);
    for(auto &f:fires) if(f.on && f.fuel) mark(cells[index(f.position)].centre);
    for(auto &c:cells) {
        auto a=read(c);
        // Refine at a strong perturbation. Require a substantially quieter
        // state before recovering an aggregate.
        double k=c.size==1?1:.18;
        if(std::abs(a.degrees-ambient)>k*1.5 || a.smoke>k*.0006 ||
           std::abs(a.oxygen-oxygen)>k*.001 || std::abs(a.density-1)>k*.035)
            mark(c.centre);
    }
    bool changed=false;
    for(size_t i=0;i<blocks.size();++i) changed|=(blocks[i].count==8)!=bool(wanted[i]);
    if(!changed) return;
    std::vector<Leaf> next;
    for(size_t i=0;i<blocks.size();++i) {
        auto b=blocks[i];
        int n=wanted[i]?8:1;
        blocks[i]={int(next.size()),n};
        Gas total{};
        for(int j=b.start;j<b.start+b.count;++j) {
            auto c=cells[j];
            c.gas.smoke=read(c).smoke*volume(c.size);
            if(b.count==n) next.push_back(c);
            total=total+c.gas;
        }
        if(b.count==n) continue;
        if(n==1) {
            ++merges;
            next.push_back({cells[b.start].centre+Vec{.25,.25,.25},1,total});
        } else {
            ++refinements;
            for(int j=0;j<8;++j) {
                Vec dp{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
                next.push_back({cells[b.start].centre+dp,.5,total*.125});
            }
        }
    }
    cells=std::move(next);
    condense();
    rebuild();
}
void AirField::step() {
    check(std::abs(wind)<=1 && fires.size()<=64);
    for(auto &f:fires) {
        index(f.position);
        planBurn(f.model,oxygen,f.on,f.fuel,dt);
    }
    if(ticks%10==0 && resolution==Resolution::adaptive) {
        auto trial=*this;
        trial.adapt();
        trial.transport();
        *this=std::move(trial);
    } else transport();
}
void AirField::transport() {
    struct State {
        Gas old{},next{};
        double density{},temp{},diagonal{},rhs{},acc{};
    };
    std::vector<State> s(cells.size()+1);
    int sky=int(cells.size());
    s[sky].density=1;
    s[sky].temp=ambient;
    s[sky].old={1,0,oxygen,0};
    for(int i=0;i<sky;++i) {
        auto &c=cells[i];
        auto a=read(c);
        auto &u=s[i];
        u.old=u.next=c.gas;
        u.old.smoke=u.next.smoke=a.smoke*volume(c.size);
        u.temp=a.degrees;
        u.density=a.density;
        u.diagonal=volume(c.size)/dt;
        u.rhs=u.old.air/dt;
    }
    // Linear drag and a soft pressure law. Predict end density with
    // damped Jacobi sweeps, then move actual inventory once per face.
    constexpr double diffusivity=6;
    std::vector<double> rates;
    rates.reserve(links.size());
    for(auto &e:links) {
        int b=e.b<0?sky:e.b;
        double t=.5*(s[e.a].temp+s[b].temp)-ambient;
        double drive=e.axis==1 ? 1.6*t/(50+std::abs(t)) : e.axis==0?wind:0;
        double q=drive*e.area;
        rates.push_back(q);
        double k=diffusivity*std::abs(e.area)/e.distance;
        s[e.a].diagonal+=k; s[b].diagonal+=k;
        s[e.a].rhs-=q; s[b].rhs+=q;
    }
    for(int it=0;it<8;++it) {
        for(auto &e:links) {
            int b=e.b<0?sky:e.b;
            double k=diffusivity*std::abs(e.area)/e.distance;
            s[e.a].acc+=k*s[b].density;
            s[b].acc+=k*s[e.a].density;
        }
        for(int i=0;i<sky;++i) {
            auto &u=s[i];
            u.density+=.85*((u.rhs+u.acc)/u.diagonal-u.density);
            u.acc=0;
        }
    }
    std::vector<double> outgoing(s.size());
    for(size_t i=0;i<links.size();++i) {
        auto &e=links[i];
        int b=e.b<0?sky:e.b;
        double k=diffusivity*std::abs(e.area)/e.distance;
        rates[i]+=k*(s[e.a].density-s[b].density);
        outgoing[rates[i]>0?e.a:b]+=std::abs(rates[i]);
    }
    for(size_t i=0;i<links.size();++i) {
        auto &e=links[i];
        int b=e.b<0?sky:e.b;
        int donor=rates[i]>0?e.a:b;
        auto gas=s[donor].old;
        if(donor!=sky && outgoing[donor]*dt>.55*gas.air)
            rates[i]*=.55*gas.air/(outgoing[donor]*dt);
        Gas exchange=gas*(rates[i]*dt/gas.air);
        // Symmetric mixing and extra conduction. Limit simultaneous
        // withdrawals even from a cell surrounded by smaller neighbours.
        auto aGas=s[e.a].old,bGas=s[b].old;
        double mix=std::min(.04*std::abs(e.area)*dt/e.distance,
                            .018*std::min(aGas.air,bGas.air)*std::abs(e.area));
        auto gradient=aGas*(1/aGas.air)+bGas*(-1/bGas.air);
        exchange=exchange+gradient*mix;
        exchange.joules+=gradient.joules*mix*.5;
        s[e.a].next=s[e.a].next+exchange*(-1);
        s[b].next=s[b].next+exchange;
    }
    std::vector<MaterialAssembly> staged;
    staged.reserve(sheets.size());
    for(auto &sheet:sheets) if(sheet.shape) {
        auto &m=staged.emplace_back(sheet.owner);
        std::vector<Film> films;
        for(auto face:sheet.contacts)
            films.push_back({face.positive?2u:0u,face.area/(1./8+1./(256*timber.conductivity)),s[face.cell].temp});
        auto q=m.exchange(m.highWater(),stencil(),films,dt);
        for(size_t i=0;i<q.size();++i) s[sheet.contacts[i].cell].next.joules+=q[i];
    }
    Gas supplied=generated;
    auto sources=fires;
    for(auto &f:sources) {
        auto &u=s[index(f.position)];
        auto fire=planBurn(f.model,u.old.oxygen/u.old.air,f.on,f.fuel,dt,.95*u.next.oxygen/dt);
        f.fuel=fire.remainingJ;
        Gas products{0,dt*fire.rate.watts,-dt*fire.rate.oxygenRate,dt*fire.rate.smokeRate};
        u.next=u.next+products;
        supplied=supplied+products;
    }
    for(int i=0;i<sky;++i) check(physical(s[i].next));
    smoke.reserve(cells.size());
    size_t j=0;
    for(auto &sheet:sheets) if(sheet.shape) sheet.owner=std::move(staged[j++]);
    for(int i=0;i<sky;++i) cells[i].gas=s[i].next;
    for(size_t i=0;i<links.size();++i) links[i].rate=rates[i];
    condense();
    fires=std::move(sources);
    generated=supplied;
    exported=exported+s[sky].next;
    ++ticks;
}
Gas AirField::inventory() const {
    Gas sum{};
    for(auto &c:cells) sum=sum+c.gas;
    for(auto &s:smoke) sum.smoke+=s.amount;
    for(auto &s:sheets) sum.joules+=s.owner.budget().stored;
    return sum;
}
Gas AirField::residual() const {
    double v=double(width)*height*width;
    return inventory()+exported+generated*(-1)+Gas{-v,0,-v*oxygen,0};
}
double AirField::flow(int axis,Box aperture) const {
    check(axis>=0 && axis<3);
    double q=0;
    for(auto &e:links) if(e.axis==axis && e.b>=0) {
        auto &a=cells[e.a],&b=cells[e.b];
        auto p=a.size<=b.size?a.centre+axes[axis]*(a.size*.5):b.centre-axes[axis]*(b.size*.5);
        if(aperture.contains(p)) q+=e.rate;
    }
    return q;
}
size_t AirField::bytes() const {
    size_t n=sizeof(*this)+cells.capacity()*sizeof(Leaf)+blocks.capacity()*sizeof(Block)+
        links.capacity()*sizeof(Flux)+smoke.capacity()*sizeof(Tracer)+sheets.capacity()*sizeof(Sheet)
        +fires.capacity()*sizeof(Burner);
    for(auto &s:sheets) n+=s.contacts.capacity()*sizeof(Contact)+s.owner.solid().body.storageBytes();
    return n;
}
save::Bytes AirField::save() const {
    records::Writer w;
    auto gas=[&](Gas g){for(double v:{g.air,g.joules,g.oxygen,g.smoke}) w.real(v);};
    w.put(width);w.put(height);w.put(unsigned(resolution));w.wide(ticks);w.real(wind);
    gas(exported); gas(generated);
    w.put(unsigned(fires.size()));
    for(auto &f:fires) {
        w.vec(f.position);
        auto m=f.model;
        for(double v:{m.cutoff,m.full,m.watts,m.smokeRate,m.oxygenRate,f.fuel}) w.real(v);
        w.put(f.on);
    }
    w.put(unsigned(sheets.size()));
    for(auto &s:sheets) {
        w.put(bool(s.shape));
        if(s.shape) w.box(*s.shape);
        auto data=MaterialCheckpoint{s.owner,0,{}}.encode();
        w.put(unsigned(data.size()));
        w.data.insert(w.data.end(),data.begin(),data.end());
    }
    for(auto b:blocks) {
        w.put(b.count);
        for(int i=b.start;i<b.start+b.count;++i) {
            auto g=cells[i].gas;
            g.smoke=read(cells[i]).smoke*volume(cells[i].size);
            gas(g);
        }
    }
    for(auto &e:links) w.real(e.rate);
    check(w.data.size()+8<=save::maxBytes);
    records::Writer file;
    file.put(0x01524941);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
AirField AirField::load(records::View data) {
    records::Reader r{data};
    check(data.size()<=save::maxBytes && r.get()==0x01524941);
    auto hash=r.get();
    check(hash==records::checksum(r.rest));
    auto gas=[&] {return Gas{r.real(),r.real(),r.real(),r.real()};};
    int w=int(r.get()),h=int(r.get());
    auto mode=Resolution(r.get());
    AirField a(w,h,mode);
    a.ticks=r.wide();a.wind=r.real();check(std::abs(a.wind)<=1);
    a.exported=gas(); a.generated=gas();
    unsigned count=r.get();
    check(count<=64);
    for(unsigned i=0;i<count;++i) {
        Burner f{r.vec(),{r.real(),r.real(),r.real(),r.real(),r.real()},r.real(),bool(r.get())};
        a.index(f.position);
        planBurn(f.model,oxygen,f.on,f.fuel,dt);
        a.fires.push_back(f);
    }
    count=r.get();
    check(count<=96);
    for(unsigned i=0;i<count;++i) {
        std::optional<Box> box;
        if(r.get()) box=r.box();
        auto m=MaterialCheckpoint::decode(r.take(r.get())).material;
        auto defs=m.definitions();
        check(m.highWater()==100+i && m.pieces().empty() && defs.size()==1 &&
            defs[0].support==slab && defs[0].conductivity==timber.conductivity &&
            defs[0].initial==ambient && defs[0].density==timber.density &&
            defs[0].specificHeat==timber.specificHeat && defs[0].phase==timber.phase &&
            m.solid().body.referenceC()==ambient && stencil().matches(m.solid().body));
        if(box) {
            auto p=placement(*box,w,h),q=m.solid().body.pose();
            check(p.origin==q.origin && p.x==q.x && p.y==q.y && p.z==q.z);
        }
        a.sheets.push_back({std::move(m),box,{}});
    }
    a.cells.clear();
    int i=0;
    for(int y=0;y<h;++y) for(int z=0;z<w;++z) for(int x=0;x<w;++x) {
        int n=int(r.get());
        check((n==1 && mode!=Resolution::fine)||(n==8 && mode!=Resolution::coarse));
        a.blocks[i++]={int(a.cells.size()),n};
        for(int j=0;j<n;++j) {
            Vec p{x+.5,y+.5,z+.5};
            if(n==8) p=p+Vec{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
            auto g=gas();check(physical(g));
            a.cells.push_back({p,n==8?.5:1.,g});
        }
    }
    a.condense();
    a.rebuild();
    for(auto &e:a.links) e.rate=r.real();
    auto b=a.residual();
    check(r.rest.empty() && std::abs(b.air)<1e-6 && std::abs(b.oxygen)<1e-6 &&
        std::abs(b.smoke)<1e-6 && std::abs(b.joules)<.01);
    return a;
}
} // namespace spatial
