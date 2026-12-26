# Sentinel I · Diagnostics and reliability

Working branch `sentinel/diagnostics` from merged `3ac6807` (v0.7.2).
Read AGENTS.md, docs/architecture.md, SOUL V and Atlas V. Keep private cartridges, local banks, user profiles, captures and failure artifacts outside Git. One PR for Mark. No release or merge.

[PR #212](https://github.com/smeagol44/MKMSZ-Decomp/pull/212) · [Report](sentinel1.md) · [Commands](../../../absolute-zero/README.md#failure-diagnostics-and-private-reproduction)

- Through `aeea9d4` the native implementation is complete. A victim entering `80055364` with primary 30 missing on kind 2 or 5 now calls recovered `800572C4` first. Valid slots still run normally. Story uses the probe's new `tale` option.
- Old action implementation reproduced 12 stops and the original Jax report replayed all 386 attempts into the same error. All 22 scenes now pass with host stacks on and off. Local 36/36 native tests, cold migration, private traces, both strict lifts, assembly, lockstep, roster sweeps, controlled and fatal reporting, overflow and installed Vulkan replays passed. Tracker behavior evidence only.
- Resume by fetching this branch, reading the report and checking the latest PR jobs and review comments. Final package results belong in the PR. Verify artifact digests before testing the two AppImages and checking the Windows archive. Share only the clean development packages. Physical device and live player follow-up remain outside CI. No merge or release.
