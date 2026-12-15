

## CI diagnosis update — run 49532486304 (2026-12-15)

- Workflow head: `d650e17a3025d2e7969797e9d449f8f663af69df`, containing the latest source tranche at `fa67159452e17748bfb7c57041503e7ffd936484` plus documentation updates.
- Linux job: **PASS** — Configure, Build and CTest succeeded.
- Windows job: **FAIL at CTest**. Boost headers installed successfully; CMake configure succeeded; the core library, CLI, Win32 GUI (`PowerFile.exe`) and `powerfile_format_tests.exe` all compiled successfully. This confirms the prior missing-Boost-include build failure is fixed for this run.
- Windows CTest then crashed immediately: `powerfile_format_tests ... ***Exception: SegFault 0.01 sec`. The test log does not include a stack trace or identify the exact statement. Do not infer a root cause yet.
- The test source executes two direct `optimize_block` solver checks before creating its temporary directory and running format fixtures. This makes those early solver checks an initial isolation target, but it is **not yet proven** which check or code path crashes on Windows.
- Next debugging step: add flushed stage markers or split the test executable into independently runnable solver/format/integration tests, rerun Windows CTest, and obtain a precise failing stage/stack trace. Do not suppress or skip the test to obtain a green CI result.
- Solver benchmarks at 5/10/30 seconds, manual GUI testing, and installer/install-uninstall testing remain outstanding. No Beta release is claimed.
