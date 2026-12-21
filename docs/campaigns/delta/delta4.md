# Operation Delta IV: portability foundations

Research and diagnostic tooling only. No file under `src/`, no manifest row,
function, byte or build input changes. The base is merged `main` at
`18f88d0` (Omega XIII, [#156](https://github.com/smeagol44/MKMSZ-Decomp/pull/156)).
This is not the start of a native port. Nothing here builds, links or runs
game code on a host. Every count below is a compiler diagnostic, a lexical
presence count or a synthetic fixture result. None of them is a portability
percentage, and they must not be added up into one.

## Result

1. **The two Omega XIII rejection counts have unrelated causes, and neither
   is mainly a compiler incompatibility.**
   * All 18 units rejected at `-m32` fail on C99 diagnostics that GCC 14
     turned into errors: implicit function declarations (18 sites in 12
     units), integer-pointer conversions without a cast (10 in 4) and
     incompatible pointer arguments (6 in 2). GCC 13 only warns and rejects
     none. The probe now requests these errors explicitly. With that change,
     GCC 13.3 reproduces every host row of the Omega XIII receipt exactly
     (18/979 rejected, 457/483 alignment, 0/879 and 0/881 pointer casts,
     18, 6 and 15). GCC 14.2 itself was not run here.
   * Every one of the 979 units rejected at `-m64` hits at least one of
     **21 struct layout assertions**. 961 fail only on layout assertions.
     The remaining 18 are the C99 units above, which fail at both widths
     and also hit a layout assertion at `-m64`. No other kind of error
     occurs at either width. `Actor` and `Controller` in
     [actors.h](../../../src/n64/include/actors.h) reject 917 units, and 816 of them have no
     other error.
2. **Pointers are the only cause of 64-bit layout change, measured against
   the period compiler.** The new [layout probe](../../../tools/layout_probe.py)
   compares 168 aggregate types under the pinned GCC 2.7.2 `cc1` with host
   `-m32` and `-m64`. All 80 sizes named by layout assertions agree with the
   target compiler. At `-m64`, exactly the 69 pointer-bearing types differ and
   no other type does. At `-m32`, sizes and member offsets all agree. Only
   `Controller` and `Corner` differ, in alignment, because o32 aligns
   `long long` to 8 and i386 to 4. At Task 7 the same difference changed
   `Controller`'s size and rejected 78 units at `-m32`.
3. **The syntax probe understates code generation.** Compiled to a host
   object, 113 units fail at `-m32`: 95 bind variables to MIPS registers
   (`register int x __asm__("$16")`), 2 name MIPS registers in asm clobbers and
   18 are the C99 units. At `-m64` GCC stops generating code after the layout
   errors, so only 3 register bindings show. The real number is hidden until
   the layouts are resolved.
4. **Most direct pointer-width conversions come from a few shared contracts.**
   Of 881 integer-to-pointer sites at `-m64`, 170 convert the `int` returned
   by `arena_bump_alloc` and 105 come from the two `TARGET_AT` macros. Of 879
   pointer-to-integer sites, 97 pass a function's address as an integer.
   In both directions, 132 sites read or store `Controller` argument words. Together the
   pointer-width sites reach 531 functions, 524 of them exact.
5. **Synthetic experiments support an explicit target-address model and rule
   out the shortcuts.** A big-endian image read through 32-bit target
   addresses gives the same results as records decoded into host
   structures, against an independent Python oracle. A native overlay, a
   host bit field and a host halfword lane each give the wrong value on a
   little-endian host. A misaligned stream word and a shift by 32 or more
   both fail under UBSan. A deliberately reversed byte order is detected.
6. **There is now a same-method trend.** The probe, audit and layout probe
   were applied to seven merged milestones from Task 7 to Omega XIII and
   recorded in the [portability ledger](../../../tracker/records/portability-history.tsv),
   which the tracker shows.

## Reproduce

From the repository root with Python 3.11+, host GCC with `-m32` and `-m64`,
and `make setup` for the pinned `cc1`:

```sh
make host-diagnostics            # probe, audit with objects, layout probe, fixtures
python3 tools/portability_audit.py --objects   # only the audit
python3 tools/layout_probe.py --no-target       # host only, without cc1
python3 tools/portability_history.py --at "Omega XIII:156:18f88d0df96d3e43b3b75b53b729f2278ef28ebc"
PYTHONPATH=tools python3 -m unittest tests.test_portability_audit -v
```

Outputs go to `build/portability.json`, `build/portability-audit.json`,
`build/layout-probe.json` and `build/portability-experiments.json`. None
needs a ROM or private media.

## Baseline

| Measurement on `18f88d0` | Value | Method |
|---|---|---|
| Exact functions | 2,253 / 2,253 attempted | `make n64-check` |
| Matching bytes | 721,472 / 811,908 mapped CPU (88.8613%) | same |
| ROM builds | assembly, mixed and external SDK identical to the clean image | same, SHA-256 `9c18254a…ffc6` |
| Translation units | 1,288 | host probe |
| Rejected units | 18 at `-m32`, 979 at `-m64` | `tools/portability.py`, GCC 13.3 |
| Strict alignment sites | 457 at `-m32`, 483 at `-m64` | same |
| Pointer-to-integer / integer-to-pointer sites | 879 / 881 at `-m64` | same |
| Host object failures | 113 at `-m32`, 982 at `-m64` | `portability_audit.py --objects` |

The matching figures confirm the Omega XIII baseline. Diagnostic sites are
deduplicated by file, line, column, level and option.

## Portability inventory

Each category has a stable ID in `build/portability-audit.json`. "Kind" says
whether shared infrastructure can address it or whether it needs semantic
knowledge of the code first.

| Category | Measured prevalence | Root cause | Kind |
|---|---|---|---|
| Layout assertions | 21 sites, 32 failing type sizes, all 979 `-m64` rejections | pointer members in target records | infrastructure to detect, semantics to resolve |
| Pointer to integer | 879 sites, 309 units | pointer values passed or stored as `int`/`u32` | mostly semantic |
| Integer to pointer | 881 sites, 266 units | `int` allocator results, argument words, address arithmetic | mostly semantic |
| Strict alignment | 457 sites at `-m32`, 171 units, 199 functions | `u32 *`, `int *` and `short *` casts over byte streams | infrastructure (decoders) |
| C99 strictness | 34 sites, 18 units | missing prototypes and conversions without casts | semantic (signatures) |
| Old-style declarations | 15 sites, 10 units | `()` parameter lists | semantic (signatures) |
| Register bindings | 220 sites in 103 functions, 95 units fail objects | GCC 2.7.2 register allocation pinned for matching | matching-only, keep out of host builds |
| Inline asm | 126 statements in 69 functions | barriers and MIPS operations | per-site review |
| Target address literals | 38 KSEG0 and 29 KSEG1 constants | fixed RAM and hardware addresses | infrastructure (address model) |
| Target access macros | 110 uses in 38 functions | unsigned guest-address arithmetic, zero-base access | infrastructure plus open semantics |
| libultra calls | 82 sites in 25 functions | OS, PI, SI and VI services | platform boundary, deferred |
| Computed goto | 1 vector of 25 labels in `player_process` | GNU label addresses | portable under GCC or Clang, not MSVC |
| Bit fields | 3 types in `sequence.h` | allocation order follows byte order | infrastructure (explicit masks) |
| Overlays | 8 overlay scopes, 250 exact functions | repeated VMAs, overlay addresses stored in words | semantic (scope-aware addresses) |
| Uncredited code | 70,272 B unresolved, 19,820 B SDK, 344 B context | assembly or external code | out of scope here |

Several earlier questions resolve cleanly. The source uses no plain `long`, so
LP64 changes only pointers. Integer widths of `char`, `short` and `int` are
the same on both hosts. Plain `char` appears in 29 files. In the one
IDO-compiled unit, it only declares external arrays, and the external SDK is
already compiled with `-funsigned-char`. A host build has to pass the same
flag wherever the target did. `float` and `double` appear in 49 and 16 files.
Floating-point equivalence was not measured.

## Root causes of host compilation failures

### 64 bits: layout assertions, then everything behind them

The assertions are deliberate. They protect target layouts that matching code
depends on, so a rejected unit is a correct refusal, not a host defect. The
error roots form 41 combinations. The largest is `Actor`+`Controller` alone
(816 units). Audio (`Synth`, `SynthFilter` and the delay types) blocks 54
units on its own, and `DrawNode`, the particle types and `Pickup` follow.
`portability_audit.py` writes every combination, so a later change can be
measured against it.

Removing an assertion would hide the layout change, not fix it. The
pointer members are the root cause. `Controller` has 19 pointer-bearing
members, `Synth` 10 and `Actor` 8. Most of them are typed, so a 64-bit host
layout is well defined, but it is not the target layout. The question is
whether any code reads such a record as bytes or by fixed offset. The
`TARGET_AT` sites, the argument words and the `field6xx` members of
`Controller` all suggest that some does.

Five assertions take the form `sizeof(void *) != 4 || ...`. On a 64-bit host
they pass without checking anything, although all five types change size
(`OSTask` 64 → 120 bytes). The layout probe now checks those types on every
host. The policy question for the gated form is listed below.

### 32 bits: compiler release and register bindings

The 18 C99 units are 15 work-package units and three segment files.
Each fix is a declaration. An added prototype can change argument promotion
under GCC 2.7.2, so each needs the callee's real signature and a ROM check.
That is semantic work. Register bindings are the next barrier at `-m32` and
exist only to reproduce the period compiler's allocation. A host build would
compile the same functions without them, which needs a build-side decision,
not a source edit.

### Direct pointer-width sites

`portability_audit.py` groups each site by the macro written at the caret, or
by the operand of the cast:

| Direction | Group | Sites | Functions (exact) |
|---|---|---|---|
| int → pointer | project macros (`TARGET_AT` 78, `DRAW` 45, `LOAD` 28 …) | 334 | 101 (98) |
| int → pointer | call results (`arena_bump_alloc` 170, `draw_peek_node` 13 …) | 215 | 75 (75) |
| int → pointer | stored words (`args` 53, `arg0` 16, `field680` 12 …) | 117 | 104 (104) |
| int → pointer | integer variables / address arithmetic | 111 / 104 | 66 / 70 |
| pointer → int | pointer values | 426 | 239 (237) |
| pointer → int | project macros | 218 | 82 (79) |
| pointer → int | function addresses / argument-word stores / object addresses | 97 / 79 / 59 | 78 / 64 / 24 |

The pattern is consistent. Target code passes pointers through 32-bit
integers on purpose: allocators return integers, processes inherit eight
argument words, and callbacks are registered by address. A host must keep
those values 32 bits wide. It needs a defined mapping from them to host
objects, not a wider integer type.

### Alignment

Of the 457 alignment sites at `-m32`, 158 are inside project macros and 235
cast to `u32 *`, `int *` or `short *`. These are byte-stream and record
decoders reading big-endian data. On x86 the unaligned load works, but it
reads the wrong byte order. On a strict-alignment host it can trap. Both are
covered by the stream experiment below.

## Experiments

All are synthetic and live in [experiments/portability](../../../experiments/portability).
The runner writes a 1 KiB big-endian image with five 24-byte records in
non-sequential order at `0x80100000`. One partner word points outside the
segment. One handler word holds an address with no mapping. The runner
decodes the image in Python and compares all 33 output lines.

| Question | Approaches | Result at `-m64` |
|---|---|---|
| Pointer-bearing records | A native overlay, B explicit model (`TargetAddr` + accessors), C decode into host records | A: size 32 instead of 24, argument words at 12 instead of 8, wrong byte order. B and C agree with the oracle on all five records. |
| Pointers in integer words | widen, or keep the 32-bit value and resolve it | Resolving keeps the stored value exact. The unknown partner is counted as a fault, not dereferenced. |
| Function addresses in words | host pointer, or address-keyed table | The table preserves the word and reports the unmapped address. |
| Byte streams | cast, `memcpy` + swap, byte assembly | The last two agree on all four words at an odd offset. The cast fails under UBSan. |
| Halfword lanes | host `u16` at +2, target rule | The host lane is wrong on little-endian. The target rule agrees. |
| Bit fields | target declaration overlaid on the host word, explicit masks | The overlay misreads all three fields. Masks agree. |
| Shift amounts | raw C shift, explicit `& 31` | The raw shift by 32 fails under UBSan. The explicit rule matches MIPS `sllv`/`srav`. |
| Negative control | byte order reversed in the model | Mismatches detected. |

Tradeoffs:

* **B, an explicit model**, preserves stored values and makes every
  unestablished access visible. It costs an accessor at every read, and
  code must be written against it. It suits host tests of established
  contracts.
* **C, decoding into host records**, gives natural C at the point of use but
  needs a complete, reviewed field map and an encoder for anything written
  back. The fixture writes back only the changed field and checks the
  whole image hash. A record whose fields are not fully understood cannot
  be decoded safely.
* **A, native overlays**, is what matching source does, and is correct only
  on the target.

The 32-bit profile did not run. This host has no 32-bit C library, so neither
compiling nor running the fixture at `-m32` was possible. The explicit-width
mirror's offsets are also checked by `_Static_assert` at compile time.

## Implemented diagnostics and improvements

* [portability.py](../../../tools/portability.py) requests the GCC 14 default
  errors explicitly when the compiler supports them. Rejected-unit counts no
  longer depend on the GCC release. Options are recorded without the
  `-Werror=` prefix, so the receipt keys are unchanged.
* [portability_audit.py](../../../tools/portability_audit.py) classifies every
  diagnostic site. It attributes rejected units to error roots and their
  combinations, groups pointer-width and alignment sites by macro or operand,
  attributes sites to functions and exact matches, and with `--objects`
  compiles every unit to a host object. It also counts lexical target
  dependencies and assigns units to tiers (below).
* [layout_probe.py](../../../tools/layout_probe.py) reads sizes, alignment and member
  offsets from `.comm` directives emitted by the target `cc1` and host GCC.
  Nothing is linked or executed. It checks every layout assertion against
  the target compiler, including the gated ones.
* [portability_experiments.py](../../../tools/portability_experiments.py) and the
  fixture, with an oracle, hazards and a negative control.
* [portability_history.py](../../../tools/portability_history.py) and the
  [ledger](../../../tracker/records/portability-history.tsv), method `delta4-v1`.
  It applies the current tools to a milestone's tree in a temporary worktree.
* `make host-diagnostics`, plus individual targets. The existing `quality`
  goal is unchanged.
* Tracker generator 1.2 reads the ledger as the optional `portability` field
  and shows a "Host portability diagnostics" panel. The existing audit
  receipt is unchanged.
* [tests/host/test_portability_audit.py](../../../tests/host/test_portability_audit.py)
  covers classification, cascades, objects, layouts against `cc1` (skipped
  without `make setup`) and the fixtures. One tracker test covers ledger
  validation.

### Unit tiers

`portability_audit.py` places each unit in one tier. This is a planning aid,
not a score:

| Tier | Units | Exact functions | Exact bytes |
|---|---|---|---|
| No host diagnostic at either width and no lexical target dependency | 249 | 369 | 49,896 |
| As above, except that every `-m64` error is a layout assertion | 498 | 779 | 144,964 |
| Other | 541 | 1,105 | 526,612 |

The first tier is mostly audio and pure computation. Compiling cleanly does
not make code portable. Such a unit can still read big-endian target data
through a pointer. It is where an independent host test of an established
contract is cheapest to try.

## Trend

Same method (`delta4-v1`, GCC 13.3), applied to each merged tree:

| Milestone | Units | `-m64` rejected | Layout only | `-m32` objects | Register bindings | Types differing at `-m64` |
|---|---|---|---|---|---|---|
| Task 7 (#9) | 130 | 78 | 74 | 79 | 1 | 7 of 7 |
| Omega VII 9 (#120) | 1,118 | 879 | 860 | 75 | 56 | 47 of 100 |
| Omega VIII 9 (#131) | 1,168 | 890 | 871 | 78 | 59 | 48 of 104 |
| Omega X (#150) | 1,236 | 941 | 923 | 94 | 76 | 61 of 140 |
| Omega XI (#151) | 1,244 | 949 | 931 | 99 | 81 | 65 of 144 |
| Omega XII (#155) | 1,271 | 970 | 952 | 108 | 90 | 68 of 154 |
| Omega XIII (#156) | 1,288 | 979 | 961 | 113 | 95 | 69 of 168 |

Counts grow with matched C, as expected. Register bindings grow faster than
units, which suggests that matching harder functions increasingly relies
on them. Layout assertions grew from 4 to 67, so more records are protected.
The Omega XII row reproduces XIII's report of 428 alignment sites before
that campaign.

## Before and after verification

| Check | `main` 18f88d0 | This branch |
|---|---|---|
| `make n64-check` (three ROMs, census, dashboard, mixed = external report) | passed, all three identical | passed, all three identical |
| Exact functions / bytes | 2,253 / 721,472 | 2,253 / 721,472, growth check +0 |
| Host probe | 18 / 979 rejected | identical |
| `make test` (media-free) | not rerun | 301 passed, 0 failed, 0 skipped |
| Tracker validation and tests | — | `tracker_data.py --check`, 18 tracker tests passed |
| Browser smoke test | not run locally | left to the tracker workflow |
| Fixture `-m32` run | — | not run: no 32-bit C library on this host |

## Outstanding semantic dependencies

These belong to Sigma or a later Omega campaign. They are listed because
portability work cannot proceed past them without guessing:

1. **Allocator return contracts.** `arena_bump_alloc`, `draw_peek_node`,
   `func_80031DDC` and `audio_arena_allocate` return integers that callers
   treat as pointers (204 sites). Is each one an address, an offset or a
   handle?
2. **Argument word typing.** `Controller.args[8]`, `arg0`, `stream` and
   `field680` carry both integers and pointers ("Non-actor processes can pass
   integers here"). A host needs the type of each word per process.
3. **Callback registration.** 97 sites pass function addresses as integers.
   The receiving parameter types and whether any consumer compares or
   prints the value decide whether an address table is sufficient.
4. **Untyped `Controller` and `Actor` members.** `field63C`–`field67C` and
   similar are pointer-bearing in the layout probe, and their owners are not
   known.
5. **Stream formats.** The 457 alignment sites read byte streams whose
   formats belong to animation, resource and audio semantics. Shared
   decoders need those formats first.
6. **Zero-base target access.** [Omega XII](../omega/12/omega12-low-access.md) leaves the
   outcome of a failed allocation's access unestablished. A host model must
   report it and must not define it.
7. **Overlay-relative addresses.** Words holding `0x802E…` addresses mean
   different things in eight scopes. A scope-aware mapping needs to know
   which words are overlay-relative.
8. **Bit-field records** in `sequence.h`: confirm the target bit order of each
   field before writing masks.

## Roadmap

In priority order. Each step should stay small and reviewable:

1. **Keep measuring.** Run `make host-diagnostics` at campaign close and add a
   ledger row with `portability_history.py` for each recorded milestone. Run
   the layout probe whenever a shared record changes. It also checks the
   five gated assertions.
2. **Decide the gated-assertion policy.** Either keep `sizeof(void *) != 4`
   gating and rely on the layout probe at 64 bits, or make every assertion
   unconditional. This changes no matching code, but it needs agreement first.
3. **Start independent host tests in the first tier.** Pick a component with
   a contract already established by an Omega report, such as a pure math
   or decode routine. Test it against the explicit model, in experiments,
   without modifying its source.
4. **Settle allocator and argument-word contracts with Sigma** (dependencies 1
   to 3). These cover about 500 pointer-width sites. The address model can
   follow them.
5. **Endian-aware decoders for one stream format** once its format is
   documented. They replace the cast pattern in host tests only.
6. **Defer** a general target-address abstraction in production source, a
   hardware or OS abstraction layer, an overlay loader, renderer and audio
   backends, and any build profile that strips register bindings. None is
   justified until steps 3 to 5 show which contracts hold.

## Limitations

* The audit is lexical where it attributes sites to macros, operands and
  functions. Function spans use a brace heuristic, and a site inside a
  macro defined in another file is grouped by the macro written at the caret.
* Layout comparisons cover named members of typedef'd aggregates. They do
  not cover bit-field allocation, byte order or anonymous nested members.
* Host diagnostics come from GCC only. Clang and MSVC were not measured.
  MSVC has no label addresses or GNU statement expressions.
* Floating-point behavior, timing and the external SDK were not examined.
* The trend applies today's tools to old trees. It is comparable within the
  `delta4-v1` method only, not with receipts made by other methods.

## Provenance

Measured on 21 December 2026 with GCC 13.3.0 (Ubuntu 24.04, x86-64), Python
3.13 and pycparser 3.00. The pinned GCC 2.7.2 `cc1` came from `make setup`.
`make n64-check` used the private USA Rev. 0 image and ultralib `e24c836`.
No ROM, image, asset or compiler output is committed.
