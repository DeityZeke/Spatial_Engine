#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace spatial::save {
using Bytes = std::vector<std::uint8_t>;
constexpr size_t maxBytes = 1024 * 1024;
enum class Budget { ordinary, largeField };
constexpr size_t limit(Budget b) {return b==Budget::largeField?64*maxBytes:maxBytes;}
Bytes read(const std::filesystem::path &, Budget = Budget::ordinary);
enum class Boundary { opened, partial, written, flushed, committed };
// One writer per slot. Only the destination name is a committed generation.
void publish(const std::filesystem::path &, std::span<const std::uint8_t>, void (*probe)(Boundary) = nullptr,
             Budget = Budget::ordinary);
} // namespace spatial::save
