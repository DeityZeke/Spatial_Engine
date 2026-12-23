#pragma once
#include "save_file.hpp"
#include "transfer.hpp"
namespace spatial {
struct RestoreWork {
    double rebuildMs{};
    size_t fieldBytes{};
};
struct MaterialCheckpoint {
    MaterialAssembly material;
    std::uint64_t ticks{};
    save::Bytes application;
    save::Bytes encode() const;
    static MaterialCheckpoint decode(std::span<const std::uint8_t>, RestoreWork *work = nullptr);
};
} // namespace spatial
