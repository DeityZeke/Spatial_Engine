#pragma once
#include "spatial.hpp"
#include <span>
#include <memory>

namespace preview {
enum class Packing { standard, minimumPitch, adaptive };
struct WindTrail {
    float centre[3], width;
    float normal[3], height;
    float speed, phase, pad[2]{};
};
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
    unsigned trailCount{};
    float oxygenStrain{};
    float hillX{}, hillY{}, hillZ{}, hillSmoke{};
    unsigned highlight{};
};
struct FieldCell {
    float lo[3], degrees;
    float hi[3], activity;
};
class Vulkan {
    struct Device;
    std::unique_ptr<Device> device;

  public:
    static constexpr int width = 1024, height = 576;
    explicit Vulkan(const char *shader);
    ~Vulkan();
    size_t upload(const spatial::Scene &, const spatial::Scene *second = nullptr,
                  Packing = Packing::standard);
    void uploadField(std::span<const FieldCell>);
    // Replace an independently indexed part of the second placement.
    size_t uploadPart(const spatial::Scene &);
    std::span<const std::uint32_t> draw(Camera, std::span<const Cloud>, std::span<const WindTrail>,
                                        spatial::Vec secondAxis = {1, 0, 0});
};
} // namespace preview
