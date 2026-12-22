# Operation Delta VIII · Native readiness

A reproducible assessment of how far the recovered C is from running natively,
and what stands in the way. No file under `src/`, no manifest row, function,
byte, layout or build input changes. The base is merged `main` at `57b89dc`
(Aurora I, [#168](https://github.com/smeagol44/MKMSZ-Decomp/pull/168)), which
measures the same as Omega XIV. After Sigma III
([#169](https://github.com/smeagol44/MKMSZ-Decomp/pull/169)) merged, the
measurement was repeated on `c0d2251`: Fire adds one unit and one exact
function, both compiling, and 290 units now depend on the core. Every link,
clean, verified and core figure below is unchanged (§6). Every count below is a number of units,
functions or bytes at one level. None is a percentage of a port, and the
levels must not be added together.

## Result

1. **Readiness now has three separate levels, measured over every unit.**
   [native_readiness.py](../../../tools/native_readiness.py) places all 1,239
   translation units at -m32 and -m64 on a ladder: compile, link and
   behavior-verified. Compile and link are measured for the whole codebase.
   Only the fixtures execute anything (§1).

   | Level (main `57b89dc`) | -m32 | -m64 |
   |---|---:|---:|
   | Compiles unmodified | 1,125 units | 293 units |
   | Compiles under the host profile | 1,221 units, 2,162 functions | 1,221 units, 2,162 functions |
   | Link-closed, whole units | 372 units, 533 functions, 96,456 B | same |
   | Link-closed, function sections | **831 functions, 155,340 B** | same |
   | of which in units with no hazard or platform flag | 598 functions | 273 functions |
   | Behavior-verified by fixtures | 18 units, 31 functions | 21 units, 33 functions |

   Both link levels are confirmed by a real GNU ld link (§1.3).
2. **Compilation is nearly solved by two build decisions.** Removing MIPS
   register bindings and barrier clobbers, and isolating the layout assertions
   to the N64 build, raises -m64 from 293 to 1,221 compiling units. The only
   remaining failures are the 18 C99 units that GCC 14 rejects (§2).
3. **Linking is the real frontier, and it is one shared core.** 363 units
   (1,004 exact functions, 349,504 B, 48% of matched bytes) reference each
   other in a single strongly connected group around `actors.c`, the sound
   wrapper, `resources.c`, `motion.c` and `animation.c`. Another 289 units
   depend on it. The core closes only when **25 unrecovered functions, 27
   libultra routines plus one context-switch routine, and 9 of the C99 units**
   are all supplied. Any one class alone adds nothing to it (§3).
4. **A host platform layer is the largest single lever outside matching.**
   Supplying libultra and the context switch link-closes 37 more units by
   itself. Unrecovered code alone adds 81, both together 211, and all three
   classes link every unit (§3.3).
5. **Most link-closed code reads target data.** Only 93 of the 372 link-closed
   units need no target data. The function-section set references 602 data
   symbols, which a native build must supply from the user's own image (§3.4).
6. **64-bit layouts are the main value hazard, and they are concentrated.**
   869 units read a record whose x86-64 layout differs from the target's,
   617 of them `Controller` and 517 `Actor`. At -m32 no size or offset
   differs. Of the 925 units rejected at 64 bits only by layout assertions,
   **179 (341 functions) never read an asserted or differing record**: for
   them, isolating the assertions is safe at the layout level (§4).
7. **Ten cross-unit declarations disagree.** GCC LTO finds ten symbols, such as
   `enemy_level_chance` and `input_test_extra_buttons`, declared with
   different types in different units. Matching tolerates this. A host link
   does not: a `u16` callee read as `int` is undefined behavior (§3.5).
8. **Unit grouping affects native linking.** Atlas I's regrouping left code
   unchanged but moved 14 link-closed functions into objects with blocked
   neighbors. Function sections remove that effect, which is why they are the
   headline link metric (§5).
9. **The tracker now carries a same-method native readiness series** for
   Omega XIII, Atlas I, Omega XIV, Aurora I and Sigma III (§6). Ranked priorities and
   **proposed** Aurora II acceptance criteria await the owner's approval (§7,
   §8). Nothing in them is adopted by this report.

## Reproduce

From the repository root with Python 3.11+, host GCC with `-m32` and `-m64`
and, for target layouts, Clang. No ROM, pinned toolchain or private media:

```sh
make native-readiness                     # build/native-readiness.json, about two minutes
python3 tools/native_readiness.py --no-layouts      # compile and link levels only
python3 tools/native_readiness.py --at "Aurora I:168:57b89dc252e115962ccd752a5d8e11b18d11aa28"
python3 tools/layout_probe.py --no-target --clang-target   # o32 reference without cc1
PYTHONPATH=tools python3 -m unittest tests.host.test_native_readiness -v
```

Without Clang or with `--no-layouts` the layout evidence is unavailable:
every unit is flagged `layout-unmeasured`, every clean count is zero, and
neither `--row` nor `--at` writes a ledger row. Compile and link counts are
still reported. `--at` measures a merged tree in a temporary worktree with
that tree's own fixture lists and writes its row to the
[ledger](../../../tracker/records/native-readiness.tsv).

## Baseline

| Measurement on `57b89dc` | Value | Method |
|---|---|---|
| Exact functions / bytes | 2,254 / 722,116 of 811,908 mapped CPU (88.94%) | `progress_dashboard.py --check`, unchanged since Omega XIV |
| Translation units | 1,239 | `src/**/*.c` |
| Host object rejections, delta4-v1 | 114 at `-m32`, 946 at `-m64` | `make portability-audit`, GCC 13.3 |
| Unit tiers, delta4-v1 | 240 no diagnostic (364 functions), 467 layout only, 532 other | same |
| Record layouts | 168 types; Clang o32 agrees with all 80 asserted sizes; 69 differ at `-m64` | `layout_probe.py --clang-target` |

## 1. Method

### 1.1 Levels

Each level is counted in units, exact functions and exact bytes, at each width.

| Level | A unit or function is counted when |
|---|---|
| Compile, unmodified | the production file compiles to a host object with the Delta IV flags plus `-fcommon -fgnu89-inline -fno-pic` |
| Compile, host profile | a temporary copy compiles after the two build decisions of §2 |
| Link-closed, units | its object and every C object it transitively references compile, and every reference resolves to compiled C, target data or the host C runtime |
| Link-closed, function sections | the same, per section of a `-ffunction-sections -fdata-sections` object, as a `--gc-sections` link sees it |
| Linked | the link-closed set links with GNU ld, `--no-undefined`, target data bound to placeholder addresses |
| Clean | link-closed and no hazard or platform flag (§1.2) |
| Behavior-verified | a Delta VI, Delta VII or Aurora I fixture executes it and compares it line by line with an independent oracle |

`-fcommon` and `-fgnu89-inline` reproduce the target compiler's tentative
definitions and inline semantics. Under C99 inline rules, `draw_nodes.c`
leaves three helpers undefined. `sqrtf`, `abs`, `memcpy` and libgcc helpers
such as `__udivdi3` count as host runtime: `sqrtf` is correctly rounded on
both the target (`sqrt.s`) and a host. Other libm routines are not
interchangeable and stay target code.

References are classified by name and address against the linker scripts:
a label at the start of exact C under another name resolves to that C (57
aliases such as `gameplay_sfx_wrapper`); a libultra routine of
`config/sdk*.tsv` by name or by an address inside one (`func_8008A3D0` is
`osAiSetFrequency`); the two context-switch routines of `config/context.tsv`;
otherwise unrecovered target code or target data by address.

### 1.2 Hazard and platform flags

Flags are never folded into a level.

* **Pointer width and alignment:** `-Wpointer-to-int-cast`,
  `-Wint-to-pointer-cast`, `-Wcast-align=strict` and pointer comparisons in
  the host-profile compile.
* **Differing layout:** the unit's own function bodies access a member, index
  or copy, take `sizeof` of, or do pointer arithmetic over a record whose host
  size or member offsets differ from the Clang o32 target. Clang's AST of the
  unmodified unit decides this. Including a header is not a use. Clang's JSON
  omits the record an `offsetof` queries, so the tool reads it from the
  spelled source; an `offsetof` it cannot resolve marks the unit
  `layout-unmeasured`, which keeps it out of every clean count. Production
  source has no `offsetof` today, and every unit's layout use was resolved.
  Alignment-only differences (`Controller` and `Corner` at -m32) are listed
  but not flagged.
* **Reinterpretation:** a cast to a pointer to a record from an integer or a
  pointer to another type. Byte order makes this a hazard at both widths.
* **Platform:** libultra calls, KSEG0 and KSEG1 literals, target access
  macros, inline asm and computed goto, from the Delta IV lexical scan.

### 1.3 Link verification

Unit level: all 372 link-closed objects link into one static, freestanding
executable at each width with `--no-undefined`, 467 target data symbols bound
by `--defsym`. Function level: every host-profile object links with
`--gc-sections` from the 831 closed functions as roots, which keeps all 831
and resolves every kept section with 602 data placeholders. No duplicate
definition occurs. Nothing is executed. This host has no 32-bit libgcc, so
`__udivdi3` is also a placeholder at -m32; the link proves resolution, not
arithmetic.

## 2. Compilation

| Rejected objects | -m32 | -m64 |
|---|---:|---:|
| Unmodified | 114: register bindings 96, C99 18, MIPS clobbers 2 | 946: layout assertions 943, C99 18, register bindings 3 |
| Host profile | 18: C99 | 18: C99 |

The two decisions, applied to a temporary copy only:

1. **Register bindings and barrier clobbers.** 224 bindings in 96 units exist
   only to reproduce GCC 2.7.2's register allocation. Empty-template asm
   statements lose MIPS register names from their clobber lists. Statements
   with an instruction template are untouched and stay flagged as inline asm.
   An empty asm with outputs, such as `__asm__("" : "=r"(previousX))` in
   `water_trigger_scan.c`, carries a register value on the target. A host
   build must review each such site, which is why inline asm remains a
   platform flag.
2. **Layout assertions isolated.** Every assertion is neutralized in the copy,
   exactly as `layout_probe.py` does. This is a compile measurement. §4 says
   where it is also safe.

The 18 C99 units (12 with implicit declarations, 4 with integer conversions
and 2 with incompatible pointers) need real prototypes. Under GCC 2.7.2 a prototype can
change argument promotion, so each fix is a matching change with a ROM check.
They compile with the inverse flags (`-Wno-error=implicit-function-declaration`
and its siblings, needed because GCC 14 makes these errors by default), so the
link analysis uses their real references but never counts them.

## 3. Linking

### 3.1 What blocks the remaining units

Units that compile but are not link-closed, by the kinds of missing provider
they reach (a unit can reach several):

| Missing provider | Units reaching it | Units blocked by this kind alone |
|---|---:|---:|
| Unrecovered target code | 812 | 81 |
| Context-switch routines of `config/context.tsv` | 716 | 1 |
| libultra | 690 | 36 |
| A C99 unit that does not compile yet | 638 | 0 |

### 3.2 The core

Strongly connected components of the reference graph: one group of 363 units,
then six groups of two. The core holds 1,004 exact functions and 349,504 bytes. Its
most referenced members are `actors.c` (142 references from inside the core),
the sound wrapper `segment_wp_80064c18.c` (72), `resources.c` (67), `motion.c`
(63) and `animation.c` (56). 289 more units (209,132 B) depend on it.

To close the core, all of the following are needed together:

* **25 unrecovered functions:** `animation_advance`, 80025ED4, 8002BADC,
  800304C0, 80036964, 80044CB4, 800453C8, 800469B0, 80046C94, 80047E10,
  80056420, 80056A8C, 8005A198, 8005E1FC, 8005F6D0, 8005FB60, 80060A3C,
  80062010, 80098210, Bridge 802EFB68, and five unidentified routines in the
  libultra range (8008E880, 8008E910, 8008E980, 8008EA30, 8008EC70). Several
  are already named by the [roadmap](../../roadmap.md): the paired collision
  loops at 8002BADC, the kind 0x1B attacks 80044CB4, 800453C8 and 80046C94,
  and the gap-audit holds 80056420, 80062010 and 8005E1FC.
* **27 libultra routines and one context switch:** messages and threads
  (`osSendMesg`, `osRecvMesg`, `osCreateThread`, `osStartThread`,
  `osSetEventMesg`, `osSetTimer`, `osGetTime`, and `context_restart` called as
  `func_8007CB84`), controllers (`osContStartQuery`, `osContGetQuery`,
  `osContGetReadData`, `osContSetCh`), the Controller
  Pak (`osPfsChecker`, `osPfsRepairId`, `__osContRamRead`, `__osCheckPackId`,
  `__osIdCheckSum`, `__osRepairPackId`, `__osPfsSelectBank`), video
  (`osViSetEvent`, `osViSwapBuffer`, `osViBlack`, `osViSetSpecialFeatures`),
  RSP tasks (`osSpTaskLoad`, `osSpTaskStartGo`, `osSpTaskYield`,
  `osSpTaskYielded`) and audio frequency (`osAiSetFrequency`).
* **9 of the 18 C99 units:** `segment_8000_b`, `segment_8000_c`,
  `segment_8005`, `wind_wp_802ed5e8`, `segment_wp_8005ee94`,
  `segment_wp_80032734`, `segment_wp_8004d280`, `segment_wp_80061fb0` and
  `segment_wp_80035fc0`.

### 3.3 What-if scenarios

Link-closed units if a whole class were supplied. A supplied function is
assumed to bring no further missing references, so these are upper bounds for
unrecovered code. They are exact for a platform layer that replaces libultra.

| Supplied | Units | Functions | Bytes |
|---|---:|---:|---:|
| nothing (current) | 372 | 533 | 96,456 |
| the 18 C99 units | 372 | 533 | 96,456 |
| host platform layer (libultra, context switch) | 409 | 570 | 109,836 |
| all unrecovered code | 453 | 665 | 116,548 |
| unrecovered code and platform layer | 583 | 836 | 163,112 |
| everything above | 1,239 | 2,254 | 722,116 |

The single-symbol ranking (`priorities` in the report) starts with
`osVirtualToPhysical` (+14 units), `__osContAddressCrc`, `osPiStartDma`,
`osRecvMesg`, unrecovered 8008E980 (+9) and `animation_advance`. Outside the
core, platform routines dominate the early gains.

### 3.4 Target data

The unit-level link binds 467 target data symbols and the function-level link
602. Only 93 link-closed units (132 functions) reach no target data. These
are ROM-resident tables, buffers and globals that the N64 build places by
linker script. A native build needs them from the user's own image, resolved
by scope and address. Placeholders prove only that the code references
resolve.

### 3.5 Declaration agreement

An LTO link of the closed set compares declarations across units. Ten symbols
disagree at both widths: `D_802E729C` (`struct Stage729C` against
`struct Platform`), `actor_history_side`, `enemy_level_chance`,
`field_800BF2EC`, `field_800C2568`, `field_802E73E0`, `input_action_buttons`,
`input_test_extra_buttons`, `scene_trigger` and `view_matrix`. Several are
return types (`u16` against `int`). They exist because each matched unit
declares what reproduces its own instructions. On x86 a mismatched return type
leaves the upper bits undefined. Each needs a single declaration that keeps
every unit's match, or a host-side resolution, before a combined native build.

## 4. Layout and the gated-assertion decision

The Clang o32 reference agrees with all 80 asserted sizes and reproduces the
Delta IV cc1 result: 69 of 168 types differ at -m64, all pointer-bearing; at
-m32 only `Controller` and `Corner` differ, and only in alignment.

| Units rejected at -m64 only by layout assertions | Units | Functions | Bytes |
|---|---:|---:|---:|
| All | 925 | | |
| Reading no differing record and no reinterpretation | 179 | 341 | 50,020 |
| … and no other hazard or platform flag | 143 | 290 | |
| … and link-closed | 54 | | |

These are the units for which Delta VII's proposal (keep assertions for the
N64 build, isolate them for host builds) is safe at the layout level. The rest
genuinely read pointer-bearing records: 869 units across the codebase, most
of them through `Controller` (617) and `Actor` (517), then the sequence
records (`SequenceTrack` 69, `SequenceState` 56, `SequenceSlot` 49) and the
synthesizer. At 64 bits they need the explicit address model or decoded
records that Delta IV and VI verified. At 32 bits they keep the target
layout, which is why clean link-closed functions number 598 at -m32 against
273 at -m64. A 32-bit host build is therefore a useful verification oracle.
Whether it is also a shipping target is an owner decision, not a finding.

## 5. Subsystems

Exact functions, function-section link-closed, and of those in units with no
flag at -m32 and -m64:

| Subsystem | Functions | Link-closed | Clean -m32 | Clean -m64 | Verified |
|---|---:|---:|---:|---:|---:|
| resident/audio | 352 | 213 | 201 | 94 | 4 units |
| resident/mixed | 309 | 97 | 41 | 1 | |
| resident/unclassified | 315 | 88 | 80 | 39 | |
| resident/render | 116 | 86 | 39 | 11 | |
| resident/math | 53 | 51 | 46 | 46 | 15 units |
| resident/ai | 227 | 48 | 26 | 7 | |
| resident/combat | 164 | 45 | 24 | 13 | |
| resident/world | 83 | 40 | 21 | 8 | |
| multi_scope | 55 | 39 | 30 | 30 | |
| resident/actors | 144 | 39 | 18 | 0 | |
| resident/inventory | 54 | 23 | 23 | 12 | 2 units (3 at -m32) |
| resident/platform | 48 | 14 | 14 | 5 | |
| resident/ui | 80 | 11 | 3 | 3 | |
| resident runtime, resources, save | 32 | 6 | 2 | 2 | |
| eight overlays | 222 | 31 | 30 | 2 | |

Audio and math are ready for more host contracts. The overlays depend on the
core almost entirely. Two verified units, `audio_clock` and `vector_root`,
are not link-closed in production: their fixtures supply what the production
graph lacks. Verification and link closure are independent evidence.

**Grouping.** Measured with this method, Omega XIII had 547 link-closed
functions in whole units and Atlas I 533 with identical code. The 14 lost
functions moved into objects that also hold blocked functions (`scene_frames`
4, `display_lists` 2, `prison_trigger_zoom` 2 and six single functions).
Function sections link all of them.

## 6. Tracker and history

`tracker/records/native-readiness.tsv` holds one row per merged tree and
method, written only by `native_readiness.py --at`. Generator 1.3 reads it as
the optional `native_readiness` field and shows a "Native readiness" panel.
The [maintenance contract](../../tracker.md) now notes a proposal, pending the
owner's approval, to add a row whenever a campaign changes what compiles,
links or is verified.

| Milestone | Units | Host profile | Link-closed units | Function sections | Verified -m32 / -m64 | Core units |
|---|---:|---:|---:|---:|---:|---:|
| Omega XIII ([#156](https://github.com/smeagol44/MKMSZ-Decomp/pull/156)) | 1,288 | 1,270 | 396 (547 functions) | 831 functions, 155,340 B | 0 / 0 | 373 |
| Atlas I ([#163](https://github.com/smeagol44/MKMSZ-Decomp/pull/163)) | 1,238 | 1,220 | 372 (533 functions) | 831 functions, 155,340 B | 5 / 5 | 363 |
| Omega XIV ([#164](https://github.com/smeagol44/MKMSZ-Decomp/pull/164)) | 1,239 | 1,221 | 372 (533 functions) | 831 functions, 155,340 B | 18 / 17 | 363 |
| Aurora I ([#168](https://github.com/smeagol44/MKMSZ-Decomp/pull/168)) | 1,239 | 1,221 | 372 (533 functions) | 831 functions, 155,340 B | 18 / 21 | 363 |
| Sigma III ([#169](https://github.com/smeagol44/MKMSZ-Decomp/pull/169)) | 1,240 | 1,222 | 372 (533 functions) | 831 functions, 155,340 B | 18 / 21 | 363 |

The verified level comes from each tree's own fixtures: none at Omega XIII,
Delta VI's five units by Atlas I, Delta VII's by Omega XIV and Aurora I's audio
units last. Unit counts change at Atlas I because it regrouped 78 functions.

## 7. Proposed priorities

Proposed for the owner's decision, ranked by measured impact on the core,
then by cost. Closing the whole core is a long-term goal. It is not a
prerequisite for Aurora II or for a first native gameplay slice, which can
start from code that already links.


1. **Host platform layer (Aurora).** Map the 28 core routines onto the Aurora I
   shell: a cooperative scheduler for messages, threads, timers and the
   context switch on the 30 Hz tick; SDL input for controller queries; file
   storage for the Controller Pak; presentation events for VI; the renderer
   and audio boundaries for RSP tasks and the audio frequency. Exact gain: 37
   units now, and needed before the core can close.
2. **Declaration agreement (Aurora with matching review).** Ten symbols, all
   resolvable by review. Required for any combined link.
3. **Target data image (Aurora).** A loader that resolves the 602 data symbols
   by scope and address from the user's image, verified against its SHA-256,
   with a synthetic image for tests. Required before link-closed code can
   execute on real data.
4. **The 9 core C99 units (matching).** Small prototype fixes with ROM checks.
5. **The 25 core functions (matching).** Several are already Omega and Sigma
   targets. Native readiness raises their priority; ownership is unchanged
   (Opus keeps functions of 512 bytes and more).
6. **64-bit layout (Aurora, later).** Decide the host assertion policy using
   §4, then apply the address model to one `Controller` field family.

## 8. Proposed Aurora II acceptance criteria

**Proposed, pending the owner's approval of an Aurora II brief.** The owner
may change any count or item, or drop it. If approved, Aurora II would be the
first campaign that runs production code inside the native build, and it
would be done when every adopted item has evidence and Mark has reviewed it.
None of these items makes the whole dependency core a prerequisite.

**Preserved**

1. The intake baseline (2,254 exact functions and 722,116 bytes, or more after
   later matching merges), no function or digest lost, and three stock-identical
   ROM builds on the merged tree. No `src/` change except separately reviewed
   matching changes.
2. No game media, extracted asset or derived content in Git, packages or CI.
   Target data is read at run time from an image the user supplies.

**Readiness**

3. A native readiness row at Aurora II's base and at its close. No unit loses a
   level without an explanation in the report.
4. Media-free CI runs `native_readiness.py` and reports the ladder, the core
   and the LTO count for the PR head.

**Production code in the native build**

5. A CMake target builds a static library from unmodified `src/` units through
   the host profile, generated at build time and never committed, for a chosen
   set of at least **100 function-section link-closed exact functions with no
   hazard or platform flag at -m64** (273 exist now). It links with
   `--gc-sections --no-undefined` on Linux x64 (GCC and Clang) and Windows x64
   (clang-cl).
6. At least **20 more units behavior-verified at -m64** (41 or more in total),
   chosen from link-closed clean units, each with an independent oracle and a
   caught mutant. Audio, math, inventory and `multi_scope` are the cheapest.

**Platform and data**

7. A written mapping of the libultra and context routines that the chosen
   library reaches to shell services, with a plan for the rest of the 28 core
   routines, and host contract tests for message queue blocking and
   non-blocking semantics, timers and time on the 30 Hz tick, and controller
   queries driven by the Aurora I input script.
8. A data-image interface that resolves target data symbols by scope and
   address. Tests use a generated image. The library of item 5 links against
   it instead of placeholders.

**Contracts**

9. A reviewed decision on host layout assertions using §4, before any header
   change.
10. The ten LTO declaration mismatches resolved, or each given a reviewed
    host-side resolution, and the LTO check reporting zero for the library.
11. The 9 core C99 units and 25 core functions recorded as requests to their
    matching owners. Aurora II tracks the core's needs and does not recover
    code itself.

**Out of scope:** a playable game, gameplay integration of the core, original
assets, RT64, PS1 work, a project license or GPL dependency (owner decision).

## Verification

| Check | `main` 57b89dc | This branch |
|---|---|---|
| `make portability-audit` (GCC 13.3) | 114 / 946 objects rejected | not affected |
| `tools/native_readiness.py` | — | full run, links pass at both widths; §1–5 |
| `native_readiness.py --at` for five merged trees | — | ledger rows above; the Sigma III row is the merged base of this PR |
| `tests.host.test_native_readiness` | — | 16 passed, 14 of them with Clang hidden from `PATH` (two layout tests skip); `test_portability_audit`, `test_delta6`, `test_delta7`, `test_object_audit` pass (2 skipped without cc1) |
| Delta VI, Delta VII and Aurora I component fixtures | pass at their receipts | `delta6.py`: 11 of 11 configurations, 8 of 8 mutants, 10 of 10 misuse cases; `delta7.py`: 17 / 29 at 64 bits and 18 / 31 at 32 bits, 7 of 7 oracle mutants; `native/tests/components.py` with GCC and Clang: all 12 fixtures pass, audio mutants caught |
| Tracker validation, tests and static preview | pass | `tracker_data.py --check`, 19 tracker tests and the preview build pass; the Chrome smoke test runs in the tracker workflow |
| `progress_dashboard.py --check` | pass | pass, no metric change |
| `make test` | Aurora I receipt, 409 passed | 163 loaded here; 151 errors and 2 failures, all from `unicorn`, `pyelftools`, `rabbitizer` and `rapidfuzz`, which this host lacks and whose installation needs the owner's approval. Every test that imports passed, including the host, tracker and documentation suites. Media-free CI installs them |
| Three ROM builds (`make n64-check`) | Aurora I receipt | **not run**: the pinned toolchain is not installed here and installing the repository's packages needs the owner's approval. No source, manifest, layout or build input changed |

## Limitations

* Link closure is static. A closed set is not a running program: its target
  data are placeholders, and no entry point or scheduler exists.
* References through function pointers stored in target data, and computed
  calls, are invisible to the graph. Such callees can be missing at run time.
* The what-if gains for unrecovered code assume each recovered function brings
  no new missing reference.
* Layout use is read from Clang's AST of the unmodified unit. A use the AST
  does not express, such as a hand-computed byte offset into a record, is
  invisible except through the pointer-width and alignment flags. Accesses inside
  macros from other headers count where they expand. Byte order is a hazard
  only where the flags detect reinterpretation or alignment casts; other
  reads of big-endian data are not detected.
* GCC 13.3 and Clang 18.1 on Linux x86-64 only. MSVC, Windows and big-endian
  hosts were not measured. No 32-bit libgcc was available.
* Behavior-verified counts come from the fixtures' declared units. They were
  last executed as the Verification table states, not by this tool.

Tracker: new native readiness ledger with five rows (Omega XIII, Atlas I,
Omega XIV, Aurora I, Sigma III), generator 1.3 and a "Native readiness" panel. No
matching, portability ledger or milestone change.

## Provenance

Measured on 22 December 2026 with GCC 13.3.0 and Clang 18.1.3 (Ubuntu 24.04,
x86-64), Python 3.13 and pycparser 3.00. No ROM, image, asset or compiler
output is committed.
