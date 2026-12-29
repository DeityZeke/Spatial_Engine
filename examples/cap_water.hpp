#pragma once
#include "sculpt.hpp"
#include "basin.hpp"
#include "spill.hpp"

// G2 control. The four G1 TerrainCaps bound one vented pool. A rectangular
// W1 basin shares the north edge (z = 1) and receives the actual discharge.
// No substitution for the geological survey or its advancing metre beds.
namespace sculpt {
class CapWater {
    using Liquid=spatial::Liquid;
    using Basin=spatial::SettledBasin;
    using U64=spatial::records::U64;
    static constexpr double rho=Basin::density;
    struct Curve {
        Dish dish;
        double sill,first,change,widthSlope;
        explicit Curve(bool cut):dish{cut},sill(dish.spill()) {
            // Certify the topology before using the single-notch law.
            // One central low point, all other perimeter edges sealed
            // through 1 m except the two meeting the cut at (0,1).
            valid(sill>0 && (cut?sill<1:sill==1));
            for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++)
                valid(dish.height(x,z)==(x?1:z<0?1:z>0?sill:0));
            // Only the centre lies at zero. The one optional lower rim
            // vertex is a simple knot. Below the knot every wet footprint
            // grows by similarity. Above it, each newly clipped triangle
            // contributes a multiple of the cube of height past the knot.
            // Coefficients come from the same eight physical facets.
            first=dish.below(sill)/(sill*sill*sill);
            change=cut?(dish.below(1)-first)/std::pow(1-sill,3):0.;
            widthSlope=0;
            if(cut)for(int x:{-1,1})widthSlope+=1./(dish.height(x,1)-sill);
        }
        double volume(double h,bool cache) const {
            if(!cache)return dish.below(h);
            double d=std::max(0.,h-sill);
            return first*h*h*h+change*d*d*d;
        }
    };
    Curve curve;
    Liquid source,total;
    Basin receiver;
    U64 revision{},tick{};
    bool cached;

    static spatial::Box bounds(double area) {
        valid(area>=1 && area<=8);
        return {{-1,0,1},{1,1,1+.5*area}};
    }
    double receiverArea() const {
        // Exactly one metre deep. Query geometry directly. Converting
        // through kg and back can round away one bit of the footprint.
        return receiver.volumeBelow(1);
    }
    CapWater(double area,Liquid pool,Liquid tail,bool cache,U64 rev)
        :curve(rev%2!=0),source(pool),total(pool),receiver({bounds(area)}),
         revision(rev),cached(cache) {
        total.add(tail);
        valid(pool.kg<=rho*curve.dish.below(1));
        receiver.pour(tail);
        valid(!tail.kg);
    }
    // Cap transfers at the first common surface. With one side dry
    // below the sill, the donor's spillable inventory is the tighter cap.
    double limit(double net) const {
        auto a=source.kg/rho,b=receiver.inventory().kg/rho;
        double area=receiverArea();
        net=std::clamp(net,-std::max(0.,b-area*curve.sill),
                            std::max(0.,a-volume(curve.sill)));
        auto crossed=[&](double x) {
            double tail=(b+x)/area;
            if(tail>1.)return true;
            double delta=a-x-volume(std::max(0.,tail));
            return net>0?delta<0:delta>0;
        };
        if(!crossed(net))return net;
        double lo=0,hi=net;
        for(int i=0;i<48;++i) {
            double mid=(lo+hi)*.5;
            if(crossed(mid))hi=mid;
            else lo=mid;
        }
        return lo;
    }
public:
    static constexpr double dt=spatial::SpillField::dt;
    static constexpr double gravity=spatial::SpillField::gravity;
    static constexpr double coefficient=.43;
    CapWater(double area,Liquid pool,Liquid tail={},bool cache=true)
        :CapWater(area,pool,tail,cache,0){}
    Liquid stock() const {return source;}
    Liquid tail() const {return receiver.inventory();}
    U64 generation() const {return revision;}
    double tailLevel() const {return receiver.level();}
    double sill() const {return curve.sill;}
    const Dish &bed() const {return curve.dish;}
    double cutM3() const {return bed().below(1)-Dish{}.below(1);}
    double volume(double h) const {
        valid(h>=0 && h<=1);
        return curve.volume(h,cached);
    }
    double level() const {
        if(!source.kg)return 0;
        // The common boundary admits over-crest head up to the uncut
        // perimeter. Dish::level is reserved for the isolated, static case.
        double lo=0,hi=1;
        for(int i=0;i<48;++i) {
            double mid=(lo+hi)*.5;
            if(volume(mid)*rho<source.kg)lo=mid;
            else hi=mid;
        }
        return hi;
    }
    std::optional<Basin::Sample> sample(Vec p) const {
        if(p.z>=1)return receiver.sample(p);
        if(!(p.x>=-1 && p.x<1 && p.z>=-1 && p.z<1 && p.y>=0 && p.y<1))return {};
        int x=p.x<0?-1:0,z=p.z<0?-1:0;
        if(p.y<bed().patch(x,z).elevation(p.x-x,p.z-z))return {};
        double depth=std::max(0.,level()-p.y);
        return Basin::Sample{depth,rho*gravity*depth};
    }
    // The removed wedge stays in stock until it can fit back without
    // exceeding the uncut rim. Editing changes capacity, never water mass.
    bool edit(U64 expected,bool cut) {
        if(revision!=expected || revision==UINT64_MAX || cut==bed().cut)return false;
        Curve next(cut);
        if(source.kg>rho*next.dish.below(1))return false;
        curve=next;
        ++revision;
        return true;
    }
    // Signed m³ accepted this tick, positive from shaped bed into W1.
    double advance() {
        valid(tick<UINT64_MAX);
        auto exchange=[&]() -> double {
            if(!bed().cut)return 0;
            double a=level(),b=tailLevel();
            double d=std::max(0.,std::min(a,b)-sill());
            double x=std::max(a,b)-sill()-d;
            if(x<=1e-12)return 0;
            // Width grows linearly from the V-shaped lip. Below the lower
            // surface pressure difference is constant. Integrate the free
            // portion above it weighted by sqrt(head at each strip / x).
            double opening=curve.widthSlope*(.5*d*d+2./3*d*x+4./15*x*x);
            double raw=spatial::hydraulicVolume(a>b?x:-x,0,coefficient*opening,gravity,dt);
            double net=limit(raw);
            if(std::abs(net)<1e-14)return 0;
            if(net>0) {
                auto staged=source;
                auto moved=staged.take(net*rho);
                receiver.pour(moved);
                // Any amount declined by W1 is still ours.
                staged.add(moved);
                source=staged;
                return net-moved.kg/rho;
            }
            receiver.drain(-net*rho,source);
            return net;
        };
        double net=exchange();
        ++tick;
        return net;
    }
    size_t storageBytes() const {return sizeof(*this)-sizeof(receiver)+receiver.storageBytes();}
    spatial::save::Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(0x31575043); // CPW1. Derived curve and surface are disposable.
        w.wide(revision);w.wide(tick);w.real(receiverArea());
        for(auto q:{source,tail(),total}) {w.real(q.kg);w.real(q.joules);}
        spatial::records::seal(w);
        return std::move(w.data);
    }
    static CapWater restore(spatial::records::View bytes,bool cache=true) {
        auto r=spatial::records::openChecked(bytes);
        valid(r.get()==0x31575043);
        auto rev=r.wide(),elapsed=r.wide();
        double area=r.real();
        Liquid pool{r.real(),r.real()},tail{r.real(),r.real()},initial{r.real(),r.real()};
        initial.validate();
        CapWater result(area,pool,tail,cache,rev);
        valid(r.rest.empty() && elapsed<UINT64_MAX &&
              std::abs(result.total.kg-initial.kg)<1e-7 &&
              std::abs(result.total.joules-initial.joules)<.001);
        result.tick=elapsed;
        result.total=initial;
        return result;
    }
};
} // namespace sculpt
