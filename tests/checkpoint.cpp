#include "checkpoint.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace spatial;
namespace {
using namespace spatial::save;
using Clock = std::chrono::steady_clock;
constexpr auto path = "checkpoint-test.spmt";
constexpr Box corner{{7, 7, -8}, {8, 8, -7}}, chip{{7.125, 7.125, -8}, {8, 8, -7.125}};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error("checkpoint comparison");
}
MaterialCheckpoint hot(double side = 16, SolidGeometry geometry = SolidGeometry::grid) {
    Box b{{8 - side, 8 - side, -8}, {8, 8, side - 8}};
    MaterialAssembly m(geometry, 641, Rigid::rotation({1, 2, 3}, .4, {.317, -2, 9}), {{b, 1, 1000, 30, 20}},
                       20);
    for (int i = 0; i < 80; i++)
        m.advance(641, {.05, 30000, corner, .25});
    return {std::move(m), 240, {1, 0}};
}
void split(MaterialCheckpoint &s) {
    s.material.cut(chip, 655);
    s.material.place(655, Rigid::rotation({2, 4, 3}, .9, {37.128, 7, -1}));
    for (int i = 0; i < 17; i++) {
        s.material.advance(641, {.05});
        s.material.advance(655, {.05, 0, {}, 0, 1, 20});
    }
    s.ticks += 52;
    s.application = {1, 1};
}
void same(const MaterialCheckpoint &a, const MaterialCheckpoint &b) {
    check(a.encode() == b.encode());
    auto compare = [](const SolidPart &x, const SolidPart &y) {
        auto i = x.inventory(), j = y.inventory();
        check(i.volume == j.volume && i.mass == j.mass && i.capacity == j.capacity && i.energy == j.energy);
        check(x.scene.items == y.scene.items);
        for (auto &cell : x.body.field().regions) {
            auto p = (cell.support.lo + cell.support.hi) * .5;
            auto r = y.body.worldSample(x.body.pose().point(p));
            check(r && r->support == cell.support && r->value.joules == cell.value.joules);
        }
    };
    compare(a.material.solid(), b.material.solid());
    for (auto &[id, p] : a.material.pieces())
        compare(p, b.material.part(id));
}
int stop;
void interrupt(Boundary b) {
    if (int(b) == stop)
        std::_Exit(73);
}
void failures(MaterialCheckpoint live) {
    auto bytes = live.encode();
    auto retained = live.material.solid().body.snapshot();
    auto reject = [&](const Bytes &bad) {
        bool rejected = false;
        try {
            live = MaterialCheckpoint::decode(bad);
        } catch (const std::exception &) {
            rejected = true;
        }
        check(rejected && live.encode() == bytes && live.material.solid().body.snapshot() == retained);
    };
    auto bad = bytes;
    bad.pop_back();
    reject(bad);
    bad = bytes;
    bad.back() ^= 1;
    reject(bad);
    // Recompute the checksum so these hit structural and semantic validation.
    auto change = [&](size_t offset, std::uint32_t v) {
        bad = bytes;
        auto put = [&](size_t n, std::uint32_t value) {
            for (int i = 0; i < 4; i++)
                bad.at(n + i) = std::uint8_t(value >> (8 * i));
        };
        put(offset, v);
        std::uint32_t h = 2166136261u;
        for (size_t i = 20; i < bad.size(); i++)
            h = (h ^ bad[i]) * 16777619u;
        put(16, h);
        reject(bad);
    };
    constexpr size_t first = 72 + 84;
    auto regions = first + 188 + 52 * live.material.solid().fragments.size();
    auto second = regions + 72 * live.material.solid().body.field().regions.size();
    change(4, 98);
    change(20, 0);
    change(60, 1);
    change(48, 641);
    change(first, 8);
    change(second + 4, 641);
    change(second + 12, 1);
    change(second + 20, 1234);
    change(first + 184, 65536);
    change(first + 188, 65536);
    change(regions + 56 + 4, 0x7ff00000);
    change(regions + 8, 1);
    change(first + 188 + 4, 1);
}
void putWord(Bytes &data, size_t pos, std::uint32_t x) {
    for (int i = 0; i < 4; i++)
        data.at(pos + i) = std::uint8_t(x >> (8 * i));
}
void seal(Bytes &data) {
    putWord(data, 12, std::uint32_t(data.size()));
    std::uint32_t h = 2166136261u;
    for (size_t i = 20; i < data.size(); i++)
        h = (h ^ data[i]) * 16777619u;
    putWord(data, 16, h);
}
void coverageAndMigration() {
    Box all{{0, 0, 0}, {1, 1, 1}};
    MaterialCheckpoint live{MaterialAssembly(SolidGeometry::grid, 1, {}, {{all, 1, 1000, 0, 20}}, 20), 0, {}};
    constexpr size_t header = 72, material = 84, owner = 188, fragment = 52, region = 72;
    constexpr size_t start = header + material;
    auto migrate = [&](bool loose) {
        // A single slab per owner has the same order in both versions.
        auto bytes = live.encode();
        constexpr size_t stride = owner + fragment + region;
        Bytes old(bytes.begin(), bytes.begin() + header);
        putWord(old, 4, 1);
        if (loose) {
            auto box = bytes.begin() + start + stride + owner + 4;
            old.insert(old.end(), box, box + 48);
        }
        old.insert(old.end(), bytes.begin() + header, bytes.begin() + start);
        for (int i = 0; i < 1 + int(loose); i++) {
            auto p = bytes.begin() + start + i * stride;
            size_t dest = old.size();
            old.insert(old.end(), p, p + owner);
            putWord(old, dest, owner + region);
            old.insert(old.end(), p + owner + fragment, p + stride);
        }
        old.insert(old.end(), 4, 0);
        seal(old);
        same(live, MaterialCheckpoint::decode(old));
    };
    auto reject = [&](Bytes bad) {
        seal(bad);
        auto control = live.encode();
        bool failed = false;
        try {
            live = MaterialCheckpoint::decode(bad);
        } catch (const std::invalid_argument &) {
            failed = true;
        }
        check(failed && live.encode() == control);
    };
    migrate(false);
    live.material.cut({{0, 0, 0}, {.5, 1, 1}}, 2);
    migrate(true);
    live.material.place(2, Rigid{{3, 0, 0}});
    auto bad = live.encode();
    // Replace one owner's fragment and heat support with its sibling's.
    // Per-owner coverage and aggregate counts still match.
    std::copy_n(bad.begin() + start + owner, fragment + region,
                bad.begin() + start + owner * 2 + fragment + region);
    reject(bad);
    live.material.join(2);
    live.material.compact(1);
    live.material.refine(1, all, .25);
    bad = live.encode();
    auto first = bad.begin() + start + owner + fragment;
    std::copy_n(first, region, first + 63 * region);
    reject(bad);
    // Recompute source disjointness even for a file with valid per-source
    // capacities, active regions and matching initial energy.
    std::vector<ThermalMaterial> stripes;
    for (int i = 0; i < 32; i++)
        stripes.push_back({{{i / 32., 0, 0}, {(i + 1) / 32., 1, 1}}, 1, 1000, 0, 20});
    MaterialCheckpoint many{MaterialAssembly(SolidGeometry::grid, 1, {}, stripes, 20), 0, {}};
    bad = many.encode();
    std::copy_n(bad.begin() + header + 4, 48, bad.begin() + header + 31 * material + 4);
    reject(bad);
}
void measure(double side) {
    auto c = hot(side);
    split(c);
    double saveMs = 0, loadMs = 0, rebuild = 0;
    RestoreWork work;
    auto original = c.encode();
    for (int i = 0; i < 12; i++) {
        auto start = Clock::now();
        auto bytes = c.encode();
        publish(path, bytes);
        auto middle = Clock::now();
        auto payload = read(path);
        auto restored = MaterialCheckpoint::decode(payload, &work);
        auto end = Clock::now();
        saveMs += std::chrono::duration<double, std::milli>(middle - start).count();
        loadMs += std::chrono::duration<double, std::milli>(end - middle).count();
        rebuild += work.rebuildMs;
        check(restored.encode() == original);
        c = std::move(restored);
    }
    std::cout << side << " m, "
              << c.material.solid().body.field().regions.size() +
                     c.material.piece()->body.field().regions.size()
              << " regions, bytes " << original.size() << " field staging " << work.fieldBytes << " mean ms "
              << saveMs / 12 << " / " << loadMs / 12 << " rebuild " << rebuild / 12 << std::endl;
}
} // namespace
int main(int argc, char **argv) {
    check(argc == 2);
    std::string mode = argv[1];
    auto expected = hot();
    if (mode == "write") {
        publish(path, expected.encode());
        return 0;
    }
    if (mode == "old") {
        same(expected, MaterialCheckpoint::decode(read(path)));
        return 0;
    }
    split(expected);
    if (mode == "multi" || (mode.size() == 2 && mode[0] == 'm')) {
        expected.material.cutFrom(655, {{7.5, 7.125, -8}, {8, 8, -7.125}}, 656);
        expected.material.place(656, Rigid{{-20, 4, 0}});
        if (mode.size() == 2) {
            stop = mode[1] - '0';
            publish(path, expected.encode(), interrupt);
            return 1;
        }
        auto multi = MaterialCheckpoint::decode(read(path));
        same(expected, multi);
        for (auto s : {&expected, &multi}) {
            s->material.advance(656, {.05, 0, {}, 0, 1, 20});
            s->material.join(655);
            s->material.join(656);
            s->material.advance(641, {.05});
        }
        same(expected, multi);
        return 0;
    }
    if (mode.size() == 1) {
        stop = mode[0] - '0';
        publish(path, expected.encode(), interrupt);
        return 1;
    }
    auto loaded = MaterialCheckpoint::decode(read(path));
    same(expected, loaded);
    if (mode == "new")
        return 0;
    failures(loaded);
    coverageAndMigration();
    for (int i = 0; i < 140; i++) {
        for (auto s : {&expected, &loaded}) {
            if (i == 70) {
                s->material.reattach();
                s->application = {1, 0};
            }
            s->material.advance(641, {.05});
            if (s->application[1])
                s->material.advance(655, {.05, 0, {}, 0, 1, 20});
            s->ticks += 3;
        }
        same(expected, loaded);
    }
    auto joined = MaterialCheckpoint::decode(loaded.encode());
    check(joined.material.highWater() == 655);
    bool stale = false;
    try {
        joined.material.cut(chip, 655);
    } catch (const std::exception &) {
        stale = true;
    }
    check(stale);
    joined.material.cut(chip, 656);
    MaterialCheckpoint mixed{
        MaterialAssembly(SolidGeometry::mesh, 2, {},
                         {{{{-1, 0, 0}, {0, 1, 1}}, 2, 10, 0, 40}, {{{0, 0, 0}, {1, 1, 1}}, 3, 15, 0, 10}},
                         20),
        0,
        {}};
    mixed.material.cut({{-.25, 0, 0}, {.5, 1, 1}}, 4);
    mixed.material.advance(4, {.05, 5, {{-.25, 0, 0}, {.5, 1, 1}}, .125});
    same(mixed, MaterialCheckpoint::decode(mixed.encode()));
    mixed.material.compact(4, .1);
    same(mixed, MaterialCheckpoint::decode(mixed.encode()));
    mixed.material.reattach();
    same(mixed, MaterialCheckpoint::decode(mixed.encode()));
    for (auto kind : {SolidGeometry::mesh, SolidGeometry::boxes}) {
        auto c = hot(16, kind);
        split(c);
        same(c, MaterialCheckpoint::decode(c.encode()));
    }
    for (double side : {8, 16, 32})
        measure(side);
    std::filesystem::remove(path);
}
