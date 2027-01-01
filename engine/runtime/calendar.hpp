#pragma once
#include "records.hpp"
#include <utility>

namespace spatial {
// Optional reference-game policy. The host supplies physical time already
// converted from elapsed time and any explicit playback policy.
class WorldCalendar {
public:
    using Units=records::U64;
    static constexpr Units unitsPerSecond=60000; // same scale as CombustionAir
    static constexpr Units unitsPerDay=86400*unitsPerSecond;
    enum class Profile : records::U32 {normal=10,fast=24};

    explicit WorldCalendar(Profile p=Profile::normal) {select(p);}
    Profile profile() const {return rate;}
    void select(Profile p) {
        records::valid(p==Profile::normal || p==Profile::fast);
        rate=p;
    }
    void pause(bool p) {frozen=p;}
    bool paused() const {return frozen;}
    Units physical() const {return elapsed;}
    Units calendar() const {return world;}
    Units day() const {return world/unitsPerDay;} // day zero at epoch
    Units timeOfDay() const {return world%unitsPerDay;}

    // Returns the accepted physical interval. No host debt during pause.
    Units advance(Units duration) {
        if(frozen) return 0;
        auto multiplier=Units(rate);
        // elapsed <= world so this also guards the physical counter.
        if(duration>(std::numeric_limits<Units>::max()-world)/multiplier)
            throw std::overflow_error("world calendar exhausted");
        elapsed+=duration;
        world+=duration*multiplier;
        return duration;
    }
    save::Bytes checkpoint() const {
        records::Writer w;
        w.put(0x314c4143); // CAL1
        w.put(records::U32(rate));
        w.put(frozen);
        w.wide(elapsed);
        w.wide(world);
        w.put(records::checksum(w.data));
        return std::move(w.data);
    }
    static WorldCalendar restore(records::View bytes) {
        using records::valid;
        valid(bytes.size()==32 && records::checksum(bytes.first(28))==records::Reader{bytes.last(4)}.get());
        records::Reader r{bytes};
        valid(r.get()==0x314c4143);
        WorldCalendar c(Profile{r.get()});
        auto flag=r.get();
        valid(flag<=1);
        c.frozen=flag!=0;
        c.elapsed=r.wide();
        c.world=r.wide();
        // Every physical unit cost either 10 or 24 calendar units.
        valid(c.elapsed<=c.world/10);
        auto extra=c.world-10*c.elapsed;
        valid(extra%14==0 && extra/14<=c.elapsed);
        return c;
    }
private:
    Units elapsed{},world{};
    Profile rate;
    bool frozen{};
};
} // namespace spatial
