# Atlas VI · Build and verification

[PR #213](https://github.com/smeagol44/MKMSZ-Decomp/pull/213) starts at
`3ac6807` (v0.7.2). [Iteration guide](../../engineering/iteration.md) ·
[CI evidence rules](../../engineering/ci.md) · [Release procedure](../../releases.md).

The largest local saving comes from keeping the build directory and building
just the prerequisites of a registered test. A clean checkout reached the
player test in 8.69 s including configuration. A timestamp change to its
implementation took 3.03 s through the test. Repeating the command took
0.31 s and ran the test again. Full validation remains a separate step.

On the first repeat PR build, Linux GCC compilation took 40 s against
164 s on the previous campaign. Total job time fell from 439 to 269 s.
Across all six native jobs, **elapsed workflow time fell only from 470 to
449 s**. Windows was last, and on the cold run runners started as much as
159 s apart. Budget for queues, graphics tests and packaging even after
a good cache hit.

## Local measurements

Single wall-clock samples on a shared x86-64 Linux host, GCC 14.2,
CMake 3.31.6, Ninja 1.13.2, Python 3.12 and four build workers. Timings
vary with concurrent work and downloads. Core uses Release, `AZ_APP=OFF`
and `BYWARD_LIFT=ON`. Desktop enables the app. The initial desktop control
at `4f6ed8a` only differs from main in Python test scheduling.

| Operation | Control | Atlas VI |
|---|---:|---:|
| Core, initial build after configure | 123.31 s | 125.08 s |
| Core, clean rebuild retaining compiler and parsed-unit caches | — | 22.06 and 58.31 s |
| Core, explicit configure then incremental build with no source edit | 2.14 + 1.64 s | 2.19 + 0.15 s |
| Commands after that configure | 35 including 7 compilations | 0 |
| Desktop configure, initial download vs verified archive reuse | 37.03 s | 21.01 s |
| Desktop compile, first tree vs populated local cache after clean | 139.54 s | 41.73 s |
| Desktop incremental build with unchanged inputs | — | 0.32 s |
| Period tool setup, first download vs revalidated local archives | 16.41 s | 0.26 s |

The cold Atlas sample at `111ed4a` used an empty cache (0/106 hits).
The original core build spent 37.52 s generating recovered C and 78.83 s
compiling one 14,382,623-byte unit. The index started at 116.87 s. With
a separate owner for the index, it started at 0.58 s and `stage.c` at
39.45 s in the first Atlas build (`782954d`). That build still took
125.54 s. The long single compilation limits cold builds. A clean rebuild
with the same build path hit 105/105 cacheable calls and compiled the large
object in 0.71 s. A second trial at `111ed4a` hit 105/105 again, but
the lifter alone took 54.78 s of 58.31 s under load. An incremental
build avoids that step entirely when the inputs have stayed the same.
The local desktop clean rebuild at `111ed4a` hit 315/318
cacheable calls. Another 250 calls were uncacheable. The desktop host
gained DBus, audio and software Vulkan support between samples, so these
are workflow measurements across configurations. The first desktop build
in the new tree took 132.88 s even with the downloads present.

To reproduce, use a disposable clean checkout, the [Ninja commands and
cache environment](../../engineering/iteration.md) and initially empty
local cache directories. Time configuration separately from compilation.
Do this for one configuration at a time. Use a separate tree for the
focused trial so no previously built target can hide a dependency.

```sh
ccache -z
time cmake --build "$b" --parallel 4
ccache -s
ccache -z
time cmake --build "$b" --clean-first --parallel 4
ccache -s
time cmake -S absolute-zero -B "$b"
time cmake --build "$b" --parallel 4
time ctest --test-dir "$b" -C Release --parallel 4 --no-tests=error --output-on-failure
```

Use `.ninja_log` for individual command times. For the player trial,
time `cmake --build "$b" --parallel 4 --target check-player` from a
fresh core configuration without compiler caching, then repeat after
`touch absolute-zero/practice/player.c` in the disposable checkout, then
repeat unchanged. This exercises recompilation and linking without changing
behavior. Other warm checks included the lift fixture (0.73 s), bridge
(0.19 s) and desktop version (0.23 s).

## Actions measurements

Seconds from the first to the last timestamp in each runner log,
including post steps. The native span runs from the first job to the
last finish, including staggered starts but excluding time before any
runner started. A warm run means a second revision with caches available.
Each job still configures and builds a fresh tree. Hit counts divide by
cacheable compiler calls only.

| Job | Atlas V PR | Atlas VI first | Atlas VI repeat | Repeat hits |
|---|---:|---:|---:|---:|
| Byward standalone | 104 | 138 | 86 | 187/387 |
| GCC contract | 439 | 438 | 269 | 389/592 |
| Clang contract | 425 | 458 | 312 | 318/524 |
| Windows ClangCL | 470 | 450 | 435 | downloads only |
| Linux AppImage | 234 | 251 | 272 | 318/518 |
| Steam Runtime | 432 | 394 | 387 | 317/519 |
| Native span | 470 | 597 | 449 | |
| Archipelago multiworlds (separate workflow) | 279 | 328 | 303 | 248/448 |

Native logs · [Atlas V](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51893583255)
· [782954d](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51906091823)
· [111ed4a](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51907250551).
Archipelago · [Atlas V](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51893583245)
· [782954d](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51906091822)
· [111ed4a](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51907250535).

The GCC build step took 164 / 167 / 40 s, Clang 191 / 213 / 62 s.
CTest for GCC took 68.42 / 53.27 / 50.07 s, Clang 63.45 / 51.32 /
49.86 s and Windows 79.45 / 52.07 / 51.83 s. The older Linux package
and multiworld jobs were slower than the Atlas V samples despite hits.
For additional context, [v0.7.2](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51897396350)
took 549 s for Steam and 472 s for Windows in the release workflow.
Release and ordinary PR jobs have different inputs and runner contention.

| Verify log | Toolchain | Matching | Other | First job through result |
|---|---:|---:|---:|---:|
| [Main](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51896084462) | 96 | included in other | 178 | about 206 |
| [4f6ed8a](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51905595918) | 146 | 142 | 106 | 158 |
| [782954d](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51906091832) | 87 | 118 | 96 | — |
| [111ed4a](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51907250541) | 155 | 138 | 68 | 290 |

The longest unit shard improved from 178 to 118–155 s at the cost of an
extra runner. At `111ed4a` toolchain started 130 s after the first job.
The five console measurements were fresh on that revision. Its workflow
and digest implementation changed, so no report reuse saving is credited.

## Design and acceptance

- The projectors still validate inputs on configure. Only changed outputs
  replace their headers. Ninja stages generated C and keeps the consumer's
  timestamp if its bytes agree. A manifest covers changes to the input
  list, including removals. Interpreter-only builds have a separate stub.
  The recovered unit, optimization flags, arithmetic and link interfaces
  stay intact. Reconfiguring after a commit still refreshes version metadata.
- Existing CMake registration helpers create opt-in `check-<name>` targets.
  They build prerequisites and run CTest by exact name. New registrations
  still enter unfiltered CTest automatically. CI runs four tests at once
  with the long shell test first. Its timeout and all exit criteria remain.
  The Python split discovers the suite once per runner and routes unknown
  packages and import errors to the residual shard.
- [Cache scope and invalidation](../../engineering/ci.md#build-inputs-and-test-scheduling)
  separate pinned downloads, preprocessed compiler inputs and report
  provenance. Only media-free jobs can populate Actions caches. No private
  tree, game image, data extraction, trace, AST, executable package or
  test result goes in the compiler and download stores. Linux uses the
  pinned ccache tool only at build time. Visual Studio keeps ClangCL.
  Pulls of both pinned Steam images overlap host lifting and SDK compilation.
- Five console reports have an explicit checkout without the two native
  directories. `--isolated` fails if either exists. All other tracked
  non-Markdown paths, modes and blob IDs, the job, toolchain and isolation
  mode contribute to the key. Fresh measurements retain the input audit.
  Exact hits still need verified provenance and file hashes and the three
  platform parts still undergo the join. Revert to full checkout and
  hashing before giving a report an engine or application dependency.
- The release workflow rehearses shared cache changes. It pins the candidate,
  measures console reports afresh, restores no compiler objects, rechecks
  downloads and assembles the actual tested packages. Upload skips further
  compression of an already compressed distribution. The workflow retains
  the owner-only manual publication gates. The [PR checks](https://github.com/smeagol44/MKMSZ-Decomp/pull/213/checks)
  and PR description carry final revision and rehearsal results.

## Verification record

- Compared the original and revised generated C, lift report, index and
  projected headers byte for byte. An unchanged fixture rule reran the
  generator without recompiling. A synthetic input change in a disposable
  fixture rebuilt it and restoration reproduced the original bytes. A
  deliberately corrupted tool archive was fetched again in 4.51 s.
  The extracted compiler and assembler hashes matched the clean setup.
- Compared 35 desktop CTest registrations, commands and criteria across
  trees, normalizing build paths and scheduling cost. Core passed 23/23.
  Early desktop runs skipped the scene check until software Vulkan was
  available. The installed build at `111ed4a` passed content, identity and
  audio checks. All 35 desktop tests passed in 55.85 s with Mesa offscreen.
  The two native checkpoints passed the independent engine, compiler,
  window, replay, packaging, Steam and Archipelago jobs. This host did
  not provide a working X11 window or physical device tests.
- Local `make test` at the third checkpoint discovered 639 in 452.01 s,
  with 633 passes and six skips. Four skipped cases passed separately
  with NumPy and MinGW available. The host cannot execute the i386 frame
  probe directly and the historical patch test requires the old source
  layout. CI ran 85 toolchain, 158 matching and 396 other cases with seven
  skips in other, including the WebAssembly tool prerequisite. The 13
  focused CI tests passed. The tracker and Verify jobs passed.
- Exercised full and reduced report checkouts of `782954d`. Native
  readiness and platform JSON matched byte for byte. The local platform
  report was partial on both trees, including unavailable 32-bit execution
  and a failed WebAssembly link. Use the passing CI parts and join for
  acceptance. A tie in the dependency report's last displayed hub varied
  across processes. Fixing `PYTHONHASHSEED=0` in that job made the two
  reports identical. Synthetic Git changes confirmed that native-only
  changes preserve the isolated digest and console changes invalidate it.
  A full checkout rejected isolated mode.
- Local private headless checks used the installed development build from
  `782954d` with the focused target changes. Solo `f33831c0`, duel
  `6d82f43a`, Temple `b1087c80` and campaign `7dc16d36` passed. Campaign
  ran 37,376 ticks with zero mismatches or unproven calls. No private
  artifacts were shared. No PS1 disc comparison was run. Matching remains
  2,374 functions and 784,972 / 811,908 bytes. No gameplay, diagnostic, SOUL or individual
  test implementation changes.

## Integration with Sentinel and the private build

At `5e0add0` all 35 development targets ran exactly one test apiece.
Unfiltered desktop CTest passed 35/35 in 53.60 s. In a disposable combined
checkout with [Sentinel I](https://github.com/smeagol44/MKMSZ-Decomp/pull/212)
at `37074a0`, CTest kept all 35 and discovered `byward_diagnostics` via
ordinary registration. All 36 passed in 53.59 s. No Sentinel edits are
in this PR. Both trees produced the same five isolated digests. Editing
a console table invalidated all five. A modified report summary and a
mismatched job each failed validation. A local audited native-readiness
run took 96.21 s. Checking its stamped result took 0.09 s, excluding
fingerprinting, setup and transfer.

The [native workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51908474466)
at that checkpoint spanned 459 s. AppImage took 213 s and
[multiworlds](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51908474482)
271 s. This illustrates the variability of both jobs. The installed
Linux checks and all four private headless digests agreed with the
previous checkpoint. A damaged copy of the pinned libyaml download
was replaced and verified on a fresh configure. Adding an old-dated rule
to the synthetic lift fixture and then removing it each retriggered
generation. An unchanged third run only ran the test.

### Period compiler

Private builds exposed a serial path through the same C compiler and ELF
linker used in the parallel digest test. The Makefile now passes its
existing `JOBS` setting (four by default) to the ordered worker pool in
`native.compile_all`. Only independent units and then independent functions
run concurrently. Their results, addresses and vector checks remain in
manifest order. The assembly, mixed and external recipes still run in
sequence. The SDK pass still compiles and links all the C again before
the report comparison. `JOBS=1` reproduces the serial path. Direct CLI
calls remain serial unless given a positive `--jobs`.

Tested in two clean private worktrees at `5e0add0`, with only the proposed
Makefile and build tool changes in the parallel checkout. After `make setup`
and [the pinned SDK checkout](../../targets.md), run
`time make n64-check ROM="$ROM" ULTRA="$ULTRA"` in each tree. For a
repeat on Atlas VI set `JOBS=1` for the control and `JOBS=4` for the trial.
Use separate storage for each run and retain the control report.

- From completion of `asm.z64` to completion of `mixed.z64`, the serial
  path took 403.91 s and the parallel path took 149.33 s (63% less).
  These are file timestamp intervals on the same host. Runs overlapped
  each other and part of the toolchain unit suite, so expect variation.
- Full four-worker `n64-check` took 259.27 s, including census, dashboard,
  label vectors, three byte-identical USA Rev. 0 images and identical
  mixed and external SDK function reports. Both reports also matched
  the serial mixed report byte for byte. Running `verify_growth.py`
  against that separate report gave zero changed matching bytes.
- All 14 build-target and toolchain pipeline cases passed, including
  relocation and the digest comparison for every match. An explicit
  zero worker count failed before reading any media. No compiler output
  or console data is cached between these two private worktrees.

## Next measurements

Collect several paired samples after merge, especially Windows compilation,
runner start delays, AppImage dependency setup and real-server setup.
Check cache eviction and per-profile hit rates before increasing storage.
Keep the original generator and flags while evaluating Windows compiler
caching separately. Splitting the lifted translation unit would need its
own linkage, code generation and private execution comparison. Retain the
full window, pacing, replay and package procedures on every relevant PR.
