#pragma once
#include "lakes.hpp"
#include "dry_fork.hpp"
#include "watershed.hpp"
#include "crown_water.hpp"
#include <optional>

namespace clearing {
// Persistent eastern survey. The station field is disposable. Hydraulic
// measures and the ordered receipts remain resident when it is retired.
class Uplands {
public:
    using Map=formations::Landscape;
    using Water=formations::Lakes;
    using Fork=formations::DryFork;
    using Delta=formations::Delta;
    using Vec=spatial::Vec;
    static constexpr unsigned edges=4+Map::count,words=edges+257;
    static constexpr unsigned forkWords=1+4*Fork::rows;
    static constexpr unsigned poses=12, regionalPoses=15, forkPoses=4;
    static constexpr unsigned deltaWords=1+4*Delta::count,deltaPoses=4;
    unsigned tourLength() const {return channel?regionalPoses:poses;}
    bool connected() const {return channel && channel->delta();}
    unsigned forkTourLength() const {return forkPoses+(connected()?deltaPoses:0);}
    static bool atDelta(Vec p) {
        return p.x>=870 && p.x<1024 && p.z>=900 && p.z<1024;
    }
    template<class View> View deltaView(unsigned i) const {
        // Along the channel, above the spillway, from the bank and over the confluence.
        constexpr View sites[]{
            {{893,104,986},{929,96,988}},
            {{970,135,969},{970,95,988}},
            {{973,105,985},{968,95.5,988}},
            {{928,179,970},{928,95,988}}
        };
        static_assert(std::size(sites)==deltaPoses);
        return sites[i%deltaPoses];
    }
    const char *deltaKey(int key,Vec eye,std::optional<Vec> lamp);
    static bool contains(Vec p,double margin=0) {
        return p.x>=Map::x0-margin && p.x<Map::x0+Map::edge+margin &&
               p.z>=Map::z0-margin && p.z<Map::z0+Map::edge+margin;
    }
    static bool catchment(Vec p) {
        return std::abs(p.x-1088)<128 && std::abs(p.z-1152)<128;
    }
    using Recipe=Map::Recipe;
    explicit Uplands(const spatial::Geology &,bool regional=false,bool connected=false,Recipe=Recipe::authored);
    Recipe profile() const {return recipe;}
    bool divided() const {return recipe!=Recipe::authored;}
    bool live() const {return map.has_value();}
    void admit(const spatial::Geology &);
    void retire();
    const Map &land() const {return map.value();}
    const Water &water() const {return bodies;}
    bool pump(unsigned side,double kg) {return bodies.pump(side,kg);}
    Fork *fork() {return channel?&*channel:nullptr;}
    const Fork *fork() const {return channel?&*channel:nullptr;}
    using Basin=formations::Watershed;
    std::optional<Basin> hollow;
    using Crown=formations::CrownWater;
    std::optional<Crown> crown;
    bool atCrown(Vec) const;
    const char *earthwork(bool cut,Vec eye,std::optional<Vec> lamp);
    static constexpr unsigned crownWords=4+Crown::triangles;
    // Relative to the forest directory, below its shared geometry.
    static constexpr unsigned crownStart=2*1024*1024-crownWords;
    std::pair<unsigned,std::span<const uint32_t>> publishCrown();
    static constexpr unsigned hollowWords=Basin::triangles;
    static constexpr unsigned hollowStart=words+forkWords+deltaWords;
    bool atHollow(Vec p) const {return hollow && std::abs(p.x-1184.)<110 && std::abs(p.z-1468.)<110;}
    const char *trench(bool undo,Vec eye,std::optional<Vec> lamp);
    void advance() {bodies.advance();if(channel)channel->advance();if(hollow)hollow->advance();if(crown)crown->advance();}
    double elevation(int i,int j) const;
    // Last published station, available for a distant plan after retirement.
    double overview(int i,int j) const;
    uint32_t baseWord(int i,int j) const {return packet.at(4+j*Map::n+i);}
    double top(double x,double z) const;
    spatial::Rock material(Vec) const;
    std::optional<double> first(Vec eye,Vec direction,double reach) const;
    static constexpr unsigned historyLimit=256;
    // A cut and a fill can leave the same receipt count but different support.
    // This observer-independent revision also covers the managed spillways.
    std::uint64_t bedRevision() const {return bedChanges;}
    const char *grade(Vec point,bool undo);
    bool outlet(bool undo,Vec eye,std::optional<Vec> lamp);
    const spatial::Inventory &stock() const {return receipts;}
    unsigned count() const {return unsigned(history.size());}
    std::optional<Vec> last() const;
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    static Uplands restore(const spatial::Geology &,spatial::records::View,bool regional=false,bool connected=false,Recipe=Recipe::authored);

    // Read-only views into the CPU base cache and its mutable overlays.
    // Changed row spans remain stable until the next call.
    template<class Emit> void publish(Emit emit) {
        auto levels=surfaceWords();
        if(packet.empty()) {
            packet.resize(words+(channel?forkWords:0)+(connected()?deltaWords:0)+(hollow?hollowWords:0));
            std::copy(levels.begin(),levels.end(),packet.begin());
            for(int j=0;j<Map::n;++j)for(int i=0;i<Map::n;++i)
                packet[4+j*Map::n+i]=pack(i,j);
            packEdges();
            if(hollow) {
                std::fill(packet.begin()+hollowStart,packet.end(),std::bit_cast<uint32_t>(-1000.f));
                packHollow();
            }
            if(channel) {
                auto reach=forkSurface();
                std::copy(reach.begin(),reach.end(),packet.begin()+words);
                if(connected()) {
                    auto next=deltaSurface();
                    std::copy(next.begin(),next.end(),packet.begin()+words+forkWords);
                }
            }
            emit(0u,std::span<const uint32_t>(packet));
        } else {
            // A header then four words per row or pool. Consecutive changes
            // share an upload. Dry spans between two waves remain untouched.
            auto update=[&](unsigned base,const auto &reach) {
                auto dst=packet.begin()+base;
                for(unsigned i=0;i<reach.size();) {
                    unsigned start=i;
                    while(i<reach.size()) {
                        unsigned end=i?i+4:1;
                        if(std::equal(reach.begin()+i,reach.begin()+end,dst+i))break;
                        i=end;
                    }
                    if(i>start) {
                        std::copy(reach.begin()+start,reach.begin()+i,dst+start);
                        emit(base+start,std::span<const uint32_t>(packet).subspan(base+start,i-start));
                    }
                    i+=i?4:1;
                }
            };
            if(channel)update(words,forkSurface());
            if(connected())update(words+forkWords,deltaSurface());
            if(!std::equal(levels.begin(),levels.end(),packet.begin())) {
                std::copy(levels.begin(),levels.end(),packet.begin());
                emit(0u,std::span<const uint32_t>(packet).first(4));
            }
            if(hollow) {
                auto [first,last]=packHollow();
                if(first<last)emit(first,std::span<const uint32_t>(packet).subspan(first,last-first));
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
    Recipe recipe;
    std::optional<Map> map;
    Water bodies;
    std::optional<Fork> channel;
    std::vector<unsigned> history;
    std::map<unsigned,unsigned> cuts;
    spatial::Inventory receipts{};
    std::vector<uint32_t> packet,crownStage;
    uint64_t crownStep{};
    int crownChange{},crownWet{};
    std::array<uint64_t,hollowWords/64> publishedWet{};
    int xmin=Map::n,zmin=Map::n,xmax=-1,zmax=-1;
    std::uint64_t bedChanges{};
    void dirty(int i,int j);
    uint32_t pack(int i,int j) const;
    void packEdges();
    std::pair<unsigned,unsigned> packHollow();
    std::array<uint32_t,4> surfaceWords() const;
    std::array<uint32_t,forkWords> forkSurface() const;
    std::array<uint32_t,deltaWords> deltaSurface() const;
    double bed(double x,double z,bool original) const;
    bool change(int i,int j,bool undo);
};
}
