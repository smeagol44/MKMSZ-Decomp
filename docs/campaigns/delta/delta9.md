# Operation Delta IX · Breaking the dependency core

A reassessment of the native dependency core that [Delta VIII](delta8.md)
found, with tools that sort every blocker by what it takes to remove it. No
file under `src/`, `config/` or `native/`, no manifest row, function, byte,
layout or build input changes. The base is merged `main` at `3c0c3a9`
(Delta VIII, [#170](https://github.com/smeagol44/MKMSZ-Decomp/pull/170)),
which measures the same as Sigma III. Aurora II
([#171](https://github.com/smeagol44/MKMSZ-Decomp/pull/171)) merged
afterwards at `a580562`. It changes no file under `src/` or `config/`, and its
tree measures the same (§7). Prism III
([#173](https://github.com/smeagol44/MKMSZ-Decomp/pull/173)) then merged at
`31e1db1`; it changes only PS1 data, Prism tools and documentation, none of
which either readiness tool reads, so it has no row of its own. Every count below is a number of units,
exact functions or bytes at one level. None is a percentage of a port, and
the levels must not be added together.

## Result

1. **The core is 110 functions, not 363 units.** Measured per function, the
   largest mutually dependent group holds 110 exact functions (74,460 B) in
   74 units. Delta VIII's 363-unit core (1,004 functions) is mostly units that
   share an object with one core function. Grouping functions into units is
   a property of the source tree, not of the code (§2).
2. **Delta VIII's 62 core needs are 61 providers, and only 18 are game code.**
   Two labels name one address (`animation_advance` is `func_800304C0`). Of
   the 25 "unrecovered functions", five are libultra and libc routines that
   the SDK manifests do not name yet (`sprintf`, `osGetCount`,
   `osInvalDCache`, `osInvalICache`, `osWritebackDCacheAll`) and one is a
   64-bit division helper. The 9 C99 units compile under host profile v2.
   What genuinely needs reverse engineering is **18 game functions** (§1, §2).
3. **The per-function core needs 7 game functions and 37 platform routines.**
   `animation_advance`, 8002BADC, 80036964, 80047E10, 80056A8C, 8005E1FC and
   8005FB60, plus libultra, the context switch and the identified routines.
   Six of the seven are 512 bytes or more, which is Opus's range (§2.2).
4. **A host platform layer is the largest lever by far.** With the platform
   layer, link-closed exact functions rise from **831 to 1,321** at both widths
   (155,340 B to 325,336 B). The manifest routines alone give 1,057; the
   identified routines add the other 264. Adding the two runtime helpers gives the
   **portability ceiling: 1,327 functions, 327,136 B, in 826 units**,
   everything a host can link without recovering any more game code (§3).
5. **One game function unlocks 148 functions by itself.** `animation_advance`
   (2,520 B) is the only missing piece for 148 functions beyond the ceiling.
   8002BADC (9,520 B) adds 79 more. After them, gains are single digits until
   the last of the seven core functions closes the core: all seven together
   take the ceiling from 1,327 to 2,152 functions (§3.2).
6. **Every unit now compiles and the whole tree links.** Host profile v2
   inserts prototypes generated from each callee's own definition into the
   temporary copy, so all 1,240 units compile at -m32 and -m64. All 1,240
   objects then link in one `--no-undefined` executable at each width, with
   every non-C reference bound to a placeholder of its class: 64 platform
   routines, 30 game functions, 2 runtime helpers and 1,651 data symbols.
   Nothing else is missing, duplicated or conflicting (§1.3, §4).
7. **Three implicit declarations return pointers.** Under GCC 2.7.2 an
   undeclared `controller_clone_alloc` or `controller_find_masked` returns
   `int`, which holds a pointer on the target. On x86-64 that truncates the
   pointer. The generated prototypes remove the hazard on a host; the source
   is unchanged (§1.2).
8. **Declaration disagreement is ten times larger than the closed set showed.**
   Across the whole tree 215 names are declared with more than one type.
   Judged call by call against each definition, 76 are hazards at -m64 and 60
   at -m32: 5 narrow returns, 16 pointer-integer mismatches (-m64 only), 6
   arity and 10 class mismatches, 38 data symbols read with different element
   types and one size difference. A GCC LTO link of all units independently
   flags 119 names, 118 of them the same (§5).
9. **The 64-bit layout hazard is real, not an artifact of the method.** At
   member granularity 866 of Delta VIII's 870 flagged units still read a moved
   member or depend on a changed size. The first member of both hub records
   is a pointer, so 68 of `Actor`'s 69 members and 74 of `Controller`'s 75
   move at 64 bits (§6).
10. **The tracker carries a dependency-core series** for Omega XIII, Atlas I,
    Omega XIV, Aurora I, Sigma III, Delta VIII and Aurora II, and native
    readiness rows for Delta VIII and Aurora II (§7). Ranked blockers and recommendations follow (§8, §9).

## Reproduce

From the repository root with Python 3.11+, host GCC with `-m32` and `-m64`
and Clang. No ROM, pinned toolchain or private media:

```sh
make dependency-core                       # build/dependency-core.json, about two and a half minutes
python3 tools/dependency_core.py --no-layouts --no-link     # graph, scenarios and ranking only
python3 tools/dependency_core.py --at "Delta VIII:170:3c0c3a91a8b9b55d1f60112608a3af71f9522cb0"
python3 tools/platform_identity.py         # list the identities
make platform-identity ROM=baserom.z64     # verify them against your own ROM, nothing is written
PYTHONPATH=tools python3 -m unittest tests.host.test_dependency_core -v
```

The measurement fails closed. The report states for how many units Clang's
AST was read; layout and declaration evidence counts as measured only when it
was read for every unit. `--row` and `--at` write a ledger row only from a
complete measurement: every AST read and both links run at both widths. They
refuse otherwise, and `--row` refuses `--no-link` and `--no-layouts` outright.
On `3c0c3a9` the AST was read for all 1,240 units.

## Baseline

| Measurement on `3c0c3a9` | Value | Method |
|---|---|---|
| Exact functions / bytes | 2,255 / 723,444 | `config/functions.tsv`, unchanged since Sigma III |
| Translation units | 1,240 | `src/**/*.c` |
| Delta VIII method | 1,222 units compile under the host profile, 831 functions link-closed, core of 363 units | `make native-readiness`, reproduced exactly |

## 1. What changed in the method

### 1.1 Providers by address and identity

Delta VIII classified each referenced label by name. Here every label that is
not C gets a canonical key, its scope and address, and a class:

| Class | Meaning | Host replacement |
|---|---|---|
| reverse engineering | game code that exists only as target instructions | recover it (matching campaigns) |
| platform | libultra, the C library, interrupt and context routines | a platform layer in the native shell |
| runtime | compiler runtime helpers of the target build | the host compiler's arithmetic |
| C99 | a unit that compiles only under host profile v2 | generated prototypes |
| target data | ROM-resident tables, buffers and globals | the user's data image |

[platform_identity.py](../../../tools/platform_identity.py) names 14 routines
that the SDK manifests do not list. Each identification is a structural rule
over the decoded instructions, checked against the user's own ROM: COP0
`Count` read and returned (`osGetCount`); the exact set of `cache` operations
and the `a0`/`a1` range arguments of the cache routines; `Status` and the
`MI_INTR_MASK` register for the interrupt routines; a varargs spill and one
formatter call for `sprintf`; the sign folding and 64-bit negation of the
division helpers. Every rule accepts its routine and rejects the other 13, and
a scan of all unrecovered routines of `config/frontier_task5.tsv` matches no
game function (two more division helpers match; no recovered code calls them).

| Address | Size | Identified as | Class |
|---|---:|---|---|
| 80088CC0, 80088CE0 | 32, 32 | interrupt disable and restore in the audio library | interrupt |
| 8008E880 | 88 | `sprintf` (formatter at 80095380, output routine 8008E8D8) | libc |
| 8008E910 | 12 | `osGetCount` | libultra |
| 8008E920, 8008EB50 | 96, 160 | `osGetIntMask`, `osSetIntMask` | libultra |
| 8008EAB0, 8008EAD0 | 32, 28 | `__osDisableInt`, `__osRestoreInt` | libultra |
| 8008E980, 8008EA30 | 176, 116 | `osInvalDCache`, `osInvalICache` | libultra |
| 8008EBF0, 8008EC70 | 116, 40 | `osWritebackDCache`, `osWritebackDCacheAll` | libultra |
| 800980A0, 80098210 | 168, 24 | signed 64-bit division, unsigned 64-bit division front end | runtime |

These identifications are structural. Byte equality with a compiled SDK
object, as [external_sdk.py](../../../tools/external_sdk.py) checks for the
manifest routines, is a separate and stronger step that this host could not
run (§Verification). Adding them to `config/sdk.tsv` is a manifest change for
the matching owners and is not made here.

### 1.2 Host profile v2

Delta VIII's host profile removes MIPS register bindings and barrier
clobbers and isolates layout assertions, in a temporary copy. Version 2 adds
one step for the 18 units that GCC 14 rejects as C99: for every function a
unit calls undeclared, `gcc -aux-info` reads the prototype from the callee's
own definition, and the prototype is inserted after the unit's last
`#include`, with a `#line` directive so later diagnostics keep their line
numbers. The two C89 conversions that GCC 2.7.2 accepted
(`-Wint-conversion`, `-Wincompatible-pointer-types`) stay warnings and become
hazard flags. Implicit declarations stay errors, so a missing prototype
cannot pass silently.

| Units | Prototypes inserted | Hazards that remain |
|---|---|---|
| 12 with implicit declarations | 18, all from C definitions (`controller_wait` in 10 units) | 3 pointer returns: `controller_clone_alloc` (2 units), `controller_find_masked`; the prototype of `player_set_horizontal_velocity` exposes 2 pointer-type mismatches in its caller |
| 4 with integer conversions | none needed | 10 `int-conversion` sites, pointer width at -m64 |
| 2 with incompatible pointers | none needed | 6 function-pointer signature mismatches |

All 18 compile at both widths. Under GCC 2.7.2 a prototype can change
argument promotion, so the same prototypes in `src/` would be matching
changes with a ROM check. Host profile v2 does not need them there.

### 1.3 One node per function

The graph has one node per section of a `-ffunction-sections
-fdata-sections` object, as a `--gc-sections` link sees it, so a blocked
function no longer blocks its neighbors in the same file. Each node's
reachable needs are computed over the condensation of the graph. The full-tree
link (§4) confirms that the graph describes everything the linker resolves.

## 2. The core

### 2.1 Delta VIII's core, reclassified

Delta VIII's unit core and its 62 needs, measured on the same objects:

| Delta VIII label class | Labels | Distinct providers | Reverse engineering | Platform | Runtime | Compiles under v2 |
|---|---:|---:|---:|---:|---:|---:|
| unrecovered target code | 25 | 24 | 18 | 5 | 1 | |
| libultra and context | 28 | 28 | | 28 | | |
| C99 units | 9 | 9 | | | | 9 |
| **Total** | **62** | **61** | **18** | **33** | **1** | **9** |

The 18 game functions are `animation_advance` (800304C0), 80025ED4,
8002BADC, 80036964, 80044CB4, 800453C8, 800469B0, 80046C94, 80047E10,
80056420, 80056A8C, 8005A198, 8005E1FC, 8005F6D0, 8005FB60, 80060A3C,
80062010 and Wind 802EFB68.

### 2.2 The core per function

| Measure (-m32 and -m64 agree) | Value |
|---|---|
| Functions in the largest strongly connected group | **110** (74,460 B) in 74 units |
| Exact functions that depend on it | 556 |
| Game functions it needs | 7: 800304C0, 8002BADC, 80036964, 80047E10, 80056A8C, 8005E1FC, 8005FB60 |
| Platform routines it needs | 37: 25 libultra, 3 context, 9 identified |
| Most referenced inside it | `enemy_end_action` (17), `action_exit` (14), `actor_run_airborne_motion` (10) |

Its most referenced members are enemy action entry and exit, airborne
motion, combat and enemy command interpretation. Its needs are everything any
member reaches: controller queries, the Controller Pak, messages, threads and
video routines of libultra, the context switch, and the identified cache and
interrupt routines.

## 3. What closes

### 3.1 Scenarios

Exact functions link-closed at function granularity. The two widths agree.

| Supplied | Functions | Bytes | Units with any |
|---|---:|---:|---:|
| Delta VIII method (host profile v1) | 831 | 155,340 | |
| nothing (host profile v2) | 835 | 155,584 | 514 |
| runtime helpers | 837 | 156,060 | 516 |
| platform layer from the SDK manifests only (Delta VIII's) | 1,057 | 239,396 | 658 |
| platform layer, identified routines included | 1,321 | 325,336 | 822 |
| **portability ceiling** (platform layer and runtime helpers) | **1,327** | **327,136** | **826** |
| portability ceiling and the 7 core game functions | 2,152 | 646,012 | 1,176 |
| everything, every game function recovered | 2,255 | 723,444 | 1,240 |

Gains for recovered game code assume that a recovered function brings no new
missing reference: they are upper bounds. Gains for the platform layer and the
runtime helpers are exact.

### 3.2 Game functions ranked beyond the ceiling

Greedy order: each step supplies the function with the largest marginal gain.
"Sole blocker" counts functions for which it is the only missing piece.

| Order | Function | Size | Unlocks | Bytes | Sole blocker of | Ownership range |
|---:|---|---:|---:|---:|---:|---|
| 1 | `animation_advance` (800304C0) | 2,520 | 148 | 48,448 | 148 | Opus (512 B and more) |
| 2 | 8002BADC, paired collision loops | 9,520 | 79 | 30,848 | 7 | Opus |
| 3 | 8005E1FC (gap-audit hold) | 820 | 8 | 2,392 | 2 | Opus |
| 4 | 80082B7C, sequence track | 620 | 5 | 724 | 5 | Opus |
| 5 | 8005FB60 | 860 | 4 | 1,460 | 0 | Opus |
| 6 | 80060A3C | 728 | 3 | 880 | 3 | Opus |
| 7 | 80062010 (gap-audit hold) | 644 | 2 | 300 | 0 | Opus |
| 8 | 80056420 (gap-audit hold) | 404 | 2 | 1,600 | 0 | under 512 B |
| 9 | 80080ADC, sequence track | 612 | 2 | 448 | 2 | Opus |
| 10 | 80047E10 | 876 | 1 | 684 | 0 | Opus |
| 11 | 80036964 | 3,760 | 1 | 368 | 1 | Opus |
| 12 | 80056A8C, the last core function | 708 | 624 | 258,928 | 0 | Opus |

30 game functions (44,264 B) are referenced from recovered C in all. The 23
outside the core reach few functions each; seven are overlay routines (Earth
802ED364, 802EF3F0 and 802ED05C, Temple 802EF6DC, Fortress 802F0DD8 and
802ECF7C, Prison 802F0754, Water 802EFD78, Wind 802EFB68). Only 80056420 and
Temple 802EF6DC are under 512 bytes.

## 4. Full-tree link proof

All 1,240 host-profile v2 objects link into one static, freestanding
executable at -m32 and at -m64 with `--no-undefined`. Every reference that is
not C is bound with `--defsym` to a placeholder, counted by class:

| Placeholder class | -m32 | -m64 |
|---|---:|---:|
| platform routines (canonical) | 64 | 64 |
| game functions | 30 | 30 |
| runtime helpers | 2 | 2 |
| host C runtime (`abs`, `sqrtf`, and `__udivdi3` without 32-bit libgcc) | 3 | 2 |
| target data | 1,651 | 1,651 |

No duplicate definition and no conflicting definition occurs. Nothing is
executed: the link proves that the classified providers are the only missing
pieces, not that the code runs.

## 5. Declaration agreement

[dependency_core.py](../../../tools/dependency_core.py) reads every external
declaration from Clang's AST of every unit, resolves typedefs and compares the
types per name. A function with one C definition is judged call by call:
each other declaration against the definition, as the caller sees it.

| Verdict | -m32 | -m64 | Meaning |
|---|---:|---:|---|
| same ABI | 126 | 110 | signedness, record tags, typedef names, promoted parameters |
| ignored return | 19 | 19 | the caller declares `void` and discards the value |
| unprototyped | 10 | 10 | a K&R `()` declaration; the definition decides |
| narrow return | 5 | 5 | the callee returns `u16` or `s8`, the caller reads `int`: x86 leaves the upper bits unspecified |
| pointer-integer | 0 | 16 | a pointer against an integer of another size |
| reinterpret | 38 | 38 | one data symbol read with different element types: byte order matters on a little-endian host |
| arity | 6 | 6 | caller and definition disagree on the number of parameters |
| class | 10 | 10 | a value read from a `void` function, or integer against floating point |
| width | 1 | 1 | `field_800BF2EC`, `u16` against a union |
| **hazards** | **60** | **76** | |

The narrow returns are `controller_test_toward_input`, `enemy_level_chance`,
`func_8002BA04`, `sfx_pan_at_fixed_x` and `strike_test_contact_by_index`.
Pointer-integer at -m64 includes `controller_opponent_side` (defined as
returning `byte *`, declared `int` elsewhere) and `draw_peek_node` (`Prim *`
against `u32`). Delta VIII's ten LTO symbols are all in this list; five of
them (`D_802E729C`, `actor_history_side`, `input_test_extra_buttons`,
`scene_floors`, `scene_trigger`) differ only in record tags or signedness and
have the same ABI at both widths.

**Cross-check.** A GCC LTO link of all 1,240 units with
`-Wlto-type-mismatch` flags 119 names at -m64 (118 at -m32). 118 of them are
in the AST list. The AST list is larger because LTO compares only definitions
and declarations that reach the link, and stays silent where GCC considers the
types compatible. The one name only LTO reports, `field_801AE720`, is declared
everywhere as `SlotView[]`, but `SlotView` is a different local record in
`earth_omega_802efbe4.c` and `temple_gates.c` than in `actor_slots.h`. Both are
8 bytes with different members, so the AST sees one spelled type.

## 6. Layout at member granularity

Delta VIII flags a unit when its own code uses a record whose -m64 layout
differs anywhere. Here a unit counts only if it reads a member whose offset
differs from the Clang o32 target, or depends on the size of a record whose
size differs (`sizeof`, indexing, pointer arithmetic, copies).

| At -m64 | Units |
|---|---:|
| Record-level flag (Delta VIII) | 870 |
| Member level: a moved member, a changed size or a member the table cannot place | 866 |
| … reads a moved member | 859 |
| … depends on a changed size | 158 |
| Flagged only by the record-level method | 4 |

At -m32 no unit qualifies. The hazard is genuine: `Actor` starts with
`next` and `field4`, `Controller` with `next`, all pointers, so nearly every
member after them moves. The members read by the most units are
`Controller.actor` (425), `Actor.x` (331), `Controller.args` (280), `Actor.y`
(230), `Controller.action` (199) and `Actor.render` (192). A 64-bit host
needs the explicit address model of Delta IV and VI, compact 32-bit handles
for record pointers, or decoded records. A -m32 host build keeps the target
layout and remains the verification oracle.

## 7. Tracker and history

`tracker/records/dependency-core.tsv` holds one row per merged tree and method,
written only by `dependency_core.py --at`. Generator 1.4 reads it as the
optional `dependency_core` field and shows a "Native dependency core" panel
under "Native readiness". The platform identities describe the ROM, not a
tree, so every row uses the same table.

| Milestone | Unit core | Function core | Link-closed (v1 / v2) | Platform layer | Portability ceiling -m32 / -m64 | Game functions referenced | Declaration hazards -m32 / -m64 | Layout units, record / member | Full-tree link |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| Omega XIII ([#156](https://github.com/smeagol44/MKMSZ-Decomp/pull/156)) | 373 units | 110 functions | 831 / 835 | 1,320 | 1,326 / 1,326 | 31 (44,908 B) | 60 / 76 | 900 / 896 | both widths |
| Atlas I ([#163](https://github.com/smeagol44/MKMSZ-Decomp/pull/163)) | 363 | 110 | 831 / 835 | 1,320 | 1,326 / 1,326 | 31 (44,908 B) | 60 / 76 | 868 / 864 | both widths |
| Omega XIV ([#164](https://github.com/smeagol44/MKMSZ-Decomp/pull/164)) | 363 | 110 | 831 / 835 | 1,320 | 1,326 / 1,326 | 30 (44,264 B) | 60 / 76 | 869 / 865 | both widths |
| Aurora I ([#168](https://github.com/smeagol44/MKMSZ-Decomp/pull/168)) | 363 | 110 | 831 / 835 | 1,320 | 1,326 / 1,326 | 30 (44,264 B) | 60 / 76 | 869 / 865 | both widths |
| Sigma III ([#169](https://github.com/smeagol44/MKMSZ-Decomp/pull/169)) | 363 | 110 | 831 / 835 | 1,321 | 1,327 / 1,327 | 30 (44,264 B) | 60 / 76 | 870 / 866 | both widths |
| Delta VIII ([#170](https://github.com/smeagol44/MKMSZ-Decomp/pull/170)) | 363 | 110 | 831 / 835 | 1,321 | 1,327 / 1,327 | 30 (44,264 B) | 60 / 76 | 870 / 866 | both widths |
| Aurora II ([#171](https://github.com/smeagol44/MKMSZ-Decomp/pull/171)) | 363 | 110 | 831 / 835 | 1,321 | 1,327 / 1,327 | 30 (44,264 B) | 60 / 76 | 870 / 866 | both widths |

The per-function core and the ceiling barely move across these trees: Atlas I
regrouped units, which changes the unit core (373 to 363) but not the code.
At Omega XIV one fewer game function (644 B) is referenced, and Sigma III's
Fire unit adds one closed function.

Native readiness rows for Delta VIII and Aurora II (method delta8-v1) were
added with `native_readiness.py --at`. Both equal the Sigma III row: neither
changed a source file, a manifest or the fixtures that the verified level
reads. Every row in both tables was recorded, or re-recorded, by the
fail-closed code of §Reproduce, so each comes from a complete measurement.

## 8. Remaining blockers, ranked by impact

Ranked by exact functions gained at -m64, then by cost.

| Rank | Blocker | Kind | Gain | What removes it |
|---:|---|---|---|---|
| 1 | Host platform layer: 64 routines, 37 of them in the core | portability | +486 functions (835 to 1,321) | Aurora: scheduler, timers and messages; controller queries; Controller Pak storage; VI events; RSP task and audio boundaries; no-op cache maintenance; a critical-section model for the interrupt routines; host `vsprintf` after a format check |
| 2 | `animation_advance` | reverse engineering | +148 functions, sole blocker of all of them | Opus |
| 3 | The other six core game functions | reverse engineering | +79 for 8002BADC, then single digits until all seven land: +825 together (1,327 to 2,152) | Opus |
| 4 | 64-bit layout of `Actor` and `Controller` | portability | 866 units carry the flag | the address model or compact handles; -m32 as oracle |
| 5 | 76 declaration hazards at -m64 | portability with matching review | needed for any combined native build | one canonical declaration per symbol, the 5 narrow returns first |
| 6 | Target data image: 1,651 symbols, 38 read with different element types | portability | needed before closed code runs on real data | resolve by scope and address; swap byte order per access, not per symbol |
| 7 | Two runtime helpers | portability | +6 functions | host 64-bit arithmetic after a fixture confirms quotient, remainder and zero divisors |
| 8 | 23 game functions outside the core | reverse engineering | small, mostly overlays | matching campaigns, as scheduled |

The 18 C99 units, the 5 misnamed libultra routines and the duplicated label
are no longer blockers: the first are solved by host profile v2 and the
others were artifacts of the earlier method.

## 9. Recommendations

1. **Use the portability ceiling to choose production code for a linked
   native library, not the core.** 1,327 functions in 826 units link once a
   platform layer exists, without recovering any more game code. Aurora II's
   player projection is runtime evidence and earns no ladder credit; the
   ceiling says which unmodified units could be linked beside it, and the
   function graph names the platform services each one needs. Delta VIII's
   proposed 100-function library remains a separate proposal, and the
   ceiling shows it is well within reach.
2. **Build the platform layer by service, ordered by gain.** The function
   graph names which routines each closed function needs; the report's
   `platform` keys group them. Cache maintenance and the interrupt routines
   are trivial on a host and appear in the core.
3. **Ask Opus for `animation_advance` first.** It is the one game function
   with a large independent gain. The remaining six core functions are worth
   recovering together: their value appears only when the last one lands.
4. **Add the identified routines to the SDK manifests in a reviewed change.**
   `config/sdk.tsv` is shared production data, so this campaign does not edit
   it. `external_sdk.py` can confirm byte equality where it builds the
   routine.
5. **Replace Delta VIII's ten-symbol declaration list with this tool's list.**
   The five narrow returns are cheap to fix in a host-only canonical header and
   cost nothing in matching. The 16 pointer-integer cases need the address
   model decision first.
6. **Keep both readiness tools.** `native_readiness.py` keeps its ladder and
   ledger; `dependency_core.py` is the method to measure the core and its
   blockers. Recording a row with both when a campaign changes what compiles
   or links remains a proposal for the owner's decision.

## Verification

| Check | `main` 3c0c3a9 | This branch |
|---|---|---|
| `tools/native_readiness.py` | 1,222 / 831 / core 363, as Delta VIII | unchanged, not modified |
| `tools/dependency_core.py --row` | — | full run at both widths, §1–6; AST read for 1,240 of 1,240 units; full-tree link passes at both widths |
| `dependency_core.py --at`, seven merged trees | — | ledger rows in §7, all re-recorded by the fail-closed code with identical values |
| `tools/platform_identity.py --rom --scan` on the user's ROM (SHA-256 `9c18254a…ffc6`) | — | 14 of 14 rules verify, each rejects the other 13; no game routine matches |
| `tests.host.test_dependency_core` | — | 25 passed: identity rules on synthetic routines, providers, graph, declarations, profile v2, a synthetic tree end to end, and partial evidence (one or every AST failing, links not run, partial options) refused as a ledger row |
| `tests.host` (all host suites) | pass | 97 passed, 2 skipped (cc1) |
| Tracker validation and tests | pass | `tracker_data.py --check`, the static build and the new panel rendered from it pass; tracker tests pass, including the new ledger validation; the Chrome smoke test runs in the tracker workflow |
| `progress_dashboard.py --check` | pass | pass, no metric change |
| `make test` | Aurora I receipt | 190 loaded here; 150 errors and 2 failures, all from `unicorn`, `pyelftools`, `rabbitizer` and `rapidfuzz`, which this host lacks and whose installation needs the owner's approval. Every test that imports passed, including the host, tracker and documentation suites. Media-free CI installs them |
| Three ROM builds (`make n64-check`) | Delta VIII receipt | **not run**: the pinned toolchain is not installed here and installing the repository's packages needs the owner's approval. No source, manifest, layout or build input changed |
| Byte equality of the 14 identities with SDK objects | — | **not run**: needs the pinned IDO and ultralib setup |

## Limitations

* Link closure is static. Placeholders prove that references resolve, not
  that the code runs. References through function pointers in target data,
  and computed calls, are invisible to the graph.
* Identifications are structural. A rule states a routine's contract; it does
  not prove byte equality with a particular libultra release.
* The declaration classification reads spelled types after typedef resolution.
  It does not see how a caller uses a returned value, so "class" and
  "ignored return" are judged from declarations alone.
* Member-level layout use comes from Clang's AST of the unmodified unit; a
  hand-computed byte offset is invisible to it.
* GCC 13.3 and Clang 18.1 on Linux x86-64 only. No 32-bit libgcc was
  available, so `__udivdi3` is a placeholder at -m32.

Tracker: new dependency-core ledger with seven rows (Omega XIII, Atlas I,
Omega XIV, Aurora I, Sigma III, Delta VIII, Aurora II), generator 1.4 and a
"Native dependency core" panel; native readiness rows for Delta VIII and
Aurora II. No matching,
portability ledger or milestone change.

## Provenance

Measured on 22 December 2026 with GCC 13.3.0 and Clang 18.1.3 (Ubuntu 24.04,
x86-64), Python 3.13. No ROM, image, asset, instruction listing or compiler
output is committed.
