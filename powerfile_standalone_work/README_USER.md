# PowerFile 0.5.0 — exact round-trip core + Windows GUI preview

## What is implemented in this development build

- A native Windows window application (PowerFile.exe) with source-file selection.
- Separate progress bars for decomposition/encoding and merge/restoration.
- The restore workflow requires the user to choose the output path with Save As.
- A CLI (powerfile.exe) remains available for automation and tests.
- Format v1 uses the exact 32-byte PWFL header specified in SPEC.md.
- Files are processed as 2 MiB blocks using exact Boost.Multiprecision integers.
- The decoder validates header fields, block count, separators, term records, block range and zero-padding bits.
- Both encode and decode write to a temporary file and publish only after validation. Existing destination files are not overwritten.
- Before publishing an encoded archive, the program independently decodes the temporary archive and compares every restored byte with the source file.

## Important algorithm limitation

For values up to UINT32_MAX, the encoder writes one exact term. For larger blocks, this development version uses an exact binary decomposition. This guarantees an exact sum and supports exact restoration, but it does not prove or guarantee the minimum number of terms k. Do not interpret the result as optimally compressed. The general OPTIMAL_PROVEN solver is not implemented yet.

## Supported input and format

- Current implementation accepts ordinary byte-aligned files.
- Each block is 2^24 bits (2 MiB).
- Integer conversion is MSB-first.
- Header fields and 64-bit term records are Big-endian.
- Format v1 is the 32-byte PWFL header defined in SPEC.md.
- The format currently has no cryptographic checksum field. The encoder performs a full byte-for-byte read-back check before publishing its archive; a separately altered archive can only be validated structurally and mathematically unless compared with its original source.

## Use the Windows GUI

1. Open PowerFile.exe.
2. For PHÂN RÃ / MÃ HÓA, choose the source file, then choose a new .pwf destination.
3. For HỢP NHẤT / KHÔI PHỤC, choose the .pwf file, then choose the original file's output name and folder in Save As.
4. Watch the corresponding progress bar. A block is counted only after it has been processed and written/validated.
5. If you cancel, the operation stops at a safe block boundary and the unfinished temporary file is removed.

The application refuses to overwrite an existing destination. Choose a new name. Cancelling Save As means no decode operation is started.

## CLI (developer/automation)

```powershell
.\powerfile.exe encode .\source.bin .\archive.pwf
.\powerfile.exe decode .\archive.pwf .\restored.bin
```

The destination path must not already exist. The CLI prints block progress to the console.

## Build from source (developer only)

Requires C++17, CMake 3.20+, Boost.Multiprecision headers and (for the Windows GUI) the Windows SDK/MSVC toolchain.

```powershell
.\scripts\build-windows.ps1 -BoostRoot C:\Libraries\boost
```

If Inno Setup's ISCC.exe is available, the script also creates PowerFile_Setup_0.5.0_x64.exe. Otherwise it creates the GUI/CLI payload only.

## Verification status

The repository includes CMake/CTest round-trip tests for empty files, zero data, short files, exact 2 MiB blocks, multi-block input, deterministic random input, invalid padding, truncated headers and destination overwrite protection. CI build/test status is reported separately in TEST_REPORT.md and GitHub Actions. A successful test run is not a claim of production readiness or optimal compression.
