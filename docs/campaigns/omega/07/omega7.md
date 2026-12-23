# Omega VII · N64 production ledger

Begin at merged `8f14f4a` after [Omega VI](../06/omega6.md). All numbers are
cumulative proposals until reviewed and merged. The denominator remains
811,908 mapped CPU bytes. The first whole instruction at 80% requires
649,528 verified bytes. Count complete matching functions once per bank.
Retain the two C fallbacks in the compiler report, with assembly in the ROM.

| Batch | Added functions | Added bytes | Exact functions | Exact bytes | Coverage | Gap |
|---|---:|---:|---:|---:|---:|---:|
| Intake | 0 | 0 | 1,960 | 567,004 | 69.8360% | 82,524 |
| 1 | 5 | 1,964 | 1,965 | 568,968 | 70.0779% | 80,560 |
| 2 | 6 | 5,040 | 1,971 | 574,008 | 70.6987% | 75,520 |
| 3 | 7 | 2,464 | 1,978 | 576,472 | 71.0021% | 73,056 |
| 4 | 8 | 4,004 | 1,986 | 580,476 | 71.4953% | 69,052 |
| 5 | 5 | 4,916 | 1,991 | 585,392 | 72.1008% | 64,136 |
| 6 | 2 | 2,304 | 1,993 | 587,696 | 72.3846% | 61,832 |
| 7 | 5 | 824 | 1,998 | 588,520 | 72.4860% | 61,008 |
| 8 | 3 | 1,324 | 2,001 | 589,844 | 72.6491% | 59,684 |
| 9 | 6 | 2,132 | 2,007 | 591,976 | 72.9117% | 57,552 |
| 10 | 1 | 880 | 2,008 | 592,856 | 73.0201% | 56,672 |

## Verification

Use separate clean working directories and the [pinned verification
workflow](../../../targets.md). Save the intake report outside the build directory.
Set `ROM` and `ULTRA` to private paths as described there.

```sh
make n64-check OMEGA6=1 PREVIOUS="$SAVED"
make test
make quality
python3 tools/progress.py --census
```

The campaign uses the same complete intake report as Omega VI. Compare
each later batch against its predecessor with
`python3 tools/verify_growth.py "$PRIOR"` as well. Each static finding
below is for N64 USA Rev. 0. Retain [semantic holds](../../tasks/task13.md), shift
holds, scope identities and the [current approach](../../../current-approach.md).
No game data or PS1 code is part of a promotion.

## Batch 1 · Resident decisions and display, Wind trigger

The [distance decision](omega7-early.md) and [random comparison](omega7-render.md)
add 648 bytes. The [glyph renderer](omega7-glyph.md) and
[counter process](omega7-battle.md) add 1,192. The [Wind process](omega7-earth.md)
adds 124 including its frame-specific restore. The 14 selected units
produced 21 exact functions. The glyph header fixes the argument type
at the call sites, and the two new bindings are recorded in the
[register ledger](../../../register-constraints.md). No change to the allocation
policy, queue capacity or scheduler is implied.

## Batch 2 · Actor update, decisions and stage processes

The [actor strip](omega7-strip.md) contributes 1,112 bytes from the
800184F0 call. The [decision tables and restart](omega7-early.md)
add 2,204. The [Water trigger scan](omega7-water.md) adds 1,116 and
the [Fortress award loop](omega7-earth.md) adds 608. All 40 outputs
in ten selected units matched, including the existing stubs. The
two overlay routines preserve incoming register state on the specific
paths described in the ledger. They ignore clone results.

The 640-byte [aim trial](../../../../experiments/omega7/aim.c) reproduced
the instructions, including both divide traps. The possible signed
overflow keeps it outside the manifest and all totals above.

## Batch 3 · Cross-build entry evidence

Seven previously unanchored N64 functions now have independent evidence
for their boundaries. The [byte scalers](omega7-scaling.md) have 13
direct calls across the two PS1 entries. The [capture and triple routines](omega7-paired.md)
and [three processes](omega7-loops.md) use ordered surrounding frames
and distinctive behavior across independent builds. Live N64 use remains
unknown. See the individual reports for required inputs and differences.
The neighboring holds at 8005D9EC and 80063080 stay in assembly.

All seven functions in five units match with GCC -O2. The two replay
commands exercised 37 scripted cases per machine and another 15 on N64,
including empty and occupied pools. In particular, 8005DDF8 explicitly
transfers control on allocation failure. No new allocator guarantee or
platform equivalence is assumed.

## Batch 4 · Thread startup, drawing and path search

The [resident startup and display](omega7-early.md) work recovers
the 80000450 game entry after the assembly trampoline. The SDK saves
an initial stack pointer 16 bytes below each supplied top. The shared
thread declaration gives all callbacks their unused pointer parameter.
The swap uses the published slot, with no change to the effect of
stray messages. [Draw setup](omega7-draw-start.md) preserves address
conversion on the 32-bit target. [Path search](omega7-render.md)
uses the existing spline convention and GCC -O2 -g to keep the sampling
and rounding order. [Fire and Earth](omega7-earth.md)
use bank-specific process and restart evidence.

All 57 outputs in 20 selected units matched. The new fixed register
is a local allocation for the PAL mode update. Fortress 802EFD2C remains
in assembly pending proof of non-stream producers.
The SDK functions, trampoline and preceding setup data earn no credit.

## Batch 5 · Scenery, panel lifetime and display handoff

[Scene traversal](omega7-scene-tree.md) adds 1,932 bytes on the
actor-update path. The 17 stock inputs establish the shift domain
and 239,524 object references. The alternate path preserves s2 as
machine state even when it skips projection. [Book dispatch and
the single-image page](omega7-render.md) add 2,552 bytes. The stock
resource probe checks allocation lifetimes across forward and rewind
schedules. These results apply only to the documented presentation
phase. The two panel holds remain in assembly. The [type-4 stream
and display submission](omega7-early.md) add 432 bytes.

Nine units produced 43 exact outputs. The register inventory covers
55 constrained functions. Compared with the intake, the source audit
reports 127 signature groups for review, down from 129, and 70 object
groups, unchanged. See the O32 qualifications on the panel call.

```sh
python3 tools/scene_leaves.py "$ROM"
python3 tools/run_trace.py panel_resources "$ROM"
```

## Batch 6 · Image dispatch and Water motion

[8000322C](../../../../src/n64/resident/render/image_dispatch.c) has direct incoming calls including
800185D8 in actor update and 800204E4 in the panels. The aligned header
address arrives in a0. The returned v0 is an address word for known
tags. The frame follows the complete 80003158 body and returns through
80003398, immediately before the type-2 decoder. All six local targets
are independently recorded in [switches.tsv](../../../../config/switches.tsv)
at 800A9FB8. The 24-byte vector is verified and earns zero credit.

* Use the isolated GCC -O2 -g profile. Keeping the 2 and 4 tails together,
  the 1/3 alignment store separate, and extracting both dimensions before
  rounding reproduces the scheduled multiply and the original labels.
  The shared [type-5 declaration](../../../../src/n64/include/fighter_image.h) preserves the
  model layout. The cursor is reloaded after decoding.
* Unknown tags branch from 80003264 to 80003380, which returns the
  incoming s1 bits. Capture a raw word with an empty output, with no
  pointer interpretation or assumed initial value. v0 only constrains
  the cursor copy. The two memory barriers prevent store merging.
* [The stock probe](../../../../tools/traces/render/trace_image_dispatch.py) exercised every
  low byte and the separate 05000000 header twice, with distinct incoming
  s1 words. Real type-2 and type-4 paths decode small synthetic streams.
  Type 5 stops at a stubbed decoder for this dispatch check. Its actual
  implementation was separately rebuilt and compared. This does not
  establish that malformed inputs are safe or reachable.

[Water 802F0A84](omega7-water.md) accounts for 1,936 bytes. Six child
registrations and the first completion flag give a local failure argument.
The stock test covers both selector arms at eight capacities. No earlier
allocator hold is released. In total all 27 outputs in 14 units match.

```sh
python3 tools/run_trace.py image_dispatch "$ROM"
python3 tools/run_trace.py water_motion "$ROM"
python3 tools/trial.py "$ROM" image_dispatch fighter_decoder water_motion water_setup
```

## Batch 7 · Sequence commands

[Two parameter launchers and two slot resets](omega7-sequence.md)
add 512 bytes. The second driver's [voice handler](../../../engineering/ido-bss.md) adds
312. The ten outputs in eight units matched. Three functions use IDO
and two use GCC. The IDO placement check now permits an explicit
unowned leading gap before the first referenced private field. A new
synthetic test rejects bad alignment, overlaps and access to the gap.
No static storage earns matching credit. The existing selector and
allocator holds remain in effect.

## Batch 8 · Scene faces, floor margins and trigger height

Wave two starts at merged `60be711` with the first seven production
batches. The [alternate scene emitter](omega7-scene.md) contributes
880 bytes. The [floor test](omega7-resident.md) adds 160 and the
[trigger callback](omega7-effects.md) adds 284. Three overlay tables
provide the missing entry evidence for the resident callback. Count it
once. Only the emitter uses GCC -O2 -g. The two new constrained
functions are classified in the [register ledger](../../../register-constraints.md).

The eleven complete units below produced 36 exact functions. The
shared scene view preserves the existing tree walker. The emitter's
shift evidence applies only to the word at 8009F718. The separate
selector and allocation holds remain unchanged.

```sh
python3 tools/trial.py "$ROM" scene_faces scene_tree floor_margin trigger_height \
  stage_triggers segment_wp_8003aeac segment_8003_b segment_wp_80004800 \
  segment_wp_800049dc segment_wp_8000bc54 segment_8000_d
```

## Batch 9 · Input, motion and sound dispatch

The [input history dispatcher](omega7-resident.md) adds 728 bytes.
Its indirect edge is a returning callback. The probe exercises the
34 maintained callers and eight destinations. The second side's
closed gate is tested independently of the enabled synthetic cases.
Keep the action installed at 80028F3C in assembly.

The [motion child](omega7-effects.md) adds 616 bytes. Alternate Fire
reads a word eight bytes into the loaded geometry and can pass 43FB
to the send routine. The probe stops at the send boundary. This says
nothing about safe playback or a general guarantee of free controllers.

[Four sequence commands](omega7-audio.md) add 788 bytes under IDO -O2.
Byte fields recover operand order across three commands. The fourth
compares the key through a byte access. The two GCC units use -O2
with [documented bindings](../../../register-constraints.md). All 48 outputs
in fifteen units matched. The isolated 80084C44 callback lacks an
independently established producer and stays outside coverage.

```sh
python3 tools/run_trace.py input_history "$ROM"
python3 tools/run_trace.py geometry_sound "$ROM"
python3 tools/run_trace.py audio_commands "$ROM"
```

## Batch 10 · Texture, palette and slot tables

[80002DC8](../../../../src/n64/resident/render/load_image_package.c) adds 880 resident bytes under
GCC 2.7.2 -O2 -g. It starts immediately after 80002DA8 and its
single return at 80003130 with delay slot ends at 80003138. Both
neighbors match. The census has 29 direct calls and no open edge.
The seven caller units below pass a loaded table in a0 and discard
the result. All 32 outputs in thirteen complete units matched.

* The first two words are image and palette counts. The signed image
  dimensions at +4 and +6 and the slot at +8 agree with the two
  downstream texture constructors. Keep the low-byte width convention,
  the two distinct remainder masks, the repeated cursor alignment steps
  and the volatile counter traffic at sp+20.
* The [shared declarations](../../../../src/n64/include/texture_table.h) cover the four
  upload and reservation wrappers. Each has just one direct call in
  the ROM and no raw address word. The first two receive three extra
  words at sp+10 through sp+18. The reservation calls place one in
  a3 and two on the stack. None is forwarded. Preserve each emitted
  word without assigning it a meaning. The source width is a signed
  halfword loaded into a full register. 8001C058 explicitly narrows
  it when forwarding to the word-width argument of 8001BF70.
  8001C0AC alone has a second sign extension at the slot call site.
  All four pre-existing callee digests are unchanged.
* The [register ledger](../../../register-constraints.md) records s0 as
  incoming state. Every checked table has a positive image count.
  Each overwrites s0 before the palette or slot phase. File 7E or 85
  can reach 8000E9AC. The two panel loads use 5E and 5F.
  The [stock probe](../../../../tools/traces/render/trace_texture_table.py) decodes all
  fifteen files in memory, consumes each exactly to its end, and
  checks 9,048 calls over four synthetic stage and selector settings
  per file. It compares the ordered register and stack arguments,
  mode switches, final state and restoration. Uploads, reservations
  and the final wait are stubbed. This does not verify rendering,
  allocation capacity or malformed input.

```sh
python3 tools/run_trace.py texture_table "$ROM"
python3 tools/trial.py "$ROM" texture_table resources segment_wp_8001c058 \
  segment_wp_8001c1fc segment_wp_8001bf70 segment_wp_8001c110 stage_start \
  stage_start_boss_rooms fortress_start panel_book frontend_start character_select segment_wp_80014308
```
