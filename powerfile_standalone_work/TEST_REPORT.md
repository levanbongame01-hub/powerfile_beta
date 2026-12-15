# PowerFile 0.5.0 — format core test report

Date: 2026-12-15
Repository: levanbongame01-hub/powerfile_beta
Tested source commit: d8ee8a6d31e6da90d920ae25cf544cf89ba600e3
CI run: https://github.com/levanbongame01-hub/powerfile_beta/actions/runs/49521989083

## Linux build and automated tests

- Host: GitHub Actions ubuntu-latest, x86_64.
- Compiler: GCC 15.2.0.
- CMake: 4.2.3.
- Boost: system Boost 1.90 headers.
- Configure: PASS.
- Build: PASS.
- CTest: PASS, 1/1 test target, 0.34 seconds total.

The test executable covers:
1. Empty source file.
2. Single zero byte.
3. Single byte value 1.
4. All-zero short source.
5. Mixed short byte sequence.
6. Exact 2 MiB block with nonzero high and low bytes.
7. Multi-block file (2 MiB + 37 bytes).
8. Deterministic random 131,071-byte source.
9. Empty archive is exactly 32 bytes and begins with PWFL.
10. Corrupted final padding bits are rejected and no destination is published.
11. Existing destination is not overwritten.
12. Truncated header is rejected and no destination is published.

Every round-trip fixture passed byte-for-byte. In addition, the encoder now decodes its own temporary archive and compares the restored output to the source byte-for-byte before publishing the archive.

## Warnings

GCC emitted an array-bounds warning from Boost.Multiprecision's internal cpp_int shift implementation during the tested build. The build and tests passed. A later source change replaced the padding-mask shift with an exact trailing-zero-bit check; that warning change still needs a new CI result.

## Not yet tested / not claimed

- Windows/MSVC compilation of the Win32 GUI.
- Windows GUI dialogs, progress bars, Unicode paths, cancellation and large-file behavior.
- Inno Setup compilation or installation.
- Large-file stress test (10 GB).
- Embedded cryptographic archive checksum (not present in v1 format).
- General solver proving minimum k for arbitrary 2^24-bit blocks.

A passing round-trip test suite verifies only the listed cases. It is not a claim that the product is production-ready or that the term count is globally optimal.


## 2026-12-15 — anytime solver integration (latest source validation pending)

Source changes added after the original test report:
- src/solver.hpp / src/solver.cpp: time-bounded multi-candidate beam search, exact power checks, incumbent retention, and a binary residual fallback.
- src/core.cpp: the encoder invokes the solver independently for each block and reports k, elapsed search time, candidate evaluations and proof status.
- src/gui_win32.cpp: editable seconds-per-block field, default 5.
- src/main.cpp: CLI accepts an optional seconds-per-block argument.
- tests/format_tests.cpp: direct tests for a discovered one-term power and a two-term near-power candidate; ordinary format fixtures set search time to zero to keep round-trip tests deterministic and fast.

### Current solver guarantees and limitations
- A discovered exact one-term representation is OPTIMAL_PROVEN, because no positive N can use fewer than one term.
- Other results are BEST_FOUND; the current candidate sampler/beam is heuristic and does not prove general k=2 or k>=3 optimality.
- Every chosen term and residual is exact; binary fallback ensures the block still has an exact representation if the time budget expires.
- The budget is applied independently per block. Default is 5 seconds; zero is supported internally for tests/fallback, while the GUI requires a positive integer.
- Longer budgets offer more search opportunity but do not guarantee a smaller k.

### CI status
- Previous Windows run 49527130775 compiled the GUI, CLI and test executable, but CTest failed with a segmentation fault.
- A decoder fix now avoids passing an all-zero limb range to Boost import_bits; this is also a performance improvement for zero-heavy blocks.
- The latest CI run must be checked after the full solver integration. No Windows pass or production-ready claim is made until that run completes.


## CI verification update — run 49529867245

Tested source commit: c2837589f232f6daa2d94440341a58f357f66a10.
Linux job: PASS — CMake configure, build, and CTest all succeeded. CTest passed 1/1 test target; the test executable completed in 0.21 seconds (0.25 seconds total test time). This includes the new direct solver tests and the existing exact round-trip/format validation fixtures.
Windows job: IN_PROGRESS at the time of this report. The prior Windows CTest segmentation fault fix is included in this source commit, but Windows build/test has not yet been confirmed. No Windows pass is claimed.


## CI verification update — Windows failure diagnosis (run 49530327881)

- Linux job: PASS — configure, build, CTest.
- Windows job: FAIL. CMake configure passed; core, CLI and Win32 GUI compiled successfully, including creation of PowerFile.exe. The test target failed to compile because tests/format_tests.cpp includes solver.hpp, but the powerfile_format_tests target does not inherit Boost include paths. MSVC error C1083: cannot open boost/multiprecision/cpp_int.hpp. Windows CTest was skipped.
- MSVC emitted C4267 size_t-to-unsigned conversion warnings in solver.cpp; these should be reviewed.
- Run 49529867245 was cancelled. New run 49531049838 is pending and had no jobs yet when checked.
- Next: propagate Boost dependency/include directories to the test target, review narrowing conversions, rerun both CI jobs, then add solver-enabled encode/decode integration tests and 5/10/30-second block benchmarks.


## 2026-12-15 — CMake dependency fix and solver-enabled integration test (CI pending)

Source changes:
- CMake now exports the Boost include directory as a PUBLIC include directory of powerfile_core. This is required because the public solver.hpp header includes Boost.Multiprecision and dependent targets must inherit that include path.
- Added a 2 MiB encode/decode integration fixture whose integer value is 3^40 + 5. The encoder runs with the time-bounded solver enabled (2 seconds/block), reports the block result, and the decoded file is compared byte-for-byte with the source.
- Replaced unsigned declarations receiving Boost msb() results with size_t at the three MSVC C4267 warning sites.

Commits: d7cb5c08e680bd437c96082aaa0af1cf92829cb2 (CMake), 4906f073366c99da78e1c691fdfcc4465d735558 (integration test), fa67159452e17748bfb7c57041503e7ffd936484 (size type fix).

CI run 49531817063 targets source commit fa67159452e17748bfb7c57041503e7ffd936484. Linux and Windows jobs were queued/pending when checked. Therefore the Boost include fix, warning cleanup and new integration test are **not yet verified** on CI. No pass is claimed. Solver 5/10/30-second performance, memory use, GUI manual testing and installer testing remain outstanding.
