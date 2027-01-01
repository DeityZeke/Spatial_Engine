#pragma once
#include "survey_observer.hpp"

// Local experiment with self-contained, replaceable samples. The host
// chooses a new subscription number whenever location or profile changes.
namespace clearing::survey {
namespace records=spatial::records;
namespace save=spatial::save;
struct Subscription {
    obs::Version epoch;
    obs::View view;
};
inline constexpr unsigned frameTag=0x31544657,limitRows=1024;
inline bool accepts(Subscription s,obs::Record r){
    auto c=s.view.centre;
    double dx=r.x-c.x*16.,dz=r.z-c.z*16.;
    return r.id && r.id<=Water::triangles && r.revision &&
           dx>=-32 && dx<48 && dz>=-32 && dz<48 && std::isfinite(r.y) &&
           (s.view.appearance?r.appearance==1u+unsigned(Water::owner(int(r.id-1))):!r.appearance);
}
inline save::Bytes frame(Subscription s,const obs::Publisher &p,size_t reader) {
    records::valid(s.epoch && p.view(reader)==s.view && p.confirmed(reader));
    records::Writer out;
    out.put(frameTag);
    out.wide(s.epoch);
    out.wide(p.confirmed(reader));
    auto rows=confirmed(p,reader);
    records::valid(rows.size()<=limitRows);
    out.put(unsigned(rows.size()));
    for(auto &[id,r]:rows) {
        records::valid(accepts(s,r));
        out.put(unsigned(id));
        out.wide(r.revision);
        out.vec({r.x,r.y,r.z});
        out.put(r.appearance);
    }
    records::seal(out);
    return std::move(out.data);
}

class Receiver {
    Subscription current;
    obs::Version applied{};
    Rows rows;
public:
    explicit Receiver(Subscription s):current(s){records::valid(s.epoch!=0);}
    const Rows &samples() const {return rows;}
    void subscribe(Subscription s) {
        records::valid(s.epoch>current.epoch);
        rows.clear();
        current=s;
        applied=0;
    }
    bool receive(records::View packet) {
        try {
            auto in=records::openChecked(packet);
            if(in.get()!=frameTag || in.wide()!=current.epoch)return false;
            auto version=in.wide();
            if(version<=applied)return false;
            unsigned n=in.get();
            if(n>limitRows || in.rest.size()!=40*n)return false;
            Rows next;
            for(unsigned i=0;i<n;++i) {
                obs::Record r{in.get(),in.wide(),in.real(),in.real(),in.real(),in.get()};
                if(!accepts(current,r) || !next.emplace(r.id,r).second)return false;
            }
            rows.swap(next);
            applied=version;
            return true;
        } catch(const std::invalid_argument &){return false;}
    }
};
}
