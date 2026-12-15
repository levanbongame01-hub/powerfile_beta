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
- [x] Windows build job added to CI; result pending.

## Verified

- [x] Linux CMake configure/build passed in GitHub Actions on commit d8ee8a6d31e6da90d920ae25cf544cf89ba600e3.
- [x] CTest format suite passed: 1/1 test, including 8 round-trip fixtures plus header, padding, truncated-header and overwrite-protection checks.
- [ ] Windows/MSVC build of GUI and CLI.
- [ ] Windows CTest run.
- [ ] Manual Windows GUI tests (open/save dialogs, progress bars, cancellation, Unicode paths, large files).
- [ ] Compile and validate Inno Setup installer on Windows.
- [ ] Install/uninstall test on a clean Windows machine.
- [ ] Sign installer and publish checksums.

## Known limitations

- General minimum-k solver is not implemented. For blocks larger than UINT32_MAX, exact binary decomposition guarantees reconstruction but does not guarantee minimum term count.
- Format v1 has no embedded cryptographic checksum. The encoder performs byte-for-byte read-back verification before publishing; an independently modified archive cannot be authenticated against its original source without an external reference.
- The Windows GUI source and installer recipe are not yet verified by a completed Windows CI run.
- No production installer is currently available. Do not distribute this development build as a finished release.
