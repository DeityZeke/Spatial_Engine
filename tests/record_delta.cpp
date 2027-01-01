#include "record_delta.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <source_location>
#include <string_view>

namespace {
using namespace spatial;
using save::Bytes;
using records::View;
using records::U32;

void check(bool ok, std::source_location line = std::source_location::current()) {
    if (!ok) throw std::runtime_error("record delta test line " + std::to_string(line.line()));
}

void rejects(auto operation, std::source_location line = std::source_location::current()) {
    try {
        operation();
    } catch (const std::invalid_argument &) {
        return;
    }
    check(false, line);
}

void roundTrip(const Bytes &old, const Bytes &now) {
    auto patch = delta::encode(old, now);
    check(patch.size() <= now.size() + 12);
    check(delta::decode(old, patch) == now);
    check(delta::decode({}, delta::encode({}, now)) == now);
}

void boundaryTests() {
    roundTrip({}, {});
    Bytes words(257, 0);
    for (size_t i = 0; i < 64; ++i) if (i % 16 < 8) words[i] = 9;
    words[256] = 1;
    roundTrip(Bytes(words.size(), 0), words);
    for (size_t size = 64; size < 80; ++size) {
        Bytes shortRecord(size, 2), longRecord(291, 2);
        auto growing = delta::encode(shortRecord, longRecord);
        auto shrinking = delta::encode(longRecord, shortRecord);
        check(growing.size() == 32 + longRecord.size() - size && shrinking.size() == 24);
        roundTrip(shortRecord, longRecord);
        roundTrip(longRecord, shortRecord);
        shortRecord[size - 1] ^= 1;
        roundTrip(shortRecord, longRecord);
        roundTrip(longRecord, shortRecord);
    }
    std::mt19937 random(3701);
    for (size_t n = 0; n < 512; ++n) {
        Bytes old(n);
        for (auto &b : old) b = std::uint8_t(random());
        roundTrip(old, old);
        Bytes now = old;
        for (size_t i = 0; i < n; i += 1 + random() % 47) now[i] ^= 7;
        if (n) now.back() ^= 1;
        roundTrip(old, now);
        now.push_back(12);
        roundTrip(old, now);
        roundTrip(now, old);
        auto resized = now;
        resized.resize(random() % 768, 0x7a);
        roundTrip(old, resized);
        roundTrip(resized, old);
        roundTrip(old, {});
        for (auto &b : old) b ^= 255;
        now.pop_back();
        roundTrip(old, now);
        check(delta::encode(old, now) == delta::encode({}, now));
    }
    Bytes old(delta::maxRecord, 1), now = old;
    now.back() = 2;
    roundTrip(old, now);
    now.push_back(0);
    rejects([&] { delta::encode(old, now); });
    rejects([&] { delta::encode(now, {}); });
    rejects([&] { delta::decode(now, delta::encode({}, {})); });
    now.resize(delta::maxRecord + 13);
    rejects([&] { delta::decode({}, now); });
}

// Recompute the outer checksum so malformed cases reach the range checks.
Bytes withField(Bytes patch, size_t offset, U32 value) {
    records::Writer field;
    field.put(value);
    check(offset + 4 <= patch.size() - 4);
    std::copy(field.data.begin(), field.data.end(), patch.begin() + offset);
    patch.resize(patch.size() - 4);
    records::Writer out{std::move(patch)};
    records::seal(out);
    return std::move(out.data);
}

void malformedTests() {
    const Bytes old(128, 3);
    Bytes now = old;
    now[2] = 5;
    now[3] = 7;
    now[127] = 11;
    auto patch = delta::encode(old, now);
    auto full = delta::encode({}, now);
    auto erase = delta::encode(old, {});
    check(patch.size() == 24 + 2 * 8 + 3 && full.size() == now.size() + 12 && erase.size() == 12);
    check(delta::decode(old, full) == now && delta::decode(old, erase).empty());
    rejects([&] { delta::decode({}, patch); });
    rejects([&] { delta::decode(now, patch); });
    for (Bytes bad : {patch, full, erase}) {
        for (size_t i = 0; i < bad.size(); ++i) {
            rejects([&] { delta::decode(old, View(bad).first(i)); });
            bad[i] ^= 0x80;
            rejects([&] { delta::decode(old, bad); });
            bad[i] ^= 0x80;
        }
        bad.push_back(0);
        rejects([&] { delta::decode(old, bad); });
    }
    auto fail = [&](const Bytes &p, size_t index, U32 value) {
        rejects([&] { delta::decode(old, withField(p, index, value)); });
    };
    fail(full, 0, 0);
    fail(full, 4, 0);
    fail(full, 4, delta::maxRecord + 1);
    fail(erase, 4, 1);
    fail(patch, 4, 127);
    fail(patch, 8, 128);
    fail(patch, 12, 0);
    fail(patch, 12, ~U32{});
    fail(patch, 18, 3); // overlap the first two-byte run
    fail(patch, 18, 0); // out of order
    fail(withField(patch, 18, 100), 22, 2); // second run overruns body
    fail(patch, 22, 2);
    fail(patch, 27, 1); // trailing run
    fail(patch, 27, ~U32{});
    fail(patch, 31, 126); // previous size
    auto growing = delta::encode(old, Bytes(160, 3));
    fail(growing, 4, 161); // missing last byte of growth
    fail(withField(growing, 4, 161), 8, 129); // gap before appended tail
    fail(delta::encode(old, Bytes(64, 3)), 4, 129); // no growth data at all
    check(delta::decode(old, patch) == now && old == Bytes(128, 3));
}

void benchmark(size_t n, std::string_view edits) {
    Bytes baseline(n, 17), now = baseline;
    if (edits == "grow") baseline.resize(n - 40);
    if (edits == "shrink") baseline.resize(n + 40, 17);
    for (size_t i = 0; i < n; ++i)
        if (edits == "dense" || (edits == "alternating" ? i % 16 < 8 : i < 8 || i + 8 >= n || i % 1024 == 64))
            now[i] ^= 0x55;
    auto cold = delta::encode({}, now), retained = delta::encode(baseline, now);
    check(delta::decode({}, cold) == now && delta::decode(baseline, retained) == now);
    const size_t repeats = 4000000 / n;
    auto time = [&](View previous, View update, bool encode) {
        using Clock = std::chrono::steady_clock;
        size_t sum = 0;
        auto start = Clock::now();
        for (size_t i = 0; i < repeats; ++i) {
            auto result = encode ? delta::encode(previous, now) : delta::decode(previous, update);
            sum += result.size() + result.back();
        }
        auto elapsed = Clock::now() - start;
        check(sum == repeats * (encode ? update.size() + update.back() : now.size() + now.back()));
        return std::chrono::duration<double, std::nano>(elapsed).count() / repeats;
    };
    std::array<std::array<double, 7>, 4> costs{};
    for (size_t cycle = 0; cycle < 7; ++cycle)
        for (size_t j = 0; j < 4; ++j) {
            size_t slot = (j + cycle) % 4;
            costs[slot][cycle] = slot < 2 ? time({}, cold, slot == 0) : time(baseline, retained, slot == 2);
        }
    std::cout << n << ',' << edits << ',' << cold.size() << ',' << retained.size();
    for (auto &samples : costs) {
        std::sort(samples.begin(), samples.end());
        std::cout << ',' << samples[3];
    }
    std::cout << '\n';
}
} // namespace

int main(int argc, char **argv) {
    boundaryTests();
    malformedTests();
    if (argc == 2 && std::string_view(argv[1]) == "--bench") {
        std::cout << "bytes,edits,full_bytes,delta_bytes,full_encode_ns,full_decode_ns,delta_encode_ns,delta_decode_ns\n";
        for (size_t n : {92u, 1024u, 25648u, 65536u})
            for (auto edits : {"sparse", "grow", "shrink", "alternating", "dense"}) benchmark(n, edits);
    }
}
