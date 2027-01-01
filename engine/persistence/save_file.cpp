#include "save_file.hpp"
#include <fstream>
#include <cstdio>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#include <fcntl.h>
#endif

namespace spatial::save {
Bytes read(const std::filesystem::path &path, Budget budget) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    auto size = file.tellg();
    if (size <= 0 || size > std::streamoff(limit(budget)))
        throw std::runtime_error("missing or invalid save");
    Bytes data(static_cast<size_t>(size));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char *>(data.data()), data.size()))
        throw std::runtime_error("short save read");
    return data;
}
void publish(const std::filesystem::path &path, std::span<const std::uint8_t> bytes,
             void (*probe)(Boundary), Budget budget) {
    if (bytes.empty() || bytes.size() > limit(budget))
        throw std::length_error("save size");
    auto temp = path;
    temp += ".pending";
    auto step = [&](Boundary b) {
        if (probe)
            probe(b);
    };
    // A stale pending file is never a recovery candidate. Unlink it before exclusive creation.
    if (std::filesystem::is_regular_file(std::filesystem::symlink_status(temp)))
        std::filesystem::remove(temp);
#ifdef _WIN32
    auto f = _wfopen(temp.c_str(), L"wbx");
#else
    auto f = std::fopen(temp.c_str(), "wbx");
#endif
    if (!f)
        throw std::runtime_error("cannot prepare save");
    try {
        step(Boundary::opened);
        auto write = [&](auto part) {
            if (std::fwrite(part.data(), 1, part.size(), f) != part.size() || std::fflush(f))
                throw std::runtime_error("cannot write save");
        };
        write(bytes.first(bytes.size() / 2));
        step(Boundary::partial);
        write(bytes.subspan(bytes.size() / 2));
        step(Boundary::written);
#ifdef _WIN32
        int failed = _commit(_fileno(f));
#else
        int failed = fsync(fileno(f));
#endif
        int closed = std::fclose(f);
        f = nullptr;
        if (failed || closed)
            throw std::runtime_error("cannot flush save");
        step(Boundary::flushed);
#ifdef _WIN32
        if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("cannot publish save");
#else
        std::filesystem::rename(temp, path);
        auto dir = path.has_parent_path() ? path.parent_path() : std::filesystem::path(".");
        int fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY);
        if (fd < 0)
            throw std::runtime_error("save published, directory unavailable");
        int result = fsync(fd);
        close(fd);
        if (result)
            throw std::runtime_error("save published, directory flush failed");
#endif
    } catch (...) {
        if (f)
            std::fclose(f);
        std::error_code ignored;
        std::filesystem::remove(temp, ignored);
        throw;
    }
    step(Boundary::committed);
}
} // namespace spatial::save
