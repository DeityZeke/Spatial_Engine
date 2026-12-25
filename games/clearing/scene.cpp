#include "clearing.hpp"
#include "condensed.hpp"
#include <random>

namespace clearing {
namespace {
Scene physical(const Scene &scene) {
    // Exclude foliage, water, flame proxies and lighting from collision.
    Scene barriers;
    barriers.unavailable = scene.unavailable;
    for (auto &item : scene.items) {
        unsigned material = item.color >> 24;
        if (material != 1 && material != 2 && material != 5 && material != 6 && material != 7 &&
            material != 9)
            barriers.items.push_back(item);
    }
    return barriers;
}
Openings channels(const Scene &scene) {
    // Measure whole panels before splitting into HUD bands.
    Openings air{};
    auto shaft = scene.opening({{-.32, 1.24, 4.10}, {.32, 7.4, 4.71}}, 1);
    if (!shaft)
        throw std::runtime_error("incomplete chimney geometry");
    air.shaft = *shaft;
    air.shaft.centre.y = 7.30;
    auto scan = [&](Box panel, Vec normal) {
        int axis = normal.x ? 0 : 2;
        auto paths = scene.passages(panel, axis);
        if (!paths)
            throw std::runtime_error("incomplete wall geometry");
        for (auto path : *paths) {
            Vec centre = (path.lo + path.hi) * .5;
            double width = path.hi[2 - axis] - path.lo[2 - axis];
            // Ignore numerical seams between touching mesh panels.
            if (width < 1e-8 || path.hi.y - path.lo.y < 1e-8)
                continue;
            auto add = [&](Aperture &a, double bottom, double top) {
                if (bottom >= top)
                    return;
                double area = width * (top - bottom);
                Vec mid = centre;
                mid.y = .5 * (bottom + top);
                a.centre = (a.centre * a.area + mid * area) * (1 / (a.area + area));
                a.bottom = a.area ? std::min(a.bottom, bottom) : bottom;
                a.top = a.area ? std::max(a.top, top) : top;
                a.area += area;
            };
            auto split = [&](WallOpening &o, double height) {
                add(o.lower, path.lo.y, std::min(height, path.hi.y));
                add(o.upper, std::max(height, path.lo.y), path.hi.y);
            };
            if (normal.z < 0 && path.lo.x >= -.8 && path.hi.x <= .8 && !air.entrance.area())
                split(air.entrance, 1.13);
            else if (normal.x > 0 && path.lo.z >= 1.45 && path.hi.z <= 3.45 && !air.side.area())
                split(air.side, 1.55);
            else if (normal.x < 0 && path.lo.z >= 3.5 && path.hi.z <= 4.2 && path.hi.y < .48)
                add(air.intake, path.lo.y, path.hi.y);
            else {
                if (air.count >= maxGaps)
                    throw std::length_error("too many wall gaps for clearing preview");
                auto &gap = air.gaps[air.count++];
                gap.normal = normal;
                split(gap.bands, centre.y);
            }
        }
    };
    scan({{-2.82, .01, -.30}, {2.82, 2.4, .32}}, {0, 0, -1});
    scan({{-2.82, .01, 4.7}, {2.82, 2.4, 5.25}}, {0, 0, 1});
    scan({{2.68, .01, .18}, {3.18, 2.4, 4.82}}, {1, 0, 0});
    scan({{-3.18, .01, .18}, {-2.68, 2.4, 4.82}}, {-1, 0, 0});
    return air;
}
} // namespace
Openings measure(const Scene &scene) {
    auto air = channels(scene);
    air.obstacles = std::make_shared<Obstacles>(physical(scene));
    return air;
}

namespace {
Box structure(Scene &s, Style style, Vec a, Vec b, unsigned color, unsigned id) {
    if (style == Style::grid) {
        auto snap = [](Vec v) {
            return Vec{std::round(v.x * 128), std::round(v.y * 128), std::round(v.z * 128)} * (1. / 128);
        };
        a = snap(a);
        b = snap(b);
        gridBox(s, {a, b}, id, color);
    } else
        meshBox(s, {a, b}, id, color);
    return {a, b};
}
} // namespace
Scene makeScreen(Style style, int missing, bool painted) {
    if (missing < -1 || missing > 11)
        throw std::invalid_argument("screen opening");
    Scene s;
    if (missing < 0)
        return s;
    auto solid = [&](Vec a, Vec b, unsigned color) { structure(s, style, a, b, color, scenery); };
    constexpr unsigned timber = 0x04713c24, oak = 0x04bb7941;
    for (double z : {1.125, 3.625}) {
        solid({3., 0, z}, {3.75, 2.3125, z + .125}, timber);
        solid({3.625, 0, z - .03}, {3.8125, 2.5, z + .16}, oak);
    }
    solid({3., 2.3125, 1.125}, {3.875, 2.40625, 3.75}, timber);
    for (int i = 0; i < 12; i++) {
        if (i >= 11 - missing && i < 11)
            continue;
        unsigned wood = i % 2 ? 0x04764426 : 0x04975a32;
        unsigned teal = i % 2 ? 0x041e6b66 : 0x0439867a;
        solid({3.625, i * .1875, 1.25}, {3.75, (i + 1) * .1875, 3.625}, painted ? teal : wood);
    }
    solid({3.625, 2.25, 1.25}, {3.75, 2.3125, 3.625}, timber);
    return s;
}
// One set of placements feeds selection, obstacles and Vulkan for both hosts.
std::array<WoodBox, Timber::count + 2> woodGeometry(const Timber &stock) {
    std::array<WoodBox, Timber::count + 2> boxes{};
    if (stock.remaining()) {
        double end = -2.625 + stock.remaining() * Timber::length;
        boxes[0] = {{{-2.625, .84375, -3.375}, {end, .96875, -3.25}}, 0x10b3763a, sawbench};
    }
    if (stock.onBlock())
        boxes[1] = {{{-1.5, .96875, -3.4375}, {-1.375, 1.21875, -3.3125}}, 0x11e1a360, sawbench};
    for (int i = 0; i < Timber::count; i++) {
        auto at = stock.piece(i).place;
        if (at == Timber::Place::bench) {
            double x = -1.671875 + (i % 4) * .1328125;
            boxes[i + 2] = {{{x, .96875, -3.453125}, {x + .0625, 1.03125, -3.203125}},
                            i % 2 ? 0x0fe1a360u : 0x0fc88b48u,
                            Timber::first + i};
        } else if (at == Timber::Place::fire) {
            double x = -.03125 + (i % 2 ? -1 : 1) * (i / 2 + .5) * .078125;
            boxes[i + 2] = {{{x, .3125, 3.84375}, {x + .0625, .375, 4.09375}}, 0x0fc58c54, hearth};
        }
    }
    return boxes;
}
void refreshConstruction(Frame &frame, Style style, const World &w) {
    // Page zero is shared scenery. A slot has either one grid box or twelve
    // triangles. The fixed prefix and the kit are stable until the next build.
    const bool initial = !frame.air.obstacles;
    Scene fixed, parts;
    auto blockers = frame.blockers;
    blockers.resize(frame.fixedBlockers);
    std::vector<GeometryPage> edits;
    if (initial) {
        fixed = physical(frame.geometry);
        edits.push_back({0, fixed.items, fixed.unavailable});
    }
    for (int i = 0; i < Workshop::count; ++i) {
        int slot = w.workshop.slot(i);
        auto b = Workshop::bounds(slot);
        structure(parts, style, b.lo, b.hi, Workshop::wood[i], Workshop::first + i);
        if (slot >= 4)
            blockers.push_back(b);
    }
    if (w.stove)
        for (int i = 0; i < 4; ++i) {
            auto b = w.stove->bounds(i);
            structure(parts, style, b.lo, b.hi, w.stove->color(i), Hearth::first + i);
        }
    auto &items = frame.geometry.items;
    size_t stride = style == Style::grid ? 1 : 12, count = w.stove ? 8 : 4;
    size_t fixedKit = stride * count;
    if (parts.items.size() != fixedKit || (!initial && items.size() < frame.fixedItems + fixedKit))
        throw std::logic_error("construction kit changed without a static build");
    // One variable-length page for the beam, chopping block contents and grate.
    if (w.stove)
        for (auto &p : woodGeometry(w.wood))
            if (p.color)
                structure(parts, style, p.bounds.lo, p.bounds.hi, p.color, p.id);
    bool walls = initial;
    for (size_t i = 0; i <= count; i++) {
        auto page = std::span(parts.items).subspan(i * stride, i == count ? std::dynamic_extent : stride);
        if (!initial) {
            auto prior = std::span(items).subspan(frame.fixedItems + i * stride,
                                                  i == count ? std::dynamic_extent : stride);
            if (std::equal(page.begin(), page.end(), prior.begin(), prior.end()))
                continue;
        }
        edits.push_back({1 + i, page});
        walls |= i < Workshop::count;
    }
    if (edits.empty())
        return;
    auto index = Obstacles::publish(2 + count, edits, frame.air.obstacles);
    auto air = frame.air;
    if (walls && !initial) {
        Scene staged = frame.geometry;
        staged.items.resize(frame.fixedItems);
        staged.items.insert(staged.items.end(), parts.items.begin(), parts.items.end());
        air = channels(staged);
        items.swap(staged.items);
    } else {
        // Only the suffix changes. Reserve before discarding the old suffix.
        items.reserve(frame.fixedItems + parts.items.size());
        items.resize(frame.fixedItems);
        items.insert(items.end(), parts.items.begin(), parts.items.end());
        if (initial)
            air = channels(frame.geometry);
    }
    air.obstacles = std::move(index);
    // A vertical collection ray starts above the bucket handle.
    air.bucketCovered=air.obstacles->distance({2.17,.68,-1.48},{0,1,0},10).has_value();
    if (w.range()) {
        auto port = frame.geometry.opening({{-.125, .140625, 3.34375}, {.125, .171875, 3.4375}}, 2);
        if (!port)
            throw std::runtime_error("incomplete firebox geometry");
        air.fireboxArea = port->area;
        if (w.vessels.valve) {
            auto aperture = frame.geometry.opening(WaterKit::throat, 1);
            if (!aperture)
                throw std::runtime_error("incomplete hydraulic outlet");
            air.tap = *aperture;
            auto &p = air.tap.centre;
            p.y = WaterKit::throat.lo.y;
            auto hit = air.obstacles->distance(p, {0,-1,0}, p.y - WaterKit::shelf);
            air.streamStop = hit ? p.y - *hit : WaterKit::shelf;
        } else {
            air.tap = {};
            air.streamStop = WaterKit::shelf;
        }
    }
    frame.air = std::move(air);
    frame.blockers = std::move(blockers);
}
Frame build(Style style, const World &w, Layout layout, const Scene *customScreen) {
    Frame result;
    auto &s = result.geometry;
    using Color = std::uint32_t;
    auto solid = [&](Vec a, Vec b, Color c, unsigned id = scenery, bool blocks = false) {
        auto box = structure(s, style, a, b, c, id);
        if (blocks)
            result.blockers.push_back(box);
    };
    auto prop = [&](Vec a, Vec b, Color c, unsigned id = scenery) { s.items.push_back({id, Box{a, b}, c}); };
    // Both hosts share analytic scenery. Structural parts use the selected provider.
    constexpr Color timber = 0x04713c24, oak = 0x04bb7941, rock = 0x08767469;
    bool village = layout == Layout::village;
    bool local = village || layout == Layout::clearing;
    bool upper = !local && layout != Layout::valley;
    if (village) {
        prop({-7, -.65, -8.5}, {7, 0, 7.5}, 0x0174993d);
        prop({-7, .001, -7.4}, {7, .013, -5.3}, 0x08938367);
    } else if (!upper) {
        prop({-70, -.65, -55}, {5.45, 0, 70}, 0x0174993d);
        prop({8.65, -.65, -55}, {70, 0, 70}, 0x01698235);
        prop({5.45, -.42, -55}, {8.65, -.12, 70}, 0x0538818b);
    }
    result.shell.floor=s.items.size();
    for (int i = 0; i < 19; i++) {
        double x = -3 + i * .316;
        solid({x, 0, 0}, {-3 + (i + 1) * .316, .075, 5}, i % 2 ? 0x0495653c : 0x04895a36);
    }
    double westStart=w.panel ? Panel::end/128. : .17;
    for (int i = 0; i < 12; i++) {
        double y = i * .22, h = (i + 1) * .22;
        Color c = i % 3 == 0 ? 0x04a15b31 : 0x0494522a;
        solid({-3, y, 0}, {-.65, h, .17}, c);
        if (i >= 6 && i < 10) {
            solid({.65, y, 0}, {Workshop::left, h, .17}, c);
            solid({Workshop::right, y, 0}, {3, h, .17}, c);
        } else if (i == 5 || i == 10) {
            solid({.65, y, 0}, {Workshop::left, h, .17}, c);
            solid({Workshop::right, y, 0}, {3, h, .17}, c);
            solid({Workshop::left, i == 5 ? y : Workshop::top, 0},
                  {Workshop::right, i == 5 ? Workshop::bottom : h, .17}, c);
        } else
            solid({.65, y, 0}, {3, h, .17}, c);
        if (i >= 10)
            solid({-.65, y, 0}, {.65, h, .17}, c);
        solid({-3, y, 4.83}, {3, h, 5}, c);
        if (i == 1) {
            // Low makeup-air slot with a centre bar.
            solid({-3, y, westStart}, {-2.83, h, 3.6}, c);
            solid({-3, y, 3.83}, {-2.83, h, 3.87}, timber);
            solid({-3, y, 4.1}, {-2.83, h, 4.83}, c);
        } else
            solid({-3, y, westStart}, {-2.83, h, 4.83}, c);
        if (i < 4 || i >= 10)
            solid({2.83, y, .17}, {3, h, 4.83}, c);
        else {
            solid({2.83, y, .17}, {3, h, 1.6}, c);
            solid({2.83, y, 3.3}, {3, h, 4.83}, c);
        }
    }
    // Exclude the window even when open from the walking surface.
    result.blockers = {{{-3, 0, 0}, {-.65, 2.6, .17}},
                       {{.65, 0, 0}, {3, 2.6, .17}},
                       {{-3, 0, 0}, {-2.83, 2.6, 5}},
                       {{2.83, 0, 0}, {3, 2.6, 5}},
                       {{-3, 0, 4.83}, {3, 2.6, 5}}};
    if(w.panel) {
        auto &part=w.panel->solid();
        auto &pose=part.body.pose();
        // Project the walk barrier independently of the stock partition.
        // The low intake at the back does not admit a standing player.
        using Mask=Condensed<bool>;
        auto wall=Mask::Value::solid(true);
        GridBox footprint{{-3072,0,0},{-2896,2704,5120}};
        Mask walk(footprint,8,wall);
        auto opening=footprint;
        opening.lo[2]=8*Panel::start;
        opening.hi[2]=8*Panel::end;
        walk=walk.painted(opening,{});
        for(auto &f:part.fragments) {
            // Axis permutations keep endpoints exact. Rigid::bounds
            // deliberately widens broad-phase boxes around their edges.
            auto a=pose.point(f.support.lo), d=pose.point(f.support.hi);
            Box b{{std::min(a.x,d.x),std::min(a.y,d.y),std::min(a.z,d.z)},
                  {std::max(a.x,d.x),std::max(a.y,d.y),std::max(a.z,d.z)}};
            auto c=w.panel->definitions()[f.source].density==600 ? timber : rock;
            solid(b.lo,b.hi,c,sidingPanel);
            if(b.lo.x<footprint.bounds().hi.x && b.hi.x>footprint.bounds().lo.x) {
                auto strip=opening;
                strip.lo[2]=index(b.lo.z);
                strip.hi[2]=index(b.hi.z);
                walk=walk.painted(strip,wall);
            }
        }
        result.blockers.erase(result.blockers.begin()+2);
        walk.visit([&](GridBox b,auto,const Mask::Value *v) {
            if(v && v->payload) result.blockers.push_back(b.bounds());
            return true;
        });
        if(Panel::stored(part)) result.blockers.push_back(Panel::bounds(part));
    }
    for (double x : {-3., -.75, .59, 2.86})
        solid({x, 0, -.09}, {x + .16, 2.76, .23}, timber);
    if (local) {
        // Two fence spans share the corner post. Socket interiors stay walkable until filled.
        for (Vec p : {Vec{3., 0, -1.5}, Vec{4.28125, 0, -1.5}, Vec{4.28125, 0, -.171875}}) {
            solid(p, p + Vec{.125, 1.25, .171875}, timber, scenery, true);
            solid(p + Vec{-.02, 1.25, -.02}, p + Vec{.145, 1.31, .192}, oak);
        }
        for (double x : {Workshop::left - .0859375, Workshop::right})
            solid({x, Workshop::bottom, -.046875}, {x + .0859375, Workshop::top, 0}, timber);
        for (double y : {Workshop::bottom - .09375, Workshop::top})
            solid({Workshop::left - .125, y, -.078125}, {Workshop::right + .125, y + .09375, 0}, oak);
    }
    if (!local)
        for (int i = 0; i < Workshop::count; ++i) {
            auto slot = w.workshop.slot(i);
            auto b = Workshop::bounds(slot);
            solid(b.lo, b.hi, Workshop::wood[i], Workshop::first + i, slot >= 4);
        }
    solid({-.78, 2.18, -.11}, {.78, 2.4, .25}, timber);
    double doorX = w.opened ? -1.97 : -.65;
    for (int i = 0; i < 6; i++) {
        double x = doorX + i * 1.30 / 6;
        solid({x, .0, -.15}, {x + 1.30 / 6, 2.18, -.04}, i % 2 ? 0x0433675b : 0x04356b60, door);
    }
    for (double y : {.26, 1.8})
        solid({doorX, y, -.20}, {doorX + 1.3, y + .115, -.036}, timber, door);
    solid({doorX + 1.08, 1, -.24}, {doorX + 1.18, 1.12, -.025}, 0xe4a048, door);
    result.blockers.push_back({{doorX, 0, -.16}, {doorX + 1.30, 2.18, 0}});
    for (double y : {.81, 2.18})
        solid({2.72, y, 1.46}, {3.12, y + .10, 3.44}, oak, window);
    for (double z : {1.49, 3.28})
        solid({2.76, .9, z}, {3.08, 2.2, z + .12}, timber, window);
    result.shell.equipment=s.items.size();
    if(w.panel) {
        // Permanent cross rails touch the underside of the stock at its
        // base beam and a raised board. Keep the bucket clear underneath.
        for(int rail:{0,1}) {
            double z=(rail?-393.:-125.)/128, h=(rail?107.:104.)/128;
            solid({1.21,h-.10,z-.023},{2.87,h,z+.023},oak,scenery,true);
            for(double x:{1.31,2.66}) solid({x,0,z-.075},{x+.12,h-.10,z+.075},timber);
        }
    }
    if (w.range()) {
        constexpr double y = WaterKit::shelf, t = 1. / 128;
        constexpr Color brass = 0x0be9ab55;
        result.rangeFurniture = true;
        for (auto b : WaterKit::supports)
            prop(b.lo, b.hi, oak);
        for (double z : WaterKit::outlets) {
            prop({2.5625, .375, z-.03125}, {2.8125, y-.0390625, z+.03125}, timber);
            prop({2.6015625, .8125, z-.03125}, {2.75, .8515625, z+.03125}, brass);
            prop({2.609375, .796875, z-.015625}, {2.640625, .8125, z+.015625}, brass);
        }
        for (double x : {3.71875, 4.28125})
            for (double z : {2.1875, 3.15625})
                prop({x, -.0625, z}, {x+.0625, y-.046875, z+.0625}, timber);
        // Vented header with a sight glass, brass trim and a sliding gate.
        auto [lo, hi] = WaterKit::tank;
        constexpr Color patina = 0x0b24605c, copper = 0x0bb86b38;
        prop({lo.x-4*t,y,lo.z-4*t}, {hi.x+4*t,lo.y-2*t,hi.z+4*t}, patina);
        prop({lo.x-5*t,lo.y-2*t,lo.z-5*t}, {hi.x+5*t,lo.y,hi.z+5*t}, copper);
        prop({lo.x-3*t,lo.y,lo.z}, {lo.x,hi.y,hi.z}, patina);
        for (double z : {lo.z-2*t, hi.z})
            prop({lo.x-3*t,lo.y,z}, {hi.x+2*t,hi.y,z+2*t}, copper);
        prop({lo.x-4*t,hi.y,lo.z-4*t}, {hi.x+4*t,hi.y+3*t,hi.z+4*t}, patina);
        prop({lo.x-2*t,hi.y+3*t,lo.z-2*t}, {hi.x+2*t,hi.y+4*t,hi.z+2*t}, brass);
        for (int i = 1; i < 10; ++i) {
            double mark = lo.y + i*.0625;
            prop({hi.x,mark,lo.z-t}, {hi.x+2*t,mark+t,lo.z+(i%2 ? 2 : 4)*t}, brass);
        }
        auto [a,b] = WaterKit::throat;
        prop({hi.x,1.03125,a.z-2*t}, {b.x+2*t,1.078125,b.z+2*t}, copper);
        for (double x : {a.x-2*t,b.x})
            prop({x,a.y,a.z-2*t}, {x+2*t,b.y,b.z+2*t}, brass);
        for (double z : {a.z-2*t,b.z})
            prop({a.x,a.y,z}, {b.x,b.y,z+2*t}, brass);
        double opening = (b.z-a.z)*w.vessels.valve/4;
        if (w.vessels.valve < 4)
            prop({a.x,a.y,a.z+opening}, b, patina);
        double handle = a.z + .035*w.vessels.valve;
        prop({4.03,1.078125,a.z-t}, {4.06,1.109375,handle+2*t}, brass);
        prop({4.01,1.109375,handle-3*t}, {4.08,1.140625,handle+3*t}, 0x0bc64025);
        if (w.vessels.board)
            prop({hi.x,.796875,2.84375}, {4.28125,.828125,3.0625}, oak);
        for (unsigned i = 0; i < 2; ++i) {
            auto [a, b] = w.vessels.cavity(i);
            Color enamel = i ? 0x0bd46732 : 0x0b249c98;
            prop({a.x-t, y, a.z-t}, {b.x+t, a.y, b.z+t}, enamel);
            for (double x : {a.x-t, b.x}) {
                prop({x, a.y, a.z-t}, {x+t, b.y-t, b.z+t}, enamel);
                prop({x, b.y-t, a.z-t}, {x+t, b.y, b.z+t}, brass);
            }
            for (double z : {a.z-t, b.z}) {
                prop({a.x, a.y, z}, {b.x, b.y-t, z+t}, enamel);
                prop({a.x, b.y-t, z}, {b.x, b.y, z+t}, brass);
                prop({a.x+.03125, b.y-2*t, z-2*t}, {b.x-.03125, b.y-t, z+3*t}, brass);
            }
        }
    }
    if (w.sash != Sash::sliding) {
        // Equal clear heights above and below the midpoint of the window reveal.
        bool top = w.sash == Sash::topOpen;
        // The snapped reveal is 163 cells tall. Keep the odd cell on the
        // blocked side in both orientations so each gap is 81 cells tall.
        double split = style == Style::grid ? (top ? 198. : 197.) / 128. : 1.545;
        double y = top ? .9 : split, h = top ? split : 2.2;
        solid({2.90, y, 1.59}, {2.92, h, 3.31}, 0x0a96d4df, window);
        solid({2.85, top ? h - .065 : y, 1.59}, {3, top ? h : y + .065, 3.31}, oak, window);
        solid({2.86, y, 2.41}, {2.99, h, 2.48}, timber, window);
    } else if (w.windowSteps < 4) {
        // The sash slides into the back wall. Clip the hidden part at the pocket.
        double start = 1.59 + w.windowSteps * .43;
        solid({2.9, .9, start}, {2.92, 2.2, 3.31}, 0x0a96d4df, window);
        solid({2.86, 1.5, start + .06}, {2.99, 1.57, 3.31}, timber, window);
        solid({2.85, .9, start}, {3, 2.2, start + .06}, oak, window);
        if (start + .82 < 3.31)
            solid({2.85, .9, start + .82}, {3, 2.2, std::min(3.31, start + .9)}, timber, window);
    }
    result.shell.roof=s.items.size();
    if (w.canopy) {
        for (int i = 0; i < 9; i++)
            solid({3.08 + i * .18, 2.33, 1.04}, {3.08 + (i + 1) * .18, 2.40, 3.90}, i % 2 ? oak : 0x04a36237);
        for (double z : {1.10, 3.70})
            solid({3., 2.21, z}, {4.72, 2.34, z + .14}, timber);
        solid({4.63, 2.26, 1.02}, {4.74, 2.415, 3.92}, timber);
    }
    for (double z : {.18, 2.4, 3.64})
        solid({-3.015, 2.42, z}, {3.015, 2.65, z + .18}, timber);
    // Pitched roof, stepped profile for grid host, planar panels for mesh host.
    for (int side : {-1, 1}) {
        if (style == Style::grid) {
            for (int i = 0; i < 112; i++) {
                double a = i / 32., b = (i + 1) / 32.;
                auto strip = [&](double from, double to) {
                    solid({side > 0 ? a : -b, 4.14 - b * .5, from}, {side > 0 ? b : -a, 4.33 - a * .5, to},
                          0x048b3925);
                };
                if (a < .32) {
                    strip(-.57, 4.10);
                    strip(4.71, 5.53);
                } else
                    strip(-.57, 5.53);
            }
        } else {
            auto roof = [&](double inner, double from, double to) {
                Vec a{side * inner, 4.33 - .5 * inner, from}, b{side * 3.5, 2.58, from}, v{0, 0, to - from};
                for (double offset : {0., -.18}) {
                    Vec u{0, offset, 0};
                    s.items.push_back({scenery, Triangle{a + u, b + u, a + v + u}, 0x048b3925});
                    s.items.push_back({scenery, Triangle{b + u, b + u + v, a + u + v}, 0x048b3925});
                }
            };
            roof(0, -.57, 4.10);
            roof(.32, 4.10, 4.71);
            roof(0, 4.71, 5.53);
            // Close the gap between the upper and lower slopes along the eave.
            // Set the end behind the front trim to avoid coplanar faces.
            solid({side > 0 ? 3.46 : -3.5, 2.40, -.60}, {side > 0 ? 3.5 : -3.46, 2.58, 5.53}, timber);
        }
        if (style == Style::mesh) {
            Vec a{0, 4.34, -.62}, b{side * 3.5, 2.59, -.62}, v{0, -.22, 0};
            s.items.push_back({scenery, Triangle{a, b, a + v}, oak});
            s.items.push_back({scenery, Triangle{a + v, b, b + v}, oak});
        } else
            for (int i = 0; i < 16; i++) {
                double x = (i + .5) * .215 * side, y = 4.29 - std::abs(x) * .50;
                solid({x - .112, y - .17, -.63}, {x + .112, y + .055, -.56}, oak);
            }
    }
    for (int i = 0; i < 13; i++) {
        double r = 3. - i * .225;
        solid({-r, 2.63 + i * .113, 0}, {r, 2.744 + i * .113, .16}, i % 2 ? timber : oak);
        solid({-r, 2.63 + i * .113, 4.83}, {r, 2.744 + i * .113, 5}, timber);
    }
    solid({-.11, 4.28, -.68}, {.11, 4.43, 4.10}, timber);
    solid({-.11, 4.28, 4.71}, {.11, 4.43, 5.6}, timber);
    result.shell.range=s.items.size();
    // Stove and flue. A decorative surround leaves the mouth open.
    solid({-.94, .07, 3.65}, {.94, .25, 4.86}, rock, hearth, true);
    if (w.range()) {
        constexpr unsigned iron = 0x1244474b, lip = 0x127e8382, brass = 0x13e69f42;
        // Cast frame and latch around the viewing pane of the enclosed firebox.
        solid({-.56, .25, 3.84375}, {.56, .34375, 3.9375}, iron, hearth);
        solid({-.56, .9375, 3.84375}, {.56, 1.30, 3.9375}, iron, hearth);
        for (double x : {-.56, .421875})
            solid({x, .34375, 3.84375}, {x + .138125, .9375, 3.9375}, iron, hearth);
        for (double x : {-.4375, .421875})
            solid({x, .328125, 3.828125}, {x + .015625, .953125, 3.84375}, lip, hearth);
        for (double y : {.328125, .9375})
            solid({-.421875, y, 3.828125}, {.421875, y + .015625, 3.84375}, lip, hearth);
        for (double y : {.421875, .8125})
            solid({-.5390625, y, 3.8125}, {-.4765625, y + .0625, 3.84375}, lip, hearth);
        solid({.46875, .578125, 3.78125}, {.515625, .671875, 3.84375}, brass, hearth);
        solid({.4765625, .453125, 3.75}, {.5078125, .65625, 3.78125}, brass, hearth);
        solid({-.55, .07, 3.4375}, {.55, .25, 3.65}, iron, hearth, true);
        solid({-.55, .07, 3.375}, {.55, .140625, 3.4375}, iron, hearth);
        solid({-.55, .171875, 3.375}, {.55, .25, 3.4375}, iron, hearth);
        for (double sign : {-1., 1.}) {
            double x = sign < 0 ? -.55 : .125;
            solid({x, .140625, 3.375}, {x + .425, .171875, 3.4375}, iron, hearth);
            x = sign < 0 ? -.55 : .46875;
            solid({x, .25, 3.43}, {x + .08125, .28125, 3.94}, lip, hearth);
            x = sign * .49;
            solid({x - .016, .117, 3.35}, {x + .016, .149, 3.375}, brass, hearth);
        }
        // The sliding shutter moves across the metering slot. Measure its unobstructed part.
        double edge = -.125 + w.shutter / 32.;
        solid({edge, .125, 3.3515625}, {edge + .25, .1875, 3.375}, lip, hearth);
        solid({edge - .0234375, .1171875, 3.296875}, {edge + .0234375, .1953125, 3.34375}, brass, hearth);
        solid({edge, .14, 3.33}, {edge + .0234375, .17, 3.359375}, brass, hearth);
        for (int i = 0; i <= 8; ++i) {
            double x = -.125 + i / 32.;
            solid({x, .0859375, 3.3671875}, {x + .0078125, i % 4 ? .1015625 : .1171875, 3.375}, brass, hearth);
        }
        // Skillet sides and handle are trim. Its thermal owner is the moving iron base.
        auto b = w.stove->bounds(Hearth::plate);
        auto x = b.lo.x, y = b.hi.y;
        for (double dx : {0., .296875}) {
            solid({x + dx, y, 3.5}, {x + dx + .015625, y + .0625, 3.8125}, iron, hearth);
            solid({x + .015625, y, 3.5 + dx}, {x + .296875, y + .0625, 3.515625 + dx}, iron, hearth);
        }
        solid({x + .1328125, y + .03125, 3.4140625}, {x + .1796875, y + .0546875, 3.5}, lip, hearth);
        solid({x + .125, y + .0234375, 3.21875}, {x + .1875, y + .0703125, 3.390625}, oak, hearth);
        solid({x + .125, y + .0234375, 3.40625}, {x + .1875, y + .0703125, 3.4375}, oak, hearth);
        solid({x + .125, y + .0234375, 3.390625}, {x + .1875, y + .0703125, 3.40625}, brass, hearth);
    } else if (w.stove) {
        solid({-.9375, .07, 3.4375}, {.9375, .25, 3.65}, 0x08575049, hearth, true);
        // Two narrow iron arms leave a gap between shelf and lower stacks.
        solid({.21875, .40625, 3.90625}, {.65625, .4375, 3.9375}, 0x493c36, hearth);
        solid({.59375, .25, 3.90625}, {.65625, .40625, 3.9375}, 0x493c36, hearth);
        for (double x : {.21875, .4375}) {
            solid({x, .4140625, 3.59375}, {x + .03125, .4375, 3.90625}, 0x66534a, hearth);
        }
    }
    // Recessed mortar keeps firelight from leaking through the courses.
    for (double x : {-.86, .56})
        solid({x + .01, .25, 3.95}, {x + .29, 1.30, 4.77}, 0x373635, hearth);
    for (int i = 0; i < 5; i++) {
        for (double x : {-.86, .56})
            solid({x, .25 + i * .21, 3.94}, {x + .30, .452 + i * .21, 4.78}, rock, hearth);
    }
    auto ring = [&](double radius, double y, double top, double front, double back, Color color,
                    unsigned id) {
        solid({-radius, y, front}, {radius, top, 4.16}, color, id);
        solid({-radius, y, 4.65}, {radius, top, back}, color, id);
        solid({-radius, y, 4.16}, {-.25, top, 4.65}, color, id);
        solid({.25, y, 4.16}, {radius, top, 4.65}, color, id);
    };
    ring(.9, 1.30, 1.52, 3.9, 4.82, rock, hearth);
    ring(.96, 1.52, 1.66, 3.8, 4.83, oak, flue);
    solid({-.55, .25, 4.67}, {.55, 1.30, 4.8}, 0x26252a, hearth);
    result.shell.stack=s.items.size();
    for (int i = 0; i < 19; i++) {
        double y = 1.66 + i * .29;
        ring(.42, y, y + .29, 4.02, 4.79, i % 2 ? rock : 0x08847b70, flue);
    }
    ring(.52, 7.14, 7.30, 3.93, 4.89, rock, flue);
    result.shell.damper=s.items.size();
    if (!w.damper)
        solid({-.26, 1.79, 4.15}, {.26, 1.85, 4.66}, 0x26252a, flue);
    solid({-.22, 1.78, 3.93}, {.22, 1.89, 4.025}, w.damper ? 0x449b70 : 0xb94323, flue);
    if (w.stove) {
        // Individual splits sit on the front fire grate. Burnout removes the
        // presentation proxy. The continuous mass stays in the material record.
        for (double z : {3.875, 4.03125})
            solid({-.5, .25, z}, {.5, .3125, z + .03125}, 0x0b3b3532, hearth);
    }
    if (!w.stove || w.starterJ > 0)
        for (int i = 0; i < 3; i++)
            solid({-.51, .25 + i * .092, 4.09375 + i * .16}, {.51, .354 + i * .092, 4.25375 + i * .16},
                  timber, hearth);
    if (w.burning)
        prop({-.48, .35, 3.98}, {.48, 1.21, 4.51}, 0x06ff9728, hearth);
    result.shell.lamp=s.items.size();
    // Hanging lantern, footpath and collector.
    solid({1.07, 1.99, -.53}, {1.14, 2.06, .08}, timber, lantern);
    solid({1.09, 1.78, -.51}, {1.12, 2.05, -.48}, 0x232827, lantern);
    for (double y : {1.4, 1.73})
        solid({.94, y, -.64}, {1.26, y + .062, -.32}, 0x0b353c3c, lantern);
    solid({.986, 1.46, -.60}, {1.214, 1.735, -.36}, w.lit ? 0x07ffe4a0 : 0x645538, lantern);
    for (double x : {.97, 1.20})
        solid({x, 1.44, -.62}, {x + .03, 1.74, -.59}, 0x0b302f2a, lantern);
    result.shell.end=s.items.size();
    if (upper) {
        // Stone retaining wall and sill. The removable timber screen is
        // wholly outside the vent measurement channel.
        for (int row = 0; row < 13; row++) {
            double y = -4.875 + row * .375;
            for (int j = 0; j < 7; j++) {
                double z = -.625 + j * .875;
                double x = 3.76 + .018 * ((row * 3 + j * 5) % 4);
                solid({-4., y, z}, {x, y + .375, z + .875}, (row + j) % 3 ? 0x0c827a6e : 0x0c736e67);
            }
        }
        solid({-4.1, -.15, -.73}, {3.92, 0, 5.62}, 0x08968f7d);
        // A closed arched cellar door on the downhill face. Fine stepped
        // contours sit in front of the continuous retaining wall.
        constexpr double base = -4.875, spring = base + 1.86;
        for (int i = 0; i < 96; i++) {
            double x = (i - 48) * .025, u = std::abs(x + .0125);
            double inner = std::sqrt(std::max(0., .91 * .91 - u * u));
            double outer = std::sqrt(std::max(0., 1.2 * 1.2 - u * u));
            int stone = int(std::asin(u / 1.2) * 8);
            if (inner > 0)
                solid({x, base, -.705}, {x + .025, spring + inner, -.62},
                      (i / 6) % 2 ? 0x04422b20 : 0x04543a26);
            solid({x, u > .91 ? base : spring + inner, -.84 - .015 * (stone % 3)},
                  {x + .025, spring + outer, -.62}, stone % 2 ? 0x08b6a48a : 0x08998770);
        }
        for (int side : {-1, 1}) {
            for (double h : {.3, 1.6})
                solid({side * .52 - .305, base + h, -.735}, {side * .52 + .305, base + h + .09, -.7},
                      0x24292a);
            solid({side * .18 - .055, base + .94, -.79}, {side * .18 + .055, base + 1.08, -.69}, 0xca8c40);
            for (double h : {.25, 1.6, 3.1})
                solid({side * 3.66 - .37, base + h, -.85}, {side * 3.66 + .37, base + h + 1.36, -.61},
                      0x0c918575);
        }
        // Decorative leaves are excluded from the structural index.
        for (int i = 0; i < 48; i++) {
            double u = i * .127, drop = .4 + 1.85 * std::pow(.5 + .5 * std::sin(u * 3.35), 2.);
            for (int j = 0; j < drop * 9; j++) {
                double v = j * .108, t = u + .08 * std::sin(v * 6 + i),
                       r = .06 + .075 * std::abs(std::sin(i * 31. + j * 11));
                Vec p = i < 23 ? Vec{3.9 + .06 * std::sin(i + j), -.08 - v, t + 2.65}
                               : Vec{t - 2.22, -.08 - v, -.78};
                Vec ext{r, .105, r};
                prop(p - ext, p + ext, (i + 3 * j) % 3 ? 0x02456c27 : 0x02789131);
            }
        }
        if (customScreen) {
            s.items.insert(s.items.end(), customScreen->items.begin(), customScreen->items.end());
            s.unavailable.insert(s.unavailable.end(), customScreen->unavailable.begin(),
                                 customScreen->unavailable.end());
        } else if (layout != Layout::bare) {
            auto panel = makeScreen(style, layout == Layout::gap ? 7 : 0, false);
            s.items.insert(s.items.end(), panel.items.begin(), panel.items.end());
        }
        result.air = measure(s);
        return result;
    }
    for (int i = 0; i < (village ? 6 : 10); i++)
        prop({-.78, .001, -1 - i * 1.}, {.78, .015, -.014 - i * 1.}, 0x08a49577);
    for (int i = 0; i < 28; i++) {
        double a = i * 6.283185 / 28, x = 2.17 + .207 * std::cos(a), z = -1.48 + .207 * std::sin(a);
        solid({x - .032, 0, z - .032}, {x + .032, .395, z + .032}, i % 2 ? oak : timber, bucket);
        for (double y : {.06, .31})
            solid({x - .041, y, z - .041}, {x + .041, y + .041, z + .041}, 0x45484a, bucket);
    }
    solid({2.01, .0, -1.64}, {2.33, .044, -1.32}, timber, bucket, true);
    for (int i = 0; i <= 42; i++) {
        double a = i * 3.14159265 / 42, x = 2.17 + .218 * std::cos(a), y = .38 + .267 * std::sin(a);
        solid({x - .014, y - .015, -1.49}, {x + .014, y + .015, -1.47}, 0x45484a, bucket);
    }
    solid({2.10, .624, -1.50}, {2.24, .665, -1.46}, timber, bucket);
    if (w.water > .0002) {
        double h = .05 + .32 * w.water / World::capacity;
        for (int i = -9; i <= 9; i++) {
            double r = .18 * std::sqrt(1. - i * i / 100.);
            prop({2.17 + i * .018 - .009, h - .01, -1.48 - r}, {2.17 + i * .018 + .009, h, -1.48 + r},
                 0x0538818b, bucket);
        }
    }

    if (local && w.stove) {
        // A small timber trestle west of the path. Reserve one collision footprint
        // while the individual boards, tools and loose pieces change.
        result.blockers.push_back({{-2.75, 0, -3.625}, {-1, .91, -2.875}});
        auto bench = [&](Vec a, Vec b, Color c) { solid(a, b, c, sawbench); };
        constexpr Color iron = 0x0b384046, cut = 0x0fe1a360;
        for (double x : {-2.625, -1.25}) {
            for (double z : {-3.5625, -3.0625}) {
                bench({x, 0, z}, {x + .125, .75, z + .125}, timber);
                bench({x - .016, .125, z - .016}, {x + .141, .18, z + .141}, iron);
            }
            bench({x - .03, .61, -3.6}, {x + .156, .75, -2.90}, oak);
        }
        bench({-2.625, .25, -3.32}, {-1.125, .36, -3.18}, timber);
        for (int i = 0; i < 4; i++) {
            double z = -3.625 + i * .1875;
            bench({-2.75, .75, z}, {-1, .84375, z + .1796875}, i % 2 ? 0x0481492c : 0x04975a35);
            for (double x : {-2.58, -1.23})
                bench({x, .84375, z + .0625}, {x + .03125, .8515625, z + .09375}, iron);
        }
        // Dark end straps, chopping block, and an axe embedded at the back.
        for (double x : {-2.71, -1.085})
            bench({x, .734375, -3.6328125}, {x + .046875, .859375, -2.8671875}, iron);
        bench({-1.75, .84375, -3.5625}, {-1.125, .9375, -3.0625}, 0x04744323);
        bench({-1.75, .9375, -3.5625}, {-1.125, .96875, -3.0625}, 0x04c58143);
        bench({-2.5, .84375, -3.04}, {-2.28125, .9375, -2.96875}, 0x0b9da6aa);
        bench({-2.46, .9375, -3.03125}, {-2.31, 1.0625, -2.9765625}, iron);
        bench({-2.3828125, 1.0625, -3.03125}, {-2.328125, 1.4921875, -2.9765625}, oak);
        for (int i = 0; i < 6; i++)
            bench({-2.390625, 1.203125 + i * .046875, -3.0390625},
                  {-2.3203125, 1.2421875 + i * .046875, -2.96875}, 0x04462c21);
        for (int i = 0; i < 12; i++) {
            double x = -2.625 + ((i * 37) % 85) / 64., z = -3.57 + (i % 3) / 24.;
            bench({x, .84375, z}, {x + .046875, .859375, z + .0234375}, i % 2 ? cut : oak);
        }
    }
    std::mt19937 rng(327);
    auto rand = [&]() { return double(rng()) / 4294967296.; };
    auto tree = [&](double x, double z, double h) {
        if (layout == Layout::valley && x > -12 && x < 8 && z < 1 && z > -16)
            return;
        double r = h * .025;
        result.blockers.push_back({{x - r, 0, z - r}, {x + r, h, z + r}});
        prop({x - r, 0, z - r}, {x + r, h * .91, z + r}, 0x03553520);
        Color green = rand() < .55 ? 0x022e6339 : 0x025d802c;
        // Keep the drooping tips above the walking camera.
        double crown = std::max(h * .31, 1.95 + .14 * h);
        for (int i = 0; i < 7; i++) {
            double radius = h * (.205 - .023 * i), y = std::lerp(crown, h * .856, i / 6.);
            prop({x - radius * .61, y, z - radius * .61}, {x + radius * .61, y + .125 * h, z + radius * .61},
                 green);
            for (int j = 0; j < 6; j++) {
                double a = j * 1.0472 + rand() * .6;
                Vec p{x + std::cos(a) * radius * .65, y - rand() * .07 * h, z + std::sin(a) * radius * .65};
                Vec extent{radius * .34, h * .047, radius * .34};
                prop(p - extent, p + extent, green);
                Vec tip = p + Vec{std::cos(a) * radius * .36, -h * .045, std::sin(a) * radius * .36};
                prop(tip - extent * .53, tip + extent * .53, green);
            }
        }
    };
    if (village) {
        tree(-5.1, 2.7, 8.5);
        tree(4.8, 5.4, 6.);
        result.fixedItems = s.items.size();
        result.fixedBlockers = result.blockers.size();
        refreshConstruction(result, style, w);
        return result;
    }
    for (int i = 0; i < 108; i++) {
        double a = i * 2.4, r = 12 + rand() * 21;
        tree(std::sin(a) * r, 2 + std::cos(a) * r, 5 + rand() * 10);
    }
    for (Vec v : {Vec{-5, 7, 0}, Vec{-5.4, 8, 4}, Vec{-6.6, 9, -4}, Vec{4.9, 7, 4.5}, Vec{3.9, 6, 8},
                  Vec{9.6, 8, -3}, Vec{10, 9, 3}, Vec{-3, 8, 9}, Vec{-2.9, 6, -7}, Vec{4.7, 7, -9.8}})
        tree(v.x, v.z, v.y);
    for (int i = 0; i < 1300; i++) {
        double x = rand() * 24 - 12, z = rand() * 24 - 10;
        if ((x > 5 && x < 9) || (std::abs(x) < 3.25 && z > -.65 && z < 5.3) || (std::abs(x) < .86 && z < 0))
            continue;
        double h = .08 + rand() * .34;
        prop({x, 0, z}, {x + .038, h, z + .037}, i % 2 ? 0x096a9e28 : 0x0991a039);
        if (i % 4 == 0) {
            Color petal = i % 5 == 0 ? 0x7099eb : i % 3 ? 0xfff3be : 0xef633a;
            prop({x - .023, h - .01, z - .02}, {x + .065, h + .065, z + .06}, 0xffbd25);
            prop({x - .07, h + .01, z - .013}, {x + .114, h + .045, z + .055}, petal);
            prop({x - .01, h + .01, z - .07}, {x + .048, h + .045, z + .104}, petal);
        }
        if (i % 2 == 0)
            prop({x - .062, h * .54, z}, {x + .091, h * .69, z + .045}, 0x095f923b);
    }
    for (int i = 0; i < 94; i++) {
        double x = i % 2 ? 5.45 : 8.65, z = rand() * 24 - 10, r = rand() * .4 + .1;
        prop({x - r, -.29, z - r}, {x + r, .2 * r, z + r}, rock);
    }
    if (layout == Layout::clearing) {
        result.fixedItems = s.items.size();
        result.fixedBlockers = result.blockers.size();
        refreshConstruction(result, style, w);
    } else
        result.air = measure(s);
    return result;
}
} // namespace clearing
