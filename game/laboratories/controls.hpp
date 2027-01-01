#pragma once
#include "stations.hpp"
#include "combustion_air.hpp"
#include "mechanical_lab.hpp"
#include "observation.hpp"
#include "reach.hpp"
#include "rigid_body.hpp"
#include "twin_pools.hpp"
#include <algorithm>
#include <cstdio>
#include <numbers>
#include <variant>

namespace clearing::shared {
namespace controls {
using namespace spatial;
using records::valid;
using Values=std::array<double,8>;

// Two independent experiments with the same material pair. No collision
// between the planar support trial and the isolated free-flight pair.
struct Collision {
    static mechanics::Body3 ball(unsigned id,Vec centre,Vec velocity) {
        constexpr double radius=.125;
        return {id,1,mechanics::Solid::ball,{radius,0,0},
                .75/(std::numbers::pi*radius*radius*radius),{centre},velocity};
    }
    mechanics::Body3 drop=ball(1,{0,1.125,0},{1,0,0});
    mechanics::Body3 left=ball(2,{-.8,0,.09},{1,0,0}),right=ball(3,{.8,0,0},{-1,0,0});
    mechanics::ContactLaw law{.55,.4,.3};
    double dissipated{},pairImpulse{};
    bool key(int k) {
        if(k=='V')law.bounce=law.bounce?.0:.55;
        else {law.grip=law.grip?0.:.4;law.slide=law.grip?.3:0.;}
        return true;
    }
    void advance(unsigned) {
        auto support=drop.onPlane(World::step,{0,-9.81,0},{0,1,0},0,law);
        auto pair=mechanics::collideBalls(left,right,World::step,{},law);
        pairImpulse+=pair.normalImpulse;
        dissipated+=support.lossJ+support.captureJ+pair.lossJ;
    }
    Values sample() const {
        return {drop.pose.origin.y,drop.velocity.y,drop.omega().z,pairImpulse,dissipated,law.bounce,
                law.slide,length(left.omega())};
    }
};

struct TwinPools {
    Geology ground;
    TerrainWater water{ground,twins::site};
    unsigned cycles{},order{};
    TwinPools() {
        valid(water.edit(ground,ground.revision(),twins::landing,false));
        valid(water.transfer(0,6000) && water.edit(ground,ground.revision(),twins::mainCut,false));
        for(unsigned i=0;i<30;++i)water.advance();
    }
    bool key(int k) {
        const auto before=water.checkpoint(ground);
        order=unsigned(k=='K');
        auto north=water.unload(0),south=water.unload(1);
        valid(!water.ready());
        const auto &first=order?south:north;
        valid(water.reload(first) && !water.ready() && !water.reload(first));
        valid(water.reload(order?north:south) && water.ready());
        valid(before==water.checkpoint(ground));
        ++cycles;
        return true;
    }
    void advance(unsigned) {if(water.active())water.advance();}
    Values sample() const {
        auto m=water.balance();
        return {m.source,m.receiver,m.flight,m.supply,m.kgError,double(cycles),double(order),
                m.outlet+m.reach+m.lower+m.overflow+m.collected};
    }
};

struct Workshop {
    // One fixture definition, independent analytical shaft owners.
    std::vector<mechanics::Assembly> shafts;
    std::vector<unsigned> live;
    examples::Reach current;
    unsigned next{},bursts{},evaluations{};
    double time{},energy{};
    Workshop() {
        auto idle=MechanicalLab{}.body();
        idle.set(0,{});
        shafts.assign(64,idle);
    }
    bool key(int k) {
        if(k=='G')current.key('D');
        if(k=='B') {
            if(live.empty())return false;
            for(auto i:live)shafts[i].set(time,{0,20});
        }
        if(k=='V') {
            for(unsigned j=0;j<8;++j) {
                auto i=next++%unsigned(shafts.size());
                shafts[i].set(time,{4,0,1});
                if(std::find(live.begin(),live.end(),i)==live.end())live.push_back(i);
            }
            ++bursts;
        }
        return true;
    }
    void advance(unsigned step) {
        time=step*World::step;
        current.advance();
        energy=0;
        std::erase_if(live,[&](unsigned i) {
            auto &a=shafts[i];
            auto m=a.sample(time);
            ++evaluations;
            energy+=m.energy(a.properties().inertia);
            return !m.omega && !a.settings().drive;
        });
    }
    Values sample() const {
        return {double(live.size()),double(shafts.size()),double(bursts),double(evaluations),
                energy,current.water.discharge(18),current.water.m3(),double(current.closed())};
    }
};

struct Plumes {
    // Three independent, open 6 m high domains. Same source history, fuel
    // and interval. Long-range support uses sparse gas and deficit storage.
    std::vector<CombustionAir> sites;
    bool active=true;
    double wind{};
    Plumes() {
        for(int spacing:{1,6,384}) {
            int width=spacing==384?512:24;
            double x=(width-spacing)*.5+.25;
            auto &air=sites.emplace_back(width,6,Box{{},{double(width),6,double(width)}});
            for(int i=0;i<4;++i)air.light({x+spacing*(i%2),.25,x+spacing*(i/2)},1,4.5/3600.);
        }
    }
    bool key(int k) {
        if(k=='V') {
            active=!active;
            for(auto &site:sites)for(unsigned i=0;i<4;++i)site.enable(i,active);
        } else wind=wind>0?-1.:wind<0?0.:1.;
        return true;
    }
    void advance(unsigned step) {
        if(!(step%3))for(auto &site:sites)site.advance(wind);
    }
    Values sample() const {
        Values sample{};
        for(unsigned i=0;i<sites.size();++i) {
            sample[i]=sites[i].air().inventory().smoke*1000;
            sample[3+i]=double(sites[i].air().records());
        }
        sample[6]=double(active);sample[7]=wind;
        return sample;
    }
};

struct Reader {
    examples::Reach flume;
    using Row=std::array<double,examples::Reach::length>;
    std::array<Row,8> depth{};
    bool absent=true;
    Values measured{};
    bool key(int k) {
        if(k=='V')absent=!absent;
        else flume.key('D');
        return true;
    }
    void advance(unsigned tick) {
        flume.advance();
        auto &row=depth[(tick-1)%depth.size()];
        for(unsigned x=0;x<row.size();++x)row[x]=flume.water.depth(x);
        if(tick%depth.size())return;
        // A complete eight-frame delivery experiment, using actual flume
        // depths. Readers may copy observations but never feed the solver.
        namespace obs=examples::observation;
        obs::Sources sources;
        obs::Publisher publication(sources,obs::Mode::vector,2);
        obs::Stats stats;
        std::optional<obs::View> request=obs::View{{1,0},true};
        for(unsigned frame=0;frame<depth.size();++frame) {
            for(unsigned x=0;x<row.size();++x)
                sources.put({x+1,frame+1,x+.5,depth[frame][x],0.,1});
            std::array views{request,request};
            if(absent && frame>0 && frame+1<depth.size())views[1].reset();
            publication.publish(views,stats);
            for(unsigned i=0;i<2;++i)if(auto version=publication.pending(i))
                valid(publication.deliver(i,version,stats));
        }
        unsigned received=0;
        for(const auto &page:publication.pages(1))for(auto &entry:page) {
            valid(entry.id>0 && entry.id<=row.size() && entry.y==row[entry.id-1]);
            ++received;
        }
        valid(received==row.size());
        auto bytes=publication.storage();
        measured={double(received),double(stats.plans),double(stats.projected),double(stats.recoveries),
                  double(bytes.readers),double(bytes.prepared),double(bytes.history),double(absent)};
    }
    Values sample() const {
        auto result=measured;
        result[7]=double(absent);
        return result;
    }
};

struct Population {
    std::shared_ptr<const Domains> current,held;
    DomainWork work;
    unsigned count=128,changes=1;
    bool retain=false;
    void seed() {
        Scene s;
        s.items.push_back({1,Box{{0,0,0},{.5,.5,.5}},0});
        auto shape=std::make_shared<const Obstacles>(s);
        std::vector<Domain> placements;
        for(unsigned i=0;i<count;++i)placements.push_back({i+1,0,{{double(i),0,0}},shape});
        current=Domains::paged(1,placements);
        work={};
    }
    Population() {seed();}
    bool key(int k) {
        if(k=='X') {
            count=count==128?1024:128;
            seed();
        } else if(k=='V')changes=changes==1?16:1;
        else {
            retain=!retain;
            held=retain?current:nullptr;
        }
        return true;
    }
    void advance(unsigned tick) {
        std::vector<Domain> updates;
        for(unsigned n=0;n<changes;++n) {
            auto d=current->get(1+(tick*17+n)%count);
            d.local.origin.y=1-d.local.origin.y;
            updates.push_back(d);
        }
        current=current->updated(current->revision(),updates,{},&work);
    }
    Values sample() const {
        return {double(count),double(changes),double(current->obstacles().storageBytes()),
                double(work.rebuilt),double(work.reused),double(work.branches),
                double(held?held->obstacles().storageBytes():0),double(current->revision())};
    }
};
} // namespace controls

class Control {
    using Model=std::variant<controls::Collision,controls::TwinPools,controls::Workshop,
                             controls::Plumes,controls::Reader,controls::Population>;
    Model trial;
    static Model create(Trial t) {
        switch(t) {
        case Trial::plane:return controls::Collision{};
        case Trial::twins:return controls::TwinPools{};
        case Trial::workshop:return controls::Workshop{};
        case Trial::plumes:return controls::Plumes{};
        case Trial::observer:return controls::Reader{};
        case Trial::population:return controls::Population{};
        default:throw std::invalid_argument("unknown control");
        }
    }
public:
    explicit Control(Trial id):trial(create(id)) {}
    bool key(int k) {return std::visit([&](auto &m){return m.key(k);},trial);}
    void advance(unsigned tick) {std::visit([&](auto &m){m.advance(tick);},trial);}
    controls::Values sample() const {return std::visit([](auto &m){return m.sample();},trial);}
};
inline std::array<std::string,2> controlLines(Trial t,const controls::Values &v) {
    auto line=[](const char *fmt,auto...args) {
        char buf[96]{};
        std::snprintf(buf,sizeof(buf),fmt,args...);
        return std::string(buf);
    };
    auto &[a,b,c,d,e,f,g,h]=v;
    switch(t) {
    case Trial::plane:return {
        line("Drop %.2f m    vy %.3f m/s    spin %+.2f rad/s    e %.2f",a,b,c,f),
        line("Pair %.3f N s    spin %.3f rad/s    lost %.3f J    slide %.1f",d,h,e,g)};
    case Trial::twins:return {
        line("North %.2f    South %.2f    Flight %.2f    Other %.2f kg",a,b,c,h),
        line("Reserve %.2f kg    Error %.2g kg    %.0f reloads, %s first",d,e,f,g?"south":"north")};
    case Trial::workshop:return {
        line("%.0f / %.0f shafts live    %.0f bursts    %.0f samples    %.2f J",a,b,c,d,e),
        line("Gate %s    Current %+.3f m3/s    Water %.2f m3",h?"closed":"open",f,g)};
    case Trial::plumes:return {
        line("1 / 6 / 384 m spacing    Soot %.2f / %.2f / %.2f mg",a,b,c),
        line("Records %.0f / %.0f / %.0f    %s    Wind %.0f m/s",d,e,f,g?"Burning":"Off",h)};
    case Trial::observer:return {
        line("Rows %.0f    Plans %.0f    Projected %.0f    Recoveries %.0f",a,b,c,d),
        line("%s    Reader %.0f B    Prepared %.0f B    History %.0f B",h?"Gap":"Live",e,f,g)};
    case Trial::population:return {
        line("%.0f placements    %.0f edits    %.0f rebuilt    %.0f reused",a,b,d,e),
        line("Rev %.0f    Index %.0f B    Reader %.0f B    Branches %.0f",h,c,g,f)};
    default:throw std::invalid_argument("unknown control");
    }
}
}
