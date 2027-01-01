#pragma once
#include "heat_network.hpp"
#include <chrono>

namespace clearing {
// Disconnected plates make a controllable activity workload. Each plate has
// 16 x 16 equal stores and its own moving source when powered.
class HeatArray {
    static spatial::HeatNetwork plates(unsigned width) {
        std::vector<spatial::HeatContact> contacts;
        for (unsigned i = 0; i < width * width / 2; i++) {
            if (i % 16)
                contacts.push_back({i - 1, i});
            if (i / width % 16)
                contacts.push_back({i - width, i});
        }
        return {width * width / 2, contacts, 1., 10., .8, 1. / 60};
    }
    std::vector<spatial::HeatPulse> pulses;
    std::vector<unsigned char> dirty;
    unsigned tickNumber{};

  public:
    unsigned width, level;
    spatial::HeatNetwork network;
    spatial::NetworkStep last;
    std::vector<float> samples;
    std::vector<unsigned> patch;
    enum class Upload { automatic, patch, full };
    Upload upload = Upload::automatic;
    bool paused{}, fullSweep{}, refresh = true;
    bool sendAll() const {
        // Scattered writes to the mapped allocation lost to a contiguous
        // copy for busy plates on the reference machine.
        return refresh || upload == Upload::full ||
               (upload == Upload::automatic && patch.size() > samples.size() / 64);
    }
    double stepUs{}, stored{};
    size_t written{};
    explicit HeatArray(unsigned width = 128, unsigned level = 3)
        : dirty(width * width / 2), width(width), level(level), network(plates(width)),
          samples(dirty.size()) {
        patch.reserve(samples.size());
        pulses.reserve(platesOn() + 1);
    }
    unsigned platesOn() const {
        unsigned count = samples.size() / 256;
        return level == 0 ? 0 : level == 1 ? 1 : level == 2 ? count / 8 : level == 3 ? count / 2 : count;
    }
    void reset(unsigned w, unsigned l) {
        HeatArray next(w, l);
        next.fullSweep = fullSweep;
        next.upload = upload;
        *this = std::move(next);
    }
    void pulse(int x, int y) {
        if (x >= 16 && x < 784 && y >= 76 && y < 460) {
            unsigned scale = 768 / width;
            pulses.push_back({(x - 16) / scale + width * ((y - 76) / scale), 2000});
        }
    }
    void tick() {
        if (paused)
            return;
        using Clock = std::chrono::steady_clock;
        auto start = Clock::now();
        for (unsigned i = 0; i < platesOn(); i++) {
            unsigned plate = (i * 53 + 5) % (samples.size() / 256);
            double t = tickNumber * .037 + i * 2.4;
            unsigned x = plate % (width / 16) * 16 + unsigned(8 + 5 * std::cos(t));
            unsigned y = plate / (width / 16) * 16 + unsigned(8 + 5 * std::sin(t));
            pulses.push_back({y * width + x, 32});
        }
        last = network.advance(pulses, fullSweep);
        stored += last.supplied - last.exported;
        pulses.clear();
        for (auto i : network.changed()) {
            float next = float(network.excessK(i));
            if (samples[i] != next) {
                samples[i] = next;
                if (!dirty[i]) {
                    dirty[i] = 1;
                    patch.push_back(i);
                }
            }
        }
        ++tickNumber;
        stepUs = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    }
    void published(size_t bytes) {
        written = bytes;
        for (auto i : patch)
            dirty[i] = 0;
        patch.clear();
        refresh = false;
    }
};
} // namespace clearing
