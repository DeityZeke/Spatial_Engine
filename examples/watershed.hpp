#pragma once
#include "landscape.hpp"
#include "water.hpp"

namespace formations {
// A bounded piece of the existing station sheet. Heights in sixteenths
// of a metre. Stable owners are triangles, independent of drainage labels.
class Watershed {
public:
    static constexpr int width=32,n=width+1,count=n*n,triangles=2*width*width;
    static constexpr int x0=1120,z0=1404,i0=(x0-Landscape::x0)/4,j0=(z0-Landscape::z0)/4;
    static constexpr double ceiling=92.,supply=2400.,heat=12.*spatial::WaterPool::specificHeat;
    static constexpr bool contains(int i,int j){return i>=i0 && i<i0+n && j>=j0 && j<j0+n;}
    static constexpr int vertex(int i,int j){return i-i0+(j-j0)*n;}
    static spatial::Vec point(int i){return {double(x0+4*(i%n)),0,double(z0+4*(i/n))};}
    struct Outlet {
        int sink=-1,pass=-1,level=0;
        bool operator==(const Outlet &)const=default;
    };
    enum class Layout { whole, regions };
    enum class Frontier { scatter, rows, retained };
    explicit Watershed(const Landscape &, Layout=Layout::whole, Frontier=Frontier::rows);
    static constexpr int span=8,across=width/span,regions=across*across;
    static constexpr int owner(int k) {return (k/2%width)/span+across*(k/2/width/span);}
    struct Work {
        int wet{},edges{},crossings{},blocked{};
        double acrossKg{};
    };
    Work last;
    bool partitioned() const {return !pages.empty();}
    int resident() const;
    int wetCount() const;
    const auto &wetMask() const {return active;}
    // An explicit physical suspension. Retiring display geometry never calls this.
    void suspend(int id,bool paused);
    bool suspended(int id) const {
        spatial::records::valid(id>=0 && id<regions);
        return stopped&(1u<<id);
    }
    double owned(int id) const;
    int source=-1;
    std::vector<int> trench; // one 250 mm stroke per entry
    std::vector<int> heights,sinks;
    std::vector<Outlet> outlets;
    std::vector<int> path(int target) const;
    int spill(int from,int to) const;
    int receiver() const {return outlets.empty()?-1:outlets.front().sink;}
    bool feeding=false;
    double reserve() const {return tank.kg*.001;}
    double stage(int k) const {auto c=find(k);return c && c->batch.kg?c->stage:-1000.;}
    double volume(int k) const {auto c=find(k);return c?c->batch.kg*.001:0.;}
    double capacity(int k,double head) const;
    double around(int vertex) const;
    spatial::Liquid inventory() const;
    // Whole-catchment recovery requires every region to be available.
    bool recover();
    void advance(bool halfStep=false);
    bool change(int v,int delta,bool full=false);
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    void load(spatial::records::View);
private:
    struct Cell {
        double a,b,c,stage;
        spatial::Liquid batch;
    };
    struct Face {int a,b,u,v;double width;};
    std::vector<Cell> cells;
    std::vector<Face> faces;
    struct Page {std::vector<Cell> data; int wet{};};
    std::vector<Page> pages;
    unsigned stopped{};
    std::array<uint64_t,triangles/64> active{};
    // The stencil depends solely on wet membership. Never retain heads,
    // flow directions, page pointers or suspension decisions.
    struct Link {uint16_t a,b,u,v;};
    std::vector<Link> stencil;
    Frontier frontier;
    bool stale=true;
    template<class Visit> void incident(Visit);
    static constexpr int offset(int k) {return k%(2*span)+(k/(2*width)%span)*2*span;}
    const Cell *find(int k) const {
        if(!partitioned())return &cells[k];
        auto &p=pages[owner(k)];
        return p.data.empty()?nullptr:&p.data[offset(k)];
    }
    Cell &access(int k);
    Cell profile(int k) const;
    void mark(int k,bool wet);
    static double capacity(const Cell &,double y);
    static double level(const Cell &);
    double transfer(Face &,double dt) const;
    spatial::Liquid tank{supply*1000,supply*1000*heat};
    int tick=0,nozzle=-1;
    std::vector<int> heads,parents;
    void rebuild(int edit,bool propagate=false,bool full=false);
    void clearWater();
    void step(double dt);
    void stepRegions(double dt);
};
} // namespace formations
