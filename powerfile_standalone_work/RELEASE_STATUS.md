# Release status — PowerFile Standalone Edition 0.4.0 packaging prototype

- [x] Separate end-user runtime payload from developer toolchain.
- [x] Configure static MSVC runtime (`/MT`) for Windows builds.
- [x] Treat Boost.Multiprecision as header-only build dependency; no Boost DLL required at runtime.
- [x] Add Windows build script, round-trip smoke-test script, and Inno Setup installer recipe.
- [ ] Produce Windows `powerfile.exe` using MSVC on a Windows build host.
- [ ] Run Windows round-trip, malformed-input, empty-file, multi-block, and partial-block tests.
- [ ] Compile and validate `PowerFile_Setup.exe` on Windows.
- [ ] Sign installer and publish checksums.

This source archive is not yet a runnable Windows standalone release. Do not install or distribute an installer until the unchecked Windows build/test steps pass.
