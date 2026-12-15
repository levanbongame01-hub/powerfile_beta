#pragma once
#include <atomic>
#include <cstdint>
#include <vector>
#include <boost/multiprecision/cpp_int.hpp>

namespace powerfile {
struct PowerTerm {
    uint32_t base{};
    uint32_t exponent{};
};
struct SolverResult {
    std::vector<PowerTerm> prefix;
    boost::multiprecision::cpp_int residual{};
    uint64_t candidate_evaluations{};
    uint64_t elapsed_ms{};
    uint64_t best_k{};
    bool optimal_proven{};
};
SolverResult optimize_block(const boost::multiprecision::cpp_int& value,
                            uint32_t budget_seconds,
                            const std::atomic_bool* cancel = nullptr);
} // namespace powerfile
