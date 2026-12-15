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
