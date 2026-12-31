#pragma once
#include "activity_mask.hpp"
#include "landscape.hpp"
#include "water.hpp"

namespace formations {
// A discovered 256 m survey. Terrain sheets own accepted material and
// geometry. Independent wet pages own the liquid above those facets.
class CrownWater {
public:
    static constexpr int width=64,n=width+1,triangles=2*width*width;
    static constexpr int span=16,across=width/span,regions=across*across;
    static constexpr double supply=2400.,flow=4.,heat=12.*spatial::WaterPool::specificHeat;
    enum class Layout { joined, regions };
    explicit CrownWater(const Landscape &,unsigned seed,Layout=Layout::regions);
    int i0{},j0{},source{},receiver{},pass{},downstream{};
    bool contains(int i,int j) const {return i>=i0 && i<=i0+width && j>=j0 && j<=j0+width;}
    int vertex(int i,int j) const {return i-i0+(j-j0)*n;}
    static constexpr int owner(int k) {return (k/2%width)/span+across*(k/2/width/span);}
    spatial::Vec point(int v) const;
    // Signed delta in sixteenths at a Landscape station.
    int offset(int i,int j) const {return contains(i,j) && vertex(i,j)==pass?change:0;}
    bool barrier(bool build);
    bool cut(bool excavate);
    bool placed() const {return change>0;}
    bool excavated() const {return change<0;}
    spatial::Inventory stock() const;

    // The decoded terrain can retire independently of hydraulic evidence.
    // Unavailable regions hold liquid, block incident seams and refuse edits.
    void admit(int id);
    void retire(int id);
    bool resident(int id) const;
    void available(int id,bool);
    bool available(int id) const;
    std::uint64_t revision(int id) const;
    std::optional<Landscape::Station> station(int id,int x,int z) const;
    // Lowest connecting head between the surveyed pocket and lower outlet.
    // Unknown if any participating sheet could be hiding a lower route.
    std::optional<double> spill();
    unsigned searches() const {return discoveries;}
    unsigned preparations() const {return builds;}

    bool feeding=false;
    void advance(); // one 60 Hz host tick, one hydraulic sweep every six
    bool recover();
    double reserve() const {return tank.kg*.001;}
    double gross() const {return crossed*.001;}
    std::uint64_t steps() const {return sweeps;}
    double owned(int id) const;
    double around(int v) const;
    int wetCount() const;
    int wetPages() const;
    double stage(int k) const;
    double volume(int k) const;
    double capacity(int k,double head) const;
    spatial::Liquid inventory() const;
    template<class Visit> void visitWet(Visit visit) const {
        for(int p=0;p<pageCount;++p)if(pages[p].count) {
            for(int row=0;row<side;++row)spatial::eachSetBit(pages[p].rows[row],[&](int bit){
                int k=first(p,row)+bit;
                visit(k,find(k)->level);
            });
        }
    }
    struct Work {
        int faces{},seams{},blocked{},moves{},participants{},branches{},merges{};
        double acrossKg{};
    } last;
    size_t storageBytes() const;
    size_t scratchBytes() const;
    spatial::save::Bytes checkpoint() const;
    void load(spatial::records::View);
private:
    using Station=Landscape::Station;
    using Liquid=spatial::Liquid;
    static constexpr int side=8,cols=width/side,pageCount=cols*cols;
    static constexpr int page(int k) {return (k/2%width)/side+cols*(k/2/width/side);}
    static constexpr int first(int p,int z) {return 2*((p/cols*side+z)*width+p%cols*side);}
    static constexpr int local(int k) {return (k%(2*side))+2*side*(k/(2*width)%side);}
    static constexpr int stride=span+1;
    struct Sheet {
        std::vector<Station> source,decoded;
        std::vector<std::int16_t> hydraulic;
        std::uint64_t revision=1,prepared=0;
        bool available=true;
        unsigned stamp{};
    };
    struct Cell {Liquid batch;double level=-1000.;int index=-1;};
    struct Page {
        std::vector<Cell> cells;
        std::array<std::uint64_t,side> rows{};
        int count{};
    };
    struct Entry {
        int k;
        Liquid remaining,incoming;
        double in{},out{},level{};
        int donors{},receivers{};
    };
    struct Move {int a,b;double kg;};
    Layout layout;
    unsigned key;
    std::array<Sheet,regions> sheets;
    std::vector<Station> joined;
    std::vector<Cell> dense;
    std::array<Page,pageCount> pages;
    std::vector<Entry> ledger;
    std::vector<Move> moves;
    unsigned builds{},discoveries{};
    std::optional<double> cachedSpill;
    int nozzle{},change{},tick{};
    std::uint64_t sweeps{};
    double crossed{};
    Liquid tank{supply*1000.,supply*1000.*heat};
    void survey(const Landscape &);
    void prepare(int id);
    int elevation(int v) const;
    int sample(int id,int v) const;
    bool edit(int delta);
    const Cell *find(int k) const;
    Cell &access(int k);
    void mark(int k,bool wet);
    void clear();
    void step();
};
} // namespace formations
