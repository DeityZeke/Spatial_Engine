#include "changes.hpp"
#include "grid_encoding.hpp"
#include <iostream>
#include <chrono>
using namespace spatial;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (false)
namespace {
void reject(auto work) {
    try {
        work();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("missing rejection");
}
void history() {
    constexpr DomainId id = 51;
    Box a{{0, 0, 0}, {1, 1, 1}}, far{{9, 0, 0}, {10, 1, 1}};
    Support home{a, {}}, away{a, {{9, 0, 0}}};
    Journal j;
    auto moved = j.stage(1, 42, {{id, Channel::pose, home, away}});
    CHECK(j.revision() == 1 && moved.records().front().origin == 42);
    for (auto box : {a, far})
        CHECK(moved.affects(1, 0, {Channel::pose}, box));
    CHECK(!moved.affects(1, id, {Channel::geometry}, a));
    CHECK(!moved.affects(1, id, {Channel::pose}, far));
    CHECK(!moved.affects(1, id + 1, {Channel::pose}));
    auto edited = moved.stage(2, 43,
                              {{id, Channel::temperature, {}, away},
                               {id, Channel::appearance, away, away},
                               {id, Channel::representation, away, away},
                               {id, Channel::derived, {}, away}});
    CHECK(!edited.affects(2, id, {Channel::geometry, Channel::permeability, Channel::availability}));
    CHECK(edited.affects(2, id, {Channel::appearance}));
    CHECK(edited.affects(2, id, {Channel::temperature}));
    CHECK(!edited.affects(3, id, {Channel::temperature}));
    auto unavailable = edited.stage(3, 44, {{id, Channel::availability, away, {}}});
    CHECK(unavailable.affects(3, id, {Channel::availability}, a));
    reject([&] { edited.stage(2, 45, {{id, Channel::geometry, home, {}}}); });
    reject([&] { edited.stage(3, 45, {{id, Channel::geometry, {}, {}}}); });
    reject([&] { edited.affects(4, id, {Channel::geometry}); });
    reject([&] { edited.stage(3, 45, {{id, Channel::pose, home, {}}}); });
    reject([&] { Journal(UINT64_MAX).stage(UINT64_MAX, 0, {{id, Channel::geometry, home, {}}}); });
    Scene base, paint, extra;
    base.items = {{1, a, 0}, {2, far, 0}};
    paint = extra = base;
    paint.items[0].color = 7;
    auto tint = comparePart(id, {}, base, paint);
    CHECK(tint && tint->channel == Channel::appearance && tint->after->local == a);
    extra.items.erase(extra.items.begin());
    auto remove = comparePart(id, {}, base, extra);
    CHECK(remove && !remove->after && remove->before->local == a);
    CHECK(!comparePart(id, {}, base, base));
    extra.unavailable.push_back(a);
    reject([&] { comparePart(id, {}, base, extra); });
    CHECK(edited.revision() == 3);
}
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
void drill() {
    // Remove one cell across, the full depth of a 16 m block.
    GridBox whole{{-8192, -8192, -8192}, {8192, 8192, 8192}}, bore{{0, -8192, 0}, {1, 8192, 1}};
    auto pose = Rigid::rotation({0, 1, 0}, .39, {-13, 2, 7});
    Scene original;
    original.items.push_back({7, whole, 0});
    auto intact = std::make_shared<const Obstacles>(original);
    auto local = Vec{pitch / 2, -9, pitch / 2};
    auto cast = [&](const Domains &frames) {
        return frames.obstacles().first(pose.point(local), {0, 1, 0}, 18);
    };
    auto frame = [&](Revision v, auto index) {
        std::array domains{Domain{8, 0, pose, index}};
        return std::make_shared<const Domains>(v, domains);
    };
    auto start = Clock::now();
    auto current = frame(1, intact), held = current;
    double edit = 0, journal = 0, discovery = 0, maintenance = 0;
    Journal log;
    bool cached = bool(cast(*current).closestKnown);
    CHECK(cached);
    std::weak_ptr<const Obstacles> retired;
    auto cut = Support(bore.bounds(), pose);
    for (unsigned i = 0; i < 4000; i++) {
        auto t = Clock::now();
        const bool drill = (i % 2) == 0;
        Scene next;
        std::uint64_t count = 0;
        if (drill) {
            for (auto &piece : whole.subtract(bore)) {
                count += piece.count();
                next.items.push_back({7, piece, 0});
            }
            CHECK(next.items.size() == 4 && count + 16384 == (1ULL << 42));
        } else
            next = original;
        edit += ms(t);
        t = Clock::now();
        Change delta{8, Channel::geometry, {}, {}};
        (drill ? delta.before : delta.after) = cut;
        auto staged = log.stage(current->revision(), i + 1, {delta});
        journal += ms(t);
        t = Clock::now();
        bool dirty = staged.affects(current->revision(), 8, {Channel::geometry}, cut.local);
        CHECK(!staged.affects(current->revision(), 8, {Channel::geometry}, Box{{1, 1, 1}, {2, 2, 2}}));
        discovery += ms(t);
        t = Clock::now();
        auto pending = frame(staged.revision(), drill ? std::make_shared<const Obstacles>(next) : intact);
        maintenance += ms(t);
        if (i == 0)
            retired = pending->get(8).geometry;
        if (dirty)
            cached = bool(cast(*pending).closestKnown);
        CHECK(cached == !drill && cached == bool(next.first(local, {0, 1, 0}, 18).closestKnown));
        CHECK(next.first({pitch * 1.5, -9, pitch / 2}, {0, 1, 0}, 18).closestKnown);
        current = std::move(pending);
        log = std::move(staged);
        CHECK(log.records().size() <= Journal::capacity);
    }
    CHECK(retired.expired() && current->get(8).geometry == intact && cast(*held).closestKnown);
    CHECK(log.records().size() == Journal::capacity && log.affects(1, 91, {Channel::appearance}));
    CHECK(!log.affects(log.records().front().from, 91, {Channel::appearance}));
    std::cout << "4000 edits ms " << edit << " journal " << journal << " discovery " << discovery
              << " indices and placement " << maintenance << " overall " << ms(start) << "\n";
}
} // namespace
int main() {
    for (int power = 8; power <= 16; power++) {
        Cell width = Cell(1) << power;
        std::array boxes{GridBox{{-5, -7, -9}, {width - 5, width - 7, width - 9}}};
        auto format = preview::GridEncoding::choose(boxes, false);
        CHECK(bool(format) == (power < 16));
        if (format) {
            CHECK(format->bits == 16 && format->encode(boxes[0].bounds().hi)[2] == unsigned(width));
        }
        auto coarse = preview::GridEncoding::choose(boxes, true);
        CHECK(coarse && coarse->bits == 8 &&
              coarse->encode(boxes[0].bounds().hi)[0] * coarse->stride == width);
    }
    history();
    drill();
}
