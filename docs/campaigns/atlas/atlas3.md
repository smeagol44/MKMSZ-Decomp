# Atlas III: engine separation

Byward Engine is now a part of its own. It builds
and passes its tests without the rest of the repository, and it knows nothing
about Mortal Kombat Mythologies: Sub-Zero. Absolute Zero is the application on
top of it. The matching sources know neither. Gameplay, menus, saves, packages
and every recorded result are those of `5c42a8c`, the main branch it started
from.

[Architecture](../../architecture.md#the-three-parts) explains who owns what,
how the parts talk, what coupling remains and where later work goes.
[byward/README.md](../../../byward/README.md) is the engine's manual.

## What changed

**One direction.** `native/` held the engine, the game and a layer of prototypes
from each campaign side by side, and all of them included each other. Now
`absolute-zero/` uses `byward/`, and nothing goes back. A new check,
[tools/boundaries.py](../../../tools/boundaries.py), fails on a wrong include, a
game's name, function or address in the engine, or a native name in the console
build. CI also builds `byward/` from a copy outside the repository.

**The machine is generic.** The interpreter, thread switches and lifter had
MKMSZ's addresses, boot memory and services compiled in. A `Machine` now gets a
`MachineHost`: a memory map, the places where a step ends, services in place of
hardware, and the lifted module. What MKMSZ needs is in
[game/](../../../absolute-zero/game/). Its state embeds the machine, so nothing
is looked up at run time that was a direct access before.

**One lifter, two sets of rules.** The generator's rules for MKMSZ moved from its
code and folder into [absolute-zero/lift](../../../absolute-zero/lift/README.md).
The engine tests the generator on a small matching tree of its own.

**Consolidation.** These did the same job twice, or a job that is gone:

| Before | Now |
|---|---|
| Two fighters on two OS threads with a pair of semaphores each (`app/stacks.c`) for `--duel` | [Coroutines](../../../byward/include/byward/coroutine.h) on the fibers that already run the game's threads. One thread, same output |
| A renderer that included every mode's scene, and a scene that knew the GPU | The engine draws a `Canvas`. Each mode has one `*_draw.cpp` that fills it from a snapshot |
| Clock, input and beacon demo in one `simulation.c` | The [clock](../../../byward/include/byward/clock.h) is the engine's, [Night Signal](../../../absolute-zero/app/night_signal.h) a mode of the application |
| Clock, last frame and capture handling in each mode | One [Session](../../../absolute-zero/app/session.h) |
| Arithmetic of the sound driver projected from matching C into the application at build time | [numerics.c](../../../byward/audio/numerics.c) in the engine, compared bit for bit with the projected matching C by a test |
| Six CMake projects that found each other's targets | One for the engine, one for the application |
| Host contracts of matching units in the application's tests | [tests/host/components](../../../tests/host/components/run.py), since they concern the matching sources |
| Campaign names (Aurora) in options, variables, targets and the workflow | Names of the thing itself |

**Kept on purpose.** `--solo`, `--duel` and Night Signal are small, are
regressions with recorded results and need no image or a fraction of one. The
character format `aurora-character/1` is a data format. Historical reports keep
their text and commands. Only their links were led to the new places.

## Where everything went

| Before | Now |
|---|---|
| `native/temple/{machine,lift,context}` , `native/core/fiber` | `byward/execution/`, headers in `byward/include/byward/` |
| `native/core/simulation` | `byward/simulation/clock.c` and `absolute-zero/app/night_signal.c` |
| `native/audio/wess_*`, `vadpcm.c` | `byward/audio/` |
| `native/app/music` | `byward/audio/mixer.c` |
| `native/app/sdl_gpu` | `byward/render/renderer.cpp` |
| `native/app/platform` | `byward/platform/{devices,pacing,files}.c` |
| `native/lift/lift.py` | `byward/lift/lift.py` |
| `native/lift/*.tsv`, `assembly/`, `derive/` | `absolute-zero/lift/` |
| rest of `native/temple/` | `absolute-zero/game/` |
| `native/player/`, `engine.c` | `absolute-zero/practice/`, `player.c` |
| rest of `native/app/`, `rules/`, `characters/`, `package/`, `assets/` | the same name in `absolute-zero/` |
| `native/tests/components.py`, `audio.c`, `opaque/` | `tests/host/components/` |
| rest of `native/tests/` | `absolute-zero/tests/`, and those of the engine in `byward/tests/` |
| `cmake -S native -B build/aurora` | `cmake -S absolute-zero -B build/absolute-zero/local` |
| programs in subfolders (`build/x/temple/campaign_trace`) | all in the build folder itself |
| `AURORA_LIFT`, `AURORA_LIFT_SOURCE`, `AURORA_SYSTEM_SDL` (CMake) | `BYWARD_LIFT`, `BYWARD_LIFT_SOURCE`, `BYWARD_SYSTEM_SDL` |
| `AURORA_APP` | `AZ_APP` |
| `AURORA_LIFT`, `_EXCLUDE`, `_VERIFY`, `_UNPROVEN`, `AURORA_THREADS` (environment) | the same with `BYWARD_` |
| `.github/workflows/aurora.yml` | `.github/workflows/native.yml` |

An old option or variable stops the configuration or the run with its new
name. A comparison that silently ignored `AURORA_LIFT=off` would have proved
nothing.

## Verification

The baseline is `5c42a8c`, built and run on the same machine before anything
moved. Private runs used the owner's image, read-only. Nothing from them is in
Git.

| Check | Result |
|---|---|
| CTest: engine alone, whole application, application without SDL and lifting | 6 of 6, 23 of 23, 16 of 16 pass |
| 17 private receipts: `--campaign`, `--temple`, `--duel`, `--solo` with `--verify`, `campaign_trace` in three forms, `campaign_paths`, `stage_trace`, `stage_paths`, `temple_live`, `encounter_test`, `lift_compare` in three forms, `lockstep` on two routes | every byte of output as before |
| Pictures through the GPU path: 12 menu screens, 60 of the campaign, 30 of Temple, 35 of the seven other stages in live play, 39 of practice and Night Signal, most of them between two ticks | identical files |
| `paired.py`: 97 routes on two complete machines, original instructions against native code | 97 of 97 match, 315,337 steps, no recovered function interpreted |
| Interpreted instructions on the campaign and on Temple ([record](../../../tracker/records/campaign-execution.json)) | 0 and 0, every other count as before |
| `derive.py --check 7`, old and new tool on the same state | the same 1,925 lines, and on both the known rare gap in `gameplay_hud` that this state happens to reach |
| Sound bank, decoder and loop states (`wess_render --verify`) | 0 failures |
| Stock comparison of practice: 931 poses, 8,214 strikes | all agree |
| Host contracts of matching units, with GCC, Clang and ClangCL | pass |
| `make test` | pass |
| `make verify`, `make verify-sdk` | three ROMs, each identical to the original. `src/`, `asm/` and `config/` have no change |
| Packages in CI: Linux AppImage, Steam Deck AppImage, Windows x64 | built, started, window and menu tour checked, contents as listed |

Two faults of the old layout came out on the way. `derive.py --check` could not
start in an empty work folder, since it asked for snapshots without the program
that takes them. The measurement for the tracker trusted that one call bound both
the bridge and the lifter. Its control run failed when they became two, as it
should, and now removes both.

## Limits

* As in Atlas II the window ran on software Vulkan here and on what CI runners
  offer. No GPU, gamepad, sound device or Steam Deck was used for this change.
* The engine has had one game. What it takes for granted because of that is in
  its [known limits](../../../byward/README.md#known-limits), and what still
  ties the parts together in [Remaining coupling](../../architecture.md#remaining-coupling).
* Archives, asset replacement, editors, cooperative play, rollback and
  achievements have a [place](../../architecture.md#where-later-work-goes), not an
  implementation.
* Branches that predate this one need their `native/` paths mapped with the table
  above. Git follows most files as renames.
