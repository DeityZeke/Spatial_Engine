#include "village.hpp"
#include "records.hpp"
#include <algorithm>

namespace clearing {
namespace {
Vec placement(unsigned i) {
    return {14. * (i % Village::columns), 0, 16. * (i / Village::columns)};
}
constexpr unsigned version = 0x014c4956; // VIL1, fixed five by four layout
}
Village::Village(Style style, unsigned count, Start start, double spacing, bool graphics, bool walls)
    : lots(count), provider(style) {
    if (!count || !std::isfinite(spacing) || spacing < 1)
        throw std::invalid_argument("invalid village layout");
    // Share immutable geometry for identical starting configurations only.
    std::optional<unsigned> prototypes[2];
    focus = start == Start::mixed && count >= columns ? 2 : 0;
    for (unsigned i = 0; i < count; ++i) {
        lots[i].origin = placement(i) * spacing;
        bool active = start == Start::cooking || (start == Start::mixed && i % columns == 2);
        auto &w = house(i);
        if (auto p = prototypes[active]) {
            w = house(*p);
            if(walls) w.panel=Panel::make(i);
            lots[i].air = lots[*p].air;
            lots[i].exterior = lots[*p].exterior;
            lots[i].shell = lots[*p].shell;
            continue;
        }
        prototypes[active] = i;
        if(walls) w.panel=Panel::make(i);
        w.stove.emplace(false, true);
        if (active) {
            w.stove->move(2, 1);
            w.stove->pour();
            while (w.refuel()) {}
            w.apply(Action::fire);
            w.opened = true;
        }
        rebuild(i, graphics);
    }
}
void Village::prepareWallTrial() {
    if(!current.panel || !current.day || !current.opened || current.windowSteps)
        throw std::logic_error("Expected a fresh wall trial");
    apply(Action::daylight);
    apply(Action::reverse);
    current.apply(Action::window);
    current.apply(Action::door);
    // Prescribed initial reservoir. Only ordinary transport acts after launch.
    auto &room=current.airState.room;
    room.low={40,16,0};
    room.high={35,36,1.6};
    rebuild(focus,bool(lots[focus].exterior));
}
void Village::movePanel(unsigned plot,bool rack,const Walker &walker,Frame &active) {
    auto &lot=lots.at(plot);
    auto &w=house(plot);
    if(!w.panel || w.panel->solid().body.field().domain!=Panel::first+plot ||
       Panel::stored(w.panel->solid())==rack) throw std::invalid_argument("Invalid panel move");
    auto next=std::make_shared<MaterialAssembly>(*w.panel);
    next->place(Panel::first+plot,Panel::socket(rack));
    auto eye=walker.eye+(lots.at(focus).origin-lot.origin);
    auto b=Panel::bounds(next->solid());
    if(eye.x>b.lo.x-.22 && eye.x<b.hi.x+.22 && eye.z>b.lo.z-.22 && eye.z<b.hi.z+.22)
        throw std::invalid_argument("Panel destination occupied");
    World proposal=w;
    proposal.panel=next;
    auto view=build(provider,proposal,Layout::village);
    auto air=view.air;
    std::shared_ptr<const Scene> exterior;
    Shell shell{};
    if(lot.exterior) {
        auto grid=provider==Style::grid ? Frame{} : build(Style::grid,proposal,Layout::village);
        auto &display=provider==Style::grid ? view : grid;
        shell=display.shell;
        exterior=std::make_shared<Scene>(display.geometry);
    }
    // No allocations after this point. The immutable old owner remains readable.
    static_assert(std::is_nothrow_move_assignable_v<Frame>);
    w.panel=std::move(next);
    lot.air=std::move(air);
    lot.exterior=std::move(exterior);
    lot.shell=shell;
    if(plot==focus) active=std::move(view);
}
void Village::rebuild(unsigned i, bool graphics) {
    auto &lot = lots.at(i);
    auto view = build(provider, house(i), Layout::village);
    lot.air = std::move(view.air);
    if (graphics) {
        // Keep remote surfaces compact even in the triangle client. This view
        // is never used for collision, atmospheric queries or picking.
        if (provider != Style::grid)
            view = build(Style::grid, house(i), Layout::village);
        lot.shell=view.shell;
        lot.exterior = std::make_shared<Scene>(std::move(view.geometry));
    }
}
Scene Village::backdrop() {
    Scene scene;
    // Meadow beyond the last road, slightly below the detailed plots.
    scene.items.push_back({scenery, Box{Vec{-120, -1, -120}, Vec{180, -.01, 180}}, 0x01698235});
    // Distant tree line beyond the walkable boundary, for orientation.
    for (int i = 0; i < 168; ++i) {
        double angle = i * 2.4, radius = 52 + 12 * std::sin(i * 31.3);
        Vec tree{28 + radius * std::cos(angle), 0, 24 + radius * std::sin(angle)};
        if (tree.x > -10 && tree.x < 66 && tree.z > -12 && tree.z < 59)
            continue;
        auto p = tree;
        double h = 8 + 4 * std::sin(i * 1.7);
        scene.items.push_back({scenery, Box{p - Vec{.18, .05, .18}, p + Vec{.18, h, .18}}, 0x03553520});
        for (int k = 0; k < 6; ++k) {
            double r = h * (.22 - .03 * k), y = h * (.24 + .13 * k);
            scene.items.push_back({scenery, Box{p + Vec{-r, y, -r}, p + Vec{r, y + h * .18, r}},
                                   i % 2 ? 0x022e6339u : 0x025d802cu});
        }
    }
    return scene;
}
bool Village::tick(AtmosphereWork *work, OutdoorSearch search) {
    std::vector<Shelter> sites;
    sites.reserve(lots.size());
    auto pieces = [](const World &w) {
        return w.wood.number(Timber::Place::fire) + int(w.starterJ > 0);
    };
    std::vector<std::pair<unsigned, int>> loaded;
    for (unsigned i = 0; i < lots.size(); ++i) {
        auto &w = house(i);
        sites.push_back({w, lots[i].air, lots[i].origin});
        if (w.burning)
            loaded.emplace_back(i, pieces(w));
    }
    tickShelters(sites, World::step, work, search);
    bool changed = false;
    for (auto [i, count] : loaded)
        if (pieces(house(i)) != count) {
            rebuild(i, bool(lots[i].exterior));
            changed = true;
        }
    return changed;
}
void Village::apply(Action action) {
    if (action == Action::rain || action == Action::wind || action == Action::reverse ||
        action == Action::daylight) {
        for (unsigned i = 0; i < lots.size(); ++i)
            house(i).apply(action);
    } else
        current.apply(action);
}
unsigned Village::fires() const {
    unsigned count = 0;
    for (unsigned i = 0; i < lots.size(); ++i)
        count += house(i).burning;
    return count;
}
double Village::smoke(Vec point) const {
    double value = current.concentration(point);
    if (World::indoors(point))
        return value;
    for (unsigned i = 0; i < lots.size(); ++i)
        if (i != focus)
            value += house(i).airState.plumes.density(point + (lots[focus].origin - lots[i].origin));
    return value;
}
bool Village::cross(Walker &walker, const Frame &departing) {
    auto &p = walker.eye;
    unsigned next = focus;
    bool free = current.wood.find(Timber::Place::hand) < 0;
    if (free && p.x < -7 && focus % columns)
        --next;
    if (free && p.x >= 7 && focus % columns + 1 < columns && focus + 1 < lots.size())
        ++next;
    if (free && p.z < -8.5 && next >= columns)
        next -= columns;
    if (free && p.z >= 7.5 && next + columns < lots.size())
        next += columns;
    bool changed = next != focus;
    if (changed) {
        // Retain the actual openings, including edits made during pause.
        // Only the distant visual needs a conversion in the mesh host.
        auto &old = lots[focus];
        old.air = departing.air;
        if(provider==Style::grid) {
            old.shell=departing.shell;
            old.exterior=std::make_shared<Scene>(departing.geometry);
        } else {
            auto view=build(Style::grid,current,Layout::village);
            old.shell=view.shell;
            old.exterior=std::make_shared<Scene>(std::move(view.geometry));
        }
        std::swap(current, lots[focus].stored);
        p = p + (lots[focus].origin - lots[next].origin);
        focus = next;
        std::swap(current, lots[focus].stored);
    }
    p.x = std::clamp(p.x, -7., 6.999999);
    p.z = std::clamp(p.z, -8.5, 7.499999);
    return changed;
}
save::Bytes Village::encode(const Walker &eye) const {
    using records::valid;
    valid(lots.size() == playable && focus < playable);
    records::Writer body;
    body.put(focus);
    body.vec(eye.eye);
    body.real(eye.yaw);
    body.real(eye.pitch);
    for (unsigned i = 0; i < playable; ++i) {
        valid(lots[i].origin == placement(i));
        auto part = house(i).saveCabin(lots[i].origin);
        body.put(unsigned(part.size()));
        body.data.insert(body.data.end(), part.begin(), part.end());
    }
    valid(body.data.size() <= save::maxBytes - 8);
    records::Writer file;
    file.put(version);
    file.put(records::checksum(body.data));
    file.data.insert(file.data.end(), body.data.begin(), body.data.end());
    return std::move(file.data);
}
Village Village::decode(records::View bytes, Style style, Walker &walker,bool walls) {
    using records::valid;
    records::Reader r{bytes};
    valid(bytes.size() <= save::maxBytes && r.get() == version);
    auto hash = r.get();
    valid(hash == records::checksum(r.rest));
    Village next;
    next.provider = style;
    next.lots.resize(playable);
    next.focus = r.get();
    Walker eye{r.vec(), r.real(), r.real()};
    auto p = eye.eye;
    valid(next.focus < playable && p.x >= -7 && p.x < 7 && p.z >= -8.5 && p.z < 7.5 &&
          p.y >= .5 && p.y <= 1.6 && std::abs(eye.pitch) <= 1.48);
    ObstacleField field;
    for (unsigned i = 0; i < playable; ++i) {
        auto &lot = next.lots[i];
        lot.origin = placement(i);
        auto &w = next.house(i);
        w = World::loadCabin(r.take(r.get()), i == next.focus ? p : Walker{}.eye, style, lot.origin);
        valid(bool(w.panel)==walls && (!walls || w.panel->solid().body.field().domain==Panel::first+i));
        valid(w.range() && !w.legacyOxygen && (i == next.focus || w.wood.find(Timber::Place::hand) < 0));
        auto &first = next.house(0);
        valid(w.raining == first.raining && w.day == first.day && w.windy == first.windy &&
              w.reversed == first.reversed && w.airState.seconds == first.airState.seconds);
        next.rebuild(i, true);
        field.add(lot.air.obstacles, lot.origin);
    }
    valid(r.rest.empty());
    field.indexPlacements();
    auto obstacles = std::make_shared<const ObstacleField>(std::move(field));
    for (unsigned i = 0; i < playable; ++i)
        next.house(i).airState.plumes.rebind(obstacles);
    walker = eye;
    return next;
}
} // namespace clearing
