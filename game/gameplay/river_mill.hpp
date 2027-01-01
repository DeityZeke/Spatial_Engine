#pragma once
#include "clearing.hpp"
#include "waterwheel.hpp"
#include <filesystem>

namespace clearing {
class Terrain;
namespace shared {

class RiverMill {
public:
    // Per-world admission budget. Storage follows the actual site count.
    static constexpr unsigned capacity=8;
    static constexpr double visibility=80.;
    static constexpr double travel=.30;
    enum class Operation {gate,brake,load,clutch};
    struct Definition {
        unsigned id{};
        Vec origin{};
        double yaw{},radius=.74,inertia=3,width=.20,area=1.5,height=1.4;
        double upstreamKg=1600,downstreamKg=200,loadNm=9,brakeNm=120;
        unsigned slots=180;
        bool operator==(const Definition &) const=default;
    };
    struct View {
        Definition definition;
        bool gate{},brake{},load{},clutch{},active{};
        double gateLift{},angle{},speed{},shaftAngle{};
        double upstreamKg{},downstreamKg{},transitKg{},flowKg{},arrivalKg{};
        double loadJ{},headJ{},lossJ{},exportKg{};
        std::uint64_t ticks{};
        unsigned raceMask{};
        bool operator==(const View &) const=default;
    };
    struct Part {
        Box bounds;
        unsigned color,motion; // 0 fixed, 1 rotor, 2 output, 3 gate
    };
    static Vec rotor(const Definition &d) {return {0,d.radius+.245,0};}
    static Vec inspection(const Definition &);
    static std::vector<Part> geometry(const Definition &);
    static Box bounds(const Definition &);
    static void validate(std::span<const Definition>);
    static void validate(Terrain &,std::span<const Definition>);
    static std::filesystem::path path();
    static std::vector<Definition> authored();
    static void writeView(records::Writer &,const View &);
    static View readView(records::Reader &);
    explicit RiverMill(Definition);
    const Definition &definition() const {return spec;}
    const Waterwheel &body() const {return wheel;}
    bool apply(Operation);
    bool withdraw(double litres);
    double exportedLitres() const {return exported;}
    void advance();
    bool active() const {return awake;}
    Walker approach() const;
    bool blocks(Vec from,Vec to) const;
    View view() const;
    save::Bytes checkpoint() const;
    static RiverMill restore(records::View);
private:
    Definition spec;
    Waterwheel wheel;
    std::shared_ptr<const std::vector<Part>> pieces;
    bool awake{};
    double exported{};
    std::uint64_t ticks{};
};

class MillPlan {
public:
    using D=RiverMill::Definition;
    std::vector<D> sites;
    static MillPlan load(const std::filesystem::path &);
    void save(const std::filesystem::path &,Terrain &) const;
    void set(Terrain &,size_t index,D);
    void insert(Terrain &,D);
    void duplicateNear(Terrain &,size_t index,unsigned id);
    void erase(size_t index);
    static D place(Terrain &,D);
};
} // namespace shared
} // namespace clearing
