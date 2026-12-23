#include "checkpoint.hpp"
#include <bit>
#include <chrono>
#include <limits>

namespace spatial {
namespace {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using View = std::span<const std::uint8_t>;
static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
constexpr U32 magic = 0x544d5053, version = 2, units = 0x000a4953; // SPMT, SI, grid exponent 10
constexpr size_t header = 24, materialBytes = 84, fixedOwner = 188, fragmentBytes = 52, regionBytes = 72;
void valid(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid material checkpoint");
}
bool near(double a, double b) {
    return std::isfinite(a) && std::isfinite(b) &&
           std::abs(a - b) <= 1e-11 * std::max(std::abs(a), std::abs(b));
}
// Accidental corruption check on the payload. No authenticity guarantee.
U32 checksum(View v) {
    U32 h = 2166136261u;
    for (auto b : v)
        h = (h ^ b) * 16777619u;
    return h;
}
struct Writer {
    save::Bytes data;
    void put(U32 x) {
        for (int i = 0; i < 4; i++)
            data.push_back(std::uint8_t(x >> (8 * i)));
    }
    void wide(U64 x) {
        put(U32(x));
        put(U32(x >> 32));
    }
    void real(double x) {
        valid(std::isfinite(x));
        wide(std::bit_cast<U64>(x));
    }
    void vec(Vec v) {
        real(v.x);
        real(v.y);
        real(v.z);
    }
    void box(Box b) {
        vec(b.lo);
        vec(b.hi);
    }
};
struct Reader {
    View rest;
    View take(size_t n) {
        valid(n <= rest.size());
        auto part = rest.first(n);
        rest = rest.subspan(n);
        return part;
    }
    U32 get() {
        auto b = take(4);
        return U32(b[0]) | (U32(b[1]) << 8) | (U32(b[2]) << 16) | (U32(b[3]) << 24);
    }
    U64 wide() {
        U64 lo = get();
        return lo | (U64(get()) << 32);
    }
    double real() {
        double x = std::bit_cast<double>(wide());
        valid(std::isfinite(x));
        return x;
    }
    Vec vec() { return {real(), real(), real()}; }
    Box box() { return {vec(), vec()}; }
};
U32 provider(SolidGeometry kind) {
    switch (kind) {
    case SolidGeometry::grid:
        return 1;
    case SolidGeometry::mesh:
        return 2;
    case SolidGeometry::boxes:
        return 3;
    }
    throw std::invalid_argument("unknown geometry");
}
} // namespace
save::Bytes MaterialCheckpoint::encode() const {
    auto &m = material;
    auto &root = m.root.body;
    valid(application.size() <= 65536);
    Writer w;
    w.data.reserve(512 + m.original.size() * materialBytes + application.size() +
                   regionBytes * (root.cells->size() + (m.piece() ? m.piece()->body.cells->size() : 0)));
    w.put(magic);
    w.put(version);
    w.put(units);
    w.put(0);
    w.put(0);
    w.put(provider(m.kind));
    w.wide(ticks);
    w.wide(root.frames->revision());
    w.wide(root.id);
    w.wide(m.lastId);
    w.put(U32(m.original.size()));
    w.put(U32(m.detached.size() + 1));
    w.real(root.reference);
    U32 index = 0;
    for (auto &a : m.original) {
        w.put(index++);
        w.box(a.support);
        w.real(a.density);
        w.real(a.specificHeat);
        w.real(a.conductivity);
        w.real(a.initial);
    }
    auto owner = [&](const SolidPart &part) {
        auto &b = part.body;
        valid(b.frames == root.frames);
        auto &d = b.frames->get(b.id);
        w.put(U32(fixedOwner + part.fragments.size() * fragmentBytes + b.cells->size() * regionBytes));
        w.wide(b.id);
        w.wide(d.parent);
        w.wide(b.frames->revision());
        w.wide(b.log.revision());
        w.wide(b.fieldRevision);
        w.vec(d.local.origin);
        w.vec(d.local.x);
        w.vec(d.local.y);
        w.vec(d.local.z);
        auto &l = b.ledger;
        w.real(l.initial);
        w.real(l.supplied);
        w.real(l.exported);
        w.real(l.stored);
        w.real(l.transferred);
        w.put(U32(b.materials->size()));
        w.put(U32(b.cells->size()));
        for (auto &f : part.fragments) {
            w.put(U32(f.source));
            w.box(f.support);
        }
        for (auto &r : *b.cells) {
            w.put(U32(r.value.material));
            w.put(r.active);
            w.box(r.support);
            w.real(r.value.capacity);
            w.real(r.value.joules);
        }
    };
    owner(m.root);
    for (auto &[key, p] : m.detached)
        owner(p);
    w.put(U32(application.size()));
    w.data.insert(w.data.end(), application.begin(), application.end());
    Writer lengths;
    lengths.put(U32(w.data.size()));
    lengths.put(checksum(View(w.data).subspan(header - 4)));
    std::copy(lengths.data.begin(), lengths.data.end(), w.data.begin() + 12);
    return std::move(w.data);
}

MaterialCheckpoint MaterialCheckpoint::decode(View bytes, RestoreWork *work) {
    valid(bytes.size() >= header && bytes.size() <= save::maxBytes);
    Reader in{bytes};
    valid(in.get() == magic);
    auto v = in.get();
    valid((v == 1 || v == version) && in.get() == units && in.get() == bytes.size());
    valid(in.get() == checksum(bytes.subspan(header - 4)));
    auto tag = in.get();
    valid(tag >= 1 && tag <= 3);
    auto kind = tag == 1 ? SolidGeometry::grid : tag == 2 ? SolidGeometry::mesh : SolidGeometry::boxes;
    auto ticks = in.wide(), rev = in.wide(), id = in.wide(), last = in.wide();
    auto materials = in.get(), owners = in.get();
    auto reference = in.real();
    constexpr auto max = std::numeric_limits<U64>::max();
    valid(rev && rev < max && id && last >= id && last < max &&
          (owners == 1 ||
           (owners >= 2 && owners <= (v == 1 ? 2 : EditBudget{}.domains) && last > id && rev >= owners)));
    valid(materials && materials <= ThermalBody::limit && materials * materialBytes <= in.rest.size());
    Box cut{};
    if (v == 1 && owners == 2)
        cut = in.box();
    std::vector<ThermalMaterial> blocks;
    for (U32 i = 0; i < materials; i++) {
        valid(in.get() == i);
        blocks.push_back({in.box(), in.real(), in.real(), in.real(), in.real()});
    }
    auto start = std::chrono::steady_clock::now();
    MaterialAssembly result(kind, id, {}, std::move(blocks), reference);
    auto initial = result.budget().initial;
    result.lastId = last;
    Partition legacy;
    if (v == 1 && owners == 2) {
        std::vector<Box> boxes;
        for (auto &m : result.original)
            boxes.push_back(m.support);
        legacy = partition(boxes, cut);
    }
    RestoreWork cost;
    auto elapsed = [&] {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };
    cost.rebuildMs = elapsed();
    std::vector<Fragment> seen;
    std::vector<U64> missing;
    for (auto &m : result.original)
        missing.push_back(alignedBox(m.support).count());
    U64 previous = 0;
    size_t cellCount = 0;
    double transferScale = 1;
    auto restore = [&](bool piece) {
        auto size = in.get();
        valid(size >= fixedOwner);
        Reader record{in.take(size - 4)};
        auto who = record.wide();
        valid((piece ? who > previous && who <= last : who == id) && record.wide() == 0 &&
              record.wide() == rev);
        previous = who;
        auto head = record.wide(), field = record.wide();
        valid(head && head < max && field && field <= head && (owners == 1 || field >= 2));
        Rigid pose{record.vec(), record.vec(), record.vec(), record.vec()};
        pose.validate();
        HeatBudget ledger{record.real(), record.real(), record.real(), record.real(), record.real()};
        valid(ledger.initial == (piece ? 0 : initial) && ledger.supplied >= 0 && ledger.balanced());
        auto count = record.get(), n = record.get();
        cellCount += n;
        valid(count && seen.size() + count <= EditBudget{}.fragments && n && n <= ThermalBody::limit &&
              cellCount <= EditBudget{}.regions &&
              record.rest.size() == n * regionBytes + (v == 1 ? 0 : count * fragmentBytes));
        std::vector<Fragment> fragments;
        if (v == 1) {
            if (owners == 1)
                fragments = result.root.fragments;
            else
                fragments = piece ? legacy.removed : legacy.remainder;
            valid(fragments.size() == count && (!piece || who == last));
        } else
            for (U32 i = 0; i < count; i++) {
                auto source = record.get();
                fragments.push_back({record.box(), source});
            }
        for (auto &f : fragments) {
            valid(f.source < materials &&
                  intersection(f.support, result.original[f.source].support) == f.support);
            auto cells = alignedBox(f.support).count();
            valid(cells <= missing[f.source]);
            missing[f.source] -= cells;
            for (auto &old : seen)
                valid(!volume(intersection(old.support, f.support)));
            seen.push_back(f);
        }
        start = std::chrono::steady_clock::now();
        auto restored = result.build(who, rev, pose, reference, std::move(fragments));
        cost.rebuildMs += elapsed();
        auto &b = restored.body;
        transferScale += std::abs(ledger.transferred);
        std::vector<HeatRegion> regions;
        regions.reserve(n);
        std::vector<double> coverage(b.materials->size());
        double sum = 0;
        for (U32 i = 0; i < n; i++) {
            auto source = record.get(), active = record.get();
            valid(source < b.materials->size() && active <= 1);
            auto support = record.box();
            Heat value{source, record.real(), record.real()};
            auto &m = (*b.materials)[source];
            auto v = volume(support);
            valid(v > 0 && intersection(m.support, support) == support && value.capacity > 0 &&
                  near(value.capacity, m.density * m.specificHeat * v) && std::isfinite(b.degrees(value)) &&
                  b.degrees(value) >= -273.15);
            for (auto &old : regions)
                valid(!volume(intersection(old.support, support)));
            coverage[source] += v;
            sum += value.joules;
            regions.push_back({support, value, bool(active)});
        }
        for (size_t i = 0; i < coverage.size(); i++)
            valid(near(coverage[i], volume((*b.materials)[i].support)));
        valid(sum == ledger.stored);
        cost.fieldBytes += regions.capacity() * sizeof(HeatRegion);
        b.cells = std::make_shared<const std::vector<HeatRegion>>(std::move(regions));
        b.ledger = ledger;
        b.fieldRevision = field;
        b.log = Journal(head);
        if (piece)
            result.detached.emplace(who, std::move(restored));
        else
            result.root = std::move(restored);
    };
    for (U32 i = 0; i < owners; i++)
        restore(i != 0);
    for (auto n : missing)
        valid(!n);
    valid(std::abs(result.budget().transferred) <= 1e-10 * transferScale && result.budget().balanced());
    start = std::chrono::steady_clock::now();
    result.refresh(rev);
    cost.rebuildMs += elapsed();
    auto length = in.get();
    valid(length <= 65536 && length == in.rest.size());
    if (work)
        *work = cost;
    return {std::move(result), ticks, save::Bytes(in.rest.begin(), in.rest.end())};
}
} // namespace spatial
