#pragma once
#include "fire_sound.hpp"
#include <array>
#include <mmsystem.h>

namespace clearing {
// Four 25 ms buffers. Only the foreground Windows range preview requests a device.
class RangeAudio {
    HWAVEOUT device{};
    FireSound sound;
    std::array<WAVEHDR, 4> buffers{};
    std::array<std::array<std::int16_t, FireSound::sampleRate / 40>, 4> pcm{};
    size_t next{};
    bool attempted{};

  public:
    RangeAudio() = default;
    RangeAudio(const RangeAudio &) = delete;
    RangeAudio &operator=(const RangeAudio &) = delete;
    void play(float fire, float draft) {
        if (!attempted && (fire || draft)) {
            attempted = true;
            constexpr DWORD rate = FireSound::sampleRate;
            WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, rate, rate * 2, 2, 16, 0};
            HWAVEOUT output{};
            if (waveOutOpen(&output, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
                return;
            device = output;
        }
        if (!device)
            return;
        for (size_t i = 0; i < buffers.size(); ++i) {
            auto &b = buffers[next];
            if (b.dwFlags & WHDR_INQUEUE)
                break;
            if (!(b.dwFlags & WHDR_PREPARED)) {
                b.lpData = reinterpret_cast<char *>(pcm[next].data());
                b.dwBufferLength = DWORD(pcm[next].size() * sizeof(std::int16_t));
                if (waveOutPrepareHeader(device, &b, sizeof b) != MMSYSERR_NOERROR)
                    return;
            }
            sound.fill(pcm[next], fire, draft);
            if (waveOutWrite(device, &b, sizeof b) != MMSYSERR_NOERROR)
                return;
            next = (next + 1) % buffers.size();
        }
    }
    ~RangeAudio() {
        if (!device)
            return;
        waveOutReset(device);
        for (auto &b : buffers)
            if (b.dwFlags & WHDR_PREPARED)
                waveOutUnprepareHeader(device, &b, sizeof b);
        waveOutClose(device);
    }
};
} // namespace clearing
