# Release status — PowerFile 0.5.0 development build

## Implemented in source

- [x] Format v1 32-byte PWFL header and Big-endian fields.
- [x] Streaming 2 MiB block processing with checked 64-bit size calculations.
- [x] Exact Big Integer term verification and strict separator/padding validation.
- [x] Temporary output files; destination is not overwritten.
- [x] Encoder read-back verification: decode temporary archive and compare every restored byte with the source before publishing.
- [x] Native Win32 GUI source with source selection, Save As restoration, two progress bars, background worker and safe block-boundary cancellation.
- [x] CLI retained for automation.
- [x] CMake/CTest format tests and Linux CI workflow.
- [x] Initial anytime k-search module integrated into block encoding; default 5 seconds per block, configurable in Win32 GUI and CLI.
- [x] Exact Big Integer validation for every selected power; binary residual fallback preserves exact reconstruction when the search budget expires.
- [x] Solver reports `OPTIMAL_PROVEN` only for a verified one-term solution; other cases remain `BEST_FOUND`.
- [x] Windows build job added to CI; result pending.

## Verified

- [x] Linux CMake configure/build passed in GitHub Actions on commit d8ee8a6d31e6da90d920ae25cf544cf89ba600e3.
- [x] CTest format suite passed: 1/1 test, including 8 round-trip fixtures plus header, padding, truncated-header and overwrite-protection checks.
- [ ] Windows/MSVC build of GUI and CLI after the latest solver integration.
- [ ] Windows CTest run after the latest solver integration.
- [ ] Manual Windows GUI tests (open/save dialogs, progress bars, cancellation, Unicode paths, large files).
- [ ] Compile and validate Inno Setup installer on Windows.
- [ ] Install/uninstall test on a clean Windows machine.
- [ ] Sign installer and publish checksums.

## Known limitations

- The current time-bounded beam/LAG candidate search is an initial heuristic, not a complete global k-min solver. General k=2 and k>=3 optimality proofs are not implemented. If the time budget expires, exact binary residual decomposition guarantees reconstruction but does not guarantee minimum term count.
- Format v1 has no embedded cryptographic checksum. The encoder performs byte-for-byte read-back verification before publishing; an independently modified archive cannot be authenticated against its original source without an external reference.
- The Windows GUI source and installer recipe are not yet verified by a completed Windows CI run. The latest prior Windows CI compiled the GUI and CLI but its CTest process crashed; a decoder change now skips importing all-zero limbs, and this fix still needs CI confirmation.
- No production installer is currently available. Do not distribute this development build as a finished release.


## Latest CI diagnosis — 2026-12-15

- Linux CI passed for solver-integrated source (run 49530327881).
- Windows CMake configure passed and core, CLI and Win32 GUI compiled; PowerFile.exe was produced.
- Windows overall build failed at the test target because Boost include paths were not propagated to powerfile_format_tests (missing boost/multiprecision/cpp_int.hpp). Windows CTest did not run.
- MSVC reported C4267 size_t-to-unsigned warnings in solver.cpp.
- This is not a verified Windows release build yet. GUI manual tests, installer, install/uninstall, and real-world solver benchmarks remain outstanding.
- Next engineering task: fix CMake test dependency propagation and review narrowing conversions, then rerun CI.


## Latest engineering tranche — 2026-12-15 (CI pending)

- **Implemented:** Boost include directory is now PUBLIC on powerfile_core so dependent test targets inherit the header dependency used by solver.hpp.
- **Implemented:** Added solver-enabled 2 MiB encode/decode round-trip integration test using the exact integer 3^40 + 5 and a 2-second/block budget.
- **Implemented:** Changed Boost msb() result receivers to size_t at the three MSVC C4267 warning sites.
- **Not yet verified:** CI run 49531817063 (source commit fa67159452e17748bfb7c57041503e7ffd936484) was queued/pending when checked. Do not mark Windows build or CTest as passing until its completed logs confirm both.
- **Not yet verified:** New integration test, 5/10/30-second solver benchmarks, GUI manual tests and installer/install-uninstall checks.

Release remains a development build; no completed Beta release is claimed.
