#pragma once
#include "woodland_sound.hpp"
#include <mmsystem.h>

namespace clearing {
// Four 25 ms stereo buffers. Only an audible scene requests a device.
class WindowsAudio {
    HWAVEOUT device{};
    WoodlandSound sound;
    std::array<WAVEHDR, 4> buffers{};
    std::array<std::array<StereoFrame, WoodlandSound::sampleRate / 40>, 4> pcm{};
    size_t next{};
    bool attempted{};

  public:
    WindowsAudio() = default;
    WindowsAudio(const WindowsAudio &) = delete;
    WindowsAudio &operator=(const WindowsAudio &) = delete;
    void play(SoundScene scene) {
        if (!attempted && (scene.fire || scene.windSpeed || scene.sizzle || scene.bubbles || scene.stream)) {
            attempted = true;
            constexpr DWORD rate = WoodlandSound::sampleRate;
            static_assert(sizeof(StereoFrame) == 4);
            WAVEFORMATEX format{WAVE_FORMAT_PCM, 2, rate, rate * 4, 4, 16, 0};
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
                b.dwBufferLength = DWORD(pcm[next].size() * sizeof(StereoFrame));
                if (waveOutPrepareHeader(device, &b, sizeof b) != MMSYSERR_NOERROR)
                    return;
            }
            sound.fill(pcm[next], scene);
            if (waveOutWrite(device, &b, sizeof b) != MMSYSERR_NOERROR)
                return;
            next = (next + 1) % buffers.size();
        }
    }
    ~WindowsAudio() {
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
