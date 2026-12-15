

## CI refresh — run 49531977011 (2026-12-15)

- Linux: **PASS** — CMake Configure, Build and CTest all succeeded on workflow head fe2da5a242b5ef2e455641ae034b76e66172d85a (includes source tranche fa67159452e17748bfb7c57041503e7ffd936484).
- Windows: **IN PROGRESS** — checkout passed; Boost header installation was still running. Configure, build and CTest had not yet started. No Windows pass/fail conclusion is available.
- Run 49531817063 was cancelled before configure/build/test completed and is not a validation result.
- The release remains a development build. Do not start performance benchmarking as a release-quality claim until Windows CI completes; 5/10/30-second solver benchmarks, GUI manual validation and installer/install-uninstall checks are still outstanding.
