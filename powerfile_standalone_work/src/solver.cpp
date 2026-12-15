#include "solver.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iterator>
#include <limits>
#include <set>
#include <utility>

#include <boost/multiprecision/integer.hpp>

namespace powerfile {
namespace {
using boost::multiprecision::cpp_int;
using Clock = std::chrono::steady_clock;
constexpr uint32_t kMaxBase = std::numeric_limits<uint32_t>::max();
constexpr size_t kBeamWidth = 4;
constexpr size_t kCandidatesPerState = 8;

struct Candidate {
    cpp_int value;
    PowerTerm term;
};
struct State {
    cpp_int residual;
    std::vector<PowerTerm> prefix;
    uint64_t score{};
};

bool expired(Clock::time_point deadline, const std::atomic_bool* cancel) {
    return (cancel && cancel->load(std::memory_order_relaxed)) || Clock::now() >= deadline;
}

bool exact_power_limited(uint32_t base, uint32_t exponent, const cpp_int& limit,
                         cpp_int& output, Clock::time_point deadline,
                         const std::atomic_bool* cancel, bool& stopped) {
    if (base < 2 || exponent == 0) return false;
    cpp_int result = 1;
    cpp_int factor = base;
    uint32_t e = exponent;
    while (e != 0) {
        if (expired(deadline, cancel)) {
            stopped = true;
            return false;
        }
        if (e & 1u) {
            if (factor > limit || product_exceeds_limit(result, factor, limit)) return false;
            result *= factor;
        }
        e >>= 1u;
        if (e != 0) {
            if (factor > limit || product_exceeds_limit(factor, factor, limit)) factor = limit + 1;
            else factor *= factor;
        }
    }
    if (result > limit) return false;
    output = std::move(result);
    return true;
}

long double log2_exact_scale(const cpp_int& value) {
    const size_t bit_count = boost::multiprecision::msb(value) + 1;
    if (bit_count <= 64) {
        const uint64_t top = value.convert_to<uint64_t>();
        return std::log2(static_cast<long double>(top));
    }
    const cpp_int top_value = value >> (bit_count - 64);
    const uint64_t top = top_value.convert_to<uint64_t>();
    return static_cast<long double>(bit_count - 64) +
           std::log2(static_cast<long double>(top));
}

uint64_t popcount_exact(const cpp_int& value) {
    if (value == 0) return 0;
    std::vector<uint8_t> bytes;
    boost::multiprecision::export_bits(value, std::back_inserter(bytes), 8, true);
    static const std::array<uint8_t, 256> counts = [] {
        std::array<uint8_t, 256> table{};
        for (unsigned i = 0; i < 256; ++i) {
            unsigned x = i, n = 0;
            while (x) { n += x & 1u; x >>= 1u; }
            table[i] = static_cast<uint8_t>(n);
        }
        return table;
    }();
    uint64_t total = 0;
    for (uint8_t byte : bytes) total += counts[byte];
    return total;
}

// Exact positive-integer product bound check. The bit-length lower bound
// rejects products that must exceed limit; ambiguous cases use exact multiply.
bool product_exceeds_limit(const cpp_int& a, const cpp_int& b,
                           const cpp_int& limit) {
    if (a == 0 || b == 0) return false;
    const auto a_msb = boost::multiprecision::msb(a);
    const auto b_msb = boost::multiprecision::msb(b);
    const auto limit_msb = boost::multiprecision::msb(limit);
    if (a_msb + b_msb > limit_msb) return true;
    return a * b > limit;
}

void add_base(std::set<uint32_t>& bases, uint64_t base) {
    if (base >= 2 && base <= kMaxBase) bases.insert(static_cast<uint32_t>(base));
}

std::vector<Candidate> generate_candidates(const cpp_int& residual,
                                           Clock::time_point deadline,
                                           const std::atomic_bool* cancel,
                                           uint64_t& evaluations,
                                           bool& stopped) {
    std::vector<Candidate> best;
    if (residual <= 1) return best;
    const long double log_n = log2_exact_scale(residual);
    std::set<uint32_t> bases;

    for (uint32_t b = 2; b <= 64; ++b) add_base(bases, b);
    for (uint32_t b : {uint32_t(95), uint32_t(127), uint32_t(191), uint32_t(255),
                       uint32_t(511), uint32_t(1023), uint32_t(4095), uint32_t(65535),
                       uint32_t(65536), uint32_t(1u << 20), uint32_t(1u << 24),
                       uint32_t(1u << 28), uint32_t(0x7fffffffu),
                       uint32_t(0xfffffffeu), uint32_t(0xffffffffu)})
        add_base(bases, b);

    // Add bases around roots corresponding to several exponent scales.
    // Logs only propose candidates; every accepted power is checked exactly.
    for (unsigned scale : {1u, 2u, 3u, 4u, 6u, 8u, 12u, 16u, 24u, 32u}) {
        if (expired(deadline, cancel)) { stopped = true; break; }
        const long double y_real = log_n / static_cast<long double>(scale);
        if (y_real < 2.0L || y_real > static_cast<long double>(kMaxBase)) continue;
        const uint32_t y = static_cast<uint32_t>(std::floor(y_real));
        if (y == 0) continue;
        const long double root = std::exp2(log_n / static_cast<long double>(y));
        if (root < 2.0L || root > static_cast<long double>(kMaxBase) + 1.0L) continue;
        const uint64_t b = static_cast<uint64_t>(std::floor(root));
        add_base(bases, b);
        if (b > 2) add_base(bases, b - 1);
        add_base(bases, b + 1);
    }

    auto keep_candidate = [&](Candidate&& candidate) {
        for (const auto& old : best) {
            if (old.value == candidate.value) return;
        }
        if (best.size() < kCandidatesPerState) {
            best.push_back(std::move(candidate));
            return;
        }
        auto smallest = std::min_element(best.begin(), best.end(),
            [](const Candidate& a, const Candidate& b) { return a.value < b.value; });
        if (candidate.value > smallest->value) *smallest = std::move(candidate);
    };

    // Rank candidates by logarithmic distance to the residual. This is
    // ordering only: no candidate is discarded on a floating-point estimate.
    std::vector<std::pair<long double, uint32_t>> ranked_bases;
    ranked_bases.reserve(bases.size());
    for (uint32_t base : bases) {
        const long double log_base = std::log2(static_cast<long double>(base));
        const long double y_real = log_n / log_base;
        if (y_real < 2.0L || y_real > static_cast<long double>(kMaxBase)) continue;
        const long double exponent_floor = std::floor(y_real);
        const long double gap = log_n - exponent_floor * log_base;
        ranked_bases.emplace_back(gap, base);
    }
    std::sort(ranked_bases.begin(), ranked_bases.end(),
        [](const auto& a, const auto& b) { return a.first < b.first; });

    for (const auto& ranked : ranked_bases) {
        if (expired(deadline, cancel)) { stopped = true; break; }
        const uint32_t base = ranked.second;
        const long double y_real = log_n / std::log2(static_cast<long double>(base));
        uint32_t exponent = static_cast<uint32_t>(std::floor(y_real));
        cpp_int power;
        bool found = false;

        // Correct the logarithmic estimate at the exact integer boundary.
        for (unsigned correction = 0; correction < 3 && exponent >= 2; ++correction) {
            ++evaluations;
            if (exact_power_limited(base, exponent, residual, power,
                                   deadline, cancel, stopped)) {
                found = true;
                break;
            }
            if (stopped) break;
            --exponent;
        }
        if (stopped) break;
        if (!found || exponent < 2) continue;

        while (exponent < kMaxBase) {
            cpp_int next_power;
            ++evaluations;
            if (exact_power_limited(base, exponent + 1, residual, next_power,
                                   deadline, cancel, stopped)) {
                ++exponent;
                power = std::move(next_power);
            } else {
                if (stopped) break;
                break;
            }
        }
        if (stopped) break;
        keep_candidate(Candidate{std::move(power), PowerTerm{base, exponent}});
    }

    std::sort(best.begin(), best.end(),
        [](const Candidate& a, const Candidate& b) { return a.value > b.value; });
    return best;
}
} // namespace

SolverResult optimize_block(const cpp_int& value, uint32_t budget_seconds,
                            const std::atomic_bool* cancel) {
    SolverResult result;
    result.residual = value;
    if (value == 0) {
        result.best_k = 0;
        result.optimal_proven = true;
        return result;
    }

    const uint64_t fallback_k = popcount_exact(value);
    result.best_k = fallback_k;
    if (fallback_k == 1) {
        // A one-term exact representation is automatically globally optimal.
        result.optimal_proven = true;
        return result;
    }
    if (budget_seconds == 0) return result;

    const auto started = Clock::now();
    const auto deadline = started + std::chrono::seconds(budget_seconds);
    std::vector<State> beam;
    beam.push_back(State{value, {}, fallback_k});

    for (unsigned depth = 0; depth < 64 && !beam.empty() && !expired(deadline, cancel); ++depth) {
        std::vector<State> next;
        for (const State& state : beam) {
            if (expired(deadline, cancel)) break;
            bool stopped = false;
            auto candidates = generate_candidates(state.residual, deadline, cancel,
                                                  result.candidate_evaluations, stopped);
            for (const Candidate& candidate : candidates) {
                if (expired(deadline, cancel)) { stopped = true; break; }
                State child;
                child.residual = state.residual - candidate.value;
                child.prefix = state.prefix;
                child.prefix.push_back(candidate.term);
                child.score = static_cast<uint64_t>(child.prefix.size());

                if (child.residual == 0) {
                    if (child.score < result.best_k) {
                        result.best_k = child.score;
                        result.prefix = child.prefix;
                        result.residual = 0;
                    }
                    if (child.score == 1) {
                        result.best_k = 1;
                        result.prefix = child.prefix;
                        result.residual = 0;
                        result.optimal_proven = true;
                        break;
                    }
                    continue;
                }

                if (child.residual <= std::numeric_limits<uint32_t>::max()) {
                    const uint64_t complete_k = child.score + 1;
                    if (complete_k < result.best_k) {
                        result.best_k = complete_k;
                        result.prefix = child.prefix;
                        result.residual = child.residual;
                    }
                    continue;
                }

                child.score += popcount_exact(child.residual);
                if (child.score < result.best_k) {
                    result.best_k = child.score;
                    result.prefix = child.prefix;
                    result.residual = child.residual;
                }
                if (child.score <= result.best_k) {
                    bool duplicate = false;
                    for (const auto& queued : next) {
                        if (queued.residual == child.residual) { duplicate = true; break; }
                    }
                    if (!duplicate) next.push_back(std::move(child));
                }
            }
            if (result.optimal_proven || stopped) break;
        }
        if (result.optimal_proven || expired(deadline, cancel)) break;
        std::sort(next.begin(), next.end(), [](const State& a, const State& b) {
            if (a.score != b.score) return a.score < b.score;
            const size_t ab = a.residual == 0 ? 0 : boost::multiprecision::msb(a.residual);
            const size_t bb = b.residual == 0 ? 0 : boost::multiprecision::msb(b.residual);
            return ab < bb;
        });
        if (next.size() > kBeamWidth) next.resize(kBeamWidth);
        beam = std::move(next);
    }

    result.elapsed_ms = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - started).count());
    if (result.best_k == 1) result.optimal_proven = true;
    return result;
}
} // namespace powerfile
