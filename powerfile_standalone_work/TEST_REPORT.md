

## CI status refresh — run 49531977011 (2026-12-15)

- Workflow head commit: fe2da5a242b5ef2e455641ae034b76e66172d85a. This run includes the latest source tranche from fa67159452e17748bfb7c57041503e7ffd936484 plus documentation-only status commits.
- Linux job: **PASS** — Configure, Build and Test steps all completed successfully.
- Windows job: **IN PROGRESS** at the latest check. Checkout passed; the job was still installing Boost headers. Configure, build and CTest had not started. Do not claim Windows pass or fail yet.
- Earlier run 49531817063 was cancelled during Linux Configure / Windows Boost installation; it provides no validation result.
- Therefore the latest CI confirms Linux for the updated source, while the Windows Boost include propagation and solver-enabled integration test remain unverified on Windows until the Windows job completes.
- Solver 5/10/30-second benchmarks, GUI manual tests and installer tests remain outstanding.
