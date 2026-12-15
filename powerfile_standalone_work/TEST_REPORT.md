

## CI diagnosis update — run 49532486304 (2026-12-15)

- Workflow head: `d650e17a3025d2e7969797e9d449f8f663af69df`, containing the latest source tranche at `fa67159452e17748bfb7c57041503e7ffd936484` plus documentation updates.
- Linux job: **PASS** — Configure, Build and CTest succeeded.
- Windows job: **FAIL at CTest**. Boost headers installed successfully; CMake configure succeeded; the core library, CLI, Win32 GUI (`PowerFile.exe`) and `powerfile_format_tests.exe` all compiled successfully. This confirms the prior missing-Boost-include build failure is fixed for this run.
- Windows CTest then crashed immediately: `powerfile_format_tests ... ***Exception: SegFault 0.01 sec`. The test log does not include a stack trace or identify the exact statement. Do not infer a root cause yet.
- The test source executes two direct `optimize_block` solver checks before creating its temporary directory and running format fixtures. This makes those early solver checks an initial isolation target, but it is **not yet proven** which check or code path crashes on Windows.
- Next debugging step: add flushed stage markers or split the test executable into independently runnable solver/format/integration tests, rerun Windows CTest, and obtain a precise failing stage/stack trace. Do not suppress or skip the test to obtain a green CI result.
- Solver benchmarks at 5/10/30 seconds, manual GUI testing, and installer/install-uninstall testing remain outstanding. No Beta release is claimed.
## CI diagnosis update — run 49538455799 (2026-12-15, Windows rerun pending at documentation time)

- Previous Windows run `49537084112` passed both solver unit checks and reached the first format fixture (`fixture 0`, empty input), then SegFaulted.
- Commit `16b5ece31669aab665c31d15178ea70790b7306b` adds fixture-level flushed markers and avoids calling `ostream::write` with an empty vector's potentially null `data()` pointer. This is a defensive test-helper change and a diagnostic hypothesis, not a confirmed root-cause fix.
- Linux Configure, Build and CTest for run `49538455799`: PASS.
- Windows run `49538455799`: still installing Boost at the time of this update; Windows Configure/Build/CTest results are pending.
- Do not claim Windows is fixed until the new CTest result and last emitted fixture marker are inspected.
- Solver 5/10/30-second benchmarks, manual GUI tests, and installer/install-uninstall tests remain outstanding. No Beta release is claimed.


## Windows empty-file diagnostic instrumentation — 2026-12-15

- Run `49539026045`: Windows build succeeded; solver unit checks passed; fixture 0 source write passed, then SegFault occurred before the test's post-`encode_file` marker.
- This localizes the failure to the `encode_file()` call tree, but does not identify the exact statement.
- Added optional `Options::diagnostic` callback (disabled by default), internal checkpoints around encode/decode/temporary-output operations, and enabled it only for fixture 0.
- Commits: `7ad4e20374f4c413b44ee0cc849637403bf709cc`, `01d7bdca27a08fd5b7dcd160d825c59f4d3151ec`, `d74edf268fce963903ca9eee3ea77507f04062e5`.
- This is diagnostic instrumentation, not a confirmed fix. Windows CI after instrumentation is pending; do not claim Windows CTest passes.

## Windows round-trip comparison stack fix — 2026-12-15

- Latest inspected Windows log, workflow run `49540272776`: solver unit checks passed; empty-file fixture passed source creation and reached `encode: internal decode returned`, then the process SegFaulted before the comparison-return checkpoint.
- Source inspection found `files_equal()` allocated two local 1 MiB `std::array` buffers (2 MiB total) on the stack. This is consistent with a Windows stack overflow at function entry, while Linux passed with a larger default stack.
- Fix committed to `main`: `a3382e2945ede391e8a19b4c11c65d8964c52531`. The two buffers now use heap-backed `std::vector<char>`; buffer size and byte-for-byte comparison semantics are unchanged.
- Existing empty-file round-trip fixture exercises this path and remains enabled. No verification step or test was removed.
- **Status: FIX IMPLEMENTED, CI NOT YET VERIFIED.** Await Windows and Linux Configure/Build/CTest for the new commit. If Windows still fails, use the existing DIAG checkpoints to continue investigation.
- Solver performance benchmarks, manual GUI testing, and installer/install-uninstall validation remain outstanding. No Beta release is claimed.
 
## Verification — Windows stack fix confirmed (workflow 49541737641, 2026-12-15)

- Windows Configure: PASS; Core, CLI, Win32 GUI and test executable Build: PASS.
- Windows CTest: PASS — 1/1 test passed in 189.45 seconds.
- Linux Configure/Build/CTest: PASS — 1/1 test passed in 0.24 seconds.
- The empty-file round-trip fixture now completes; this verifies the heap-backed `files_equal()` buffers fix the previously reproducible Windows SegFault in CI.
- Workflow: https://github.com/levanbongame01-hub/powerfile_beta/actions/runs/49541737641
- **Performance observation:** Windows test duration (189.45 s) is unusually high compared with Linux (0.24 s). Current successful CTest output suppresses per-fixture STAGE/DIAG output, so the slow fixture/phase is not yet identified. Measure each fixture and encode/decode/round-trip phase before making a performance change.
- Remaining: solver 5/10/30-second benchmarks, manual GUI validation, installer and clean-machine install/uninstall tests. No Beta release is claimed.

 
## Per-fixture performance instrumentation added (2026-12-15)

- Prior baseline: workflow 82 Windows CTest 189.45 s vs Linux 0.24 s; both passed.
- Added per-fixture steady-clock timings for encode, decode, byte comparison and total fixture time. Test commit: `30942b9d8ab410063e490fdbb9df9373673af8aa`.
- Changed CI CTest invocation to verbose so successful test output retains timing diagnostics. Workflow commit: `b3d18caa8cb7128cc4e8c9e51b13a4e656c16d85`.
- The 131,071-byte random fixture may produce a large number of binary-fallback records; this is a hypothesis to measure, not a proven bottleneck.
- No core optimization or fixture reduction has been made. Await Windows/Linux timings before selecting a targeted optimization.
- Status: instrumentation implemented; new CI measurement pending. Beta remains development-only.


## Phase timing result — workflow 49543997883 (run #90, 2026-12-15)

- Windows Configure/Build (Core, CLI, Win32 GUI, tests): PASS. Windows CTest: PASS 1/1, **202.61 s**.
- Linux Configure/Build/CTest: PASS 1/1, **0.36 s**.
- Windows per-fixture logs show the 131,071-byte random fixture takes only **212 ms total** (encode 177 ms, decode 33 ms, compare 1 ms). It is not the dominant cause.
- Solver integration fixture is 2 MiB, with 3^40 + 5 placed in the final eight bytes and optimization_time_seconds=2.
- Whole encode_file() call in that integration takes about **101.13 s**. This includes encoding, solver and internal decode/byte verification; it is not a solver-only measurement.
- The subsequent external decode_file() call takes about **100.89 s**. These two phases account for nearly all Windows CTest time.
- **Finding:** bottleneck is in the Solver integration path for the 2 MiB block, not the random fixture. Exact internal cause remains unknown.
- Next: instrument bytes-to-BigInt conversion, optimize_block actual elapsed time, residual serialization, internal verification decode, and decode subphases (record reading, power accumulation, block reconstruction, output write). Preserve all tests, format and byte-for-byte verification; do not optimize speculatively.
- Windows/Linux CI is green, but solver 5/10/30-second representative benchmarks, manual GUI tests and installer/clean-machine install-uninstall remain outstanding. No Beta completion is claimed.



## Deep phase diagnosis — workflow 49546416998 (run #95, 2026-12-15)

- Windows Configure/Build (Core, CLI, Win32 GUI, tests): PASS; CTest PASS 1/1 in **218.50 s**. Linux Configure/Build/CTest: PASS; CTest 1/1 in **0.37 s**.
- The 2 MiB integration source produces a 48-byte archive with exactly 2 records.
- Windows bytes_to_integer took about 5 ms; optimize_block reported 0 ms (180 candidate evaluations), and record/residual serialization was effectively immediate.
- The internal Decoder's record-reading section took about **108.93 s** to read/count 2 records. The external Decoder's same section took about **108.79 s**, again for 2 records.
- Subsequent power2 limb import, block reconstruction and output write took only about 1–2 ms per stage. Linux record-reading sections took about 11–12 ms each; the full integration completed in about 31 ms.
- **Finding:** the Windows slowdown is localized to the Decoder record-reading loop (final-block peek / get_u64 / EOF path), not Solver or Big Integer conversion in this fixture.
- **Not yet isolated:** individual peek versus read cost, stream state/position, or runtime/filesystem cause. Add per-call micro-timing and call counts before changing implementation. Preserve archive validation, truncated-record detection and byte-for-byte round-trip.
- Both platforms pass CI, but the performance defect is unresolved. Solver 5/10/30 s representative benchmarks, manual GUI tests, installer and clean-machine install/uninstall remain pending. Development-only; not Beta-ready.


## Per-call Decoder I/O instrumentation — 2026-12-15

- Source commit: `73bc778e0c0bed5776b92f6d079b163089ec32c2` adds diagnostic-only timing around each final-block `peek()` and `get_u64()/read()`, including call index, peek result, `rdstate()`, `gcount()`, and per-operation totals.
- Expected integration-loop workload: 2 record reads and 3 EOF probes for the 48-byte archive (32-byte header + 2 records).
- Instrumentation is enabled only when the optional diagnostic callback is supplied; no archive format, validation, fixture, or round-trip behavior was intentionally changed.
- **Not yet tested:** Windows/Linux workflow results for this instrumentation are pending. The exact slow call remains unknown until those per-call logs are inspected. No performance fix is claimed.
- Preserve separator validation, EOF/truncated-record detection, trailing-data checks and byte-for-byte round-trip. Development-only; not Beta-ready.
\n\n## Decoder record-processing diagnosis — workflow #102 (2026-12-15)

- Workflow 49549314554 passed Windows and Linux. Windows CTest: 1/1 in **202.33 s**; Linux CTest: 1/1 in **0.60 s**.
- Per-call I/O timings show Windows read#0 about 0 us and next peek#1 about 2 us, while elapsed integration time advances by about **100.874 s** between them. The second decode repeats the same pattern. Total measured peek/read times are microseconds. Linux corresponding interval is about 13 ms.
- **Finding:** the long interval occurs between I/O calls, inside accept_record(rec), not in peek() or read() themselves.
- accept_record calls pow_limited for non-base-2 terms. Its bound checks currently divide the very large Big Integer limit by the small factor (limit/factor), making this a strong suspected hotspot; not yet proven until per-division timing is available.
- Source commit 8897e336699173e15cf44cc84fbee4db64f502a1 adds diagnostic timing for each bound division and each power calculation. **Not yet tested.** No performance fix claimed.
- Preserve exact power validation, archive checks and byte-for-byte round-trip. Development-only; not Beta-ready.


## Follow-up: Big Integer suspected hotspot and CI status — 2026-12-15

- Workflow #102 established that the ~100-second Windows delay occurs inside `accept_record(rec)`, not in `peek()` or `read()`.
- `accept_record` invokes `pow_limited()`; its exact Big Integer bound divisions (`limit/factor`) are the leading suspected hotspot, not yet proven.
- Source commit `8897e336699173e15cf44cc84fbee4db64f502a1` adds per-division and per-power timing diagnostics. The source was re-fetched and the instrumentation is present.
- Workflow #103 (`49550726761`), triggered by that source commit, was cancelled by workflow concurrency. Workflow #109 (`49550949271`) was triggered by documentation commits and must not be treated as a test of the new source instrumentation.
- **Not yet tested:** no Windows/Linux per-division timing logs have been collected. No performance fix is claimed.
- Next: run CI against the instrumentation source and inspect per-division logs; only then decide whether to replace the large Big Integer division with a mathematically equivalent exact bound check. Preserve archive validation and byte-for-byte round-trip.
- Development-only; not Beta-ready.


## Root cause confirmed — workflow 49551238876 (2026-12-15)

- Windows and Linux Configure/Build/CTest both PASS. Windows CTest: 1/1 in **117.65 s**; Linux CTest: 1/1 in **0.53 s**.
- Direct timing inside `pow_limited()` proves the Windows hotspot: `result > limit / factor` takes **58,742,485 µs (~58.74 s)** in internal decode and **58,409,337 µs (~58.41 s)** in external decode. The square-bound division takes about 2.7 ms; I/O and reconstruction are fast.
- Linux performs the corresponding result-bound division in about 1.8 ms.
- **Root cause CONFIRMED:** large arbitrary-precision integer division by the small factor in the result-bound check. This is measured evidence, not a hypothesis.
- Exact optimization planned: use bit-length lower-bound checks, then exact Big Integer multiplication/comparison only when needed. Preserve all overflow/bound semantics, archive validation and byte-for-byte round-trip; do not use floating point or remove fixtures.
- Fix and post-fix CI are **not yet implemented/verified**. Development-only; not Beta-ready.


## Performance fix verified — workflow #116 (2026-12-15)

- Source commit: `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0`.
- Replaced Big Integer division-based bounds in `pow_limited()` with exact bit-length precheck plus exact Big Integer multiplication/comparison. No floating point, no format change, no weakened validation.
- Workflow 49553156629: Windows and Linux Configure/Build/CTest all PASS. Windows CTest **0.78 s**, Linux CTest **0.43 s**, 1/1 tests each.
- Previous Windows CTest in workflow #112: **117.65 s**; current: **0.78 s**, about **151x faster** for this test suite.
- Windows reproducer record `base=3486784401, exponent=2`: exact-multiply bound checks report 0 µs at log resolution; total power about **11 µs** (previous result-bound division ~58.74 s). External decode power about 12 µs.
- Windows integration (encode, internal decode/compare, external decode) about **18 ms**. Full format fixtures, solver integration and byte-for-byte round-trip passed.
- Linux CTest 0.43 s; integration about 10 ms; base=3 exponent=40 power calculation 15–19 µs.
- **Verified for this regression fixture.** Do not generalize to all workloads. Further large-file benchmarks, malformed-archive/boundary tests, manual GUI and installer tests remain. Product remains development-only, not Beta-complete.


## Root cause, verified fix, and next work priorities — 2026-12-15

- **Confirmed root cause:** Decoder `accept_record()` calls `pow_limited()`; the old result-bound guard `result > limit/factor` divided a 16,777,216-bit (~2 MiB) Big Integer. Windows micro-timing measured 58.742 s for this single division in internal decode and 58.409 s in external decode. The square-bound division was ~2.7 ms; stream I/O and block reconstruction were not the cause. Linux measured ~1.8 ms for the corresponding division. The platform difference is observed; its lower-level attribution to CPU/compiler/Boost has not been isolated.
- **Verified fix:** Source commit `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0` replaces both division guards with `product_exceeds_limit()`: a safe most-significant-bit early rejection followed, when needed, by exact Big Integer multiplication and comparison. No floating point, truncation, format change, or weakened validation.
- **CI evidence:** Workflow #116 (`49553156629`) passed Configure/Build/CTest on Windows and Linux. Windows CTest improved from 117.65 s to 0.78 s (~151x for this suite); Linux CTest 0.43 s. The reproducer power calculation is ~11 µs on Windows after the fix; integration round-trip and byte comparison passed.
- **Scope:** Confirmed for the reproduced regression fixture and current test suite, not a universal large-file benchmark.
- **Next priorities (in order):** (1) Decoder malformed-archive and numeric-boundary regression tests; (2) representative multi-size/multi-pattern large-file benchmarks on Windows/Linux; (3) profile and optimize only measured next hotspots; (4) manual Windows GUI workflow tests; (5) installer, clean-machine install/upgrade/uninstall tests.
- The general k-minimizing solver remains incomplete; do not mark global optimality or Beta completion prematurely. Hardware-tier adaptation remains post-Beta as previously decided.
- Development-only until outstanding Beta gates are completed.

## Decoder robustness regression suite — workflows #124/#125 (2026-12-15)

- Test commits: dcb87b45bf7c200ad02d7d60d67942f9df737709 and 538aa85db16254df17e7c644240a1a9226c208b6.
- Expanded tests/format_tests.cpp with valid and invalid uint32 base/exponent cases, canonical (1,1), highest in-block power and one-bit-past-block rejection, block-sum overflow, malformed/missing/short/final separators, truncated records, trailing bytes, Header field corruption, byte-alignment and output-publication safety.
- Existing eight round-trip fixtures remain active, including empty/small files, 2 MiB, multi-block and deterministic random data; solver-enabled 2 MiB encode/decode integration and byte comparison remain active.
- Workflow #124 (49555979228): Windows and Linux Configure/Build/CTest PASS.
- Workflow #125 (49556601286) on final test commit 538aa85db16254df17e7c644240a1a9226c208b6: Windows and Linux jobs completed successfully. Windows CTest 1/1 9.14 s; Linux CTest 1/1 4.11 s. Both logs report: PASS: 8 round-trip cases plus decoder corruption and boundary checks.
- No Decoder implementation change was required in this tranche; regression coverage was expanded and reviewed against the existing validation paths.
- Priority 1: ĐÃ KIỂM THỬ. Scope limitation: no 2^24-record all-ones stress archive; decoder v1 has no checksum for detecting every semantically valid archive alteration. This is not a large-file performance benchmark.
- Next: Priority 2 — representative file-size/data-pattern benchmarks on Windows/Linux. Priority 3 profiling, Priority 4 manual Windows GUI tests, and Priority 5 installer/clean-machine tests remain pending. Solver is not globally k-optimal and PowerFile is not Beta-complete.

## Solver optimization correction — 2026-12-15 (NOT VERIFIED)

- A proposed 32-bit chunk residual fallback was rejected after source review: `(chunk,1)` records do not encode each chunk's original bit offset, so this would not reconstruct the source integer. It was removed from `src/core.cpp`; exact binary residual output and popcount scoring are preserved. The invalid chunk test was removed.
- Retained change: `src/solver.cpp` replaces Big Integer division bounds in `exact_power_limited()` with bit-length early rejection plus exact multiplication/comparison (`579b7aa`). No floating-point acceptance or archive-format change.
- Final correction commits: `579b7aac8388369dd14c50b47790c57b50317238`, `8b5e2f400cc698f34288885bddb8726a6a63de25`, `4fcc6771e41df3c6f3d4916e0b144019d2f1fd83`.
- Workflow #134 (`49566312295`) pending on final source; workflows #132/#133 cancelled due to successive commits. No post-change build, tests, benchmark or round-trip evidence yet. Status: CHƯA KIỂM THỬ. See NHAT_KY_GPT.md sections 66–67.
