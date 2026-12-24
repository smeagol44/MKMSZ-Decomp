# Operation Delta XII · Native framework evaluation

Absolute Zero renders with its own sprite and mesh renderer over SDL3 and
SDL_GPU, schedules recovered code on SDL threads, and supplies console
services through the Delta X compatibility layer. This campaign asks whether
existing N64 porting infrastructure should replace any of that. Delta VII
answered the question from documentation (§[7](delta7.md)). Delta XII
answers it by building each candidate from source and running the game's
own graphics output through the two renderers. The base is merged `main` at
`129359c` (Delta XI, [#177](https://github.com/smeagol44/MKMSZ-Decomp/pull/177)),
which includes Aurora III ([#174](https://github.com/smeagol44/MKMSZ-Decomp/pull/174)),
Delta X ([#175](https://github.com/smeagol44/MKMSZ-Decomp/pull/175)) and
Prism III ([#173](https://github.com/smeagol44/MKMSZ-Decomp/pull/173)).
No file under `src/`, `config/`, `asm/`, `native/` or `ps1/` changes, and no
function, byte, manifest row, layout or ROM build input changes. The
experiments live in [`experiments/delta12/`](../../../experiments/delta12/README.md).
Production integration and any architectural commitment are left to Aurora IV.

## Result

1. **The game's recovered display-list code produces a complete graphics
   task on a PC for a synthetic scene.** Nine matching units
   (`src/n64/resident/render/draw_start.c`, `draw_nodes.c`,
   `draw_buckets.c`, `display_lists.c`, `display_events.c` and four
   math units), passed through the repository's host-profile transformation
   and compiled for i386 with RDRAM mapped at `0x80000000`, build a 616-byte
   task that calls the ROM's two stock static lists. Walked in full it holds
   137 commands of 31 kinds: the opcodes the emitters write and the static
   lists contain (§1). GCC 13 and Clang 18 produce the same RDRAM bytes. It
   is not a real level, and it does not exercise every display-list
   behaviour of the game.
2. **The original F3DLX.Rej 1.21 microcode runs that task to completion.**
   Under the cxd4 RSP interpreter with paraLLEl-RDP it reaches its break,
   emits 106 RDP commands and one full sync. That framebuffer is the
   reference for everything below (§2). The harness refuses a reference
   that did not halt on a break, completed no full sync or left a partial
   RDP command, and a comparison only uses a reference made in the same run.
3. **RT64 is the strongest candidate in this test.** It identified the
   microcode itself as F3DEX with ReJ and LowP and drew all four objects in
   place. 62.6% of pixels are exact and 93.2% are within one level of 31 in
   every channel. Where both images cover a pixel, no channel differs by
   more than 6 levels; separately, 121 pixels (one edge column and one
   corner) differ in coverage. Averaged over 4×4 blocks, each object is
   within 0.1 to 0.64 levels. Those averages are consistent with dithering
   but do not establish the cause of each difference (§3).
4. **libultraship does not render the game's lists without a translation
   layer, and with one it misplaced the texture rectangle.** Fast3D expects
   64-bit host command words and host pointers. A 16-rewrite adapter got the
   three triangles right; the rectangle landed flipped over the shaded quad,
   leaving 4,363 pixels with the wrong coverage (§3).
5. **ultramodern builds but cannot be adopted as it stands.** It is
   GPL-3.0, its native mode is compiled out, and it defines 23 of the game's
   44 public libultra entries. Its thread model is the mechanism Aurora
   already uses (§4, §5).
6. **Vulkan is a tested workaround for the Windows Direct3D 12 failure;
   its root cause is unknown.** The reported duel failed on D3D12 three
   times out of three and ran on Vulkan three times out of three. Aurora
   gets D3D12 on Windows whenever the driver initializes, because SDL 3.4
   tries it before Vulkan and `native/app/sdl_gpu.cpp` names no driver, and
   it has no fallback after that. `SDL_GPU_DRIVER=vulkan` forces Vulkan in
   the current build without a code change. A probe tool tests each backend
   on a machine (§6).

| Technology | Recommendation | Main reason |
|---|---|---|
| RT64 | **Partial adoption, staged**: an optional N64-faithful backend, not a replacement for SDL_GPU | Closest to the original microcode on a synthetic frame; needs a real-scene check, a 32-bit RDRAM arena, the native emitters and an SDL2/SDL3 decision |
| cxd4 + paraLLEl-RDP | **Adopt as verification tooling only** | CC0 and MIT, runs the original microcode, gives a reference image any renderer can be measured against |
| libultraship | **Reject** as a foundation and as a renderer | Different command format, resource archive model, no Vulkan or D3D12 backend, and the worst result here |
| ultramodern / librecomp | **Reject now**; revisit only with an owner licence decision | GPL-3.0, recompilation-only data model, same thread mechanism Aurora has, partial coverage |
| SDL3 + SDL_GPU (existing) | **Keep**, add a driver policy | Vulkan passed the reported Linux and Windows runs; D3D12 failed the Windows duel for a reason not yet known, and Aurora cannot fall back |

## Reproduce

Commands, pins and licences are in the
[experiments README](../../../experiments/delta12/README.md). Media-free,
with GCC `-m32`:

```sh
python3 experiments/delta12/frame/build.py --out build/delta12/f0
python3 experiments/delta12/frame/census.py build/delta12/f0
PYTHONPATH=tools python3 -m unittest tests.host.test_delta12 -v
```

The renderer comparison needs the owner's clean image, read only, and the
three harnesses built against pinned checkouts:

```sh
python3 experiments/delta12/run.py --rom baserom.z64 --out build/delta12/run \
  --lle build/delta12/lle/lle_task --rt64 build/delta12/rt64/rt64_task \
  --lus build/delta12/lus/lus_task --lus-shaders build/delta12/lus/shaders
```

[`results.json`](../../../experiments/delta12/results.json) records the run
reported here: the 16 task words, the RDRAM SHA-256 (`cb8e8d9f…560e`), the
command census, framebuffer hashes, timings and every comparison number.

## 1. The frame

`frame/framegen.c` maps 8 MiB at `0x80000000` in an i386 process, so the
game's KSEG0 arithmetic yields usable addresses. `frame/build.py` compiles
the nine matching units through the host profile that the native readiness
tools use (the files under `src/` are not edited; the profile rewrites the
compiled text for the host) and links them against a script that places each game symbol at its address from
`config/symbols.ld`. It then calls the game's own functions:
`draw_begin_frame`, four node builders, `draw_emit_buckets`,
`display_submit_list` and `display_patch_graphics_task`, and appends the
`E9`/`B8` tail that `actor_update.c` writes. Vertices are swapped to console
order afterwards. With `--rom` the boot code, microcode, data and the code
segment (ROM `0x1000` to `0xB4FC0`) are copied in, so the two static lists
at `800A5E40` and `800A5F10` and the viewport at `800A5E30` are the
cartridge's own bytes.

The scene is synthetic: an untextured shaded quad, a CI8 quad, a CI4 quad
with a second palette and a 32×32 texture rectangle, each in its own draw
bucket. Textures and palettes are generated, not extracted.

| Measurement | Value |
|---|---|
| OSTask | type 1, boot `80098270`/`0xD0`, ucode `80099160`, data `800A9790`/`0x800`, stack `800C0380`, FIFO `800A6F60`–`800A7F60`, list `80291C20`/`0x268`, yield `800C1350`/`0xC00` |
| Commands, static lists included | 137, 31 kinds |
| Most frequent | `G_SETOTHERMODE_H` 28, `G_RDPPIPESYNC` 11, `G_MOVEWORD` 10, `G_SETOTHERMODE_L` 10, `G_SETTILE` 9 |
| Geometry | 3 `G_VTX`, 3 `G_TRI2`, 1 `G_TEXRECT` with `G_RDPHALF_1`/`_2`, 1 `G_FILLRECT` |
| Not present | `G_SETZIMG`: the game draws without a depth buffer |
| Without the ROM | 75 commands, 23 kinds; the static lists are replaced by `G_ENDDL` |

The 31 kinds equal the union of the opcode literals in the matching emitters
and the commands in the two static lists; `tests/host/test_delta12.py` checks that
equality on every run. The image does not cover the game's real sprite banks,
the camera or a full scene; it covers the command vocabulary.

## 2. The reference

`lle/lle_task.cpp` emulates `osSpTaskLoad`: it copies the task into DMEM at
`0xFC0` and the boot code into IMEM, starts the RSP at 0 and runs cxd4 until
break. Commands the microcode writes to the RDP FIFO are split by RDP length
and queued to paraLLEl-RDP, which aims to be bit-exact against Angrylion.
Three harness details matter for anyone repeating this: cxd4 expects DMEM and
IMEM to be one contiguous 8 KiB block, `InitiateRSP` leaves the RSP halted
with random RDP registers, and the yield poll must not time out.

| Measurement | Value |
|---|---|
| RSP | reached break, `sp_pc` in range, no yield |
| RDP commands | 106, one `G_RDPFULLSYNC` |
| Time per task, llvmpipe | 295 ms (CPU interpretation and CPU Vulkan) |
| Framebuffer SHA-256 | `6cba89ba…1193` |

This shows that the ROM's own microcode accepts and completes the list the
recovered C builds for this scene. `lle_task` exits with an error and writes
no framebuffer unless the RSP halted on a break, at least one full sync
completed and no partial RDP command remained; `run.py` checks the same
receipt, deletes every framebuffer an earlier run left, and compares only
against a reference produced by the same invocation. With `--rom` it refuses
any image whose SHA-256 is not the clean USA Rev. 0 digest in
`tools/layout.py` and records that digest in `results.json`.

## 3. RT64 and libultraship against the reference

Both harnesses load the same RDRAM image. RT64 gets the task through its
plugin-style interface (`loadUCodeGBI`, `processDisplayLists`) and writes
the frame back to RDRAM, as on a console. libultraship gets it through an
adapter (`lus/lus_task.cpp`) that rewrites each command into Fast3D's
64-bit host form, replaces RDRAM addresses with host pointers, converts
vertices and drops segment updates, because Fast3D only resolves an address
as segmented when bit 0 is set.

| Versus the reference, 320×240 | RT64 | libultraship |
|---|---|---|
| Exact pixels | 48,112 (62.6%) | 46,192 (60.1%) |
| Within 1/31 in every channel | 71,587 (93.2%) | 58,708 (76.4%) |
| Largest channel difference, pixels both cover | 6 | 31 |
| Coverage differences | 121 | 4,363 |
| Shaded quad, 4×4 block mean | 0.096 | 3.587 (overdrawn) |
| CI8 quad | 0.291 | 1.185 |
| CI4 quad, second palette | 0.402 | 0.390 |
| Texture rectangle | 0.640 | 15.85 (drawn in the wrong place) |
| Input changes needed | none | 16 address rewrites, 12 vertex conversions, 2 segment words dropped |
| First frame / mean, llvmpipe | 1.95 s / 13.5 ms | 45 ms / 16.1 ms |

RT64 was repeatable byte for byte across runs, and disabling its post-blend
noise changed nothing. Its colour differences (at most 6 of 31 levels where
both images cover a pixel) average out over 4×4 blocks, which is what a
different dither pattern would do, but the block means do not prove that
cause. The 121 coverage differences are one column at the left edge of the
shaded quad and a corner of the CI4 quad; their cause was not isolated.
The first frame includes its shader compilation. libultraship's rectangle
error was not isolated further: it may be in Fast3D's `G_TEXRECT` handling
for F3DEX or in the adapter, and either way it is work the RT64 path does
not need. The timings are CPU rendering in a container and say nothing about
GPU performance.

RT64 identified the microcode independently of our fingerprint work: the
XXH3 hashes of the text and data in RDRAM match its `F3DLX_1_21_REJ` entry,
which upstream still marks as needing confirmation. This frame is
supporting evidence for that entry on the command kinds it contains, not a
confirmation of every behaviour of the microcode.

## 4. Runtime services

[`sdk_coverage.tsv`](../../../experiments/delta12/sdk_coverage.tsv) lists
the game's 44 public libultra entries (`config/sdk.tsv` and
`config/sdk_external.tsv`) against what each runtime defines.

| Provider | Entries defined | Notes |
|---|---|---|
| ultramodern | 23 | threads, queues, timers, VI, controllers; no SP task, PI or Pfs entries |
| librecomp (`*_recomp` wrappers) | 42 | take recompiled MIPS register state, not C arguments; Pfs entries return `PFS_ERR_NOPACK` |
| libultraship | 18 | queues, time, VI and controller reads; no threads, SP tasks or Pfs |
| Delta X compatibility layer | 24 | includes the four SP task entries |

No candidate covers the controller pak entries for real. The SP task
entries, which a renderer handoff needs, are in the Delta X layer and in
librecomp's recompilation ABI only.

## 5. Builds and architecture

| | RT64 | libultraship | ultramodern |
|---|---|---|---|
| Built here | static library, GCC 13.3 | static library with SDL3, GCC 13.3 | GCC 13.3 in 8 s, Clang 18 in 10 s; 15 sources, about 2,100 lines |
| Licence | MIT; contrib parts carry their own | MIT; bundles LGPL-2.1 libtcc | **GPL-3.0** |
| Graphics backends | Vulkan, D3D12, Metal | OpenGL, D3D11, Metal | none (expects a renderer such as RT64) |
| Windowing | SDL2 (`find_package(SDL2 REQUIRED)`) | SDL3 | SDL2 in its users |
| Input it needs | N64 display lists in a 32-bit RDRAM arena | 64-bit host display lists and a resource archive for its shaders | recompiled code; native mode is `#if 0` |
| Ran here | yes, full comparison | yes, through the adapter | no runtime harness possible |

Fit with Absolute Zero:

* **RT64** consumes exactly what the game produces, so it can show the game
  as the console did, including effects the sprite renderer would have to
  reimplement. It owns its own device and swapchain (plume, not SDL_GPU),
  so selecting it means it presents the window; it cannot run behind
  SDL_GPU. It is built on SDL2 while Aurora ships SDL3, and two SDL major
  versions in one process need a deliberate answer (RT64's own window path,
  or a port). Its upstream is active and serves the N64: Recompiled projects.
* **libultraship** assumes a port that recompiles the game against its own
  `gbi.h` with 64-bit `Gfx` words. Our matching sources keep 32-bit words
  and layout assertions, so its renderer needs either source changes that
  break matching parity or a permanent adapter. It also brings a resource
  archive format, a libultra surface and a menu system that the evidence
  policy does not need.
* **ultramodern** runs one host thread per `OSThread` with semaphores, the
  same mechanism as Aurora's [stacks](../../../byward/execution/coroutine.c). Its data
  model is guest addresses into RDRAM for recompiled code; the native
  branch is disabled upstream. Linking it would make the native build
  GPL-3.0, which needs the owner's decision under AGENTS.md.

## 6. Direct3D 12 and Vulkan

The reported Windows results are: the duel failed on Direct3D 12 three times
out of three and ran on Vulkan three times out of three, the headless
receipts passed, and the solo mode ran on D3D12. Linux Vulkan also passed.
That establishes Vulkan as a tested workaround. It does not identify why the
duel fails on D3D12, and nothing here reproduces it: this campaign had no
Windows or Deck machine. What the code does show is why Aurora gets D3D12 at
all. SDL 3.4 orders its backends Metal, D3D12, Vulkan and takes the first
whose probe succeeds, unless `SDL_GPU_DRIVER` names one. Aurora calls
`SDL_CreateGPUDevice(SPIRV | DXBC, false, NULL)` and gives up if claiming the
window fails. So on Windows it gets D3D12 whenever the D3D12 probe passes,
even if presentation then fails or misrenders, and never tries Vulkan. That
explains the selection, not the failure.

RT64 handles the same problem in code: in automatic mode on Windows it falls
back to the other API when device creation fails, and it forces Vulkan for
D3D12 drivers known to misbehave (older AMD, RDNA3 with high-precision
colour, RDNA4, older NVIDIA). That list shows D3D12 driver problems are a
known class for N64 renderers; whether Aurora's failure is one of them, or a
defect in Aurora, is still open.

`experiments/delta12/gpu/gpu_probe.c` creates each backend in the SDL build
with Aurora's shader formats, claims a window and presents frames, and prints
which backend Aurora's default call would choose. On Linux with llvmpipe it
reports one backend, Vulkan, presenting 60 of 60 frames. It has not run on
Windows.

## 7. Recommendations for Aurora IV

These are recommendations for Aurora IV to weigh. Neither the driver policy
nor any RT64 work is approved for integration by this report.

1. **Add a GPU driver policy to `sdl_gpu.cpp`.** Prefer Vulkan on Windows
   when it initializes, fall back to D3D12, accept `--gpu vulkan|d3d12|auto`,
   and log the chosen backend in the failure report `native/RUN.md` asks for.
   Until then the owner can set `SDL_GPU_DRIVER=vulkan`. Further device
   testing, including `gpu_probe` on the Windows machine that failed and any
   Deck test, is deferred until a substantially playable build unless the
   owner chooses otherwise.
2. **Keep SDL_GPU and the sprite renderer as the default path.** Nothing
   here shows they are wrong, and they carry the Linux and Windows results
   reported so far. No physical Deck test has been confirmed.
3. **Stage RT64 as an optional backend, gated on evidence.** In order:
   (a) run the render emitters inside the native build into a 32-bit RDRAM
   arena (they ran here only as an i386 process; at 64 bits their stored
   addresses need translation, and Delta X records which units the 64-bit
   layout assertions reject);
   (b) repeat §3 privately on a real scene with the game's sprite banks and
   camera;
   (c) measure on the owner's GPUs under Vulkan and D3D12;
   (d) decide SDL2 against SDL3 for RT64's window and input;
   (e) audit the licences of the RT64 contrib code that would ship.
   Commit to it only if (b) and (c) hold.
4. **Use cxd4 and paraLLEl-RDP as an oracle.** Any renderer change can be
   measured against the original microcode with `run.py` and `fbdiff.py`,
   privately, as here.
5. **Do not adopt libultraship or ultramodern.** Reopen ultramodern only if
   the owner chooses a GPL-3.0 licence for the native build and its native
   mode becomes supported upstream.

## Verification

| Check | `main` 129359c | This branch |
|---|---|---|
| Frame generator | — | 616-byte task, 137 commands, 31 kinds with the ROM; 75 commands, 23 kinds without; RDRAM identical with GCC 13.3 and Clang 18.1 |
| `run.py` with the owner's image (SHA-256 `9c18254a…ffc6`, read only) | — | §2 and §3; `results.json`. Rerun after the reference checks were added: RDRAM and all three framebuffer hashes unchanged. A rerun with only `--rt64` into the same directory removed the old reference and compared nothing |
| `tests.host.test_delta12` | — | 17 passed, the frame generator included: census walk, comparison metrics, SDK scan, recorded results, the media-free task, and negative controls for a stale or missing reference, an incomplete reference receipt and a wrong ROM image |
| `tests.host` (all host suites) | pass | pass, 157 tests, 2 skipped as on `main` |
| Tracker validation and tests | pass | `tracker_data.py --check` and `tests.reporting.test_tracker` pass with the new row; the documentation link test passes |
| `progress_dashboard.py --check` | pass | pass, no metric change |
| `make test` | Delta XI receipt | the same 2 failures and 154 import errors as `main`, all from modules this host lacks (`unicorn`, `pyelftools`, `rabbitizer`, `rapidfuzz`); installing them needs the owner's approval. Media-free CI installs them |
| Three ROM builds (`make n64-check`) | Delta XI receipt | **not run**: no source, manifest, layout or build input changed, and the pinned toolchain is not installed here |

## Limitations

* One synthetic frame, built by host-profile-transformed emitters and the
  stock static lists. It covers the command vocabulary, not the game's
  scenes, sprite banks, camera, texture sizes, frame rate or every
  display-list behaviour.
* The emitters ran as an i386 process. A 64-bit native build was not tried.
* Linux x86-64 with Mesa llvmpipe only. No GPU, no Windows, no Metal and no
  D3D12 was exercised; every timing is CPU rendering.
* The reference is paraLLEl-RDP, not hardware. It targets Angrylion
  bit-exactness, which this campaign did not re-check.
* libultraship was run through an adapter written for this campaign. Its
  rectangle error was not attributed to Fast3D or to the adapter.
* ultramodern was compiled, not executed.

Tracker: one new behaviour evidence row, "Graphics task", linking this
report. No matching, portability, native readiness, platform foundations or
dependency-core metric changes.

## Provenance

Measured on 22 December 2026 with GCC 13.3.0, Clang 18.1.3, CMake 3.28,
Python 3.13, Mesa 25.2.8 (llvmpipe, LLVM 20.1) and Xvfb on Ubuntu 24.04 x86-64.
Revisions: RT64 `d9817c68`, libultraship `759b1340`, N64ModernRuntime
`e4342ae0`, cxd4 `2a4a3009`, parallel-rdp-standalone `388d70f5`, SDL 3.4.22.
The ROM was read locally and read-only. No ROM, RDRAM image, framebuffer,
picture, microcode, asset or external source is committed.
