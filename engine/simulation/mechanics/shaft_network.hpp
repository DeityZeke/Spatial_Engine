#pragma once
#include "gears.hpp"
#include <numbers>

namespace spatial::mechanics {
// M4a. Parallel shafts with one coplanar, axially sliding spur gear apiece.
// Input order fixes the local index and reduction order. IDs survive slides.
struct SpurStation {
    DomainId id{};
    double x{},y{};
    unsigned teeth{};
    double phase{};
    Inputs input{};
};
struct ShaftReading {
    double angle{},speed{},inertia{};
    double kinetic() const { return .5*inertia*speed*speed; }
};
struct ShaftBalance {
    double supplied{},returned{},useful{},brake{},bearing{};
    double residual(double kinetic) const {return supplied-returned-useful-brake-bearing-kinetic;}
};

class ShaftNetwork {
    static constexpr double pi=std::numbers::pi;
    static void require(bool ok) {
        if(!ok) throw std::invalid_argument("invalid supported spur network");
    }
    struct Hub {
        double inertia;
        std::vector<unsigned> neighbours;
    };
    // Shared mounting geometry only. An edge is a possible mesh. A real
    // constraint also requires both gears in the same plane and in phase.
    struct Layout {
        std::vector<Hub> hubs;
    };
    struct Axis {
        unsigned group;
        double ratio;
    };
    struct Group {
        double inertia{};
        Inputs input{};
        double opposed{}; // reflected drive magnitude cancelled by other drives
        double angle{},speed{},travel{};
    };
    std::shared_ptr<const Layout> layout;
    std::vector<SpurStation> station;
    std::vector<Axis> axes;
    std::vector<Group> groups,trial;
    std::vector<bool> raised;
    std::vector<double> settled;
    double clock{};
    ShaftBalance work{};
    unsigned meshes{};

    std::shared_ptr<const Layout> qualify() const {
        require(!station.empty() && station.size()<=1024);
        auto p=std::make_shared<Layout>();
        p->hubs.reserve(station.size());
        for(unsigned i=0;i<station.size();++i) {
            auto &s=station[i];
            require(s.id && std::isfinite(s.x) && std::isfinite(s.y) && std::isfinite(s.phase));
            auto g=gear(s);
            p->hubs.push_back({gearProfile(g,.09).rotor.inertia,{}});
            for(unsigned j=0;j<i;++j) {
                auto &t=station[j];
                require(t.id!=s.id);
                auto b=gear(t);
                auto d=std::hypot(s.x-t.x,s.y-t.y);
                if(d>g.tip()+b.tip()) continue;
                require(std::abs(d-g.pitchRadius()-b.pitchRadius())<1e-9);
                p->hubs[i].neighbours.push_back(j);
                p->hubs[j].neighbours.push_back(i);
            }
        }
        return p;
    }
    void reflect() {
        for(auto &g:groups) {g.input={}; g.opposed=0;}
        for(unsigned i=0;i<size();++i) {
            auto [n,r]=axes[i];
            auto &g=groups[n];
            auto &u=station[i].input;
            (void)torques(u,0);
            double k=std::abs(r);
            g.input.drive+=r*u.drive;
            g.opposed+=std::abs(r*u.drive);
            g.input.load+=k*u.load;
            g.input.brake+=k*u.brake;
            g.input.dry+=k*u.dry;
            g.input.viscous+=r*r*u.viscous;
        }
        for(auto &g:groups) {
            require(std::isfinite(g.opposed));
            g.opposed=std::max(0.,(g.opposed-std::abs(g.input.drive))*.5);
            (void)torques(g.input,0);
        }
    }
    // Rebuild only at a topology edit. Traversal labels each axis once,
    // checks closure at revisited axes, and keeps inertia out of edge sums.
    void reduce() {
        groups.clear();
        settled.resize(size());
        axes.assign(size(),{size(),0});
        meshes=0;
        std::vector<unsigned> queue;
        for(unsigned root=0;root<size();++root) {
            if(axes[root].ratio) continue;
            auto n=unsigned(groups.size());
            groups.emplace_back();
            axes[root]={n,1};
            queue.assign(1,root);
            for(size_t next=0;next<queue.size();++next) {
                unsigned i=queue[next];
                auto &hub=layout->hubs[i];
                auto &a=station[i];
                double r=axes[i].ratio;
                groups[n].inertia+=r*r*hub.inertia;
                for(unsigned j:hub.neighbours) {
                    if(raised[i]!=raised[j]) continue;
                    auto &b=station[j];
                    if(i<j) {
                        ++meshes;
                        double phi=std::atan2(b.y-a.y,b.x-a.x);
                        double phase=a.teeth*(a.phase-phi)+b.teeth*(b.phase-phi-pi);
                        require(std::abs(std::remainder(phase-pi,2*pi))<1e-7);
                    }
                    double ratio=-std::copysign(double(station[root].teeth)/b.teeth,r);
                    if(axes[j].ratio) {
                        require(axes[j].group==n && axes[j].ratio==ratio);
                    } else {
                        axes[j]={n,ratio};
                        queue.push_back(j);
                    }
                }
            }
        }
        trial.resize(groups.size());
        reflect();
    }

public:
    // Bounded material and mount fixture. The same involute outline,
    // windows and axle supply inertia in the two-axis reference.
    static Gear gear(const SpurStation &s) {
        Mount m{s.id,{},1,1,1,.025,7870,{{{2,-.39,.07},{3,.39,.07}}}};
        m.frame.origin={s.x,s.y,0};
        return {m,4,1,s.teeth,.025,0,.04,7870};
    }
    explicit ShaftNetwork(std::vector<SpurStation> s):station(std::move(s)),raised(station.size()) {
        layout=qualify();
        reduce();
    }
    unsigned size() const {return unsigned(station.size());}
    unsigned components() const {return unsigned(groups.size());}
    unsigned contacts() const {return meshes;}
    DomainId id(unsigned i) const {require(i<size());return station[i].id;}
    double seconds() const {return clock;}
    ShaftBalance ledger() const {return work;}
    double delivered(unsigned i) const {
        require(i<size());
        auto [g,r]=axes[i];
        return settled[i]+groups[g].travel*std::abs(r)*station[i].input.load;
    }
    ShaftReading read(unsigned i) const {
        require(i<size());
        auto [g,r]=axes[i];
        return {station[i].phase+r*groups[g].angle,r*groups[g].speed,layout->hubs[i].inertia};
    }
    // Total incident mesh torque on this axle. A held component has an
    // indeterminate split between the various available static reactions.
    std::optional<double> meshTorque(unsigned i) const {
        auto p=read(i);
        auto [n,r]=axes[i];
        auto &g=groups[n];
        double alpha=r*torques(g.input,g.speed).net/g.inertia;
        auto u=station[i].input;
        if(!p.speed) {
            if(!alpha) return std::nullopt;
            u.viscous=0;
        }
        return p.inertia*alpha-torques(u,p.speed?p.speed:alpha).net;
    }
    double kinetic() const {
        double sum=0;
        for(auto &g:groups) sum+=.5*g.inertia*g.speed*g.speed;
        return sum;
    }
    void controls(std::span<const Inputs> inputs) {
        require(inputs.size()==size());
        auto next=*this;
        for(unsigned i=0;i<size();++i) {
            next.settled[i]=delivered(i);
            next.station[i].input=inputs[i];
        }
        for(auto &g:next.groups) g.travel=0;
        next.reflect();
        *this=std::move(next);
    }
    // Withdraw one gear by 90 mm or return it. No inelastic capture.
    // A new mesh must already be synchronized and aligned.
    void slide(unsigned i,bool out) {
        require(i<size());
        if(raised[i]==out) return;
        auto next=*this;
        for(unsigned j=0;j<size();++j) {
            next.station[j].phase=read(j).angle;
            next.settled[j]=delivered(j);
        }
        next.raised[i]=out;
        next.reduce();
        // Reverse order leaves the smallest index (component root) last.
        for(unsigned j=size();j-->0;) {
            auto [g,r]=next.axes[j];
            next.groups[g].speed=read(j).speed/r;
        }
        for(unsigned j=0;j<size();++j)
            require(std::abs(next.read(j).speed-read(j).speed)<1e-10);
        *this=std::move(next);
    }
    void advance(double dt) {
        require(dt>0 && std::isfinite(clock+dt) && clock+dt>clock);
        auto w=work;
        for(unsigned i=0;i<components();++i) {
            auto &g=groups[i];
            auto m=evolve({0,0,g.speed},g.inertia,g.input,dt);
            // Opposed drives exchange equal work even at zero net drive.
            // A velocity reversal needs path length, not signed travel.
            double travel=std::abs(m.radians);
            if(g.speed*m.omega<0) travel=(m.supplied+m.returned)/std::abs(g.input.drive);
            w.supplied+=m.supplied+g.opposed*travel;
            w.returned+=m.returned+g.opposed*travel;
            w.useful+=m.useful;
            w.brake+=m.brakeHeat;
            w.bearing+=m.bearingHeat;
            trial[i]=g;
            trial[i].angle+=m.radians;
            trial[i].travel+=travel;
            trial[i].speed=m.omega;
            require(std::isfinite(trial[i].angle) && std::isfinite(trial[i].travel));
        }
        require(std::isfinite(w.supplied+w.returned+w.useful+w.brake+w.bearing));
        groups.swap(trial);
        work=w;
        clock+=dt;
    }
    save::Bytes checkpoint() const {
        records::Writer w;
        w.put(0x314e4853); // SHN1
        w.put(size());
        for(unsigned i=0;i<size();++i) {
            auto &s=station[i];
            w.wide(s.id);
            w.real(s.x);w.real(s.y);w.put(s.teeth);w.real(s.phase);
            auto &u=s.input;
            for(double x:{u.drive,u.brake,u.load,u.dry,u.viscous}) w.real(x);
            w.put(raised[i]);
            w.real(settled[i]);
        }
        for(auto &g:groups) {w.real(g.angle);w.real(g.speed);w.real(g.travel);}
        for(double x:{clock,work.supplied,work.returned,work.useful,work.brake,work.bearing}) w.real(x);
        w.put(records::checksum(w.data));
        return std::move(w.data);
    }
    static ShaftNetwork restore(records::View data) {
        require(data.size()>=4 && records::Reader{data.last(4)}.get()==records::checksum(data.first(data.size()-4)));
        records::Reader r{data.first(data.size()-4)};
        require(r.get()==0x314e4853);
        auto count=r.get();
        require(count && count<=1024);
        std::vector<SpurStation> s(count);
        std::vector<bool> mask(count);
        std::vector<double> settledLoad(count);
        for(unsigned i=0;i<count;++i) {
            auto &a=s[i];
            a={r.wide(),r.real(),r.real(),r.get(),r.real(),{r.real(),r.real(),r.real(),r.real(),r.real()}};
            auto plane=r.get();
            require(plane<=1);
            mask[i]=bool(plane);
            settledLoad[i]=r.real();
            require(settledLoad[i]>=0);
        }
        ShaftNetwork n(std::move(s),std::move(mask));
        n.settled=std::move(settledLoad);
        for(auto &g:n.groups) {
            g.angle=r.real();g.speed=r.real();g.travel=r.real();
            require(g.travel>=0);
        }
        n.clock=r.real();
        n.work={r.real(),r.real(),r.real(),r.real(),r.real()};
        for(double x:{n.clock,n.work.supplied,n.work.returned,n.work.useful,n.work.brake,n.work.bearing})
            require(x>=0);
        require(r.rest.empty() && std::abs(n.work.residual(n.kinetic()))<1e-8*(1+n.work.supplied));
        double exported=0;
        for(unsigned i=0;i<count;++i) exported+=n.delivered(i);
        require(std::abs(exported-n.work.useful)<1e-8*(1+n.work.useful));
        return n;
    }
private:
    ShaftNetwork(std::vector<SpurStation> s,std::vector<bool> mask):station(std::move(s)),raised(std::move(mask)) {
        layout=qualify();
        reduce();
    }
};
} // namespace spatial::mechanics
