#pragma once
#include "sound_scene.hpp"
#include "stations.hpp"

namespace clearing::shared {
// Playback is local to this client. The sensor position and physical
// state are shared. No audio device, PCM or random state crosses the wire.
inline SoundScene stationSound(Trial trial,const Measurement &reading) {
    SoundScene out;
    if(!reading.running || reading.failed)return out;
    const auto &v=reading.values;
    switch(trial) {
    case Trial::ear:
        out.fire=float(v[0]);out.fireGain=float(v[1]);out.firePan=float(v[2]);
        out.windSpeed=float(v[3]);out.windPan=float(v[4]);out.indoors=v[5]!=0.;
        break;
    case Trial::panSound:
        out.sizzle=float(v[0]);out.bubbles=float(v[1]);
        out.panGain=float(v[2]);out.panDirection=float(v[3]);
        break;
    case Trial::jetSound:
        out.stream=float(v[0]);out.impactGain=float(v[1]);
        out.impactPan=float(v[2]);out.wetImpact=v[3]!=0.;
        break;
    default:break;
    }
    return out;
}
}
