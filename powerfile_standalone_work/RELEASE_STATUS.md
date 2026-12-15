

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
