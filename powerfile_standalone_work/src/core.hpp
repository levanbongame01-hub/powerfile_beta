#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace powerfile {
enum class Phase { Reading, Encoding, Decoding, Verifying, Publishing, Completed };
struct Progress {
    Phase phase{};
    uint64_t completed_blocks{};
    uint64_t total_blocks{};
    std::string message;
};
using ProgressCallback = std::function<void(const Progress&)>;

struct Options {
    std::atomic_bool* cancel = nullptr;
    ProgressCallback progress;
    // Optional diagnostic hook for platform-specific test failures; empty in normal use.
    std::function<void(const std::string&)> diagnostic;
    // Search budget applied independently to each 2^24-bit block.
    // Zero disables heuristic search and uses the exact binary fallback.
    uint32_t optimization_time_seconds = 5;
};

void encode_file(const std::filesystem::path& source,
                 const std::filesystem::path& destination,
                 const Options& options = {});
void decode_file(const std::filesystem::path& source,
                 const std::filesystem::path& destination,
                 const Options& options = {});
const char* phase_name(Phase phase) noexcept;
} // namespace powerfile
