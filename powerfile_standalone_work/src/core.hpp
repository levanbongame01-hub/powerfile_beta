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
};

void encode_file(const std::filesystem::path& source,
                 const std::filesystem::path& destination,
                 const Options& options = {});
void decode_file(const std::filesystem::path& source,
                 const std::filesystem::path& destination,
                 const Options& options = {});
const char* phase_name(Phase phase) noexcept;
} // namespace powerfile
