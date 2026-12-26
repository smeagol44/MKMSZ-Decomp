# Architecture and source ownership

This repository holds the N64 matching implementation, a game engine, the PC
application on top of it, PS1 research and host experiments. They have separate
inputs and evidence standards. Start with the [target selector](targets.md) for builds and the
[documentation index](README.md) for reports.

## The three parts

| | [Byward Engine](../byward/README.md) | [Absolute Zero](../absolute-zero/README.md) | Historical decompilation |
|---|---|---|---|
| Where | `byward/` | `absolute-zero/` | `src/`, `asm/`, `config/`, the `Makefile`, `tools/`, `tests/`, `experiments/`, `ps1/` |
| Owns | Execution, clock, rendering, sound driver, devices, files, the lifter | What MKMSZ is to the engine, the application, menus, settings, saves, packages, practice modes, placement rules | The original's matching sources, what is known about them and the proof |
| Knows MKMSZ | no | yes | yes |
| Result | libraries and a generator | `absolute-zero` | a byte-identical ROM |
| Is right when | it does the same as the console code, for any game | the recorded routes and paired runs agree with the original instructions | every byte matches |

Dependencies go in one direction:

```
absolute-zero ──> byward
      │              ▲
      │ rules        │ reads as input
      ▼              │
  byward/lift <── src/n64, config
```

- `absolute-zero/` uses `byward/` through `<byward/...>` headers and its CMake
  functions. It reads the matching sources only to generate code in the build
  tree: the lifter for the game, two projections for practice and the sound check.
- `byward/` includes nothing from outside. The lifter takes the matching tree
  and the game's rules as arguments.
- The console build knows neither. Its tools and tests may look at the native
  parts to measure them, such as `tools/temple_execution.py` for the tracker. The
  host fixtures in `tests/host/components` compile unmodified matching units
  and need no engine.

[tools/boundaries.py](../tools/boundaries.py) checks these rules. It also looks
for the game's name, function names and addresses in the engine's code. It runs
in `make test`, and CI builds a copy of `byward/` alone.

### What the game tells the engine

Everything specific to MKMSZ reaches Byward through one of these:

| What | Where it is written |
|---|---|
| Memory map, stops, services, host state | `mkmsz_host` and `Hosted` in [stage.c](../absolute-zero/game/stage.c) and [guest.h](../absolute-zero/game/guest.h) |
| Typed C in place of guest routines | [bridge.c](../absolute-zero/game/bridge.c) |
| Overlay file IDs, thread switches, pauses, unset words, frame layouts | [absolute-zero/lift](../absolute-zero/lift/README.md) |
| Sound bank location, message format | [sound.c](../absolute-zero/game/sound.c) |
| 30 Hz, actions and their bindings | [session.h](../absolute-zero/app/session.h), [controls.c](../absolute-zero/app/controls.c) |
| Draw queue as quads in space, scenery beyond the console's screen | [queue.c](../absolute-zero/game/queue.c), [scenery.c](../absolute-zero/game/scenery.c), [visual.c](../absolute-zero/game/visual.c), [stage_draw.cpp](../absolute-zero/app/stage_draw.cpp) |
| Rhythm of the Rumble Pak | [pulse.c](../absolute-zero/game/pulse.c) |
| Options | the table in [settings.c](../absolute-zero/app/settings.c) |
| Modules beside the stock game | [extension.h](../absolute-zero/game/extension.h): an image, guarded patches, hooks and run state |
| Randomizer | [randomizer/](../absolute-zero/randomizer/), its choices in [choices.c](../absolute-zero/randomizer/choices.c) |
| Characters | [soul/](../absolute-zero/soul/): what a definition may say in this game, how a package becomes its tables, and how moves run. The packages themselves are read by `byward/soul`. See [SOUL](soul.md). |

### Memory ownership

[Prometheus IV](campaigns/prometheus/prometheus4.md) separates instruction
identity, data storage and native state. Use the smallest representation
that can be shared with every reader.

| Reader | Storage and lifetime |
|---|---|
| Instruction fetch, services and overlays | Byward keeps the original addresses in an 8 MiB core. Absolute Zero supplies the bank and hooks. Only code inside this core can be hooked. |
| Interpreted and recovered code sharing data | Use big-endian accessors and 32-bit references. [Regions](../byward/include/byward/regions.h) add data beyond the core with stable guest bases and separately allocated backing. Views expire on resize. Removal ends the identity. |
| SOUL, Randomizer and the game | A loadout owns the compiled templates. Each stage owns an independent writable copy and the original file fixups. [Pool policy](../absolute-zero/game/pools.c) belongs to the game. Imported player and independent fighter sessions can replenish empty actor and controller lists once each. Original-pool playback keeps the stock limits. |
| Native code alone | Stage state owns SOUL notes, texture leases and pool bookkeeping. Use value fields for reversible state. Keep pointers to runtime services and compiled templates out of persistent data. |

A layout change must be outside a speculative comparison. Full local test
snapshots include the core, hooks, live regions and host state. Suspended
native call stacks require reconstruction from the entry. User replays
store inputs and logical checks. Save, clip and network formats never
acquire an allocator layout. See [the private controls](../absolute-zero/README.md#memory-and-allocation-checks).

### Fighter ownership

[Gemini I](campaigns/gemini/gemini1.md) adds two combatants to the existing
game extension. [Match](../absolute-zero/soul/fighters.h) describes the
loaded pair. Each live stage has its own `Fighters` with two controller and
actor bindings, generations, command history, action notes and child process
owners. A move number means something only in its owner's compiled cast.
The victim can execute the attacker's reaction on its own controller.
[Dispatch](../absolute-zero/randomizer/run.c) resolves that distinction
before entering [the move runtime](../absolute-zero/soul/act.c).

The encounter owns progression. Allegiance still uses the game's player
and enemy classes. A new body pair gets a fresh stage and its own sound
bank. A quick reset can reuse the compiled pair.

### Local play

[Gemini II](campaigns/gemini/gemini2.md) puts two human players in the
same stage. A device belongs to a local input slot. A slot supplies a
logical pad. The fighter receiving that pad owns its own actions.
The encounter still determines whom those actions can target.

- [Byward](../byward/include/byward/devices.h) associates each local
  player with a gamepad instance or keyboard and routes timed edges to
  its clock. [Shell](../absolute-zero/app/shell.c) owns assignments,
  sharing, binding conflicts, focus and menu policy.
- [Play](../absolute-zero/app/play.c) latches both streams on one tick,
  runs one simulation and records logical masks. Playback reconstructs
  from the starting rules, fighter identities, edits and input history.
  Only the live session needs devices.
- [Arena](../absolute-zero/game/arena.h) owns layouts, match rules, scoring,
  drops and belts. [Environment](../absolute-zero/game/environment.h) advances
  a mechanism against both bodies and returns contacts without changing lives.
  [Fighters](../absolute-zero/soul/fighters.c) installs stage contact rows,
  runs the resident terrain and reaction paths, and applies both outcomes.
  [Queue](../absolute-zero/game/queue.c) assembles the original models from
  disposable installed stage samples and projects the same simulation poses.
  See [arena recovery](campaigns/gemini/arenas.md) for replay boundaries and
  single-player assumptions. Campaign saves remain outside the match.

See [fighter ownership](soul-instances.md#gemini-ii) for the command and
targeting boundaries that matter to cooperative play.

### Remaining coupling

Known, accepted and worth removing only for a reason:

- **One game shaped the engine.** The [known limits](../byward/README.md#known-limits)
  list what it takes for granted, such as the scheduler's four routines and the
  driver's voice counts.
- **The layout tools build the engine's sources.** `absolute-zero/lift/derive`
  compiles `byward/execution` with instrumentation, and `byward/audio` because the
  game's machine asks a sequencer whether a sound still plays. The method would fit another
  game, but the generator's starting state, its thread area and the
  routes are this game's. Split it when a second game needs it.
- **Practice reads game data its own way.** `practice/` decodes the banks on host
  structs, and `game/visual.c` reuses its scenery decoder. It predates the machine
  and stays as a separate regression.
- **Checks look inside.** `lockstep`, `lift_compare`, `campaign_paths` and the
  layout tools use the machine of a stage directly, through `stage_machine` and
  `guest.h`. [Play](../absolute-zero/app/play.c) also reads lift statistics
  and applies the current Training rules through the stage extension at
  setup and edit boundaries.

### Where later work goes

None of this exists yet. The boundaries were drawn so that it has a place.

| Aim | Place and starting point |
|---|---|
| Native archives and asset replacement | Reading and caching archives is the engine's. Which texture, model or sound a key means is the game's. `Canvas::load` already takes a key for each picture. A replacement must not change what the guest reads, so apply it where a snapshot becomes a picture or a sound. |
| More graphics, audio and input settings | One row in `settings.c` each. The effect belongs in `SceneLook`, `QueueLook`, `MixerLevels` or `Bindings`. |
| Randomization, SMRE characters | The game's. Placement in `rules/`, characters in `characters/`. They write guest memory between ticks or through a service, never from the renderer, and keep their own random numbers. |
| Character, move and stage editors | A second program beside `app/` that links `game` and `byward_desktop` |
| Local cooperative play | Reuse the two input streams, bindings, replay and pair tracking. Separate team and target from player slot. Resolve shared triggers, camera volumes, checkpoints, deaths and progress in the campaign. |
| Rollback networking | Needs a machine that can be copied. With the interpreter alone, `Registers`, RAM and `Hosted` are the whole state. With native code, thread stacks are not in it. Either rebuild them from their records at a tick boundary, which exact layouts bring closer, or resimulate from a checkpoint. |
| RetroAchievements | The core preserves console offsets in big-endian order. Extra data has a separate lifetime. Read it between ticks. Their N64 memory map and byte order have to be checked, and there is no client code. |
| Another Midway title | [byward/README.md](../byward/README.md#another-title) |

## Find a function

Look up the scope and start in [the manifest](../config/functions.tsv).
The end is exclusive. The `unit` column selects the compiler input by its
unique filename stem. For example, this finds the resident vector length
helper and its Delta VI caller without guessing a directory.

```sh
awk -F '\t' '$7=="global" && $1=="80037944"' config/functions.tsv
git ls-files 'src/n64/*/vector_root.c'
git grep -n vector_root -- tools/delta6_oracles.py
```

In Python use `source_tree.source(unit, root)`. It indexes each checkout
separately, including earlier flat revisions. Reject ambiguous names even
across banks. Use the manifest scope for linking and the [semantic
ledger](semantics.md) for evidence. A folder is a navigation aid. It
cannot establish a signature, a field meaning or an original symbol.

## Directory ownership

| Location | Responsibility |
|---|---|
| [Resident](../src/n64/resident/) | Global units grouped by their main subject. Follow existing neighbors in actors, AI, audio, combat, inventory, math, platform, rendering, resources, runtime, save, UI and world. `audio/wess` holds the sound driver, one file per linked IDO unit. `libultra` holds the Nintendo library routines kept as local C, one file per routine, in the folders of the public library. Use `mixed` for established cross-domain units. A new unit starts in `unclassified` until its subject is known. |
| [Overlays](../src/n64/overlays/) | One stage per bank. For example, `overlay_fire` lives under `fire/`. A common VMA gives no reason to combine stage implementations. |
| [Multiple scopes](../src/n64/multi_scope/) | Five inherited translation units with several linker scopes. Preserve each row's bank and review all peers before splitting. |
| [Include](../src/n64/include/) | Unique, flat N64 header names. Use quoted basename includes. Keep private declarations local and introduce shared layouts only with producer and consumer evidence. |
| [Assembly](../asm/) and [configuration](../config/) | Startup and context assembly, layout, symbols, compiler exceptions, accepted digests, semantic evidence and migrations. Keep generated listings and all media outside Git. |
| [Tools](../tools/) and [probes](../tools/traces/README.md) | Build and audit entry points remain at the tool root. Run domain probes through `python3 tools/run_trace.py NAME`. Keep their imports inert and use package-qualified helper imports. |
| [Tests](../tests/) and [experiments](../experiments/) | Put discoverable regressions under matching, toolchain, host, research or reporting. Keep BizHawk fixtures separate. Isolate campaign-specific trials and synthetic host fixtures in experiments. |
| [PS1](../ps1/) | Private media validation, EXE assembly, sector re-encoding, scoped correspondences and [headless analysis](../ps1/ghidra/README.md). Preserve the independent `make ps1-test` suite. |
| [Byward Engine](../byward/README.md) | Everything a recovered game needs from a PC. Nothing about this game. |
| [Absolute Zero](../absolute-zero/README.md) | The application, and what MKMSZ is to the engine. Generated code goes to the build tree. Keep SDL and GPU code outside the N64 build. |
| [Documentation](README.md) and [tracker](../tracker/README.md) | Current guidance at the documentation root, reusable engineering and research notes in their own folders, reports under `campaigns/<series>/`. Keep report stems unique for evidence links. Follow the [tracker contract](tracker.md). |

## Add or move an N64 unit

1. Establish the bank and interval first. For a new file, use
   `source_tree.destination` for placement and `create_unit` in writers
   so subsequent reads see the new source. Work packages place a new
   resident unit in `unclassified/`. Move it to an established family
   once supported. Keep a pure path move separate from source edits.
2. Keep the stem when moving a file. Check profile exceptions, quoted
   includes, linker symbols, test and host fixtures, evidence references
   and register tables. The coverage report takes its groups from the
   folders. For directory changes use a fresh reader process. Do not assume flat globs enumerate N64 code.
3. Consider grouping only with a common purpose, compatible profiles and
   reviewed declarations. Check ordering, local symbols, relocations,
   scheduled instructions, BSS, switch vectors and callers. Preserve
   isolation for units with conflicting declarations or coupled storage.
   Use [whole-unit trials](engineering/unit-trials.md) for every peer.
4. Record a reviewed key transition per affected scope and start in
   [unit migrations](../config/unit-migrations.tsv). It pins the prior key,
   new key and accepted machine-code digest. The validator supports one
   forward transition per identity. A second regrouping needs a separate
   design for replaying older reports. Keep [symbol renames](semantics.md)
   independent. A directory move alone needs neither ledger.
5. Run `python3 tools/source_tree.py`, the semantic and tracker checks,
   `make test` and the [engineering audit](engineering.md). For migration
   work compare the normalized compiler, layout and work-package inputs
   as well as the [parsed definitions](../tools/semantic_diff.py). Use
   [separate clean builds](targets.md) and retain the earlier report
   outside both worktrees for `PREVIOUS`.

## Platform direction

The N64 chain owns the matching measurement. Keep host code and device
headers out of its compilation. The [Delta VI](campaigns/delta/delta6.md) and
[Delta VII](campaigns/delta/delta7.md) fixtures exercise bounded contracts and
unmodified production units on the host. Native engineering is an active
workstream ([current direction](current-approach.md#revision-22-december-2026)):
[Aurora I](campaigns/aurora/aurora1.md) established the CMake shell,
now [Absolute Zero](../absolute-zero/README.md) on [Byward](../byward/README.md). [Aurora II](campaigns/aurora/aurora2.md)
adds a private-media player route. [Aurora III](campaigns/aurora/aurora3.md)
retains that route and adds an encounter. Night Signal, solo and duel share
the 30 Hz clock and input queue. Each session runs one simulation.

[Aurora V](campaigns/aurora/aurora5.md) extends the
[Temple engine](campaigns/aurora/aurora4.md) across all eight stage banks.
One session retains the address space across DMA and stage transitions.
The loaded file owns overlay PCs. Dispatch, comparisons and profiling use
that identity. The stage field can be transient during loading. Maintain
the same rule for calls originating inside lifted C. Run the texture-group
initializer because it also starts gameplay processes. Keep the save codec
in the game and host file operations in the application.

[Aurora VI](campaigns/aurora/aurora6.md) made the picture independent of
the console's screen. Everything it adds reads the state that a step left
behind and changes nothing in it: `queue.c` hands over quads in space,
`scenery.c` finds what the game left out beyond 320 pixels, and `pulse.c`
keeps a rhythm that the machine never sees. Keep it so. A picture option
that writes guest memory or takes part in a decision breaks every replay.

[Aurora VII](campaigns/aurora/aurora7.md) replaces the bitmaps of letters on
the same way: `letters.c` recognizes them in the queue by slot and content, and
the engine's `lettering.cpp` draws outlines in their place. Menus are drawn with
`style.h` from the materials of `decor.c`. What of them belongs to the game comes
from the player's private installation. [Atlas V](campaigns/atlas/atlas5.md)
keeps cartridge layout and install policy in `absolute-zero/app/resources.c`.
The game and the donor readers consume verified memory views with stock
offsets. The engine has no dependency on this game-specific archive.
The Archipelago editor owns a separate player draft. Only the host's
generated slot data determines the rules of a live multiworld.

[Sentinel I](campaigns/sentinel/sentinel1.md) keeps failure reporting on
this same boundary. Byward owns bounded file rotation, report publication
and native fatal handlers. The application observes the mapped input at
the simulation boundary, copies numeric state and checks guest offsets
without raising machine traps. Only the main thread prepares snapshots.
A fatal handler freezes the last complete one. Report generation cannot
consume randomness, advance simulation, change a save or fetch resources.

[Instant replay](campaigns/sentinel/sentinel2.md) observes the same normalized
pad and commits only completed gameplay ticks. Absolute Zero owns the
versioned entry, multiworld event journal, 450-tick check ring, gallery and
viewer. Reconstruction starts at the entry and steps the input prefix
without displaying it. It gets a private save service, separate SOUL and
Randomizer state and no network client. Byward can connect an offline mixer
to the device without losing its cursor. Format 1 clips use simulation 1 for original pool
semantics and simulation 2 for new imported-player sessions. Test both
contracts independently of the wire format.

[Atlas II](campaigns/atlas/atlas2.md) puts the application in front:
menus, splash, options and pause live in `absolute-zero/app` and only start, hold
and end a game session. They never write guest memory. Runs with
`--rom`, `--replay` or `--verify` do not pass through them.

The stage owns the original scheduler and an explicit
list of host services. Resolve guest addresses through bounded big-endian
accessors. Give each projected function a typed adapter with explicit
writeback. Check the active overlay before interpreting an address as
stage-specific code. Any extension must preserve the independent reference
trace and the same live input path. Keep recording and replay data out of
live decisions. Start the audio timeline at the first simulation step. Native WESS receives copies of message fields, never guest
pointers. Sound constructors consume live random state even with no output.
Only the fixed regression policy isolates sound randomness. Preserve the
game's draw order down to nodes within a bucket. The renderer consumes a
read-only view of the sampled quads and atlas, interpolating without
advancing a process.
The stock stage uses three wait ticks per step. Retain the one-tick
practice sessions separately for regression.

In a duel each fighter's process and the match itself run on coroutines of
one thread. A wait returns to the dispatcher. Replacement restarts only the
selected stack. The match yields one pose after the whole list has run. No
SDL type enters the practice library.

The session owns the authenticated banks, their palette references and
the Temple geometry. Each fighter holds another palette reference until
its stack has stopped. Close both stacks before unlinking actors and
controllers. Cut interpolation on round changes. The presentation thread
owns both texture caches and submits the scene through SDL_GPU. Keep
placement rules and character validation free of platform tables and
game resources.

[Delta VIII](campaigns/delta/delta8.md) measures compile, link and verified
readiness for every unit and ranks the shared blockers. Its host profile
lives in a temporary copy and never changes production files.
[Delta IX](campaigns/delta/delta9.md) measures the dependency core per
function and classifies each blocker as reverse engineering, portability or
a measurement artifact; host profile v2 adds generated prototypes to the same
temporary copy. [Delta X](campaigns/delta/delta10.md) measures each host ABI
with the layout assertions left in force, adds host profile v3 (declarations
that keep each caller's conversions), a compatibility layer in
[experiments/delta10](../experiments/delta10/README.md) and generated record
accessors for hosts whose records differ. The layer is isolated; whether the
native runtime adopts or replaces it, service by service, is the owner's
decision.
Introduce shared code only with a second proven consumer, explicit widths,
byte order and ownership. Keep game addresses and platform services at
the boundary. Keep the root Makefile as a dispatcher and run concurrent
jobs in separate worktrees. Keep long-lived Ghidra projects outside
`build/`.

### Native layout policy

Keep all target ABI assertions unconditional. Each 32-bit host ABI that
[Delta X](campaigns/delta/delta10.md#1-host-abis) measured with o32 record
sizes, offsets and alignment compiles every unit with them: Linux x86 needs
`-malign-double`, Windows x86 needs MinGW with `-mno-ms-bitfields`. For
64-bit hosts Delta X proposes, for the owner's decision, reading target memory
through the generated accessors and a 32-bit target address rather than the
original structs or a host pointer. A host fixture must report
the original rejection before it may run a separately labeled experiment
with opaque types. Restrict that include path to a reviewed, layout-free
leaf. The [inventory selection test](../tests/host/components/run.py) gives
the leaf only forward declarations for actors. Field references and
sizeof on those types are impossible. The other tests see the original
headers. Never count this variant as an unmodified-header pass. Any
production header split or assertion move needs separate matching review.

The [player projection](../absolute-zero/practice/project.py) is a separate host
implementation path. It selects matching source bodies, adapts target
operations explicitly and binds named fields to private host types.
Do not reinterpret target memory as those structs. Retain the original
source and headers unchanged. Report dynamic entries separately from
unmodified unit compilation and oracle-based unit verification. The
[stock comparison](../absolute-zero/tests/stock.py) checks behavior under
declared service assumptions.

## Evidence and input boundaries

Use a tuple of platform, media digest, resident or stage scope and address
for functions. For resources include package and local selector. Resolve
a reference only inside its owning image. The N64 overlay base is
802ECE30. The PS1 stages reuse 80130FF8. Even within PS1 the historical
[validation table](../ps1/task3/validation.tsv) uses 80133500 for both
Bridge and Fire with different N64 partners. A global address dictionary
would silently collapse them. Only eight stage IDs have the documented
translation in the [PS1 map](../ps1/README.md#runtime-layout-and-overlays).

Keep a pinned oracle panel, live candidate rankings and semantic signoff
as distinct records. [Task 3](../ps1/task3/README.md) provides scoped
leads. Validate boundaries, ABI, control flow, reads, writes, observed
calls and unusual cases on each machine. Matching effects under stubs
alone cannot transfer a struct or prove equivalence. The panel's 15
oracle rows remain the only seeds for that workflow. Never seed a
fresh ranking as if it were independently verified.

Media flow should be local and one-way. Authenticate the user's input,
identify platform and revision, validate ranges and compression, then
build disposable outputs under a revision-specific cache. Reuse the
[N64 layout checks](../tools/layout.py) and [PS1 input validation](../ps1/ghidra/psx_analysis.py).
Keep the original intact. A future PC importer must reject traversal,
truncation, case collisions and stale caches. Preserve separate global
and stage-local resource indices as documented in the
[canonical overlay research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/ROM-Overlay-and-Resource-Map.md).
Only version source, synthetic fixtures, schemas and reviewed evidence.
No extracted packages, disc sectors, compiled assets or project databases.

## Alternatives

| Option | Strength | Cost and reason for the decision |
|---|---|---|
| Branch or fork per platform | Independent release cadence and clean native toolchains | Low startup cost. Ongoing cherry-picks and divergent metadata make it harder to reproduce a paired experiment. Reject while the same reviewers maintain all evidence. |
| Move everything into a shared core with compile-time platform switches | A single apparent implementation of each system | High initial cost across 1,079 C units, include paths, compiler selectors, linker manifests and historical commands. Conditionalized layouts can silently change offsets. Reject until contracts are demonstrated. |
| Keep the console layouts, add separate platform workflows and extract shared components by evidence | Existing projects and commands keep working. Each domain can advance independently. | Low initial cost. Some tools and declarations remain duplicated. Future extraction needs two independent consumers, ownership and regression evidence. Recommended. |
| Run generated guest code under a host compatibility layer | Could preserve guest addresses and provide a differential reference before all algorithms are understood | Adds a dispatcher, service emulation, overlay lifetime and asset dependencies. Useful as a comparative experiment. A poor basis for assuming maintainable native source. Defer. |

## Native PC feasibility

A native target is plausible as a sequence of verified subsystem
replacements. There is insufficient evidence to estimate a full port.
The hard problems are observable game state at context changes, lifetime
of references into reused memory, and reconstructing device behavior.
Changing compiler flags cannot solve them. Matching percentage is a
poor effort estimate for these dependencies.

### Dependency map

| Work | Depends on | Evidence required before the next step |
|---|---|---|
| A. Host value and address model | Source audit and register inventory | Check signed arithmetic, narrow/wide conversion, endian loads and failed lookups on synthetic examples. |
| B. Media index and immutable buffers | A and per-revision digest checks | Reject out-of-range spans, invalid compression, wrong platform, namespace collisions and cache mismatch. |
| C. Overlay resolver and allocation lifetimes | A and B | Resolve two banks at the same guest address. Unload, reload and reject stale callbacks. Verify pool order and explicit failure cases. |
| D. Simulation clock, input and process transitions | A, context/interrupt contracts, then C for stage execution | Feed the same input log under different presentation rates. Compare update order, histories, waits and resumed state at every tick. |
| E. Graphics and sound | B for isolated decoders, C and D for game integration | Compare normalized draw commands and audio event/sample timing before pixels or device playback. |
| F. First end-to-end experiment | A through E, independent approval and available stock observations | Repeat one bounded interaction with state and output checkpoints on both operating systems. Stop on unexplained divergence. |

A research spike for D can use a synthetic scheduler in parallel with
B. E can start with independent fixture formats. No implementation of
these proposed host components is included.

### Design choices to test later

**Memory and execution.** Keep guest addresses as fixed-width values.
Translate checked spans through a resolver that knows bank and lifetime.
Compare a contiguous guest-memory image, easier to trace, with typed
host-owned objects plus handles, easier to maintain but harder to
correlate with aliasing. Start with the former in tests. A host pointer
cannot stand in for a guest word or be persisted to disk. Never
dereference a low guest address on the host. Represent a fault as
an observed outcome until the platform's behavior is known. Pool
capacity, actor identity and allocation order can affect game state.

[Context assembly](../asm/context.s) saves stack and saved registers.
Its restart path differs from a full restore. An explicit state machine
makes waits and replay visible. Fibers reduce manual transformation
but complicate stack lifetime, determinism and platform parity.
Use a deterministic simulated tick first. [Retrace input](../src/n64/resident/runtime/retrace_input.c)
has a 55/60 conversion and multiple reads. Preserve the sampling order
and wrap rules. Measure mode-specific cadence rather than deriving it
from monitor refresh. Queue timestamped input changes, latch them on
the correct tick, and test reconnect, simultaneous buttons, analog
thresholds, pause and lost focus. Distinguish controller identity from
device enumeration.

**Rendering.** [Draw nodes](../src/n64/include/draw_queue.h) contain four vertices,
texture and palette references and combine state. Capture sort order,
clipping, coordinates, alpha and palette choice before translating to
any API. Preserve command and buffer lifetimes, including resource reuse.
A deterministic software reference is valuable for small golden scenes.
A modern GPU backend should be compared against it for blend order,
fixed-point rounding, transparency seams and upscale policy. The PS1
command format and texture addressing require separate evidence.

**Audio.** Separate the sequence clock, queue ordering, voice state,
sample decoding and the output device. The [N64 boot and DMA evidence](campaigns/omega/02/omega2-audio-boot.md)
describes asynchronous buffers. A synchronous host file read inside
the audio callback can change timing. Test synthetic event logs and
offline PCM with different buffer sizes, underruns, voice exhaustion
and a device rate change. Do not make the audio callback the game clock.
A device library supplies transport. It cannot supply the missing
synthesizer or determine the correct mix.

| Technology option | Potential benefit | Risk or comparison to run |
|---|---|---|
| SDL3 [GPU](https://wiki.libsdl.org/SDL3/CategoryGPU), [gamepad](https://wiki.libsdl.org/SDL3/CategoryGamepad) and [audio streams](https://wiki.libsdl.org/SDL3/SDL_OpenAudioDeviceStream) | A single family of host interfaces for both operating systems | Check shader variants, mapping overrides, input latency and resampling. Keep APIs out of simulation. |
| [GLFW](https://www.glfw.org/docs/latest/) plus OpenGL or Vulkan and [miniaudio](https://miniaud.io/docs/manual/index.html) | Smaller window/input boundary and separate audio choice. OpenGL allows an early renderer experiment. Vulkan offers explicit resource control. | More integration and synchronization work. Compare driver variability, packaging, callback jitter and teardown. |
| Native graphics and audio backends per OS | Precise platform controls and device diagnostics | Two implementations, divergent behavior and a larger validation matrix. Require a measured deficiency before adopting. |

[Delta VII](campaigns/delta/delta7.md#2-technology-assessment) compared SDL3, Dear
ImGui, RmlUi, RT64, libultraship, N64ModernRuntime and RecompFrontend and
prototyped the shell core with SDL2 and Dear ImGui. It recommends SDL3 with a
renderer interface over SDL_GPU. No GPU backend was benchmarked.

**ABI and platform tests.** Target Linux x86-64 GCC and Clang, then
Windows x64 MSVC and clang-cl on the same original fixtures. Linux
LP64 and [Windows LLP64](https://learn.microsoft.com/en-us/windows/win32/winprog64/abstract-data-models)
differ on long. Use explicit-width serialized fields, unsigned operations
for defined wrap and byte-wise reads or aligned copies plus conversion.
Do not serialize host structs, bit-fields, paths or pointers. Test file
case, non-ASCII names, separator handling, binary mode and atomic save
replacement. Track floating-point contraction, rounding and evaluation
order with edge fixtures. Run ASan and UBSan where supported on the
future host layer. Include malformed input and forced allocation failure.
Use deterministic traces as the primary gate, then a tolerant presentation
comparison where device behavior varies. The current GCC probe does
not execute console code, exercise MSVC or certify any native target.

## Review and migration order

1. **Now, in parallel.** Review the [P0 and P1 issues](engineering.md#prioritized-debt-and-work-order).
   Keep unrelated matching work moving with seeded caller evidence,
   exact linked bytes, unchanged prior function reports and all three
   comparisons. Refresh PS1 hypotheses in isolated projects. Track
   compiler constraints at each addition.
2. **After these contracts are accepted.** Propose one bounded decoder
   fixture with explicit platform and byte order. Review an ABI repair
   separately. Agree an owner for each schema and one direction of
   dependency. Do not make console source import a host library.
3. **After cross-platform evidence.** Run the same independent oracle
   on both candidates. Extract only pure calculations with verified
   equal semantics. Keep different implementations if load timing,
   signedness, aliasing or resource lifetime differs.
4. **For wider native integration.** Use the [Temple comparison](campaigns/aurora/aurora4.md)
   and the A–F dependency map to choose the next comparison. A native milestone
   needs OS-specific validation, deterministic state evidence and a
   documented asset requirement. A successful compile alone is insufficient.

**Review outcome.** A second read-only review found a collision between
the replay and live panel outputs. The two paths now write separate
tables. They still share analysis scratch files, so parallel jobs need
isolated worktrees. The review also clarified the Python requirement,
the [baseline comparison](campaigns/omega/03/omega3-validation.md) and the limits of the
[signature and register checks](engineering.md). None of those checks
is sufficient to approve a cross-platform extraction.

**Challenge to the recommendation.** Keeping the legacy tree can make
new shared code hard to find. Use an ownership index and reconsider
moving a directory only when two workflows need the same module and
a migration can preserve history and command compatibility. Conversely,
a useful counterexample to premature sharing is the paired empty-list
store in [Task 11](../ps1/README.md#immediate-n64-evidence). The offsets
and intervening cleanup differ. If the proposed shared API needs a
platform flag to express different semantics, leave that behavior in
the target adapter. Revisit the single-repository decision if platform
release or distribution restrictions actually diverge.
