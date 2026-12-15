# PowerFile Standalone Edition (packaging prototype)

## For end users

The intended Windows release is a self-contained `PowerFile_Setup.exe` or a portable ZIP containing `powerfile.exe` and documentation. End users will **not** need Visual Studio, CMake, Git, vcpkg, Python, or Boost installed.

This source package is not itself a Windows installer. A Windows executable must be built and tested on Windows (or by a Windows CI runner) before a Setup.exe can be published.

## What this prototype does

- Reads files and processes 2^24-bit blocks.
- Uses exact Boost.Multiprecision integer arithmetic for accepted values and decoding.
- Provides encode/decode commands and a binary exact fallback.
- Includes experimental search flags documented below.

## Important algorithm limits

This is still an alpha, not the completed LAG solver. The search prototype is restricted to small inputs (up to 4096 bits); a full 2^24-bit block uses the exact binary fallback. The fallback preserves data exactly but does not minimize the number of terms. The current search does not implement exhaustive P-P, general beam/backtracking, a complete k>=3 solver, proof ledger, or full resumable checkpoints. Do not interpret a successful round trip as proof of optimal compression.

## Search-time options

- Default initial window: **5 seconds per block**.
- Change it with `--initial-window N` or the equivalent `--search-window-seconds N`.
- Example: `powerfile encode input.bin output.pwf --search-window-seconds 30` uses a 30-second initial window.
- This initial window is an assessment/progress interval, not a hard timeout. With the default `--max-search-seconds 0`, the implemented search stages are not stopped just because the initial window elapsed.
- Optional `--max-search-seconds N` is a separate total-search cap. Leave it at 0 (default) to avoid imposing that cap.
- Ctrl+C requests a controlled stop; the current alpha then uses the exact binary fallback for the active block.

The current candidate engine is incomplete: it does not guarantee a compact k for every block. If its implemented search stages finish without a witness, the exact binary fallback preserves the data but does not prove minimum k.

## Command line

```text
powerfile encode <input-file> <encoded-file> [--threads N] [--initial-window N] [--search-window-seconds N] [--max-search-seconds N]
powerfile decode <encoded-file> <restored-file>
```

`--initial-window 5` is an initial assessment window, not a hard timeout. `--max-search-seconds 0` means no automatic time limit for the implemented search. A positive value sets the total search limit. Ctrl+C requests a controlled stop; the current alpha then uses the exact binary fallback for the active block.

## Verify round trip (Windows PowerShell)

```powershell
Set-Content -NoNewline -Encoding Byte .\sample.bin ([byte[]](0,1,2,3,127,128,254,255))
.\powerfile.exe encode .\sample.bin .\sample.pwf --threads 1 --max-search-seconds 1
.\powerfile.exe decode .\sample.pwf .\restored.bin
$h1 = (Get-FileHash .\sample.bin -Algorithm SHA256).Hash
$h2 = (Get-FileHash .\restored.bin -Algorithm SHA256).Hash
if ($h1 -ne $h2) { throw 'Round-trip verification FAILED' }
'Round-trip verification PASSED'
```

## Build (developer only)

Building from source requires a C++17 compiler, CMake 3.20+, and Boost headers. These are developer dependencies only; they are not end-user runtime dependencies. See `scripts/build-windows.ps1`.
