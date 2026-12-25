#pragma once
#include "environment.hpp"
#include "records.hpp"
#include "checkpoint.hpp"

namespace spatial {
// Finite-volume experiment. Quantities are extensive, including the oxygen
// equivalent. Heat is relative to the prescribed ambient temperature.
struct Gas {
    double air{}, joules{}, oxygen{}, smoke{};
    Gas operator+(Gas b) const { return {air+b.air,joules+b.joules,oxygen+b.oxygen,smoke+b.smoke}; }
    Gas operator*(double f) const { return {air*f,joules*f,oxygen*f,smoke*f}; }
};
struct Burner {
    Vec position;
    Combustion model;
    double fuel;
    bool on;
};
struct FieldReading {
    double degrees, oxygen, smoke, density;
};
struct AirField {
    enum class Resolution { adaptive, fine, coarse, reactive };
    static constexpr double dt=.05, ambient=12, capacity=1200, oxygen=AirLayer::ambientOxygen;
    // Keep the finite-volume trial bounded when spreading sources over a wide floor.
    static constexpr int maxWidth=72, maxHeight=24, maxBlocks=72*72*6;
    static constexpr size_t maxFires=144;
    struct Flux { int a,b,axis; double area,distance,rate; }; // b=-1 for reservoir, area signed there
    struct Contact { int cell; bool positive; double area; };
    struct Leaf { Vec centre; double size; Gas gas; int tracer{}; };
    struct Block { int start,count; };
    struct Sheet {
        MaterialAssembly owner;
        std::optional<Box> shape;
        std::vector<Contact> contacts;
    };
    int width, height;
    Resolution resolution;
    std::vector<Leaf> cells;
    std::vector<Block> blocks;
    std::vector<Flux> links;
    std::vector<Sheet> sheets;
    std::vector<Burner> fires;
    Gas exported{}, generated{};
    double wind{};
    uint64_t ticks{};
    size_t refinements{},merges{};
    struct Work {
        size_t prepared{}, sleeping{}, skippedFaces{}, idleSheets{}, largeTracers{};
    } work;
    size_t editedFaces{},graphBuilds{}; // local face patches and complete topology builds
    // Smoke uses its own partition. It may remain homogeneous across
    // pressure cells. Leaf gas.smoke is scratch only.
    struct Tracer {double amount,volume;};
    std::vector<Tracer> smoke;
    explicit AirField(int width=6,int height=6,Resolution=Resolution::adaptive);
    // One aligned square metre of impermeable material per slot. A missing
    // shape parks that owner insulated, keeping all its stored heat.
    void layout(std::span<const std::optional<Box>>);
    // Exhaustive mode is a parity control for the quiet-region scheduler.
    void step(bool exhaustive=false);
    FieldReading at(Vec) const;
    FieldReading read(const Leaf &) const;
    Gas inventory() const;
    Gas residual() const;
    double flow(int axis, Box aperture) const;
    size_t bytes() const;
    save::Bytes save() const;
    static AirField load(records::View);
  private:
    int index(Vec) const;
    int block(int x,int y,int z) const {return (y*width+z)*width+x;}
    std::vector<unsigned char> plan(Work &) const;
    void adapt(const std::vector<unsigned char> &);
    void condense();
    void rebuild();
    void emit(int i,int d,Sheet *wall,std::vector<Flux> &out) const;
    void transport(bool exhaustive,Work);
    void solve(bool exhaustive,Work &stats);
};
}
