#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace spatial::save {
using Bytes = std::vector<std::uint8_t>;
constexpr size_t maxBytes = 1024 * 1024;
Bytes read(const std::filesystem::path &);
enum class Boundary { opened, partial, written, flushed, committed };
// One writer per slot. Only the destination name is a committed generation.
void publish(const std::filesystem::path &, std::span<const std::uint8_t>, void (*probe)(Boundary) = nullptr);
} // namespace spatial::save
