# PowerFile 0.4.0 packaging prototype — test report

Date: 2026-12-15
Source: Alpha v3 source archive supplied in this conversation, repackaged with standalone build/install scaffolding.

## Build performed

- Host: Linux x86_64
- Compiler: GCC 14.2.0
- CMake: 3.31.6
- Boost headers: system Boost.Multiprecision headers
- Result: CMake configure and C++17 build succeeded.
- Compiler emitted a GCC/Boost `-Wstringop-overflow` diagnostic in Boost's internal `cpp_int` shift implementation. Build completed; this warning has not been independently resolved.

## Round-trip tests performed

All three passed byte-for-byte (`cmp`):

1. Empty input: 0 bytes; encoded file 32 bytes; decoded output matched.
2. Nonzero short input: 13 bytes; encoded file 312 bytes; decoded output matched. Search was capped at 1 second for this smoke test, then exact binary fallback was used.
3. Multi-block all-zero input: 4,194,311 bytes; encoded file 48 bytes; decoded output matched.

## Not tested / not claimed

- No Windows/MSVC build was run in this Linux environment.
- No Windows installer executable was generated.
- No full 2^24-bit LAG optimization was run; the current alpha uses binary fallback for target-size blocks.
- No exhaustive k-min proof, P-P search, general k>=3 solver, proof ledger, or full resumable search checkpoint is present.
- The round-trip tests establish data restoration for the listed samples only, not production readiness or optimal compression.

## Binary fingerprint

Linux test executable SHA-256: `7e4c04644c27b2726eaad5a49a8ef62aa108bb4a106ba248771013ca8bfe7d87`

This is a Linux test binary and is not included as a Windows application.
