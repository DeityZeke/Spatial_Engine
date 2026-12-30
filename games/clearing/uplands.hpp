#pragma once
#include "lakes.hpp"
#include <optional>

namespace clearing {
// Persistent eastern survey. The station field is disposable. Hydraulic
// measures and the ordered receipts remain resident when it is retired.
class Uplands {
public:
    using Map=formations::Landscape;
    using Water=formations::Lakes;
    using Vec=spatial::Vec;
    static constexpr unsigned edges=4+Map::count,words=edges+257;
    static constexpr int poses=12;
    static bool contains(Vec p,double margin=0) {
        return p.x>=Map::x0-margin && p.x<Map::x0+Map::edge+margin &&
               p.z>=Map::z0-margin && p.z<Map::z0+Map::edge+margin;
    }
    static bool catchment(Vec p) {
        return std::abs(p.x-1088)<128 && std::abs(p.z-1152)<128;
    }
    explicit Uplands(const spatial::Geology &);
    bool live() const {return map.has_value();}
    void admit(const spatial::Geology &);
    void retire();
    const Map &land() const {return map.value();}
    const Water &water() const {return bodies;}
    bool pump(unsigned side,double kg) {return bodies.pump(side,kg);}
    void advance() {bodies.advance();}
    double elevation(int i,int j) const;
    double top(double x,double z) const;
    spatial::Rock material(Vec) const;
    std::optional<double> first(Vec eye,Vec direction,double reach) const;
    static constexpr unsigned historyLimit=256;
    const char *grade(Vec point,bool undo);
    bool outlet(bool undo,Vec eye,std::optional<Vec> lamp);
    const spatial::Inventory &stock() const {return receipts;}
    unsigned count() const {return unsigned(history.size());}
    std::optional<Vec> last() const;
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    static Uplands restore(const spatial::Geology &,spatial::records::View);

    // Changed row spans point into a stable packet until the next call.
    template<class Emit> void publish(Emit emit) {
        auto levels=surfaceWords();
        if(packet.empty()) {
            packet.resize(words);
            std::copy(levels.begin(),levels.end(),packet.begin());
            for(int j=0;j<Map::n;++j)for(int i=0;i<Map::n;++i)
                packet[4+j*Map::n+i]=pack(i,j);
            packEdges();
            emit(0u,std::span<const uint32_t>(packet));
        } else {
            if(!std::equal(levels.begin(),levels.end(),packet.begin())) {
                std::copy(levels.begin(),levels.end(),packet.begin());
                emit(0u,std::span<const uint32_t>(packet).first(4));
            }
            for(int j=zmin;j<=zmax;++j) {
                int a=Map::n,b=-1;
                for(int i=xmin;i<=xmax;++i) {
                    auto &v=packet[4+j*Map::n+i];
                    auto q=pack(i,j);
                    if(q!=v) {v=q;a=std::min(i,a);b=i;}
                }
                if(a<=b) {
                    unsigned start=4+j*Map::n+a;
                    emit(start,std::span<const uint32_t>(packet).subspan(start,b-a+1));
                }
            }
        }
        xmin=zmin=Map::n;xmax=zmax=-1;
    }
private:
    std::optional<Map> map;
    Water bodies;
    std::vector<unsigned> history;
    std::map<unsigned,unsigned> cuts;
    spatial::Inventory receipts{};
    std::vector<uint32_t> packet;
    int xmin=Map::n,zmin=Map::n,xmax=-1,zmax=-1;
    void dirty(int i,int j);
    uint32_t pack(int i,int j) const;
    void packEdges();
    std::array<uint32_t,4> surfaceWords() const;
    double bed(double x,double z,bool original) const;
    bool change(int i,int j,bool undo);
};
}
