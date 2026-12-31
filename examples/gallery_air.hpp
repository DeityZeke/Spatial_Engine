#pragma once
#include "air_field.hpp"
#include "geology.hpp"

namespace formations {
// Dry ventilation control on one connected component of the accepted
// western gallery. Gas.air and oxygen are ambient-equivalent m?, smoke
// is passive tracer in grams, heat is sensible excess above 12 C.
class GalleryAir {
public:
    enum Port { north,south,shaft,ports };
    static constexpr double density=1.2,tracer=1000.,energy=100000.;
    explicit GalleryAir(const spatial::Geology &,int mixingMetres=8);
    void wind(double speed); // signed +Z drive, m/s
    double wind() const {return speed;}
    double area(Port) const; // actual exterior-facing unit faces, m?
    double flux(Port) const; // signed outwards m?/s
    bool sealed(Port) const;
    void seal(Port,bool);
    void isolateBlind(bool);
    bool isolated() const {return closed&(1u<<ports);}
    // One finite test pulse. Optionally place in the blind lateral cell.
    bool release(bool blind=false);
    void advance(); // 60 Hz host clock, transport every three ticks
    std::uint64_t clock() const {return ticks;}
    spatial::Gas inventory() const;
    spatial::Gas imported() const {return entering;}
    spatial::Gas exported() const;
    spatial::Gas exported(Port) const;
    spatial::Gas blindContents() const {return state.at(side);}
    spatial::Vec blindPoint() const {return zones.at(side).anchor;}
    spatial::Vec pulsePoint() const {return zones.at(source).anchor;}
    // Anchors are accepted air cells. The renderer may sample these for a
    // tracer diagnostic without maintaining another copy of the graph.
    template<class Visit> void visitTracer(Visit visit) const {
        for(size_t i=0;i<state.size();++i)if(state[i].smoke>0.)
            visit(zones[i].anchor,state[i].smoke,zones[i].volume);
    }
    bool used() const {return released;}
    spatial::Box bounds() const {return support;}
    struct Work {
        int volume{},zones{},interfaces{};
        size_t iterations{},rows{};
        double imbalance{};
    };
    const Work &work() const {return stats;}
    size_t storageBytes() const;
    // Stage with a geological edit. A change to occupied gas support
    // requires an explicit remap once transport or a deposit has begun.
    bool sync(const spatial::Geology &);
    spatial::save::Bytes checkpoint(const spatial::Geology &) const;
    static GalleryAir restore(spatial::records::View,const spatial::Geology &);
private:
    using Gas=spatial::Gas;
    struct Zone {spatial::Vec anchor;int volume;};
    struct Face {int a,b,area;double rate;};
    std::vector<Zone> zones;
    std::vector<Face> faces;
    std::vector<Gas> state,next;
    std::array<Gas,ports> leaving{};
    Gas entering{};
    Work stats{};
    spatial::Box support{};
    std::vector<std::array<int,3>> cuts;
    std::uint64_t ticks{},revision{};
    unsigned seed{},baseSeed{},signature{},shape{},closed{};
    int pitch,source{},side{},cycles=1;
    bool released{};
    double speed{};
    void discover(const spatial::Geology &);
    void project();
};
} // namespace formations
