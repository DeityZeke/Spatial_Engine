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
    explicit Watershed(const Landscape &);
    int source=-1;
    std::vector<int> trench; // one 250 mm stroke per entry
    std::vector<int> heights,sinks;
    std::vector<Outlet> outlets;
    std::vector<int> path(int target) const;
    int spill(int from,int to) const;
    int receiver() const {return outlets.empty()?-1:outlets.front().sink;}
    bool feeding=false;
    double reserve() const {return tank.kg*.001;}
    double stage(int k) const {return cells[k].batch.kg?cells[k].stage:-1000.;}
    double volume(int k) const {return cells[k].batch.kg*.001;}
    double capacity(int k,double head) const;
    double around(int vertex) const;
    spatial::Liquid inventory() const;
    void recover();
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
    spatial::Liquid tank{supply*1000,supply*1000*heat};
    int tick=0,nozzle=-1;
    std::vector<int> heads,parents;
    void rebuild(int edit,bool propagate=false,bool full=false);
    double level(int k) const;
    void step(double dt);
};
} // namespace formations
