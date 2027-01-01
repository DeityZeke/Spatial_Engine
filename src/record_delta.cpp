#include "record_delta.hpp"
#include <algorithm>
#include <cstring>

namespace spatial::delta {
namespace {
using records::U32;
using records::valid;
using records::View;
constexpr U32 replace = 0x314c5546, erase = 0x314c4544, runs = 0x314e5552; // FUL1, DEL1, RUN1
constexpr size_t fullOverhead = 12; // tag, decoded size, checksum
constexpr size_t runFooter = 12;    // count, baseline size, baseline checksum

// Compare word-sized blocks, then trim each changed run to byte precision.
// Bridging eight clean bytes between edits costs exactly one offset/length
// pair. Keeping them together avoids many tiny writes on alternating fields.
bool writeRuns(records::Writer &out, View previous, View current) {
    size_t n = current.size();
    out.data.reserve(std::min(n + fullOverhead, size_t{128}));
    out.put(runs);
    out.put(U32(n));
    U32 count = 0;
    const size_t overlap = std::min(n, previous.size());
    const size_t whole = overlap - overlap % 8;
    // A growing tail belongs to the last dirty run. A shrinking tail needs
    // no bytes since the new length already discards it.
    const bool tailEqual = overlap == n && (n == whole ||
        std::memcmp(previous.data() + whole, current.data() + whole, n - whole) == 0);
    auto same = [&](size_t i) {
        return i == whole ? tailEqual : std::memcmp(previous.data() + i, current.data() + i, 8) == 0;
    };
    auto bridge = [&](size_t i) {
        return i + 8 < n && current[i - 1] != previous[i - 1] &&
               (i + 8 >= overlap || current[i + 8] != previous[i + 8]);
    };
    size_t next = 0;
    while (next < n) {
        if (same(next)) {
            next += 8;
            continue;
        }
        size_t first = next;
        do next += 8; while (next < whole && (!same(next) || bridge(next)));
        if (next >= whole && !tailEqual) next = n;
        size_t end = std::min(next, n);
        while (first < overlap && current[first] == previous[first]) ++first;
        while (end <= overlap && current[end - 1] == previous[end - 1]) --end;
        size_t runBytes = 8 + (end - first);
        if (out.data.size() + runBytes + runFooter + 4 >= n + fullOverhead) return false;
        out.put(U32(first));
        out.put(U32(end - first));
        out.data.insert(out.data.end(), current.begin() + first, current.begin() + end);
        ++count;
    }
    out.put(count);
    out.put(U32(previous.size()));
    out.put(records::checksum(previous));
    return true;
}
} // namespace

save::Bytes encode(View previous, View current) {
    valid(previous.size() <= maxRecord && current.size() <= maxRecord);
    records::Writer out;
    if (std::min(current.size(), previous.size()) <= runFooter ||
        !writeRuns(out, previous, current)) {
        out.data.clear();
        out.data.reserve(current.size() + fullOverhead);
        out.put(current.empty() ? erase : replace);
        out.put(U32(current.size()));
        out.data.insert(out.data.end(), current.begin(), current.end());
    }
    records::seal(out, save::Budget::largeField);
    return std::move(out.data);
}

save::Bytes decode(View previous, View patch) {
    valid(previous.size() <= maxRecord && patch.size() <= maxRecord + fullOverhead);
    auto in = records::openChecked(patch, save::Budget::largeField);
    U32 mode = in.get();
    size_t n = in.get();
    valid(n <= maxRecord);
    if (mode == erase) {
        valid(n == 0 && in.rest.empty());
        return {};
    }
    if (mode == replace) {
        valid(n && n == in.rest.size());
        return {in.rest.begin(), in.rest.end()};
    }
    valid(mode == runs && !previous.empty() && in.rest.size() >= runFooter && in.rest.size() < n);
    records::Reader body{in.take(in.rest.size() - runFooter)};
    U32 count = in.get();
    valid(count <= body.rest.size() / 9 && in.get() == previous.size() && in.get() == records::checksum(previous));
    save::Bytes result;
    result.reserve(n);
    size_t end = 0;
    for (U32 i = 0; i < count; ++i) {
        size_t start = body.get(), length = body.get();
        valid(start >= end && start <= previous.size() && start < n && length && length <= n - start);
        auto bytes = body.take(length);
        result.insert(result.end(), previous.begin() + end, previous.begin() + start);
        result.insert(result.end(), bytes.begin(), bytes.end());
        end = start + length;
    }
    valid(body.rest.empty() && (end == n || n <= previous.size()));
    if (end < n) result.insert(result.end(), previous.begin() + end, previous.begin() + n);
    return result;
}
} // namespace spatial::delta
