#pragma once
#include "environment.hpp"
#include "records.hpp"
#include "checkpoint.hpp"
#include "summaries.hpp"
#include <unordered_map>

namespace spatial {
// Finite-volume experiment. Quantities are extensive, including the oxygen
// equivalent. Heat is relative to the prescribed ambient temperature.
struct Gas {
    double air{}, joules{}, oxygen{}, smoke{};
    bool operator==(const Gas &) const = default;
    static Gas join(const std::array<Gas,8> &);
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
// Optional per-step observation, in joules relative to ambient. Positive
// means heat left the field. Pressure is a signed part of advection.
struct BoundaryHeat {
    struct FaceTotals {
        double advected{},pressure{},mixed{};
        double total() const {return advected+mixed;}
        void add(double carried,double correction,double diffusion) {
            advected+=carried;
            pressure+=correction;
            mixed+=diffusion;
        }
    };
    // Optional interior cuts. Select complete faces by centre, positive
    // along the specified axis. These exchanges never count as exports.
    struct Cut {
        int axis=-1;
        Box bounds{};
        double forward{},backward{},carried{},mixed{}; // m3, m3, signed J, signed J
        void add(double volume,double advected,double diffusion) {
            if(volume>0) forward+=volume;
            else backward-=volume;
            carried+=advected;
            mixed+=diffusion;
        }
    };
    FaceTotals top,other;
    std::array<Cut,3> cuts{};
    bool watching() const {
        return cuts[0].axis>=0 || cuts[1].axis>=0 || cuts[2].axis>=0;
    }
    BoundaryHeat fresh() const {
        BoundaryHeat next;
        for(size_t i=0;i<cuts.size();++i) next.cuts[i]={cuts[i].axis,cuts[i].bounds};
        return next;
    }
    void observe(int axis,Vec centre,double volume,double advected,double diffusion) {
        for(auto &c:cuts) if(c.axis==axis && c.bounds.contains(centre)) c.add(volume,advected,diffusion);
    }
    double total() const {return top.total()+other.total();}
};
struct AirField {
    friend class RegionalAir;
    enum class Resolution { adaptive, fine, coarse, reactive, sparse, multiscale };
    static constexpr double dt=.05, ambient=12, capacity=1200, oxygen=AirLayer::ambientOxygen;
    // Keep the finite-volume trial bounded when spreading sources over a wide floor.
    static constexpr int maxWidth=72, maxHeight=24, maxBlocks=72*72*6;
    static constexpr size_t maxFires=144;
    struct Flux { int a,b,axis; double area,distance,rate; }; // b=-1 for reservoir, area signed there
    struct Contact { int cell; bool positive; double area; };
    struct Leaf { Vec centre; double size; Gas gas; int tracer{}; };
    struct Block { int start,count; };
    struct SheetMaterial {
        double density,specificHeat,conductivity;
        bool operator==(const SheetMaterial &) const = default;
    };
    static constexpr SheetMaterial timber{600,1600,.15};
    struct Sheet {
        MaterialAssembly owner;
        std::optional<Box> shape;
        std::vector<Contact> contacts;
        std::shared_ptr<const ThermalStencil> stencil;
        // Shape is the fixed frame. Signed travel moves a full slab into
        // an insulated pocket, exposing the low (+) or high (-) edge.
        int travel{};
        static constexpr int steps=64;
        std::optional<Box> exposed() const;
        double opening() const;
        SheetMaterial material() const {
            auto &m=owner.definitions().front();
            return {m.density,m.specificHeat,m.conductivity};
        }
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
    // Experimental implicit ambient provider. Only sparse mode publishes
    // summaries. The dense modes remain controls for simulation and restart.
    struct Page {
        int key,first,count;
        bool changed{},pressure{},heated{},coarse{},weak{},regridded{};
        int faceBegin{},faceEnd{};
        size_t topology{}; // last reconstruction, relative to this field
    };
    std::vector<Page> pages;
    SparseSummaries heat;
    SummaryResult thermal(Box) const;
    size_t pageChanges{},peakScratch{},coarsened{},expanded{};
    size_t coarseCells() const;
    static constexpr size_t sparseLimit=save::limit(save::Budget::largeField);
    size_t editedFaces{},graphBuilds{}; // panel patches and topology publications
    // Derived work only. Switch off for the full reconstruction control.
    bool incremental=true;
    struct Maintenance {
        size_t rebuiltPages{},keptPages{},rebuiltFaces{},keptFaces{},builtRows{},keptRows{};
        bool profile{};
        double faceMs{},contributionMs{};
    } maintenance;
    // Smoke uses its own partition. It may remain homogeneous across
    // pressure cells. Leaf gas.smoke is scratch only.
    struct Tracer {double amount,volume;};
    std::vector<Tracer> smoke;
    explicit AirField(int width=6,int height=6,Resolution=Resolution::adaptive);
    // One aligned square metre of impermeable material per slot. A missing
    // shape parks that owner insulated, keeping all its stored heat.
    // Issue parked stock once, before stepping. Layout alone still adds timber.
    void issueSheets(std::span<const SheetMaterial>);
    void layout(std::span<const std::optional<Box>>,std::span<const int> travel={});
    // Exhaustive mode is a parity control for the quiet-region scheduler.
    // Optional cumulative wall-clock milliseconds. Excluded from checkpoints.
    struct Timings { double schedule{},residency{},refine{},pressure{},exchange{},summary{}; };
    void step(bool exhaustive=false,Timings *timings=nullptr,BoundaryHeat *heatOut=nullptr);
    FieldReading at(Vec) const;
    FieldReading read(const Leaf &) const;
    Gas inventory() const;
    Gas residual() const;
    double flow(int axis, Box aperture) const;
    size_t bytes() const;
    save::Bytes save() const;
    static AirField load(records::View,std::span<const SheetMaterial> allowed={});
  private:
    void checkpointHeader(records::Writer &) const;
    save::Bytes checkpointFile(const records::Writer &) const;
    int index(Vec) const;
    std::unordered_map<int,int> locations;
    struct Neighbours { int positive[3]{},negative[3]{}; };
    std::vector<Neighbours> adjacency;
    // Gather pressure contributions in the same order as the face loop.
    struct Row {
        int neighbours[6];
        int count,offset;
        double k; // zero selects the variable-weight list
    };
    struct Term { int neighbour; double k; };
    std::vector<Row> rows;
    std::vector<Term> terms;
    void buildRows(const AirField *previous=nullptr,std::span<const int> remap={},
                   std::span<const int> retained={},std::span<const int> owners={});
    bool multiscale() const {return resolution==Resolution::multiscale;}
    bool sparse() const {return resolution==Resolution::sparse || multiscale();}
    int block(int x,int y,int z) const;
    int pageKey(Vec) const;
    Box support(int key) const;
    struct Request { int key; bool coarse; };
    std::vector<Request> schedule(std::span<const std::optional<Box>> extra={},bool local=false) const;
    AirField stage() const;
    void activate(const std::vector<Request> &keys,const AirField &source,bool forLayout);
    void reconnect(const AirField &source,bool keepRates);
    Neighbours neighbours(int block) const;
    void emitRange(int first,int end,std::span<const int> walls);
    void restoreSummaries(bool all=true);
    void publishHeat(std::span<const Gas>);
    static void clipHeat(Aggregate &,Box,Vec,double,const Gas &);
    static void observe(Page &,Aggregate &,Vec,double,Gas);
    void patch(std::span<const std::optional<Box>>,std::span<const int> travel={});
    void advance(bool exhaustive,Timings *,BoundaryHeat *);
    std::vector<unsigned char> plan(Work &) const;
    void adapt(const std::vector<unsigned char> &,const AirField &);
    void condense();
    void rebuild();
    void emit(int i,int d,Sheet *wall,std::vector<Flux> &out) const;
    void transport(bool exhaustive,Work,Timings *,BoundaryHeat *);
    void solve(bool exhaustive,Work &stats,Timings *,BoundaryHeat *);
};
}
