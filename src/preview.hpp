#pragma once
#include "spatial.hpp"
#include <span>
#include <memory>

namespace preview {
struct Camera {
    float eye[3], time;
    float forward[3], daylight;
    float lowerExtinction, wind, rain, exhaust;
    float lamp[3], lit;
    float fire[3], burn;
    float upperExtinction, boundary, blend, padding;
};
class Vulkan {
    struct Device;
    std::unique_ptr<Device> device;

  public:
    static constexpr int width = 1024, height = 576;
    explicit Vulkan(const char *shader);
    ~Vulkan();
    void upload(const spatial::Scene &);
    std::span<const std::uint32_t> draw(const Camera &);
};
} // namespace preview
