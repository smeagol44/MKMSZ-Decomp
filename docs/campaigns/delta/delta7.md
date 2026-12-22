# Operation Delta VII · Native engineering readiness

Component tests, a technology assessment and a roadmap. No playable game, no
native port and no start of one. No file under `src/`, no manifest row,
function, byte, layout or build input changes. The base is merged `main` at
`63692ca` (Atlas I, [#163](https://github.com/smeagol44/MKMSZ-Decomp/pull/163)).
Every result below is a bounded host experiment on Linux x86-64 and i386,
plus Windows x64 objects that were built and linked but not executed. None of
them is a percentage of a native port, and they must not be added together.

## Result

1. **Twelve more production units run on a host and match their recorded
   contracts.** The resident inventory (5 functions), the XP tier routine,
   inventory selection (2) and 16 fixed-point and 16.16 transform helpers
   from 10 math units were compiled as they are and compared with independent
   oracles. With Delta VI's five units, **17 units and 29 functions** are now
   behavior-verified at 64 bits and **18 units and 31 functions** at 32 bits,
   in every x86-64 and i386 configuration (§1).
2. **A "layout-only" unit can be correct and still unbuildable at 64 bits.**
   `inventory_selection.c` uses no `Actor` or `Controller` field. It passes all
   2,049 compared lines at 32 bits and is rejected at every 64-bit host only
   because it includes `actors.h`, whose size assertions describe the 32-bit
   target. This is the first measured case for the gated-assertion decision
   that Delta IV left open (§1.3).
3. **Three fixed-width traps were found in production code.** The packing
   helper `matrix_pack_fixed` converts floats to `int`, which is undefined in C
   outside ±2^15; UBSan reports it in the production unit, and x86 returns
   `0x80000000` where the target's result was not measured. The rotation
   product rounds each partial sum to binary32, so exact arithmetic gives a
   different Q12 result in 3 constructed rows; x87, FMA and GNU-mode
   contraction all reproduce exact arithmetic instead of binary32 in those 6
   lines. The split-word transform depends on 32-bit wrap of a dot product
   (§1.4).
4. **Interpolation delays motion, not discrete feedback.** A new pose
   appears at the same frame whether the display draws the latest state or
   interpolates. The first motion appears up to one display frame later with
   interpolation (mean 29.2 against 34.4 ms at 60 Hz), and the full new state
   33.3 ms later, at every display rate. A
   frame timestamp that rounds down by under a nanosecond shows the previous
   tick; at 30 Hz two of every three frames land just before their boundary
   (§1.5).
5. **Scoped code references and reference-counted resources behave as the
   contracts say, and their simplifications fail visibly.** Of 36 checks, a
   (bank, address, load) resolver accepts 5. An address-only lookup accepts
   19 more, 12 of them into another overlay or an earlier load of the same one. The palette cache
   contract (identity hits, reference counts, 512-entry palettes surviving bulk
   release) holds. All three broken variants of the two parts are caught (§1.6).
6. **Recommended native stack: our own C11 core, SDL3, Dear ImGui for
   developer tools, RmlUi for player-facing menus later, and our own renderer
   boundary.** RT64 stays an optional, later N64-faithful backend experiment.
   libultraship, N64ModernRuntime and RecompFrontend are not adopted: each
   brings an architecture (a libultra compatibility layer, a recompilation
   runtime, an RT64-coupled frontend) that the evidence policy does not need
   yet, and two of them are GPL-3.0 or appear to be (§2).
7. **The prototypes work without game media.** The shell core reproduces one
   simulation digest at 30, 60, 144 and 240 Hz with GCC and Clang and links for
   Windows. Through SDL2's event queue the digest is the same when the
   adapter carries nanosecond times, and differs when it uses SDL2's
   millisecond timestamps, which moved 1 of 16 scripted inputs to an earlier
   tick. SDL3 timestamps are nanoseconds. A headless Dear ImGui overlay leaves
   the digest unchanged and costs about 5 µs per frame here (§2.4).
8. **Randomizer rules, solver, configuration and fighter descriptions are
   already portable in shape; persistence and item identity are not.** A
   media-free character manifest prototype identifies user-supplied sources by
   size and SHA-256, verifies every resource span, and describes moves as
   engine-neutral components (§3).
9. **The roadmap now follows the owner's revised priorities**, and Aurora I,
   the first native engineering campaign, has concrete acceptance criteria
   (§4, §5, [roadmap](../../roadmap.md)).

## Reproduce

From the repository root with Python 3.11+ and host GCC; Clang, MinGW-w64,
SDL2 and Dear ImGui are optional and recorded as unavailable when missing:

```sh
make delta7-experiments                 # build/delta7.json
make aurora-prototypes                  # build/aurora-proto.json
python3 tools/aurora_character.py experiments/delta7/character/example.json
PYTHONPATH=tools python3 -m unittest tests.host.test_delta7 -v
make delta6-experiments                 # Delta VI, unchanged, for the baseline
```

No ROM, image or private media is read. The production probes read the
unmodified `src/` files and the headers under `src/n64/include`.

## Baseline

| Measurement on `63692ca` | Value | Method |
|---|---|---|
| Exact functions | 2,253 | `progress_dashboard.py --check`, unchanged since Omega XIII |
| Matching bytes | 721,472 / 811,908 mapped CPU (88.86%) | same |
| Translation units | 1,238 (1,288 before Atlas I regrouped 78 functions) | `portability.py`, GCC 13.3 |
| Host object rejections | 113 at `-m32`, 945 at `-m64` | `portability_audit.py --objects`, same as Atlas I's GCC 14.2 receipt |
| Unit tiers | 240 no diagnostic (364 functions), 467 layout only, 531 other | same |
| Delta VI | 11 of 11 configurations; all fixtures, 8 of 8 mutants, 10 of 10 misuse cases; production probe passes | `tools/delta6.py` |

The three ROM builds were not rebuilt here (see Verification).

## 1. Native component validation

### 1.1 Configurations and levels

`tools/delta7.py` reuses Delta VI's 11 configurations, its output layer and
its ladder (syntax, object, link, execute, behavior). It adds:

* **`mingw-w64-O2`**, Windows x64 with LLP64 `long`, built with MinGW-w64
  GCC 13. The Windows loader available here (Wine 9.0) aborts before running
  any program, so this configuration records syntax, object and link only.
  Execute and behavior are recorded as unavailable, never as passed.
* **float-cast-overflow** in the GCC sanitizer configuration. GCC's
  `-fsanitize=undefined` leaves it out by default; Clang's includes it.
* **binary32 separation.** Lines that start with `fp` depend on IEEE binary32
  evaluation. They are compared strictly in 7 configurations and reported
  separately under x87 (`gcc-m32-free-x87`, `clang-m32-free`), FMA
  (`clang-m64-v3`) and GNU-mode contraction (`gcc-m64-v3-gnu`).
* **oracle mutants**: plausible misreadings of each production contract. Each
  must disagree with the unmodified production output, which shows the cases
  can tell the rule from the misreading.

### 1.2 Production probes

| Fixture | Units (unmodified) | Functions verified | Lines | Contract and oracle |
|---|---|---:|---:|---|
| production_inventory | `inventory/inventory.c`, `inventory/segment_wp_80074fbc.c` | 6 | 1,513 | [pickups contracts](../../../config/contracts/pickups.tsv): occupied count across all 1,024 occupancy masks, first slot left untouched for an empty list, insert into the first empty slot and 0 when full; the sanitizer's stated removal of the strength urn and IDs 13–46; tier = number of Wiki thresholds (85 … 7,354) reached, with the stage cap replacing the argument and the global only on a clamp, as [the stock check](../../../tools/traces/inventory/trace_inventory_use.py) tests |
| production_selection | `inventory/inventory_selection.c` | 2 (32-bit only) | 2,049 | next or previous occupied slot, row ± 1 and 0x8000, else 0x4000 |
| production_transform | `transform_scale`, `split_vector`, `segment_wp_800710f0`, `matrix_ops`, `math_80089FA0`, `math_8008A038`, `math_8008A0E0`, `math_8008A130`, `scale_triples`, `byte_fill` (an IDO unit on the target) | 16 | 713 (232 `fp`) | signed Q12 with halfword stores; per-axis column scale; split-word dot products with 32-bit wrap; installer flags (01 for 1.0, 10 for 0.0); rotation products in binary32 with the right matrix read first; signed 16.16 packing with the integer words first; byte triples with the low product word as a signed dividend; composition order X·Y·Z and Y·X·Z |

The XP thresholds rule was also checked against the C logic for every
argument from 0 to 200,000 before it was used: no difference. The synthetic
stage cap table is chosen for edges and is not the ROM table at `800A63FC`.
`matrix_ops.c` calls two angle helpers; the harness supplies fixed Q12 values,
so the probe covers composition order, not trigonometry. Two functions that
need other unexercised helpers (`transform_premultiply_z`,
`view_project_packed_point`) are linked and not counted.

| Fixture | 8 x86-64 configurations | 3 i386 configurations | Windows x64 |
|---|---|---|---|
| production_inventory | pass | pass | linked |
| production_selection | rejected: `actors.h` assertion | pass | rejected: `actors.h` assertion |
| production_transform | pass (6 `fp` lines differ under FMA and GNU contraction) | pass (6 `fp` lines differ under x87) | linked |

Oracle mutants, each run against the `gcc-m64-O2` output:

| Misreading | Lines differing |
|---|---:|
| sanitizer keeps the strength urn | 1 |
| tier ignores the stage cap | 139 |
| thresholds compared with `>` instead of `>=` | 132 |
| split-word dot product without 32-bit wrap | 2 |
| byte triples with an unsigned dividend | 32 |
| rotation product in exact arithmetic | 6 |
| 16.16 packing that rounds instead of truncating | 20 |

The sanitizer case shows the inventory cases are thin on the strength urn:
only one sanitized slot holds item 11. It is caught, but a second urn case
would be cheap. The split-word case needed two constructed rows whose dot
product exceeds 2^31. Random Q12 inputs never reached it.

**Ladder for production source** (`build/delta7.json`, `ladder`):

| Behavior-verified | 64-bit | 32-bit |
|---|---:|---:|
| Delta VI units / functions | 5 / 7 | 5 / 7 |
| Delta VII units / functions | 12 / 22 | 13 / 24 |
| Total | **17 / 29** | **18 / 31** |

These are counts at one level, not progress toward a port. The no-diagnostic
tier alone has 240 units and 364 exact functions.

### 1.3 Layout compatibility

* **Pointer-free records travel well.** `Transform` (nine halfwords, two pad
  bytes, three words) has the target size and offsets (32, x at 20, z at 28)
  on every host, Windows included. A big-endian codec decodes a target-order
  record, the production `transform_scale_columns` runs on it, and the
  re-encoded bytes equal the oracle in all 12 cases. Reinterpreting the same
  bytes with `memcpy` reads the wrong values on every little-endian host
  (recorded as a hazard). Identical layout does not remove the codec.
* **The 64-bit rejection of layout-only units is not evidence that the code
  needs those layouts.** `inventory_selection.c` reaches the compiler's
  negative-array check in `actors.h` lines 137–138 before code generation,
  although its functions touch only `g_live_inventory`. At 32 bits the same
  unmodified file passes every case.

  **Proposal for the gated-assertion decision** (Delta IV roadmap step 2): keep
  the assertions unconditional for the N64 build. For host builds, a unit that
  only includes a header should be distinguishable from a unit that uses the
  type, for example by moving the assertions next to the code that depends on
  the layout, or by a host-only check that a unit's object references no field
  of the asserted types. Either is a source change and needs its own review.
  This campaign changes nothing.

### 1.4 Fixed-width arithmetic

| Rule | Where | Evidence |
|---|---|---|
| Float-to-`int` conversion is undefined in C outside the destination range | `matrix_pack_fixed` (16.16 packing) | UBSan reports `math_80089FA0.c:5` for 40,000.0 × 65,536. x86 gives `0x80000000`. The target's result was not measured here. A host build must clamp or define this at the boundary, and must not inherit the x86 value |
| binary32 rounding is part of the result | `transform_multiply_rotation` | 3 rows where the float sum crosses a Q12 step: exact arithmetic gives −78,561, binary32 gives −78,560. Under x87, FMA and GNU contraction the host reproduces exact arithmetic instead, in all 6 affected lines. Pin SSE2 and `-ffp-contract=off` (MSVC `/fp:precise`) |
| A dot product may wrap at 32 bits before the shift | `transform_split_words` | 2 constructed rows exceed 2^31. The source relies on unsigned wrap; the oracle mutant without wrap fails |
| Signed dividend from an unsigned product | `scale_triples` | the unsigned-dividend reading differs in 32 lines |
| Halfword stores truncate | column scale, rotation product | every out-of-range product wraps to 16 bits as on the target |
| IDO and GCC units link together on the host | `byte_fill.c` (IDO on the target) | no difference in behavior; compiler identity does not travel to the host |

### 1.5 Scheduling: responsiveness

Delta VI showed a 30 Hz integer-time simulation gives the same trace at every
display rate, and named responsiveness as the next measurement.
[responsiveness.c](../../../experiments/delta7/responsiveness.c) places 16 abrupt
inputs at 16 phases of a tick and measures, for each display schedule, how
long after the input the first frame shows the new pose, the first frame
whose drawn position moves, and the first frame that draws the latching
tick's position in full. Policy A draws the latest complete state. Policy B
interpolates between the last two, as Prism II recommends. The oracle is a
closed form from the tick and frame times.

Mean latency in milliseconds after the input, over the 16 inputs:

| Schedule | Pose (A and B) | Motion A / B | Full state A / B |
|---|---:|---:|---:|
| 30 Hz | 40.6 | 40.6 / 51.0 | 40.6 / 74.0 |
| 60 Hz | 29.2 | 29.2 / 34.4 | 29.2 / 62.5 |
| 144 Hz | 21.5 | 21.5 / 22.0 | 21.5 / 55.0 |
| 240 Hz | 20.6 | 20.6 / 21.9 | 20.6 / 53.9 |
| 1,000 Hz | 18.1 | 18.1 / 18.4 | 18.1 / 51.4 |
| jittered 1–50 ms | 38.1 | 38.1 / 38.1 | 38.1 / 73.3 |

Worst cases and 75 and 120 Hz are in `build/delta7.json`. Findings:

* **Discrete feedback costs nothing extra.** Pose, palette or sound cues read
  the current state, so they appear at the same frame under both policies.
* **First motion costs up to one display frame; the full state costs one
  tick.** With interpolation the drawn position does not move on a frame that
  lands exactly on the tick boundary (blend factor 0), so motion starts one
  display frame later there: 10.4 ms more on average at 30 Hz, 5.2 ms at
  60 Hz and 2.6 ms or less at 75 Hz and above. The drawn position reaches the
  new state 33.3 ms after the latest-state policy shows it. That is the price
  of smooth motion.
* **Higher display rates approach the floor of half a tick (16.7 ms mean)
  plus the input's position in its tick.** They do not remove the tick.
* **Frame time rounding matters at exact multiples.** At 30 Hz, frame times
  `j × 10^9 / 30` rounded down to whole nanoseconds fall up to 1 ns before the
  tick boundary for two of every three frames, so those frames show the
  previous tick. Present at a predicted display time, or align the frame
  clock with the tick clock, rather than comparing truncated timestamps.

A mutant that gives a boundary input to the earlier tick is caught (8 lines).

### 1.6 Resource lifetimes and target-address representations

[lifetime.c](../../../experiments/delta7/lifetime.c) has two parts.

**Overlay-scoped references.** Four banks share one window at `802ECE30`, as
the stage overlays do. A reference is (bank, address, load generation). Over
six steps (load, swap banks, unload, reload the same bank, a fresh reference,
another bank) the strict resolver reports `other_bank`, `stale_load`,
`not_resident`, `outside` and `misaligned` as they arise. Of 36 checks it
accepts 5. An address-only table, the "global dictionary" that
[the architecture](../../architecture.md#evidence-and-input-boundaries) warns about,
also accepts 19 that the strict resolver rejects: 12 name another bank or an
earlier load, and 7 are misaligned or outside the reference's own bank but
inside the resident one.
A reload of the same bank is the subtle case: without the generation, a
reference from the earlier load resolves silently (mutant caught, 2 lines).
This completes the dependency map's step C test ("resolve two banks at the
same guest address, unload, reload and reject stale callbacks") on a synthetic
fixture.

**Palette cache contract.** The synthetic cache follows the recorded
contract: 8-byte handles with active = −1 for free, CPU handle = index + 0x80,
identity compared only when the parallel size entry is nonzero, a reference
count that frees the handle at zero, the original handle returned on a hit,
and bulk release that frees every 256-entry palette while 512-entry ones
survive and stay hits. Two mutants (release without counting, bulk release
of 512-entry palettes) are caught, 3 and 5 lines. Allocation
order (lowest free index) is a test choice; Delta VI showed order is
observable, so a host pool must take it from evidence.

Both records are 8 bytes on every host. Neither part touches game code.

## 2. Technology assessment

### 2.1 What the native target needs

From Delta IV, Delta VI, Prism I–II and the architecture notes: a fixed 30 Hz
simulation that never reads presentation; input with simulation timestamps;
presentation that interpolates positions and never blends across cuts;
explicit-width, big-endian codecs at every data boundary; media that the user
supplies, read locally and one way; Linux, Windows and Steam Deck; and the
N64 build kept independent. Anything that dictates how the simulation is run
(a libultra emulation layer, a recompiled guest) is an architectural choice,
not a library choice.

### 2.2 Candidates

Facts are from each project's own pages, read on 22 December 2026; licenses
and platform claims were not independently audited.

| Component | License | What it is | Rendering dependency | Platforms (upstream) | Integration cost | Extensibility |
|---|---|---|---|---|---|---|
| [SDL](https://wiki.libsdl.org/SDL3/SDL_CommonEvent) 3 | zlib | windows, input (gamepads, Steam Deck controls), audio streams, timers, a GPU API (Vulkan, D3D12, Metal) | none required; optional SDL_GPU | Linux, Windows, macOS, SteamOS, consoles via vendors | low; C API, no framework | high; every layer optional |
| [Dear ImGui](https://github.com/ocornut/imgui) | MIT | immediate-mode developer UI | needs a renderer backend; SDL and Vulkan backends exist | everywhere SDL runs | very low; measured here | high for tools, limited for player-facing styling |
| [RmlUi](https://github.com/mikke89/RmlUi) | MIT (needs FreeType) | retained HTML/CSS UI with data binding, flexbox, gamepad spatial navigation | provided backends for SDL 2/3, OpenGL, Vulkan, SDL GPU, DX11/12 | Windows, Linux, macOS, Android, iOS, Switch | medium; C++17 and FreeType | high for menus and settings |
| [RT64](https://github.com/rt64/rt64) | MIT | N64 renderer for ports and patches: consumes the RDP command stream, extended GBI, frame generation for higher rates, widescreen | D3D12, Vulkan, Metal | Windows 10/11, Linux, macOS | high; needs N64 display lists as input | medium; extended GBI |
| [libultraship](https://github.com/Kenix3/libultraship) | MIT (bundled parts carry their own, including LGPL-2.1 libtcc) | libultra reimplementation, Fast3D display-list renderer, OTR/O2R archives, resource manager, SDL3, ImGui, scripting | OpenGL, Metal (Fast3D) | Linux, macOS, Windows, iOS, Android | high; brings a resource format, a libultra surface and a menu system | high inside its own model |
| [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) | GPL-3.0 | ultramodern (libultra threads, queues, VI timing, audio, RSP tasks) and librecomp (glue for N64Recomp output, overlays, PI DMA, saves) | expects a registered renderer; RT64 recommended | not listed; C++20, Clang 15 | high; a runtime for recompiled or ported guest code | medium |
| [RecompFrontend](https://github.com/N64Recomp/RecompFrontend) | not shown on its page; a pull request titled "Added GPL3 license" exists (merge state not verified) | menus (recompui, on RmlUi) and input (recompinput, on SDL2) for N64: Recompiled projects | renders through RT64 | as its host projects | high; coupled to RT64 and the recomp runtime | low outside that ecosystem |

### 2.3 What can be reused on its own

* **Independently reusable:** SDL3, Dear ImGui, RmlUi. Each is a library
  that takes our data and returns events, geometry or frames. None of them
  decides how the simulation runs.
* **Reusable with a boundary:** RT64. It is useful only for a presentation
  that renders N64 display lists faithfully at high rates. It would sit behind
  a renderer interface as one backend, fed by display lists that a future
  native build would have to produce or translate. Prism II's rule still
  applies: interpolate between finished steps and mark cuts.
* **Imposes architecture:** libultraship (the game talks to a libultra
  surface and loads an archive format), N64ModernRuntime (the game runs as
  guest code under a libultra runtime; GPL-3.0), RecompFrontend (tied to RT64
  and the recomp runtime). These fit the "host compatibility layer"
  alternative that [the architecture](../../architecture.md#alternatives)
  defers. They are good references and possible comparative tools, not a
  foundation for Aurora today.
* **Licensing.** Neither this repository nor MKMSZ-Randomizer has a license
  file. A GPL-3.0 dependency would make any distributed native binary GPL. The
  owner should choose the project's license before any such dependency is
  considered. MIT and zlib choices keep every option open.

### 2.4 Prototypes

All three are media-free and live in [experiments/delta7/shell](../../../experiments/delta7/shell).
`make aurora-prototypes` builds what the host has and records the rest as
unavailable.

| Prototype | Built with | Result |
|---|---|---|
| Shell core + headless adapter | GCC 13.3, Clang 18.1; MinGW-w64 (link only) | one simulation digest (`3aa8f88f`) at 30, 60, 144 and 240 Hz with both compilers; 90 ticks in 3 s; presentation digests differ by rate, as they should |
| SDL2 adapter | SDL 2.30.0 (Ubuntu package; SDL3 is not packaged on this host) | with nanosecond user events, the same digest at all rates. SDL2 replaced a pushed event's timestamp with its own millisecond clock (`pushed_timestamp_kept 0`). At millisecond resolution 1 of 16 inputs moved to the earlier tick and the digest changed. SDL3's event timestamp is a 64-bit nanosecond value, so the adapter can keep simulation time exact |
| Dear ImGui overlay | Dear ImGui 1.90.1, no window or GPU backend, embedded font | digest unchanged with the overlay on and off; 236 vertices per frame; about 5 µs to build a frame on this host |

What the prototypes do not show: real windows, vsync, GPU rendering, audio,
controllers, Windows or Steam Deck execution, or RmlUi and RT64 at all.

### 2.5 Recommended stack for the Aurora shell

| Layer | Choice | Reason |
|---|---|---|
| Simulation clock, input queue, snapshots | our own C11 core (the prototype's shape) | the contracts are ours; no library should own them |
| Platform, input, audio transport | **SDL3** | zlib, nanosecond timestamps, Steam Deck controls, one API on all three targets |
| Rendering | our own renderer interface over **SDL_GPU** first (Vulkan on Linux and Steam Deck, D3D12 or Vulkan on Windows) | keeps synthetic scenes and later formats behind one boundary; no OpenGL-only path |
| Developer tools | **Dear ImGui** over the same renderer | measured cost is negligible; reads a const snapshot |
| Player-facing menus (Randomizer settings, character select) | **RmlUi**, when menus exist | data binding and gamepad navigation; MIT |
| N64-faithful presentation | **RT64**, later and optional, as a second backend spike | only once display lists exist to feed it |
| Build | CMake with presets: Linux GCC and Clang, Windows MSVC and clang-cl, MinGW for CI link checks, Steam Runtime container for Steam Deck | matches the platforms the owner named |
| Not adopted | libultraship, N64ModernRuntime, RecompFrontend | each imposes an architecture the evidence policy does not need yet |

## 3. Randomizer foundations

Read at `6c86468` of MKMSZ-Randomizer (unchanged since Delta VI). Nothing was
changed there.

### 3.1 What is already reusable

| Area | Where | State |
|---|---|---|
| Placement rules and solver | `global_generation.py`: 85-location catalog, domain-separated SHA-256 Fisher-Yates candidates, fixed-point reachability, caller-owned `CompletionPolicy`, retry ceiling | pure logic; Delta VI reproduced the candidate step in C for 12 of 12 seeds |
| Enemy plans | `enemy_planner.py`: same digest pattern per stage | pure, but stage payload capacities are N64 numbers |
| Configuration | `config.py`: frozen `RandomizerConfig` with explicit validation | portable as a versioned settings schema |
| Seeds | `seed.py`: 64-bit hexadecimal, UTF-8 | portable |
| Fighter descriptions | `fighters/*.json` (format 1) and the fighter-recompiler charter: one data file per fighter, moves as engine-neutral micro-components | portable in shape; some files still carry N64 addresses (`smre`) |
| Donor resources | `patch_bytes(..., fighter_donor=...)`: the user supplies the MKT ROM locally | already the right model for external resources |

### 3.2 What is still N64-bound

* Item identity: logical items are derived from N64 record bytes and callback
  addresses (`0x800388FC` and others). Delta VI recommended an N64 mapping
  table keyed by item ID; that still stands.
* Persistence: the MKSV header, the V1 and V2 state blocks, the per-stage
  bitsets and the XP word live in reserved RDRAM and are written by ROM
  patches. The run-state model (collected bits per stage, progression count,
  persistent XP, reset at the final Game Over) is portable; its storage is not.
* Fighter swaps and controls: patch modules with guarded addresses.

### 3.3 Contracts Delta VII verified for integration

Two items on Delta VI's list of engine contracts now have host evidence on the
production code: **inventory capacity and full-inventory behavior** (ten
slots, first empty slot, insert returns 0 when full, sanitizer rules) and
**the XP gate's tier rule** (Wiki thresholds, stage caps, a clamp replaces the
argument). Persistence across reloads, award semantics per item class, the
scripted Temple check and enemy resource capacity are still open.

### 3.4 Proposed interfaces

1. **Catalog** (platform-independent): location IDs, item IDs, requirement
   sets, completion policies. Per-platform **mapping tables** carry record
   bytes, callbacks, offsets and capacities.
2. **Placement table** (canonical big-endian bytes, as Delta VI specified),
   identified by the digest of table, settings and generator version.
3. **Run state** (platform-independent record and per-platform codec):
   collected bits, progression count, XP, run reset policy.
4. **Runtime hooks** as interfaces: `collected(location)`, `grant(item)`,
   `inventory_insert` semantics, progression gates.
5. **Settings schema**: the current `RandomizerConfig` fields and their
   validation, versioned, with golden digests per seed, settings and
   generator version across Python and C.

### 3.5 Custom characters from authorized external resources

[aurora_character.py](../../../tools/aurora_character.py) is a media-free prototype of
the manifest a portable character framework would need, following the
fighter-recompiler charter:

* **Data only.** A manifest names sources by platform, title, revision, size
  and SHA-256, never by path and never with content. Each resource is a span
  inside a source, checked by the digest of the span itself.
* **Local, one-way resolution.** The user supplies the files. They are
  identified by size and digest, not by name; a modified file is rejected;
  spans are verified before any bytes are handed out; the cache key covers
  the manifest, the source digests and the tool version.
* **Engine-neutral behaviour.** Moves are lists of components (play an
  animation, wait, spawn a projectile, strike, wait until landed) with integer
  parameters. Addresses, floats and unknown components are rejected. Each
  target lowers components itself.
* **Strict validation.** Unknown keys, identifiers outside
  `[a-z0-9][a-z0-9-]*` (matched in full, so a trailing newline fails),
  case-colliding identifiers, spans outside their source, references to
  undeclared resources, missing component parameters and values of the wrong
  kind or range are rejected. Target bindings must be objects; their contents
  stay opaque until a consumer interprets them.

**Relation to Sigma II.** [Sigma II](../sigma/sigma2.md#recommended-character-framework-interfaces)
(#165, merged while this report was in review) proposes the engine-side character
interfaces (descriptor, animation bank, move definition, strike list, combo
graph, special command and body, reactions, throws) and build rules such as
validating every index and requiring a complete row per kind. This manifest
is the portable container those interfaces would be filled from. If both
merge, align the component list with Sigma II's move, special and strike
vocabulary and add its first two build rules to the validator in the next
step.

The [example](../../../experiments/delta7/character/example.json) describes a
generated 4 KiB byte pattern, not a game file. Five tests with 20 rejection
cases cover resolution, tampering, cache keys and validation. What this does not settle: codecs from
donor formats to native assets, which stay per platform; and whether a given
external resource is one the user is entitled to use, which is the user's
responsibility and is why the tools only read local files and never fetch or
redistribute them.

## 4. Strategic direction

The owner revised the priorities on 22 December 2026.
[Current direction](../../current-approach.md#revision-22-december-2026) records them
and [the roadmap](../../roadmap.md#strategic-roadmap-from-22-december-2026) orders the
work:

1. **N64-first research and presentation direction.** The N64 is the
   reference for behavior and for the presentation the native build aims at.
2. **Native portability as an active engineering workstream** (Aurora), with
   the contracts-first rules unchanged.
3. **Independent high-framerate rendering**: fixed 30 Hz simulation,
   presentation-only interpolation, cuts marked, as Prism II and this report
   measured.
4. **Portable Randomizer and custom-character infrastructure**, through the
   interfaces in §3.4 and the manifest in §3.5.
5. **Selective PS1 research and presentation enhancements, deferred** until
   the N64 foundations are more mature. The Prism III items that serve the N64
   or the Randomizer (cadence measurement, contact pairing, save progression)
   stay available on request.

## 5. Aurora I acceptance criteria

Aurora I is the first native engineering campaign. It builds an original
application shell, not a game. It is done when every item below has evidence
and Mark has reviewed it.

**Preserved**

1. The accepted intake baseline of Aurora I's base revision (2,253 exact
   functions and 721,472 matching bytes on `63692ca`; more if later matching
   campaigns such as Omega XIV merge first), with no function or digest lost,
   and three stock-identical ROM builds verified on the merged tree. No
   `src/` change unless reviewed separately under the matching rules.
2. No game media, extracted asset or derived content in Git, builds or CI.

**Shell**

3. The C11 core and an SDL3 adapter build and **run** on Linux x86-64 (GCC and
   Clang), Windows x64 (MSVC or clang-cl, executed on Windows) and Steam Deck
   (SteamOS, executed on the device or in the Steam Runtime container).
4. One shared input script gives the same simulation digest at 30, 60, 120
   and 144 Hz, on a jittered schedule and on all three platforms.
5. Input carries SDL3 nanosecond timestamps into simulation time. In the
   boundary script no input crosses a tick boundary. Keyboard and gamepad
   both work, including Steam Deck controls.
6. A synthetic scene (no game data) is drawn through the renderer interface
   over SDL_GPU at the display rate. Positions interpolate, discrete state
   does not, nothing blends across a cut, and a frame-pacing log is recorded.
7. Two separate responsiveness records. (a) A deterministic schedule check:
   the shell's own frame and tick arithmetic reproduces the closed-form
   latencies of §1.5 on each platform. (b) A real-platform measurement of
   input-to-photon latency on each platform, reported with its method. The
   closed form does not bound OS, compositor, driver or display latency, so
   (b) is a measurement with no pass threshold until the owner sets one.
8. A Dear ImGui developer overlay leaves the simulation digest unchanged.

**Components and portability**

9. Delta VI and VII fixtures execute on Windows x64 and pass, with
   floating-point flags pinned (SSE2, no contraction, `/fp:precise`); the 6
   binary32 lines pass on every shipped configuration.
10. At least one further subsystem of the no-diagnostic tier is
    behavior-verified on the host with independent oracles and mutants.
11. A written decision on the gated-assertion policy for host builds (§1.3),
    reviewed before any source change.

**Randomizer and characters**

12. A platform-independent catalog module and the placement table
    specification, with golden digests that agree between Python and C.
13. The character manifest schema reviewed, with a fighter description
    expressed in it as a worked example that contains no media.

**Owner decisions before or during Aurora I**

14. The project license, before any GPL-3.0 dependency is considered.
15. Whether a native build offers only the steady 30 Hz step or also an
    optional console-like slowdown (carried from Prism II).

**Out of scope:** a playable game, original game assets, PS1 work, RT64
integration (a separate spike may follow), and any change to the N64 build.

## Verification

| Check | `main` 63692ca | This branch |
|---|---|---|
| `tools/delta6.py` | 11 of 11 configurations, all fixtures, 8 of 8 mutants, 10 of 10 misuse, production probe | unchanged and identical |
| `tools/delta7.py` | — | 12 configurations built, 11 executed; every fixture matches its oracle in every executed configuration; selection rejected at 64 bits as expected; 4 of 4 fixture mutants and 7 of 7 oracle mutants caught; UBSan reports the out-of-range conversion; no failures |
| `tools/aurora_proto.py` | — | core, SDL2 and Dear ImGui prototypes pass; Windows link only |
| `tests.host.test_delta7` | — | 22 passed |
| `tests.host.test_delta6`, `test_portability_audit`, `test_object_audit` | pass | pass |
| Tracker validation and tests | pass | pass (one evidence row, native panel text) |
| `progress_dashboard.py --check` | pass | pass, no metric change |
| Three ROM builds (`make n64-check`) | Atlas I receipt | **not run**: the pinned toolchain needs `make setup`, which installs the repository's listed packages and needs the owner's approval in this environment. No source, manifest, layout or build input changed |

Installed for this campaign on the cloud host only, from Ubuntu's archive:
SDL2 2.30.0 and Dear ImGui 1.90.1 development packages, MinGW-w64 GCC 13 and
Wine 9.0. None of them is required by the repository's own builds.

## Limitations

* Windows objects were built and linked but not executed; Wine aborts in this
  container. Windows behavior is still unmeasured.
* No big-endian host, macOS or Steam Deck run.
* SDL3, RmlUi and RT64 were assessed from their documentation only.
* Responsiveness is measured on a synthetic simulation with ideal frame
  times. Real display latency, vsync and input device delay are not included.
* The production probes check host behavior against contracts. They say
  nothing about the N64 build, which only the three ROM comparisons establish.

Tracker: one behavioral evidence row ("Host contracts II · Native (Linux,
Windows build)") and an updated native PC panel. No matching, portability
ledger or milestone change.
