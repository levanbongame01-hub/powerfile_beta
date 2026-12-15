

## CI result update — run 49532486304 (2026-12-15)

- Linux: **PASS** — Configure, Build and CTest succeeded.
- Windows: **PARTIAL** — Boost installation and CMake configure succeeded; core, CLI, Win32 GUI (`PowerFile.exe`) and test executable all compiled. The earlier Boost include-path build failure is resolved in this run.
- Windows CTest: **FAIL** — `powerfile_format_tests` terminated with Segmentation Fault after 0.01 seconds. The CI log contains no stack trace, so the exact crashing statement/root cause is not yet established. The two direct solver checks run first in the test source are the first isolation target, not a confirmed cause.
- Required next action: isolate the failing test stage and capture a Windows diagnostic; do not disable or bypass the test. Solver benchmarks, manual GUI validation and installer/install-uninstall checks remain pending.
- Release status remains development-only; Windows CI is not green and Beta is not complete.
