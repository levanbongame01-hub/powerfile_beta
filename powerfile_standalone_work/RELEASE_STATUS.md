

## CI result update — run 49532486304 (2026-12-15)

- Linux: **PASS** — Configure, Build and CTest succeeded.
- Windows: **PARTIAL** — Boost installation and CMake configure succeeded; core, CLI, Win32 GUI (`PowerFile.exe`) and test executable all compiled. The earlier Boost include-path build failure is resolved in this run.
- Windows CTest: **FAIL** — `powerfile_format_tests` terminated with Segmentation Fault after 0.01 seconds. The CI log contains no stack trace, so the exact crashing statement/root cause is not yet established. The two direct solver checks run first in the test source are the first isolation target, not a confirmed cause.
- Required next action: isolate the failing test stage and capture a Windows diagnostic; do not disable or bypass the test. Solver benchmarks, manual GUI validation and installer/install-uninstall checks remain pending.
- Release status remains development-only; Windows CI is not green and Beta is not complete.
## Release status update — run 49538455799 (2026-12-15)

- Previous Windows diagnostic run `49537084112`: solver unit checks passed; SegFault occurred in first empty-file format fixture. Exact statement not yet proven.
- Diagnostic commit `16b5ece31669aab665c31d15178ea70790b7306b` adds per-step fixture markers and guards zero-length test writes. This is not yet a confirmed fix.
- Linux CI for run `49538455799`: PASS.
- Windows CI for run `49538455799`: pending during Boost installation at documentation time. Do not mark Windows green until CTest completes.
- Development-only; not Beta-ready. Outstanding: Windows CTest pass, solver benchmarks, manual GUI validation, installer and clean-machine install/uninstall checks.


## Windows empty-file diagnostic instrumentation — 2026-12-15

- Latest inspected run `49539026045`: Windows build passed, solver checks passed, but empty-file fixture SegFaulted inside the `encode_file()` call tree before returning to the test.
- Added opt-in diagnostic callback and checkpoints in encode/decode and empty-archive publication; enabled only for the empty-file test fixture.
- Commits: `7ad4e20374f4c413b44ee0cc849637403bf709cc`, `01d7bdca27a08fd5b7dcd160d825c59f4d3151ec`, `d74edf268fce963903ca9eee3ea77507f04062e5`.
- Not a fix yet. Awaiting the next Windows CTest log to identify the final completed checkpoint. Release remains development-only; Beta is not ready.

## Windows CTest stack-overflow fix submitted — 2026-12-15

- Latest inspected Windows run `49540272776` passed both solver unit checks and reached the post-internal-decode point in the empty-file encode round-trip, then SegFaulted before byte comparison returned.
- Code inspection identified two 1 MiB local stack arrays in `files_equal()` (2 MiB total), a strong match for Windows thread-stack exhaustion at function entry.
- Commit `a3382e2945ede391e8a19b4c11c65d8964c52531` moves those unchanged-size comparison buffers to heap-backed vectors. Exact byte comparison and round-trip verification remain enabled.
- **Current status: FIX IMPLEMENTED; NOT YET CI-VERIFIED.** Keep release state as development-only until Windows and Linux CTest pass and the remaining Beta gates are complete.
- If the next Windows run still fails, continue diagnosis using the existing internal DIAG checkpoints; do not disable tests.
 
## Windows CTest stack fix verified — workflow 49541737641 (2026-12-15)

- **Windows: PASS** — Configure, Core/CLI/GUI/test Build, and CTest all succeeded. CTest: 1/1 passed, 189.45 seconds.
- **Linux: PASS** — Configure, Build and CTest all succeeded. CTest: 1/1 passed, 0.24 seconds.
- The heap-backed comparison buffers in `files_equal()` resolve the previously observed Windows SegFault in this CI run; the empty-file round-trip test remains active.
- **Performance follow-up required:** Windows CTest is much slower than Linux. The cause is not yet known because successful CTest suppresses the test's stage output. Measure fixture/phase timings before optimization.
- Release remains **development-only / not Beta-ready**. Outstanding: solver 5/10/30-second benchmarks, manual GUI testing, installer and clean Windows install/uninstall validation.

 
## Performance investigation — per-fixture timing added (2026-12-15)

- Baseline remains workflow 82: Windows CTest 189.45 s, Linux 0.24 s; both PASS.
- Added timing output for each fixture's encode, decode, byte comparison and total duration; CI now runs verbose CTest to preserve successful test output.
- Changes: test commit `30942b9d8ab410063e490fdbb9df9373673af8aa`; CI commit `b3d18caa8cb7128cc4e8c9e51b13a4e656c16d85`.
- A high-record-count random fixture is a candidate to investigate, not yet a confirmed cause. No speculative Core changes and no test coverage reduction.
- **Current status: measurement instrumentation committed; fresh CI pending.** Release remains development-only / not Beta-ready.


## Release status — workflow 49543997883 (run #90, 2026-12-15)

- **Windows: PASS** — Configure, Core/CLI/Win32 GUI/test Build and CTest; 1/1 test passed in **202.61 s**.
- **Linux: PASS** — Configure, Build and CTest; 1/1 test passed in **0.36 s**.
- Per-fixture Windows timings disprove the initial suspicion that the 131,071-byte random fixture is the main slowdown: it takes 212 ms total.
- Solver integration on a 2 MiB source (2-second configured search budget) takes about 101.13 s for the full encode_file() call, including internal verification; subsequent decode_file() takes about 100.89 s. The exact internal cause is not yet isolated.
- Next engineering task: add phase timing around Big Integer conversion, solver itself, residual writing, internal verification decode, and decode record/power/reconstruction/output stages. Do not remove fixtures or skip byte-for-byte verification.
- CI is green, but the severe Windows/Linux runtime gap is unresolved. Solver 5/10/30-second benchmarks, manual GUI validation, installer and clean-machine install/uninstall are still outstanding.
- Release remains **development-only / not Beta-ready**.



## Release status — deep Decoder timing, workflow #95 (2026-12-15)

- **Windows PASS:** Configure, Core/CLI/Win32 GUI/tests Build and CTest; 1/1 passed in **218.50 s**.
- **Linux PASS:** Configure, Build and CTest; 1/1 passed in **0.37 s**.
- Deep timing localizes almost all Windows delay to Decoder record reading: approximately **108.93 s** internal and **108.79 s** external, each reading only 2 records from a 48-byte archive. Solver reported 0 ms; Big Integer conversion about 5 ms; later limb import/reconstruction/output stages about 1–2 ms.
- The slow region is the final-block record loop around peek() and get_u64()/read(); the individual slow call and runtime/filesystem cause are not yet identified.
- Next: micro-time each peek/read, count calls, capture stream state/position, then select a measured fix. Keep all format checks and byte-for-byte verification.
- **Release remains development-only / not Beta-ready.** Outstanding: resolve Windows Decoder I/O performance, benchmark solver 5/10/30 seconds on representative data, manual GUI validation, installer and clean-machine install/uninstall.


## Release status — per-call Decoder I/O diagnostics (2026-12-15)

- **Implemented, not yet tested:** commit `73bc778e0c0bed5776b92f6d079b163089ec32c2` adds diagnostic-only per-call timing for final-block `peek()` and `get_u64()/read()`, plus call counts and stream-state details.
- The exact Windows slow operation remains **unidentified** pending the next Windows/Linux CI logs. This is instrumentation, not a performance fix.
- Keep all archive validation and byte-for-byte verification unchanged. Release remains **development-only / not Beta-ready**.
\n\n## Release status — Decoder record-processing diagnosis (2026-12-15)

- Workflow #102 (49549314554) passed Windows and Linux; Windows CTest **202.33 s**, Linux **0.60 s**.
- Micro-timing excludes peek() and read() as the direct ~100-second cost: Windows read takes ~0 us, next peek ~2 us, while ~100.874 s elapses between them. Delay is inside accept_record(rec).
- Suspected hotspot is pow_limited Big Integer bound division (limit/factor) using a roughly 2 MiB limit. Per-division instrumentation added in source commit 8897e336699173e15cf44cc84fbee4db64f502a1; awaiting CI evidence.
- No performance fix yet. Keep exact validation and round-trip. Release remains **development-only / not Beta-ready**.


## Release note — Big Integer hotspot investigation (2026-12-15)

- The Windows delay is confirmed inside `accept_record(rec)`; I/O calls are not the direct bottleneck.
- Big Integer bound division in `pow_limited()` is the leading suspect. Per-division diagnostics exist in source commit `8897e336699173e15cf44cc84fbee4db64f502a1`.
- CI #103 for that source commit was cancelled. CI #109 was triggered by docs-only commits and is not evidence that the new source instrumentation passed.
- No per-division Windows/Linux logs yet; cause remains suspected, not proven. No performance fix has been implemented or validated.
- Preserve exact validation and round-trip. Release remains development-only / not Beta-ready.


## Release status — root cause confirmed, optimization pending (2026-12-15)

- Workflow 49551238876: Windows Configure/Build/CTest PASS (1/1, **117.65 s**); Linux PASS (1/1, **0.53 s**).
- Direct micro-timing confirms `pow_limited()` result-bound Big Integer division `limit/factor` costs about **58.4–58.7 seconds per decode** on Windows; square-bound division is about 2.7 ms. Linux result-bound division is about 1.8 ms.
- **Root cause confirmed:** arbitrary-precision division in `result > limit/factor`, not I/O, solver search, or block reconstruction.
- Planned fix: exact bit-width precheck plus bounded exact multiplication/comparison, with no floating point and no format changes.
- **Fix not yet implemented or post-fix tested.** Keep release development-only / not Beta-ready; all existing fixtures and round-trip checks must remain enabled.


## Performance bottleneck fix verified — 2026-12-15

- Source commit `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0` replaces Big Integer division bounds with exact bit-length precheck and exact multiplication/comparison.
- Workflow #116 / run 49553156629: Windows and Linux Configure/Build/CTest PASS (1/1 each). Windows CTest **0.78 s**, Linux **0.43 s**.
- Windows CTest improved from **117.65 s** in workflow #112 to **0.78 s** in #116 (~151x faster). The prior 58.4–58.7 s result-bound division is now ~0 µs at log resolution; record power about 11–12 µs.
- Solver integration encode/internal decode/byte comparison/external decode completes about 18 ms on Windows; byte-for-byte verification passed.
- **Fix implemented and CI-verified for the reproduced case.** Additional representative large-file benchmarks, malformed archive/boundary tests, manual GUI and clean Windows installer tests remain outstanding.
- PowerFile is still development-only; do not mark Beta complete.


## Confirmed Big Integer decoder bottleneck, verified fix, and next priorities — 2026-12-15

- Root cause: `pow_limited()` used the result-bound guard `result > limit/factor`; dividing the ~2 MiB (16,777,216-bit) block limit Big Integer was measured at ~58.74 s on Windows per decode pass. I/O, Solver and block reconstruction were not responsible for this regression fixture. Linux measured ~1.8 ms for the same division; lower-level cause of platform disparity is not isolated.
- Fix commit: `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0`. Replaced division guards with bit-length early rejection plus exact Big Integer multiply/compare. Exact integer semantics and archive format are preserved.
- Workflow #116 (`49553156629`): Windows/Linux Configure, Build and CTest PASS. Windows CTest 117.65 s -> 0.78 s (~151x for this suite); Linux 0.43 s. Reproducer power calculation ~11 µs; integration byte-for-byte round-trip PASS.
- Verified only for the reproduced case/current test suite; not a claim about every workload. PowerFile remains development-only, not Beta-complete.

### Next work priorities

1. Decoder malformed-archive and numeric-boundary regression tests.
2. Representative large-file benchmarks across file sizes and data patterns on Windows/Linux.
3. Profile and optimize only the next measured bottlenecks.
4. Manual Windows GUI workflow tests.
5. Installer and clean-Windows install/upgrade/uninstall tests.

The general k-minimizing solver remains incomplete. Hardware-tier adaptation remains post-Beta. Do not claim Beta completion until all required gates are tested.

## Decoder robustness gate passed — workflow #125 (2026-12-15)

- Priority 1 — Decoder correctness/robustness: ĐÃ KIỂM THỬ. Regression coverage added in test commits dcb87b45bf7c200ad02d7d60d67942f9df737709 and 538aa85db16254df17e7c644240a1a9226c208b6.
- Coverage includes Header corruption/consistency, truncated records, invalid base/exponent encodings, uint32 boundaries, canonical (1,1), highest in-block power and one-bit-past-block, sum overflow, missing/short/misplaced separators, trailing bytes, padding and safe output publication. Eight byte-for-byte round-trip fixtures and solver-enabled 2 MiB integration remain enabled.
- Workflow #125 (49556601286) checked out the final source commit 538aa85db16254df17e7c644240a1a9226c208b6. Windows PASS: dependency install, Configure, Build, CTest; 1/1 tests in 9.14 s. Linux PASS: Configure, Build, CTest; 1/1 tests in 4.11 s. Both logs show PASS: 8 round-trip cases plus decoder corruption and boundary checks.
- Workflow #124 (49555979228) also passed both platforms for the first tranche of tests.
- No Decoder source logic change was needed; this gate adds regression coverage. No test was skipped and no validation weakened.
- Scope caveat: no exhaustive archive with 2^24 records (all block bits set) was generated; decoder v1 has no checksum to detect every mutation that remains a different valid archive. This result is not a large-file performance benchmark.
- Next active gate: Priority 2 — benchmark representative file sizes and data patterns on Windows/Linux. Priority 3 profiling, Priority 4 manual GUI tests, and Priority 5 installer/clean-machine install/upgrade/uninstall remain outstanding.
- Release remains development-only / not Beta-ready; solver does not prove global k-minimality for all blocks.

## Solver optimization correction — 2026-12-15 (NOT VERIFIED)

- A 32-bit chunk fallback proposal was rejected and removed because `(chunk,1)` does not preserve the chunk's bit offset in the current record format. Exact binary residual fallback and popcount scoring remain unchanged; the invalid test was removed.
- Retained source change: `src/solver.cpp` replaces Big Integer division bounds in `exact_power_limited()` with bit-length early rejection plus exact multiplication/comparison (`579b7aac8388369dd14c50b47790c57b50317238`).
- Final source/test commits: `579b7aac8388369dd14c50b47790c57b50317238`, `8b5e2f400cc698f34288885bddb8726a6a63de25`, `4fcc6771e41df3c6f3d4916e0b144019d2f1fd83`. Workflow #134 (`49566312295`) pending; #132/#133 cancelled after subsequent commits.
- No post-change CI or benchmark evidence yet. Do not claim time-budget compliance or smaller k. Release remains development-only / not Beta-ready.
