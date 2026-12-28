#include "transfer.hpp"
#include <type_traits>
#include <limits>
#include <chrono>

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
// Original labels survive cut, reordering and recovery. A source may occupy
// many slabs, each of which contributes one box or twelve triangles.
std::shared_ptr<const Obstacles> materialIndex(DomainId id, size_t sources, const Scene &scene,
                                               const SolidPart *prior, PageWork *work) {
    constexpr size_t width = 32;
    auto slot = [](const Item &item) { return (item.id - 1) / width; };
    if (sources < 64 || scene.items.size() < 32 ||
        !std::is_sorted(
            scene.items.begin(), scene.items.end(), [&](auto &a, auto &b) { return slot(a) < slot(b); }))
        return std::make_shared<const Obstacles>(scene);
    std::shared_ptr<const Obstacles> base;
    std::span<const Item> old, now(scene.items);
    if (prior) {
        auto &index = prior->body.snapshot()->get(id).geometry;
        if (index->pageCount()) {
            base = index;
            old = prior->scene.items;
        }
    }
    size_t count = (sources + width - 1) / width;
    std::vector<GeometryPage> changes;
    changes.reserve(count);
    for (size_t i = 0; i < count; i++) {
        auto take = [&](std::span<const Item> &input) {
            size_t n = 0;
            while (n < input.size() && slot(input[n]) == i)
                ++n;
            auto page = input.first(n);
            input = input.subspan(n);
            return page;
        };
        auto a = take(old), b = take(now);
        if (!std::equal(a.begin(), a.end(), b.begin(), b.end()))
            changes.push_back({i, b});
    }
    return Obstacles::publish(count, changes, base, work);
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
SolidPart MaterialAssembly::build(SolidGeometry kind, const std::vector<ThermalMaterial> &original,
                                  DomainId id, Revision rev, Rigid pose, double ref,
                                  std::vector<Fragment> parts, const SolidPart *prior, PageWork *work) {
    require(!parts.empty() && parts.size() <= ThermalBody::limit);
    Scene scene;
    std::vector<ThermalMaterial> blocks;
    blocks.reserve(parts.size());
    scene.items.reserve(parts.size() * (kind == SolidGeometry::mesh ? 12 : 1));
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
    auto space = snapshot(rev, {id, 0, pose, materialIndex(id, original.size(), scene, prior, work)});
    return {std::move(scene), std::move(parts), ThermalBody(id, space, std::move(blocks), ref)};
}
MaterialAssembly::MaterialAssembly(SolidGeometry geometry, DomainId id, Rigid pose,
                                   std::vector<ThermalMaterial> blocks, double ref)
    : kind(geometry), original(std::move(blocks)),
      root(build(kind, original, id, 1, pose, ref, whole(original))), lastId(id) {}
MaterialAssembly::MaterialAssembly(SolidGeometry geometry, std::vector<ThermalMaterial> blocks,
                                   SolidPart first, DomainId last)
    : kind(geometry), original(std::move(blocks)), root(std::move(first)), lastId(last) {}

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
    auto &body = select(id);
    auto next = body;
    next.refine(local, spacing);
    size_t total = root.body.cells->size() + next.cells->size() - body.cells->size();
    for (auto &[key, p] : detached)
        total += p.body.cells->size();
    require(total <= EditBudget{}.regions);
    body = std::move(next);
}
std::shared_ptr<const Domains> MaterialAssembly::prepareFrames(Revision rev, EditBudget limit,
                                                               Changes edits) const {
    struct View {
        const SolidPart &part;
        const ThermalBody &body;
        const Rigid &pose;
        bool changed;
    };
    std::vector<View> owners;
    std::vector<Domain> frames;
    owners.reserve(detached.size() + 2);
    // The first split and checkpoint restore have no paged base.
    const bool incremental = (edits.replacement || edits.moving || !edits.placements.empty()) && !detached.empty();
    frames.reserve(incremental ? 2 : detached.size() + 2);
    size_t fragments = 0, regions = 0;
    HeatBudget total;
    // During decode there is no trusted prior snapshot. Recheck all pairs.
    const bool fresh = !edits.replacement && !edits.moving && edits.placements.empty();
    auto add = [&](const SolidPart &p) {
        if (p.body.id == edits.retired)
            return;
        bool replace = edits.replacement && p.body.id == edits.replacement->body.id;
        bool move = edits.moving && p.body.id == edits.moving->id;
        auto &part = replace ? *edits.replacement : p;
        auto &body = move ? *edits.moving : part.body;
        if (owners.empty())
            total = body.budget();
        else
            combine(total, body.budget());
        fragments += part.fragments.size();
        regions += body.cells->size();
        auto pose = std::find_if(edits.placements.begin(), edits.placements.end(),
                                 [&](const Domain &d) {return d.id == body.id;});
        const bool placed = pose != edits.placements.end();
        owners.push_back({part, body, placed ? pose->local : body.pose(),
                          fresh || replace || move || placed || &p == edits.added});
        if (!incremental || owners.back().changed)
            frames.push_back(placed ? *pose : body.frames->get(body.id));
    };
    add(root);
    for (auto &[id, p] : detached)
        add(p);
    if (edits.added)
        add(*edits.added);
    constexpr EditBudget hard{};
    require(owners.size() <= std::min(hard.domains, limit.domains) &&
            fragments <= std::min(hard.fragments, limit.fragments) &&
            regions <= std::min(hard.regions, limit.regions) && total.balanced());
    for (size_t i = 0; i < owners.size(); i++) {
        auto &p = owners[i];
        auto &a = p.pose;
        for (size_t j = 0; j < i; j++) {
            auto &q = owners[j];
            if (!p.changed && !q.changed)
                continue;
            auto &b = q.pose;
            if (a.origin == b.origin && a.x == b.x && a.y == b.y && a.z == b.z)
                continue;
            auto relative = a.relativeTo(b);
            for (auto &f : p.part.fragments) {
                auto projected = relative.bounds(f.support);
                if (!volume(intersection(projected, q.body.extent)))
                    continue;
                for (auto &g : q.part.fragments)
                    require(!volume(intersection(projected, g.support)));
            }
        }
    }
    if (incremental) {
        std::span<const DomainId> retired(&edits.retired, edits.retired ? 1 : 0);
        return root.body.frames->updated(rev - 1, frames, retired);
    }
    return Domains::paged(rev, frames);
}
void MaterialAssembly::publishFrames(const std::shared_ptr<const Domains> &frames) noexcept {
    root.body.frames = frames;
    for (auto &[id, p] : detached)
        p.body.frames = frames;
}
void MaterialAssembly::place(DomainId id, Rigid pose) {
    require(detached.empty() || id != root.body.id);
    auto &body = select(id);
    auto moving = body;
    auto rev = root.body.frames->revision() + 1;
    auto record = moving.frames->get(id);
    record.local = pose;
    std::optional<Journal> log;
    if (id != root.body.id)
        log = root.body.log.stage(
            root.body.log.revision(), 3,
            {{id, Channel::pose, Support(moving.extent, moving.pose()), Support(moving.extent, pose)}});
    moving.place(snapshot(rev, record));
    auto frames = prepareFrames(rev, {}, {.moving = &moving});
    static_assert(std::is_nothrow_move_assignable_v<ThermalBody>);
    body = std::move(moving);
    if (log)
        root.body.log = std::move(*log);
    publishFrames(frames);
}
void MaterialAssembly::placeBatch(Revision expected, std::span<const std::pair<DomainId,Rigid>> poses) {
    require(expected == root.body.frames->revision() && expected < std::numeric_limits<Revision>::max()
            && !poses.empty() && poses.size() <= 1 + detached.size());
    std::vector<Domain> placements;
    std::vector<Change> changes;
    std::vector<std::pair<ThermalBody *, Journal>> updates;
    for (const auto &[id,pose] : poses) {
        require((id == root.body.id || detached.contains(id)) &&
                std::none_of(placements.begin(),placements.end(),[&](const Domain &d){return d.id == id;}));
        pose.validate();
        auto &b = select(id);
        placements.push_back({id,0,pose,b.frames->get(id).geometry});
        changes.push_back({id,Channel::pose,Support(b.extent,b.pose()),Support(b.extent,pose)});
        if (id != root.body.id)
            updates.emplace_back(&b,b.log.stage(b.log.revision(),3,{changes.back()}));
    }
    updates.emplace_back(&root.body,root.body.log.stage(root.body.log.revision(),3,std::move(changes)));
    auto frames = prepareFrames(expected+1, {}, {.placements=placements});
    static_assert(std::is_nothrow_move_assignable_v<Journal>);
    for (auto &[body,log] : updates) body->log=std::move(log);
    publishFrames(frames);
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
    using Clock = std::chrono::steady_clock;
    TransferWork cost;
    auto last = work ? Clock::now() : Clock::time_point{};
    auto mark = [&](double &value) {
        if (!work)
            return;
        auto end = Clock::now();
        value += std::chrono::duration<double, std::micro>(end - last).count();
        last = end;
    };
    auto &source = owner(id);
    auto &before = source.body;
    auto rev = before.frames->revision() + 1;
    auto pose = before.pose();
    Partition parts;
    auto returning = joining ? &detached.at(newId) : nullptr;
    mark(cost.discoveryUs);
    if (joining) {
        parts.remainder.reserve(source.fragments.size() + returning->fragments.size());
        parts.remainder.insert(parts.remainder.end(), source.fragments.begin(), source.fragments.end());
        parts.remainder.insert(parts.remainder.end(), returning->fragments.begin(),
                               returning->fragments.end());
    } else {
        std::vector<Box> filled;
        filled.reserve(source.fragments.size());
        for (auto &part : source.fragments)
            filled.push_back(part.support);
        parts = partition(filled, cut);
        for (auto *group : {&parts.remainder, &parts.removed})
            for (auto &p : *group)
                p.source = source.fragments[p.source].source;
    }
    mark(cost.partitionUs);
    parts.remainder = recoverSupport(std::move(parts.remainder));
    if (!joining)
        parts.removed = recoverSupport(std::move(parts.removed));
    mark(cost.recoveryUs);
    auto next = build(kind, original, id, rev, pose, before.reference, std::move(parts.remainder), &source,
                      &cost.retainedIndex);
    std::optional<SolidPart> other;
    if (!joining)
        other = build(kind, original, newId, rev, pose, before.reference, std::move(parts.removed), nullptr,
                      &cost.detachedIndex);
    mark(cost.buildUs);
    // Clip against the destination material slabs. The two local coordinate
    // systems coincide at the join, even after independent world motion.
    std::vector<HeatRegion> retained, taken;
    retained.reserve(next.fragments.size());
    if (other)
        taken.reserve(other->fragments.size());
    // recoverSupport groups fragments by source. Prefix offsets retain
    // the previous per-cell clipping and accumulation order.
    auto offsets = [&](const SolidPart &p) {
        std::vector<size_t> result(original.size() + 1);
        size_t n = 0;
        for (size_t i = 0; i < original.size(); i++) {
            while (n < p.fragments.size() && p.fragments[n].source == i)
                n++;
            result[i + 1] = n;
        }
        require(n == p.fragments.size());
        return result;
    };
    auto kept = offsets(next);
    auto removed = other ? offsets(*other) : std::vector<size_t>{};
    auto distribute = [&](const SolidPart &from) {
        for (auto &cell : from.body.field().regions) {
            auto source = from.fragments[cell.value.material].source;
            double fraction = 0;
            size_t count = 0;
            auto clip = [&](const SolidPart &to, std::vector<HeatRegion> &output, const auto &range) {
                for (size_t i = range[source]; i < range[source + 1]; i++) {
                    auto &part = to.fragments[i];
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
            clip(next, retained, kept);
            if (other)
                clip(*other, taken, removed);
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
    mark(cost.clipUs);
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
        list.reserve(who == id ? 6 : 3);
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
    mark(cost.journalUs);
    std::optional<Journal> rootLog;
    if (id != root.body.id)
        rootLog = root.body.log.stage(root.body.log.revision(), 3, delta);
    prepare(next.body, std::move(retained), balance,
            before.log.stage(before.log.revision(), 3, std::move(delta)));
    mark(cost.journalUs);
    // Sum each participant separately so signed energies still add in the
    // same order as SolidPart::inventory, including near cancellation.
    auto inventory = [&](const SolidPart &part) {
        std::vector<Inventory> totals(original.size());
        for (auto &r : part.body.field().regions) {
            auto &sum = totals[part.fragments[r.value.material].source];
            double v = volume(r.support);
            sum.volume += v;
            sum.mass += v * (*part.body.materials)[r.value.material].density;
            sum.capacity += r.value.capacity;
            sum.energy += r.value.joules;
        }
        return totals;
    };
    auto oldTotals = inventory(source), newTotals = inventory(next);
    auto second = inventory(joining ? *returning : *other);
    for (size_t i = 0; i < original.size(); i++) {
        auto &old = oldTotals[i], &now = newTotals[i];
        auto &sum = joining ? old : now;
        sum.volume += second[i].volume;
        sum.mass += second[i].mass;
        sum.capacity += second[i].capacity;
        sum.energy += second[i].energy;
        require(close(old.volume, now.volume) && close(old.mass, now.mass) &&
                close(old.capacity, now.capacity) && close(old.energy, now.energy));
    }
    mark(cost.inventoryUs);
    auto removedOwner = joining ? detached.find(newId) : detached.end();
    auto frames = prepareFrames(rev, limit, {&next, other ? &*other : nullptr, joining ? newId : 0});
    mark(cost.placementUs);
    // A single map insertion has the strong exception guarantee and does
    // not invalidate source. No throwing work remains once it succeeds.
    if (other) {
        require(detached.emplace(newId, std::move(*other)).second);
        lastId = newId;
    }
    mark(cost.stageUs);
    static_assert(std::is_nothrow_move_assignable_v<SolidPart> && std::is_nothrow_move_assignable_v<Journal>);
    if (joining)
        detached.erase(removedOwner);
    source = std::move(next);
    if (rootLog)
        root.body.log = std::move(*rootLog);
    publishFrames(frames);
    mark(cost.commitUs);
    if (work)
        *work = cost;
}
ContactStep advanceContacts(std::span<SolidOwner> owners, std::span<const double> watts, double dt,
                            double bathK, double bath, std::span<const double> localDegrees,
                            std::span<const double> localWattsPerK, const RadiantExchange *radiation,
                            double resistance) {
    require(std::isfinite(resistance) && resistance >= 0);
    if (radiation)
        radiation->validate(owners);
    require(localWattsPerK.empty() || localWattsPerK.size() == owners.size());
    require(localDegrees.empty() || localDegrees.size() == owners.size());
    require(owners.size() == watts.size() && dt > 0 && bathK >= 0 && bath >= -273.15 &&
            std::isfinite(dt + bathK + std::abs(bath)));
    struct Site {
        Box world;
        double degrees, k, coupling, loss;
    };
    std::vector<Site> sites;
    ContactStep result;
    for (size_t i = 0; i < owners.size(); ++i) {
        auto &m = owners[i];
        require(m && m->pieces().empty() && m->definitions().size() == 1 &&
                m->solid().body.field().regions.size() == 1 && watts[i] >= 0 && std::isfinite(watts[i]));
        auto &b = m->solid().body;
        auto &p = b.pose();
        require(p.x == Rigid{}.x && p.y == Rigid{}.y && p.z == Rigid{}.z);
        auto &r = b.field().regions.front();
        double t = b.degrees(r.value);
        double h = localWattsPerK.empty() ? bathK : localWattsPerK[i];
        require(h >= 0 && std::isfinite(h));
        double ambient = localDegrees.empty() ? bath : localDegrees[i];
        require(std::isfinite(ambient) && ambient >= -273.15);
        Site a{{r.support.lo + p.origin, r.support.hi + p.origin},
               t,
               m->definitions()[0].conductivity,
               h,
               h * (t - ambient)};
        require(a.world.hi - a.world.lo == r.support.hi - r.support.lo);
        result.supplied += dt * watts[i];
        result.exported += dt * a.loss;
        for (size_t j = 0; j < i; ++j) {
            auto &other = sites[j];
            require(owners[j]->solid().body.field().domain != b.field().domain &&
                    !volume(intersection(a.world, other.world)));
            double g = faceConductance(a.world, other.world, a.k, other.k, resistance);
            if (!g)
                continue;
            double q = g * (t - other.degrees);
            a.loss += q;
            other.loss -= q;
            a.coupling += g;
            other.coupling += g;
            ++result.links;
            result.conducted += dt * std::abs(q);
        }
        sites.push_back(a);
    }
    if (radiation) {
        for (auto &link : radiation->links()) {
            auto &a = sites[link.a], &b = sites[link.b];
            double g = link.conductance(a.degrees, b.degrees);
            double wattsAB = g * (a.degrees - b.degrees);
            a.loss += wattsAB;
            b.loss -= wattsAB;
            a.coupling += g;
            b.coupling += g;
            result.radiated += dt * std::abs(wattsAB);
        }
    }
    // The old neighbours act as one equivalent bath during this explicit step.
    // The ordinary solver checks stability and journals each changed owner.
    std::vector<SolidOwner> next(owners.begin(), owners.end());
    for (size_t i = 0; i < sites.size(); ++i) {
        auto &s = sites[i];
        auto &r = owners[i]->solid().body.field().regions.front();
        require(dt * s.coupling <= r.value.capacity && std::isfinite(s.loss));
        if (!watts[i] && !s.loss && !r.active)
            continue;
        auto copy = std::make_shared<MaterialAssembly>(*owners[i]);
        double effective = s.coupling ? s.degrees - s.loss / s.coupling : 0;
        copy->advance(copy->solid().body.field().domain,
                      {dt, watts[i], r.support, 0, s.coupling / r.value.capacity, effective});
        next[i] = std::move(copy);
    }
    std::move(next.begin(), next.end(), owners.begin());
    return result;
}
} // namespace spatial
