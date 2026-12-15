#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <iterator>
#include <chrono>
#include <cmath>
#include <csignal>
#include <atomic>

#include <boost/multiprecision/cpp_int.hpp>

namespace fs = std::filesystem;
using boost::multiprecision::cpp_int;

static constexpr uint32_t BLOCK_BITS = 1u << 24;
static constexpr size_t BLOCK_BYTES = BLOCK_BITS / 8;
static constexpr uint64_t SEPARATOR = 0;
static constexpr uint32_t U32_MAX = std::numeric_limits<uint32_t>::max();
static constexpr char MAGIC[8] = {'P','W','R','F','I','L','E','1'};

static void write_u32(std::ostream& out, uint32_t v) {
    for (int i = 3; i >= 0; --i) out.put(static_cast<char>((v >> (i * 8)) & 0xff));
}
static void write_u64(std::ostream& out, uint64_t v) {
    for (int i = 7; i >= 0; --i) out.put(static_cast<char>((v >> (i * 8)) & 0xff));
}
static uint32_t read_u32(std::istream& in) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        int c = in.get(); if (c == EOF) throw std::runtime_error("Tep bi cat: thieu truong 32-bit.");
        v = (v << 8) | static_cast<uint8_t>(c);
    }
    return v;
}
static uint64_t read_u64(std::istream& in) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        int c = in.get(); if (c == EOF) throw std::runtime_error("Tep bi cat: thieu truong 64-bit.");
        v = (v << 8) | static_cast<uint8_t>(c);
    }
    return v;
}

struct EncodedBlock { std::vector<uint64_t> records; };

static cpp_int bytes_to_integer(const std::vector<uint8_t>& bytes) {
    const auto first = std::find_if(bytes.begin(), bytes.end(), [](uint8_t b) { return b != 0; });
    if (first == bytes.end()) return 0;
    auto last = std::find_if(bytes.rbegin(), bytes.rend(), [](uint8_t b) { return b != 0; }).base();
    cpp_int n;
    boost::multiprecision::import_bits(n, first, last, 8, true);
    const size_t trailing_zero_bytes = static_cast<size_t>(bytes.end() - last);
    n <<= trailing_zero_bytes * 8;
    return n;
}

// Search controls: the first window is a checkpoint/assessment interval, not
// a hard stop. max_search_seconds==0 means continue until a search stage ends
// or the user interrupts (Ctrl+C). All accepted terms are checked exactly.
struct SearchConfig {
    unsigned initial_window_seconds = 5;
    unsigned max_search_seconds = 0; // 0 = unlimited
};
static std::atomic<bool> g_stop_requested{false};
static void on_signal(int) { g_stop_requested.store(true); }

static cpp_int pow_limited(uint32_t base, uint32_t exponent, const cpp_int& limit,
                           std::chrono::steady_clock::time_point deadline, bool has_deadline) {
    if (base == 0 && exponent == 0) throw std::runtime_error("Cap 0^0 khong hop le.");
    if (exponent == 0) return 1;
    if (base == 0) return 0;
    cpp_int result = 1, factor = base;
    uint32_t e = exponent;
    while (e) {
        if (has_deadline && std::chrono::steady_clock::now() >= deadline) return limit + 1;
        if (e & 1u) {
            const unsigned rb = boost::multiprecision::msb(result) + 1;
            const unsigned fb = boost::multiprecision::msb(factor) + 1;
            const unsigned lb = boost::multiprecision::msb(limit) + 1;
            if (static_cast<uint64_t>(rb) + fb - 1 > lb) return limit + 1;
            result *= factor;
            if (result > limit) return limit + 1;
        }
        e >>= 1u;
        if (e) {
            const unsigned fb = boost::multiprecision::msb(factor) + 1;
            const unsigned lb = boost::multiprecision::msb(limit) + 1;
            if (static_cast<uint64_t>(fb) * 2 - 1 > lb) factor = limit + 1;
            else if (factor > limit / factor) factor = limit + 1;
            else factor *= factor;
        }
    }
    return result;
}

static long double log2_bigint(const cpp_int& n) {
    const unsigned b = boost::multiprecision::msb(n) + 1;
    const unsigned shift = b > 63 ? b - 63 : 0;
    const uint64_t top = (n >> shift).convert_to<uint64_t>();
    return std::log2(static_cast<long double>(top)) + shift;
}

static uint32_t approximate_root_base(const cpp_int& n, uint32_t exponent) {
    const long double v = std::exp2(log2_bigint(n) / exponent);
    if (!std::isfinite(v) || v < 2.0L) return 2;
    if (v >= static_cast<long double>(U32_MAX)) return U32_MAX;
    return static_cast<uint32_t>(v);
}

static bool search_exact_one_power(const cpp_int& n, uint32_t bitlen,
                                   const SearchConfig& cfg,
                                   std::chrono::steady_clock::time_point started,
                                   uint64_t& tested, uint64_t& last_exponent,
                                   uint32_t& out_base, uint32_t& out_exp) {
    const uint32_t min_y = std::max<uint32_t>(2, (bitlen - 2) / 32 + 1);
    const uint32_t max_y = std::min<uint32_t>(U32_MAX, bitlen - 1);
    const bool has_deadline = cfg.max_search_seconds != 0;
    const auto deadline = started + std::chrono::seconds(cfg.max_search_seconds);
    for (uint32_t y = min_y; y <= max_y; ++y) {
        if (g_stop_requested.load()) return false;
        if (cfg.max_search_seconds && std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now()-started).count() >= cfg.max_search_seconds) return false;
        const uint32_t center = approximate_root_base(n, y);
        const uint32_t lo = center > 2 ? center - 2 : 2;
        const uint32_t hi = std::min<uint32_t>(U32_MAX, center + 2);
        for (uint64_t x = lo; x <= hi; ++x) {
            ++tested;
            if (pow_limited(static_cast<uint32_t>(x), y, n, deadline, has_deadline) == n) {
                out_base = static_cast<uint32_t>(x); out_exp = y; return true;
            }
            if (has_deadline && std::chrono::steady_clock::now() >= deadline) return false;
        }
        last_exponent = y;
        if (y == max_y) break;
        if (y == 2 && cfg.initial_window_seconds &&
            std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now()-started).count() >= cfg.initial_window_seconds) {
            std::cerr << "\n[PowerFile] Qua cua so " << cfg.initial_window_seconds
                      << " giay dau; tiep tuc tim kiem, khong khoi dong lai.\n";
        }
    }
    return false;
}

static bool search_linear_plus_power(const cpp_int& n, uint32_t bitlen,
                                     const SearchConfig& cfg,
                                     std::chrono::steady_clock::time_point started,
                                     uint64_t& tested, uint64_t& last_exponent,
                                     uint32_t& out_base, uint32_t& out_exp,
                                     uint32_t& out_linear) {
    if (n <= U32_MAX) return false;
    const cpp_int low = n - U32_MAX;
    const uint32_t min_y = std::max<uint32_t>(2, (bitlen - 2) / 32 + 1);
    const uint32_t max_y = std::min<uint32_t>(U32_MAX, bitlen - 1);
    const bool has_deadline = cfg.max_search_seconds != 0;
    const auto deadline = started + std::chrono::seconds(cfg.max_search_seconds);
    for (uint32_t y = min_y; y <= max_y; ++y) {
        if (g_stop_requested.load()) return false;
        if (cfg.max_search_seconds && std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now()-started).count() >= cfg.max_search_seconds) return false;
        // Approximate both interval edges, then verify candidate powers exactly.
        const uint32_t c1 = approximate_root_base(n - 1, y);
        const uint32_t c2 = approximate_root_base(low, y);
        const uint32_t centers[2] = {c1, c2};
        for (uint32_t center : centers) {
            const uint32_t lo = center > 2 ? center - 2 : 2;
            const uint32_t hi = std::min<uint32_t>(U32_MAX, center + 2);
            for (uint64_t x = lo; x <= hi; ++x) {
                ++tested;
                const cpp_int q = pow_limited(static_cast<uint32_t>(x), y, n - 1, deadline, has_deadline);
                if (q >= low && q < n) {
                    const cpp_int rem = n - q;
                    if (rem >= 1 && rem <= U32_MAX) {
                        out_base = static_cast<uint32_t>(x); out_exp = y;
                        out_linear = rem.convert_to<uint32_t>(); return true;
                    }
                }
                if (has_deadline && std::chrono::steady_clock::now() >= deadline) return false;
            }
        }
        last_exponent = y;
    }
    return false;
}

static EncodedBlock encode_block(const std::vector<uint8_t>& bytes, const SearchConfig& cfg) {
    EncodedBlock result;
    const cpp_int n = bytes_to_integer(bytes);
    if (n == 0) return result;
    if (n <= U32_MAX) {
        const uint32_t base = n.convert_to<uint32_t>();
        result.records.push_back((static_cast<uint64_t>(base) << 32) | 1u);
        return result;
    }

    const auto started = std::chrono::steady_clock::now();
    const uint32_t bitlen = boost::multiprecision::msb(n) + 1;
    if (bitlen > 4096) {
        std::cerr << "\n[PowerFile] Khoi lon hon 4096 bit: bo giai LAG hien tai chua toi uu cho khoi 2^24 bit; dung fallback exact an toan.\n";
        cpp_int remaining = n;
        while (remaining != 0) {
            const unsigned bit = boost::multiprecision::lsb(remaining);
            const uint32_t b = bit == 0 ? 1u : 2u;
            const uint32_t e = bit == 0 ? 1u : bit;
            result.records.push_back((static_cast<uint64_t>(b) << 32) | e);
            remaining &= (remaining - 1);
        }
        return result;
    }
    uint64_t tested = 0, last_exp = 0;
    uint32_t base = 0, exponent = 0, linear = 0;
    std::cerr << "\n[PowerFile] Tim kiem luy thua exact; cua so dau "
              << cfg.initial_window_seconds << " giay, sau do tu dong tiep tuc.\n";
    if (search_exact_one_power(n, bitlen, cfg, started, tested, last_exp, base, exponent)) {
        result.records.push_back((static_cast<uint64_t>(base) << 32) | exponent);
        std::cerr << "[PowerFile] Tim thay nghiem 1 hang exact.\n"; return result;
    }
    if (!g_stop_requested.load() &&
        search_linear_plus_power(n, bitlen, cfg, started, tested, last_exp, base, exponent, linear)) {
        result.records.push_back((static_cast<uint64_t>(linear) << 32) | 1u);
        result.records.push_back((static_cast<uint64_t>(base) << 32) | exponent);
        std::cerr << "[PowerFile] Tim thay nghiem 2 hang exact (linear + power).\n"; return result;
    }
    if (cfg.max_search_seconds || g_stop_requested.load())
        std::cerr << "[PowerFile] Het ngan sach/dung boi nguoi dung; chuyen fallback exact.\n";
    else
        std::cerr << "[PowerFile] Da duyet cac muc dang cai dat; chuyen fallback exact.\n";

    // Guaranteed exact binary fallback. This is not a minimum-k proof.
    cpp_int remaining = n;
    while (remaining != 0) {
        const unsigned bit = boost::multiprecision::lsb(remaining);
        const uint32_t b = bit == 0 ? 1u : 2u;
        const uint32_t e = bit == 0 ? 1u : bit;
        result.records.push_back((static_cast<uint64_t>(b) << 32) | e);
        remaining &= (remaining - 1);
    }
    return result;
}

static void write_header(std::ostream& out, uint64_t original_bits, uint64_t block_count) {
    out.write(MAGIC, sizeof(MAGIC));
    write_u32(out, 1);
    write_u32(out, BLOCK_BITS);
    write_u64(out, original_bits);
    write_u64(out, block_count);
}

static void encode_file(const fs::path& input_path, const fs::path& output_path, unsigned threads, const SearchConfig& search_cfg) {
    const uint64_t file_bytes = fs::file_size(input_path);
    if (file_bytes > std::numeric_limits<uint64_t>::max() / 8) throw std::runtime_error("Tep qua lon.");
    const uint64_t original_bits = file_bytes * 8;
    const uint64_t block_count = (original_bits + BLOCK_BITS - 1) / BLOCK_BITS;
    std::ifstream in(input_path, std::ios::binary);
    std::ofstream out(output_path, std::ios::binary | std::ios::trunc);
    if (!in || !out) throw std::runtime_error("Khong mo duoc tep dau vao/dau ra.");
    write_header(out, original_bits, block_count);
    if (!block_count) return;

    threads = std::max(1u, threads);
    const uint64_t batch_size = std::min<uint64_t>(threads, 4);
    uint64_t completed = 0;
    while (completed < block_count) {
        const uint64_t n = std::min<uint64_t>(batch_size, block_count - completed);
        std::vector<std::vector<uint8_t>> batch(static_cast<size_t>(n), std::vector<uint8_t>(BLOCK_BYTES, 0));
        for (uint64_t i = 0; i < n; ++i) {
            const uint64_t bit_offset = (completed + i) * BLOCK_BITS;
            const uint64_t valid_bits = std::min<uint64_t>(BLOCK_BITS, original_bits - bit_offset);
            const size_t valid_bytes = static_cast<size_t>((valid_bits + 7) / 8);
            in.read(reinterpret_cast<char*>(batch[static_cast<size_t>(i)].data()), static_cast<std::streamsize>(valid_bytes));
            if (static_cast<size_t>(in.gcount()) != valid_bytes) throw std::runtime_error("Khong doc du du lieu nguon.");
        }
        std::vector<std::future<EncodedBlock>> jobs;
        for (uint64_t i = 0; i < n; ++i) jobs.emplace_back(std::async(std::launch::async, [&, i] { return encode_block(batch[static_cast<size_t>(i)], search_cfg); }));
        for (uint64_t i = 0; i < n; ++i) {
            EncodedBlock encoded = jobs[static_cast<size_t>(i)].get();
            for (uint64_t rec : encoded.records) write_u64(out, rec);
            if (completed + i + 1 < block_count) write_u64(out, SEPARATOR);
            if (!out) throw std::runtime_error("Loi khi ghi tep ket qua.");
        }
        completed += n;
        std::cerr << "\rDa ma hoa " << completed << "/" << block_count << " khoi" << std::flush;
    }
    std::cerr << "\n";
}

static cpp_int pow_exact_limited(uint32_t base, uint32_t exponent, const cpp_int& limit) {
    if (base == 0 && exponent == 0) throw std::runtime_error("Cap 0^0 khong hop le.");
    if (exponent == 0) return 1; // base > 0
    if (base == 0) return 0;
    if (base == 1) return 1;
    if (exponent == 1) return cpp_int(base);
    if (base == 2) {
        if (exponent >= BLOCK_BITS) throw std::runtime_error("Luy thua vuot qua gioi han khoi.");
        return cpp_int(1) << exponent;
    }
    cpp_int result = 1, factor = base;
    uint32_t e = exponent;
    while (e) {
        if (e & 1u) {
            result *= factor;
            if (result > limit) throw std::runtime_error("Luy thua vuot qua gioi han khoi.");
        }
        e >>= 1u;
        if (e) {
            if (factor > limit / factor) factor = limit + 1;
            else factor *= factor;
        }
    }
    return result;
}

static void write_block(std::ostream& out, const cpp_int& value, uint64_t valid_bits) {
    const size_t valid_bytes = static_cast<size_t>((valid_bits + 7) / 8);
    std::vector<uint8_t> bytes(BLOCK_BYTES, 0), packed;
    boost::multiprecision::export_bits(value, std::back_inserter(packed), 8, true);
    if (packed.size() > BLOCK_BYTES) throw std::runtime_error("Gia tri khoi vuot qua 2^24 bit.");
    std::copy(packed.begin(), packed.end(), bytes.begin() + (BLOCK_BYTES - packed.size()));
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(valid_bytes));
    if (!out) throw std::runtime_error("Loi khi ghi tep giai ma.");
}

static void decode_file(const fs::path& input_path, const fs::path& output_path) {
    std::ifstream in(input_path, std::ios::binary);
    std::ofstream out(output_path, std::ios::binary | std::ios::trunc);
    if (!in || !out) throw std::runtime_error("Khong mo duoc tep dau vao/dau ra.");
    char magic[8]; in.read(magic, 8);
    if (in.gcount() != 8 || !std::equal(magic, magic + 8, MAGIC)) throw std::runtime_error("Khong dung dinh dang PWRFILE1.");
    const uint32_t version = read_u32(in), block_bits = read_u32(in);
    const uint64_t original_bits = read_u64(in), block_count = read_u64(in);
    if (version != 1 || block_bits != BLOCK_BITS) throw std::runtime_error("Phien ban/kich thuoc khoi khong duoc ho tro.");
    if (block_count != (original_bits + BLOCK_BITS - 1) / BLOCK_BITS) throw std::runtime_error("Header co so khoi khong nhat quan.");

    const cpp_int max_block = (cpp_int(1) << BLOCK_BITS) - 1;
    for (uint64_t block = 0; block < block_count; ++block) {
        cpp_int sum = 0;
        while (true) {
            if (block + 1 == block_count && in.peek() == EOF) break;
            if (in.peek() == EOF) throw std::runtime_error("Thieu dau phan cach hoac du lieu cua khoi.");
            const uint64_t rec = read_u64(in);
            if (rec == SEPARATOR) {
                if (block + 1 == block_count) throw std::runtime_error("Dau phan cach khong hop le sau khoi cuoi.");
                break;
            }
            const uint32_t base = static_cast<uint32_t>(rec >> 32), exponent = static_cast<uint32_t>(rec);
            const cpp_int term = pow_exact_limited(base, exponent, max_block);
            if (term == 0) throw std::runtime_error("So hang 0 khong duoc luu trong tong toi gian.");
            sum += term;
            if (sum > max_block) throw std::runtime_error("Tong cac so hang vuot qua kich thuoc khoi.");
        }
        const uint64_t bit_offset = block * BLOCK_BITS;
        const uint64_t valid_bits = std::min<uint64_t>(BLOCK_BITS, original_bits - bit_offset);
        write_block(out, sum, valid_bits);
        std::cerr << "\rDa giai ma " << (block + 1) << "/" << block_count << " khoi" << std::flush;
    }
    if (in.peek() != EOF) throw std::runtime_error("Du lieu thua sau khoi cuoi.");
    std::cerr << "\n";
}


int main(int argc, char** argv) {
    try {
        if (argc < 4) {
            std::cerr << "Su dung:\n  powerfile encode <tep_nguon> <tep_dich> [--threads N] [--initial-window N] [--search-window-seconds N] [--max-search-seconds N]\n  powerfile decode <tep_ma_hoa> <tep_khoi_phuc>\n  initial-window (mac dinh 5 giay): cua so danh gia ban dau, co the tuy chon.\n  search-window-seconds: ten thay the cho initial-window.\n  max-search-seconds=0: khong dat gioi han tong; Ctrl+C de dung.\n";
            return 2;
        }
        const std::string mode = argv[1];
        const fs::path input = argv[2], output = argv[3];
        unsigned threads = std::max(1u, std::thread::hardware_concurrency());
        SearchConfig search_cfg;
        for (int i = 4; i < argc; ++i) {
            const std::string key = argv[i];
            if (i + 1 >= argc) throw std::runtime_error("Thieu gia tri cho tham so " + key);
            const unsigned value = static_cast<unsigned>(std::stoul(argv[++i]));
            if (key == "--threads") threads = value;
            else if (key == "--initial-window" || key == "--search-window-seconds")
                search_cfg.initial_window_seconds = value;
            else if (key == "--max-search-seconds") search_cfg.max_search_seconds = value;
            else throw std::runtime_error("Tham so khong duoc ho tro: " + key);
        }
        if (threads == 0 || threads > 256) throw std::runtime_error("So luong luong phai trong khoang 1..256.");
        if (search_cfg.initial_window_seconds == 0) throw std::runtime_error("initial-window phai lon hon 0.");
        if (fs::absolute(input).lexically_normal() == fs::absolute(output).lexically_normal()) throw std::runtime_error("Tep dau vao va dau ra khong duoc la cung mot tep.");
        std::signal(SIGINT, on_signal);
        if (mode == "encode") encode_file(input, output, threads, search_cfg);
        else if (mode == "decode") decode_file(input, output);
        else throw std::runtime_error("Che do phai la encode hoac decode.");
        std::cout << "Hoan tat.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\nLoi: " << e.what() << "\n";
        return 1;
    }
}
