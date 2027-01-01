#pragma once
#include "basin.hpp"
#include "channel.hpp"

namespace spatial {
// A vented rectangular reservoir abuts the channel's right face. Supply
// both the bed and the box in the same horizontal frame. The channel can
// still have an internal gate. The junction uses a separate width fraction.
class BasinChannel {
    OpenChannel reach;
    Box box;
    SettledBasin basin;
    Liquid spilled{},supplied{},withdrawn{};
    double aperture{1},rate{};
public:
    struct Step {
        double impulse{}; // total longitudinal impulse on the reach, N s
        double terminalImpulse{}; // part due to the right boundary, N s
    };
    BasinChannel(OpenChannel,Box interior,Liquid initial={});
    const OpenChannel &channel() const {return reach;}
    const SettledBasin &pool() const {return basin;}
    Liquid overflow() const {return spilled;}
    Liquid inventory() const;
    double m3() const {return inventory().kg/SettledBasin::density;}
    double temperature() const;
    double discharge() const {return rate;} // m³/s, positive into the basin
    double opening() const {return aperture;}
    void gate(double fraction);
    // A separate obstruction inside the reach. Use the OpenChannel
    // convention, immediately before the indexed section.
    void gate(unsigned face,double fraction) {reach.gate(face,fraction);}
    void pour(Liquid); // basin fill, excess goes to overflow()
    void pour(unsigned section,Liquid,double velocity=0);
    Liquid drain(double kg); // basin withdrawal
    bool resting() const;
    Step advance();
    size_t storageBytes() const {
        return sizeof(*this)+reach.storageBytes()-sizeof(reach)+basin.storageBytes()-sizeof(basin);
    }
    save::Bytes checkpoint() const;
    static BasinChannel restore(records::View,BasinChannel geometry);
};
} // namespace spatial
