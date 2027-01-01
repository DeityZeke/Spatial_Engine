#pragma once
#include "spatial.hpp"
#include "visibility.hpp"
#include "lighting.hpp"
#include "presentation_mode.hpp"
#include <span>
#include <memory>
#include <functional>

namespace preview {
// Construction buffer in woodland.comp, in floats.
inline constexpr unsigned constructionFloats = (4 + 8 + 28 + 4 + 3 + 4 + 3) * 4;
enum class Packing { standard, minimumPitch, adaptive };
// The terrain shader can store one packed, pre-overlay frame in the
// upper half of the output buffer. Other pipelines use single output.
enum class Retention { none, terrain };
struct WindTrail {
    float centre[3], width;
    float normal[3], height;
    float speed, phase, pad[2]{};
};
inline constexpr size_t maxClouds = 1024;
struct Cloud {
    float centre[3], radius;
    float peak, phase, age, shade;
};
// The terrain pipeline uses the space after the wind indicators for an
// optional local-space installation. See Indicators in terrain.comp.
struct TerrainInstallation {
    static constexpr size_t maxMills=8,perSite=2048,capacity=maxMills*perSite;
    struct MillPose {
        float origin[3],time;
        float yaw[2],rotor[2],shaft[2],lift,clutch;
        float bearing;
        unsigned begin,end,pad;
    };
    struct Header {
        float origin[3],time;
        float watts,plateC,flowKg,shaftFlow;
        float burning;
        unsigned millCount;
        float window,door;
        MillPose mills[maxMills]{};
    } header{};
    struct Node {
        float low[3];
        unsigned end;
        float high[3];
        unsigned colour;
    };
    std::vector<Node> nodes;
};
static_assert(sizeof(TerrainInstallation::Node)==32 && sizeof(TerrainInstallation::MillPose)==64 &&
              sizeof(TerrainInstallation::Header)==48+8*64);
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
struct FieldPlacement {
    float origin[3], axisX;
    float lo[3], axisZ;
    float hi[3], selected;
};
// Stable slots in a translated scene. A null scene reserves an inactive slot.
struct ScenePage {
    std::shared_ptr<const spatial::Scene> scene;
    spatial::Vec translation;
    size_t capacity; // primitives
};
struct FrameStats {
    double rasterMs{},binMs{};
    double computeMs{-1}, transferMs{-1}, waitMs{}, acquireMs{}, submitMs{}, presentMs{}, overlayMs{};
    size_t nodeBytes{}, reservedNodeBytes{}, overlayBytes{}, readbackBytes{}, localBytes{};
    unsigned images{},candidates{},visible{},triangles{},coarse{};
    unsigned lightVisits{},shadowRays{},lightHits{};
    unsigned groupTests{},partTests{};
    size_t regionBytes{};
    double regionBuildMs{},selectionMs{};
    bool reusedScene{};
};
// Optional compute preparation for a page-backed view. Both modules
// specialize constant 0 to the tile side. Binding 3 is zeroed before
// each fresh view and is reserved for their shared candidate masks.
struct ScreenPass {
    const char *shader{};
    unsigned tile{},wordsPerTile{},groups{};
};
class Vulkan {
    struct Device;
    std::unique_ptr<Device> device;

  public:
    static constexpr int width = 1920, height = 1080;
    // An optional immutable storage buffer replaces the writable scene hierarchy
    // at binding 1 for a separate compute shader.
    explicit Vulkan(const char *shader, void *window = nullptr, std::span<const uint32_t> storage = {},
                    const char *rasterPrefix = nullptr,size_t pageWords = 0,bool modular = false,
                    size_t primitiveCapacity = 32768,Presentation policy=Presentation::fifo,
                    Retention retention=Retention::none,ScreenPass bins={});
    Presentation policy() const;
    size_t place(std::span<const Instance>);
    bool indirect() const;
    void visibility(Visibility);
    // The construction view reserves the field buffer tail for point lights.
    size_t uploadLights(const spatial::LightField &,unsigned method);
    // An optional writable tail after the immutable shader words. Compute-only
    // page clients can use an empty prefix and publish all words before drawing.
    // Offsets are absolute in words. Retire and validate the entire batch first.
    struct Write { unsigned first; std::span<const uint32_t> words; };
    void uploadWords(std::span<const Write>);
    // At a frame boundary, stage a writable tail and optional placement
    // changes. Empty sampleIndices replaces all supplied samples. With
    // rebuild=true the caller supplies every live tail range anew.
    struct WordBatch {
        size_t tailWords;
        bool rebuild;
        std::span<const Write> writes;
        std::span<const float> samples;
        std::span<const unsigned> sampleIndices;
    };
    struct WordStats {
        size_t reserved{},previousAllocation{},allocation{},copied{},sampleBytes{};
    };
    // Invoke accept once after validation and allocation. It can throw
    // to cancel. The callback must not reenter the renderer.
    WordStats publishWords(WordBatch,const std::function<void()> &accept);
    void uploadMesh(const Indexed &);
    ~Vulkan();
    bool direct() const;
    // Retire the previous submission before modifying any shared input.
    FrameStats retire();
    // In direct mode draw records work. Finish it with the CPU HUD only.
    void present(std::span<std::uint32_t> overlay, bool capture);
    size_t allocatedBytes() const;
    size_t uploadPages(std::span<const ScenePage>);
    size_t upload(const spatial::Scene &, const spatial::Scene *second = nullptr, Packing = Packing::standard,
                  std::span<const spatial::Scene *const> additional = {});
    void uploadField(std::span<const FieldCell>);
    // Alternative use of the field buffer. Publish a full array first,
    // then absolute replacements from that same generation.
    size_t uploadSamples(std::span<const float>, std::span<const unsigned> changed, bool full);
    // Replace an independently indexed part of the second placement.
    size_t uploadPart(const spatial::Scene &);
    std::span<const std::uint32_t> draw(Camera, std::span<const Cloud>, std::span<const WindTrail>,
                                        spatial::Vec secondAxis = {1, 0, 0},
                                        std::span<const FieldPlacement> pieces = {},
                                        std::span<const IndexRange> draws = {},
                                        const TerrainInstallation *installation = nullptr);
};
} // namespace preview
