# Aurora I continuation

Resume `aurora/native-shell` from its published HEAD, PR #168. Base
`3496034`, [acceptance](../delta/delta7.md#5-aurora-i-acceptance-criteria).
Mark reviews. Do not merge. Keep all native code outside the N64 build.

* Intake `make n64-check` passed. All three stock images identical,
  2,254 matches and 722,116 / 811,908 bytes. Retain this baseline.
* CMake in `native/`, CTest. Linux GCC and Clang core trace a7755c63 at
  eight schedules, 128 latency cases. SDL3 settings, event queue and
  virtual controller checks. Offscreen SDL Vulkan works with lavapipe.
* [Windows x64 clang-cl, GCC and Clang on Linux](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50964197501)
  ran `native/tests/components.py` at cca2b68. Keep target assertions.
  Selection tested separately with opaque types after stock rejection.

Next: draw and measure the synthetic scene, ImGui overlay and platform
packages. Then portable placement and fighter contracts, verification,
tracker and report. Keep hardware latency separate. Keep report stems unique.

GPU checkpoint: SDL3 + ImGui Night Signal executed on Linux offscreen
Vulkan (lavapipe), both compilers, 30/60/120/144/240/unlimited caps and
clean replays. Trace a7755c63 throughout. See native/RUN.md. Check
installed artifacts, CI window logs and Steam Runtime before reporting.

[638b194](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50965468930):
both Linux X11/Vulkan windows and Windows D3D12 ran with GPU captures,
HUD on/off and matching digests. Bare Steam Runtime SDK executed CTest
but had no SDL_GPU backend. Recheck with a test-only Mesa/Xvfb stack.

Portable rules: CTest checks four AZP1 goldens. Optional comparison
(`native/rules/README.md`) passed on both Linux compilers against
MKMSZR 6c86468, both 85 and 92 checks. The catalog consumes only logical
IDs, masks and power flags. Delta VI and native rules share the original
SHA-256 helper. Clang core/rules ASan+UBSan passed (LSan unavailable).
The Ventus fighter/1 profile exercises Sigma II index and complete-row
checks. All four CTests pass on both Linux compilers. Delta VII 22/22.
Next: close platform evidence and delivery, report, tracker, handoff.

Launch and measure: native/README.md, RUN.md and native/tests/pacing.py.
CMake core preset passed. The installed app's six compact sweeps passed
frame/tick validation. CI now records percentiles and includes an explicit
Xvfb startup bound in Steam Runtime. Check all four jobs before closeout.

17f4f36: all four tests pass inside the SDK 3 container, but SDL_GPU
rejects its Mesa 20.3 lavapipe. Preserve this limitation. Re-test the
unchanged SDK 3 archive in the pinned Steam Runtime 4 graphics environment.
