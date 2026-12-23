#include "transfer.hpp"
#include <type_traits>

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
std::shared_ptr<const Domains> snapshot(Revision rev, Domain first, std::optional<Domain> second = {}) {
    std::array entries{first, second.value_or(Domain{})};
    return std::make_shared<const Domains>(rev, std::span(entries).first(second ? 2 : 1));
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

HeatBudget MaterialAssembly::budget() const {
    auto total = root.body.budget();
    if (detached) {
        auto &p = detached->body.budget();
        total.stored += p.stored;
        total.supplied += p.supplied;
        total.exported += p.exported;
        total.transferred += p.transferred;
    }
    return total;
}
ThermalBody &MaterialAssembly::select(DomainId id) {
    if (root.body.id == id)
        return root.body;
    require(detached && detached->body.id == id);
    return detached->body;
}
void MaterialAssembly::place(DomainId id, Rigid pose) {
    auto &moving = select(id);
    auto &frames = *root.body.frames;
    auto record = frames.get(id);
    record.local = pose;
    if (!detached) {
        moving.place(snapshot(frames.revision() + 1, record));
        return;
    }
    require(id == detached->body.id);
    auto projected = pose.relativeTo(root.body.pose()).bounds(moving.extent);
    for (auto part : root.fragments)
        require(!volume(intersection(projected, part.support)));
    auto next = snapshot(frames.revision() + 1, frames.get(root.body.id), record);
    auto staged = root.body.log.stage(
        root.body.log.revision(), 3,
        {{id, Channel::pose, Support(moving.extent, moving.pose()), Support(moving.extent, pose)}});
    moving.place(next);
    root.body.frames = std::move(next);
    root.body.log = std::move(staged);
}
void MaterialAssembly::cut(Box local, DomainId newId, TransferWork *work) {
    require(!detached && newId > lastId);
    replace(local, newId, work);
}
void MaterialAssembly::reattach(TransferWork *work) {
    require(detached.has_value());
    replace(detached->body.extent, detached->body.id, work);
}
void MaterialAssembly::replace(Box cut, DomainId newId, TransferWork *work) {
    bool joining = detached.has_value();
    auto &before = root.body;
    auto id = before.id;
    auto rev = before.frames->revision() + 1;
    auto pose = before.pose();
    Partition parts;
    if (joining)
        parts.remainder = whole(original);
    else {
        std::vector<Box> filled;
        for (auto &b : original)
            filled.push_back(b.support);
        parts = partition(filled, cut);
    }
    auto next = build(id, rev, pose, before.reference, std::move(parts.remainder));
    std::optional<SolidPart> other;
    if (!joining) {
        other = build(newId, rev, pose, before.reference, std::move(parts.removed));
        auto both = snapshot(rev, next.body.frames->get(id), other->body.frames->get(newId));
        next.body.frames = other->body.frames = both;
    }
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
    distribute(root);
    if (joining)
        distribute(*detached);
    cost.stagingBytes =
        (taken.capacity() + retained.capacity()) * sizeof(HeatRegion) +
        (next.fragments.capacity() + (other ? other->fragments.capacity() : 0)) * sizeof(Fragment);
    auto balance = budget();
    auto changes = [&](DomainId who, std::optional<Support> old, std::optional<Support> now) {
        std::vector<Change> list;
        for (auto c : {Channel::geometry, Channel::temperature, Channel::representation})
            list.push_back({who, c, old, now});
        return list;
    };
    auto delta = changes(id, Support(before.extent, pose), Support(next.body.extent, pose));
    auto child = joining ? changes(newId, Support(cut, detached->body.pose()), {})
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
    prepare(next.body, std::move(retained), balance,
            before.log.stage(before.log.revision(), 3, std::move(delta)));
    for (size_t i = 0; i < original.size(); i++) {
        auto sum = [&](const SolidPart &a, const std::optional<SolidPart> &b) {
            auto x = a.inventory(i), y = b ? b->inventory(i) : Inventory{};
            return Inventory{x.volume + y.volume, x.mass + y.mass, x.capacity + y.capacity,
                             x.energy + y.energy};
        };
        auto old = sum(root, detached), now = sum(next, other);
        require(close(old.volume, now.volume) && close(old.mass, now.mass) &&
                close(old.capacity, now.capacity) && close(old.energy, now.energy));
    }
    static_assert(std::is_nothrow_move_assignable_v<SolidPart> &&
                  std::is_nothrow_move_assignable_v<std::optional<SolidPart>>);
    root = std::move(next);
    detached = std::move(other);
    lastId = newId;
    if (work)
        *work = cost;
}
} // namespace spatial
