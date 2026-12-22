# Aurora I continuation

Resume on `aurora/native-shell` from its published HEAD. Base `3496034`
has 2,254 exact functions and 722,116 / 811,908 matching bytes.
[Delta VII §5](../delta/delta7.md#5-aurora-i-acceptance-criteria) governs
acceptance. Mark reviews independently. Leave the PR unmerged.

Intake complete. No N64 source, build or media changes permitted here.
Use a separate native build, fixed 30 Hz and synthetic inputs only.
Next checkpoints in order of dependency:

1. Core replay and all 128 responsiveness cases pass on Linux GCC and
   Clang (ASan/UBSan with leak detection unavailable). Trace a7755c63.
   Run `cmake -S native -B build/clock`, build and run CTest there.
   SDL3 3.4.22 with lavapipe can claim an offscreen Vulkan window here.
2. Run SDL3, GPU, developer overlay, controls and preferences. Package for
   Linux, Deck and Windows. Separate execution from linking.
3. Extend component checks, portable placement and fighter contracts.
4. Verify preservation, refresh tracker and handoff, publish measured
   evidence and hardware checklist in the campaign report.

Keep this file short. Replace completed steps with commands and tested
revision pointers. Never infer physical display latency from a schedule.

Component checkpoint: `python3 native/tests/components.py gcc` and
`clang-19` pass on x64 Linux. Target assertions remain mandatory.
Inventory selection has an explicitly separate opaque-header experiment
only after verifying the stock rejection. Check CI for Windows execution.
[Windows x64 clang-cl, GCC and Clang on Linux](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50964197501)
executed all twelve fixtures at cca2b68. Tracker discovery needs unique
report stems. Use this filename, never just continuation.md.
