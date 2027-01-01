#pragma once
#include "authored.hpp"
#include "clearing.hpp"
#include <filesystem>

namespace clearing::shared {
// A fixed display bay in the SizeComparison frame. All positions are
// metres relative to the platform origin. The plan holds no live stock.
class AuthoredScene {
public:
    using Path=std::filesystem::path;
    static constexpr Box counter{{3.5,-.105,1},{6.5,0,2.25}};
    static constexpr unsigned capacity=12;
    struct Placement {
        unsigned id;
        std::string file;
        double x,z; // centre of the occupied bounds, supported from below
        unsigned yaw; // positive quarter turns around Y
        bool operator==(const Placement &) const=default;
    };
    struct Definition {
        std::string file;
        authored::Object object;
        Box local;
        std::vector<double> cubicMetres; // by palette index, including partial cells
        Vec focus; // interior point near the centre for hollow or open silhouettes
    };
    struct Instance {
        unsigned id,definition,yaw;
        Vec origin; // object-space (0,0,0) in the platform frame
        Box bounds;
        Rigid frame() const;
        bool operator==(const Instance &) const=default;
    };
    struct Hit {
        unsigned id,definition,word;
        mvx::Key cell;
        double distance;
    };
    std::vector<Definition> definitions;
    std::vector<Instance> instances;
    std::uint64_t revision{}; // identity check for immutable plans, not authentication

    static std::vector<Placement> read(const Path &);
    static AuthoredScene admit(const Path &folder,std::span<const Placement>);
    static AuthoredScene savePlan(const Path &,std::span<const Placement>);
    static AuthoredScene load(const Path &path) {return admit(path.parent_path(),read(path));}
    static const AuthoredScene &installed();
    // Shared native-cell operations. Callers own placement policy and
    // material bindings. Each removed key names an aligned 8-cell cube.
    static Path folder();
    static Definition decodeDefinition(std::string filename,const mvx::Bytes &);
    static double fraction(unsigned word);
    static Box cellBounds(unsigned word);
    static Vec cellInterior(unsigned word);
    static std::optional<Hit> probe(const Instance &,const authored::Object &,std::span<const mvx::Key> removed,
                                    Vec eye,Vec unit,double reach);
    Walker view(unsigned index) const;
    static Vec walkingPosition(Vec eye);
    std::optional<Hit> target(Vec eye,Vec direction,double reach=6) const;
    bool blocks(Vec eye) const;
private:
    std::vector<Walker> views;
    Walker approach(const Instance &) const;
};
} // namespace clearing::shared
