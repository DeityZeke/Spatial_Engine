#include "transfer.hpp"
#include <type_traits>
#include <limits>

namespace spatial {
namespace {
void require(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid material transfer");
}
bool close(double a, double b) {
    return std::isfinite(a) && std::isfinite(b) &&
           std::abs(a - b) <= 1e-10 * (1 + std::max(std::abs(a), std::abs(b)));
}
std::vector<Fragment> whole(std::span<const ThermalMaterial> input) {
    std::vector<Fragment> result;
    for (size_t i = 0; i < input.size(); i++) {
        alignedBox(input[i].support);
        result.push_back({input[i].support, i});
    }
    return result;
}
std::shared_ptr<const Domains> snapshot(Revision rev, Domain first) {
    return std::make_shared<const Domains>(rev, std::span(&first, 1));
}
} // namespace

Inventory SolidPart::inventory(std::optional<size_t> source) const {
    Inventory result;
    for (auto &r : body.field().regions) {
        if (source && fragments[r.value.material].source != *source)
            continue;
        double v = volume(r.support);
        result.volume += v;
        result.mass += v * (*body.materials)[r.value.material].density;
        result.capacity += r.value.capacity;
        result.energy += r.value.joules;
    }
    return result;
}
SolidPart MaterialAssembly::build(DomainId id, Revision rev, Rigid pose, double ref,
                                  std::vector<Fragment> parts) const {
    require(!parts.empty() && parts.size() <= ThermalBody::limit);
    Scene scene;
    std::vector<ThermalMaterial> blocks;
    for (auto part : parts) {
        auto block = original.at(part.source);
        block.support = part.support;
        blocks.push_back(block);
        auto label = static_cast<std::uint32_t>(part.source + 1);
        if (kind == SolidGeometry::grid)
            gridBox(scene, part.support, label, 0xffffff);
        else if (kind == SolidGeometry::mesh)
            meshBox(scene, part.support, label, 0xffffff);
        else
            scene.items.push_back({label, part.support, 0xffffff});
    }
    auto space = snapshot(rev, {id, 0, pose, std::make_shared<const Obstacles>(scene)});
    return {std::move(scene), std::move(parts), ThermalBody(id, space, std::move(blocks), ref)};
}
MaterialAssembly::MaterialAssembly(SolidGeometry geometry, DomainId id, Rigid pose,
                                   std::vector<ThermalMaterial> blocks, double ref)
    : kind(geometry), original(std::move(blocks)), root(build(id, 1, pose, ref, whole(original))),
      lastId(id) {}

namespace {
void combine(HeatBudget &total, const HeatBudget &p) {
    total.stored += p.stored;
    total.supplied += p.supplied;
    total.exported += p.exported;
    total.transferred += p.transferred;
}
} // namespace
HeatBudget MaterialAssembly::budget() const {
    auto total = root.body.budget();
    for (auto &[id, p] : detached)
        combine(total, p.body.budget());
    return total;
}
SolidPart &MaterialAssembly::owner(DomainId id) {
    if (root.body.id == id)
        return root;
    require(detached.contains(id));
    return detached.at(id);
}
ThermalBody &MaterialAssembly::select(DomainId id) {
    return owner(id).body;
}
void MaterialAssembly::checkLimits(EditBudget limit) const {
    constexpr EditBudget hard{};
    require(detached.size() + 1 <= std::min(hard.domains, limit.domains));
    size_t fragments = root.fragments.size(), cells = root.body.cells->size();
    for (auto &[key, p] : detached) {
        fragments += p.fragments.size();
        cells += p.body.cells->size();
    }
    require(fragments <= std::min(hard.fragments, limit.fragments) &&
            cells <= std::min(hard.regions, limit.regions));
}
void MaterialAssembly::advance(DomainId id, Heating h) {
    auto &body = select(id);
    if (!h.watts || !h.spacing || (1 + detached.size()) * ThermalBody::limit <= EditBudget{}.regions) {
        body.advance(h);
        return;
    }
    auto next = body;
    next.advance(h);
    size_t total = root.body.cells->size() + next.cells->size() - body.cells->size();
    for (auto &[key, p] : detached)
        total += p.body.cells->size();
    require(total <= EditBudget{}.regions);
    body = std::move(next);
}
void MaterialAssembly::refine(DomainId id, Box local, double spacing) {
    auto staged = *this;
    staged.select(id).refine(local, spacing);
    staged.checkLimits({});
    *this = std::move(staged);
}
// The caller stages the complete assembly before rebuilding this shared snapshot.
void MaterialAssembly::refresh(Revision revision) {
    std::vector<Domain> frames;
    std::vector<const SolidPart *> owners;
    auto add = [&](const SolidPart &p) {
        auto &a = p.body.pose();
        for (auto *q : owners) {
            auto &b = q->body.pose();
            // Canonical support is already disjoint when transforms coincide.
            if (a.origin == b.origin && a.x == b.x && a.y == b.y && a.z == b.z)
                continue;
            auto relative = a.relativeTo(b);
            for (auto &f : p.fragments) {
                auto projected = relative.bounds(f.support);
                for (auto &g : q->fragments)
                    require(!volume(intersection(projected, g.support)));
            }
        }
        owners.push_back(&p);
        frames.push_back(p.body.frames->get(p.body.id));
    };
    add(root);
    for (auto &[id, p] : detached)
        add(p);
    auto all = std::make_shared<const Domains>(revision, frames);
    root.body.frames = all;
    for (auto &[id, p] : detached)
        p.body.frames = all;
}
void MaterialAssembly::place(DomainId id, Rigid pose) {
    require(detached.empty() || id != root.body.id);
    auto staged = *this;
    auto &moving = staged.select(id);
    auto rev = root.body.frames->revision() + 1;
    auto record = moving.frames->get(id);
    record.local = pose;
    if (id != root.body.id)
        staged.root.body.log = root.body.log.stage(
            root.body.log.revision(), 3,
            {{id, Channel::pose, Support(moving.extent, moving.pose()), Support(moving.extent, pose)}});
    moving.place(snapshot(rev, record));
    staged.refresh(rev);
    *this = std::move(staged);
}
void MaterialAssembly::cut(Box local, DomainId newId, TransferWork *work) {
    cutFrom(root.body.id, local, newId, work);
}
void MaterialAssembly::reattach(TransferWork *work) {
    require(detached.size() == 1);
    join(detached.begin()->first, work);
}
void MaterialAssembly::cutFrom(DomainId from, Box local, DomainId newId, TransferWork *work,
                               EditBudget limit) {
    require(newId > lastId && newId < std::numeric_limits<DomainId>::max() &&
            detached.size() + 2 <= std::min(EditBudget{}.domains, limit.domains));
    replace(from, local, newId, false, work, limit);
}
void MaterialAssembly::join(DomainId returning, TransferWork *work, EditBudget limit) {
    require(detached.contains(returning));
    replace(root.body.id, {}, returning, true, work, limit);
}
void MaterialAssembly::replace(DomainId id, Box cut, DomainId newId, bool joining, TransferWork *work,
                               EditBudget limit) {
    auto &source = owner(id);
    auto &before = source.body;
    auto rev = before.frames->revision() + 1;
    auto pose = before.pose();
    Partition parts;
    auto returning = joining ? &detached.at(newId) : nullptr;
    if (joining) {
        parts.remainder = source.fragments;
        parts.remainder.insert(parts.remainder.end(), returning->fragments.begin(),
                               returning->fragments.end());
    } else {
        std::vector<Box> filled;
        for (auto &part : source.fragments)
            filled.push_back(part.support);
        parts = partition(filled, cut);
        for (auto *group : {&parts.remainder, &parts.removed})
            for (auto &p : *group)
                p.source = source.fragments[p.source].source;
    }
    auto next = build(id, rev, pose, before.reference, recoverSupport(std::move(parts.remainder)));
    std::optional<SolidPart> other;
    if (!joining)
        other = build(newId, rev, pose, before.reference, recoverSupport(std::move(parts.removed)));
    // Clip against the destination material slabs. The two local coordinate
    // systems coincide at the join, even after independent world motion.
    std::vector<HeatRegion> retained, taken;
    TransferWork cost;
    auto distribute = [&](const SolidPart &from) {
        for (auto &cell : from.body.field().regions) {
            auto source = from.fragments[cell.value.material].source;
            double fraction = 0;
            size_t count = 0;
            auto clip = [&](const SolidPart &to, std::vector<HeatRegion> &output) {
                for (size_t i = 0; i < to.fragments.size(); i++) {
                    auto &part = to.fragments[i];
                    if (part.source != source)
                        continue;
                    auto b = intersection(part.support, cell.support);
                    double share = volume(b) / volume(cell.support);
                    if (!share)
                        continue;
                    require(output.size() < ThermalBody::limit);
                    output.push_back(
                        {b, {i, cell.value.capacity * share, cell.value.joules * share}, cell.active});
                    fraction += share;
                    count++;
                }
            };
            clip(next, retained);
            if (other)
                clip(*other, taken);
            require(close(fraction, 1));
            if (count > 1)
                cost.splitRegions++;
        }
    };
    distribute(source);
    if (joining)
        distribute(*returning);
    cost.stagingBytes =
        (taken.capacity() + retained.capacity()) * sizeof(HeatRegion) +
        (next.fragments.capacity() + (other ? other->fragments.capacity() : 0)) * sizeof(Fragment);
    require(cost.stagingBytes <= std::min(limit.stagingBytes, EditBudget{}.stagingBytes));
    auto balance = before.budget();
    if (joining) {
        combine(balance, returning->body.budget());
        // No internal transfer remains once the last piece is back. Check the
        // combined energy against external inputs and exports in prepare().
        if (detached.size() == 1)
            balance.transferred = 0;
    }
    auto changes = [&](DomainId who, std::optional<Support> old, std::optional<Support> now) {
        std::vector<Change> list;
        for (auto c : {Channel::geometry, Channel::temperature, Channel::representation})
            list.push_back({who, c, old, now});
        return list;
    };
    auto delta = changes(id, Support(before.extent, pose), Support(next.body.extent, pose));
    auto child = joining ? changes(newId, Support(returning->body.extent, returning->body.pose()), {})
                         : changes(newId, {}, Support(cut, pose));
    delta.insert(delta.end(), child.begin(), child.end());
    auto prepare = [&](ThermalBody &b, std::vector<HeatRegion> &&cells, HeatBudget ledger, Journal journal) {
        ledger.stored = 0;
        for (auto &cell : cells) {
            require(cell.value.capacity > 0 && std::isfinite(b.degrees(cell.value)));
            ledger.stored += cell.value.joules;
        }
        require(ledger.balanced());
        b.cells = std::make_shared<const std::vector<HeatRegion>>(std::move(cells));
        b.ledger = ledger;
        b.log = std::move(journal);
        b.fieldRevision = b.log.revision();
    };
    if (other) {
        HeatBudget incoming;
        for (auto &r : taken)
            incoming.transferred += r.value.joules;
        balance.transferred -= incoming.transferred;
        prepare(other->body, std::move(taken), incoming, other->body.log.stage(1, 3, std::move(child)));
    }
    auto staged = *this;
    if (id != root.body.id)
        staged.root.body.log = root.body.log.stage(root.body.log.revision(), 3, delta);
    prepare(next.body, std::move(retained), balance,
            before.log.stage(before.log.revision(), 3, std::move(delta)));
    for (size_t i = 0; i < original.size(); i++) {
        auto sum = [&](const SolidPart &a, const SolidPart *b) {
            auto x = a.inventory(i), y = b ? b->inventory(i) : Inventory{};
            return Inventory{x.volume + y.volume, x.mass + y.mass, x.capacity + y.capacity,
                             x.energy + y.energy};
        };
        auto old = sum(source, returning), now = sum(next, other ? &*other : nullptr);
        require(close(old.volume, now.volume) && close(old.mass, now.mass) &&
                close(old.capacity, now.capacity) && close(old.energy, now.energy));
    }
    staged.owner(id) = std::move(next);
    if (other) {
        staged.detached.emplace(newId, std::move(*other));
        staged.lastId = newId;
    } else
        staged.detached.erase(newId);
    staged.checkLimits(limit);
    staged.refresh(rev);
    require(staged.budget().balanced());
    static_assert(std::is_nothrow_move_assignable_v<MaterialAssembly>);
    *this = std::move(staged);
    if (work)
        *work = cost;
}
} // namespace spatial
