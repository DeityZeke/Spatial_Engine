#pragma once
#include "spatial.hpp"
#include <span>
#include <memory>

namespace preview {
struct Cloud {
    float centre[3], radius;
    float peak, phase, age, shade;
};
struct Camera {
    float eye[3], time;
    float forward[3], daylight;
    float lowerExtinction, wind, rain;
    unsigned cloudCount{};
    float lamp[3], lit;
    float fire[3], burn;
    float upperExtinction, boundary, blend, strain;
    float cough;
};
class Vulkan {
    struct Device;
    std::unique_ptr<Device> device;

  public:
    static constexpr int width = 1024, height = 576;
    explicit Vulkan(const char *shader);
    ~Vulkan();
    void upload(const spatial::Scene &);
    std::span<const std::uint32_t> draw(Camera, std::span<const Cloud>);
};
} // namespace preview
