# Omega XIII collision contracts

These names describe observed N64 operations. No original symbols are implied.
The [excluded strike trial](../../../../experiments/omega11/global_8002BADC.c)
is still outside the manifest. [Omega XI](../11/omega11-collision.md) covers
the allocation hazard. [Omega XII](../12/omega12-collision.md) describes the
two transform branches and the original differential controls.

## The first point can inherit a face edge

[80034F80](../../../../src/n64/resident/math/segment_wp_80034f80.c) tests XY against six faces
even though both input vertices and face anchors also carry Z. A positive
dot product rejects the point. [The normalizer](../01/omega-matrix.md) writes
nothing on zero displacement. The relevant input on that path is two
signed halfwords already on the guest stack. Clearing the output at each
face or at function entry can change the result.

The direct calls at 8002C87C, 8002C8B4, 8002DB2C and 8002DB70 all run
in the same 0xE0-byte strike frame. They are the only four raw JALs
targeting 80034F80 in the clean ROM. The raw J and literal pointer scans
are empty. These scans cannot rule out constructed pointers. With SP
measured inside 8002BADC, the sequence is as follows.

1. The final defensive face uses corners 3, 2 and 6. At 80034EA4,
   [80034E70](../../../../src/n64/resident/math/segment_wp_80034e70.c) writes its first edge's
   Z component, corner 2 minus corner 3, at SP − 0x48 + 0x28.
2. The projected point test supplies SP − 0x40 + 0x20 as the direction
   buffer at 80034FC4. The addresses coincide. Zero XY on the first
   point therefore exposes the edge word as big-endian signed X and Y
   halfwords. An intervening center-distance acceptance can skip this
   point test entirely on the player branch.
3. Subsequent zero vectors inherit the last written direction across
   faces and even across point calls. The per-face empty GCC memory
   output models this existing target storage. It emits no instruction.
   The old byte match alone gave no portable initialization guarantee.
   Recheck both compiled frame layouts after any compiler or source change.
   A host implementation would need to carry the two halfwords explicitly.

In the [bounded Fire probe](../../../../tools/traces/combat/trace_contact_bounds.py) the first
attack point and first defensive anchor have identical XY and distinct Z.
The harness injects rotations, positions and strike descriptors. The
stock execution writes the observed edge itself and overwrites an
unrelated sentinel. Both directions exercise the same rule.

| Attacker | Target yaw | Edge Z | Inherited X, Y | First point accepted | Final query |
| --- | --- | ---: | --- | --- | --- |
| Opponent | 0x400 | 88 | 0, 88 | yes | 0x8000 |
| Opponent | 0xC00 | −88 | −1, −88 | no | 0x8000 |
| Player | 0x400 | 112 | 0, 112 | yes | 0x8000 |
| Player | 0xC00 | −112 | −1, −112 | no | 0x8000 |

The opposite yaw reverses the first face's horizontal normal. With
negative edge Z, both normal X and inherited X are negative and their
product is positive. A later point can still count as contact. There
is no demonstrated gameplay route or change in these final results.

A separate zero-normal case affects the global 0x90-byte hulls. At zero
yaw and strike flags 2, width 1 truncates to zero after 90% scaling.
All six attack normal triples at 80111F08 retain prefilled values. Width
2 produces a one-unit separation but zero depth radius, so only slots
0 and 3 change. Width 100 and height zero update only slots 4 and 5.
The 100 by 108 control updates all six. No conclusion about stock
descriptor frequency follows.

## Contact ownership and block selection

The [canonical strike entry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies 80034888 and the block branch. Two details matter in N64 code.
The result slot is written with SH. The AI call at 80005284 supplies
zero flags and discards the halfword. The strike call at 8002C9A0 passes
+C and SP+34. Both now use the [same declaration](../../../../src/n64/include/contact_bounds.h).

The input test rejects when 800C0938 is set, CURRENT is PLAYER, the
player is above its stored floor, or the actor at CURRENT+63C has bit
4 set. [8002B194](../../../../src/n64/resident/combat/segment_wp_8002b194.c) follows CURRENT+640,
then +638, and checks Block mask 8. With Block held, Down mask 0x4000
returns 0x8000 and variant 1 before flag 2 is tested. Flag 2 disables
the remaining standing path. This qualifies the Wiki shorthand for
flag 2. The probe checks both successful variants, the rejecting gates
and the untouched halfword after the output. These flags are injected.

In the opposite direction [80034964](../../../../src/n64/resident/mixed/combat.c) ignores the flags
actually supplied in a2. The new prototype models that observed call
interface. When 800C0938 is clear and the target differs from PLAYER,
actions 0x700 and 0x701 select variants 0 and 1. The block result selects
the low damage byte. Subsequent application differs between paths. In
particular a nonpositive remainder on the player input branch falls
through to the high byte.

In both directions the probe starts with the player's and opponent's
+63C and +640 links cleared and stops on entry to the block test.
Both actors and controllers have been paired reciprocally. A third
control clones a class 0x700 controller, supplies a distinct copied actor,
sets CURRENT+63C to the hero and gives CURRENT action 0x321 while PLAYER
has 0x302. The old link selects the player [input map](../../../../src/n64/resident/actors/motion.c).
The opponent receives the hero and PLAYER in +63C and +640, yet
+6C4 receives 0x321. The projectile's own links are unchanged.
This establishes the difference between action source and partner for
this path. There is no general guarantee of ownership, reciprocity or
lifetime across a wait. [800318E4](../../../../src/n64/resident/actors/segment_wp_800318e4.c) borrows
the linked +640 controller's stream for paired animation and gets the
second actor independently from the original controller's +714.

## Shared bounds

[8002E2C0](../../../../src/n64/resident/mixed/combat.c) is called at 8002BC20 and 8002CD28 for
strikes and twice at [80066F94](../../../../src/n64/resident/world/encounter_region.c) for projected
encounters. Its two arguments are Y,X pairs. Only X changes. If flag 1
is set, each side moves inward by `((width >> 2) + (width >> 3)) >> 1`.
The individual signed shifts matter. Width 6 gives zero, whereas a
single 3/16 scaling gives one. The probe includes signed and wrapping
controls and checks both Y sentinels.

[Omega II](../02/omega2-earth.md#resident-80066f94) identified the two
bounds passes. The Fire fixture passes widths 44 and 88 in sequence.
A vertical line region overlaps inclusively from X −24 to 32.
Actions 0x210 and 0x215 skip both insets, widening this to −40 through
48. One-unit outside controls miss on each side. The first pass
publishes pixel-space offsets while the second drives the overlap test.

## From encounter streams to contact

The [scene object layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and [Earth analysis](../02/omega2-earth.md) can be connected through an active
object table. In this mode actor +7C points at 0x48-byte objects. See
[src/n64/include/encounter_pose.h](../../../../src/n64/include/encounter_pose.h) for the partial view.
Follow the assignments in stage_start.c, stage_start_w1.c,
bridge_action_start.c and fortress_start.c. The various routes have distinct
active table slots. A read at table +78 in scene_pushes.c is part 1's Y.
Resident 8006FFC8 swaps **whole objects** 9 and 31 in the shared table
along with two corresponding companion words. A double swap restores all
three arrays in the probe. The companion words remain opaque.

The controller retains a different pointer at +6E4. Selector 80067CD0
reads a little-endian offset from the file and publishes the resulting
stream there. Its callers still mix pointer and integer declarations.
The first two little-endian words give the part count and frame limit N.
Each record at `stream + 8 + 18 * (part * N + frame)` carries nine
10-bit sign-magnitude coefficients followed at +12 by three signed
little-endian halfwords. The two decoders 800672B0 and 80067754 write
coefficients times 16 to object +18 and expanded XYZ to +2C through +34.
Only object zero supplies and receives the frame at +44. The probe
independently decodes each record, checks all parts, and guards +2A,
+38 and subsequent +44 words. Keep this format separate from the
32-byte records in scene_playback.h.

### Reversal across a wait

The fixed-direction loops 80067C34 and 80067BF4 wait two ticks after each
update, finishing at frame >= N−1 forward or < 2 backward. The turn routine
8006A354 checks facing again after a wait. If it reverses at frame 1,
the decrement produces zero and **the decoder substitutes N**. For all
but the last part that selects the next part's frame zero. The last part
consumes 18 bytes past the nominal stream, still inside the same file in
all three cases. The following offset table entry establishes how much
of that read belongs to the next stream, including its header.

| Turn caller | File | Selector | Parts | N | Gap in bytes | Bytes in next stream |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| global 8006A594 | 50 | 3 | 15 | 58 | 0 | 18 |
| global 8006F588 | 54 | 3 | 15 | 35 | 2 | 16 |
| overlay_bridge 802F059C | 2D | 10 | 19 | 33 | 2 | 16 |

The test runs stock dispatch 80028610 with one encounter controller,
zero extra ticks, injected actor state and the shared path's sound
services replaced. With encounter X zero and facing bit 0x10 clear,
start player X at −55, −54 or −53 in units of X shifted right by eight.
Give the player the 0x90000 velocity used by actor_start_run through
8002B1EC. Two stock movement slices advance X by 27 each. At −1 the
five dispatches produce frames 1, 1, 2, 2, 3. At equality or +1 they
produce 1, 1, N, N, N−1. The memory watch sees exactly the 18 additional
bytes read on the third dispatch and no writes there. Setting controller
+6BC bit zero makes 800343E8 compare signed actor +E0 instead. With
−1 versus zero there, crossing in X alone keeps the forward sequence.

This demonstrates a scheduler and stream interaction under supplied
conditions. Stage positioning, player dispatch, separation, barriers,
actual +6BC mode and visible effects still require a gameplay trace.
Preserve the backing file extent and wrap behavior. Splitting these
streams into separately bounded arrays or clamping the index can change
the pose on an original execution path.

### Two contact directions

Four wrappers of 80066F94 select the part from region word zero, scale
its translation, round down before applying facing to X and add it to
the actor position. The probe captures their arguments at the overlap
boundary for both facings and an asymmetric negative Y offset.

| Wrapper | Scale over 256 | Action 0x503 |
| --- | --- | --- |
| global 80066EB0 | 0xE0 | Skip |
| global 8006C954 | 0x70 | Skip unless forced |
| overlay_bridge 802F1664 | 0x80 | Skip unless forced |
| overlay_fortress 802ED478 | Signed actor halfword +88 | No gate |

Bridge temporarily replaces 802C1900 with the actor from 802C19C8 and
restores it even on a skip. In the opposite direction 80066A84, 8006C370
and Bridge 802F1B00 use 800665D0 to check a strike against encounter
regions. The shared route gates geometry on zero Z. All three publish
player controller +63C = player actor and +640 = current controller
even on a miss. Tests distinguish the current and encounter controllers
and exercise a miss and a zero-health hit with service substitutions.
The full response matrix remains open. Preserve the arithmetic order
in 800665D0. It doubles terms before scaling and subtracts height once.
Doubling the bounds published by the other path can give different
edges.

## Excluded strike reconstruction

| Workbench comparison | Omega XII | Omega XIII | Stock |
| --- | ---: | ---: | ---: |
| Linked bytes | 9,496 | 9,512 | 9,520 |
| Differing word positions | 2,077 | 1,618 | 0 |
| Aligned edits | 201 | 178 | 0 |
| Ordered calls | 108 | 108 | 108 |

This remains **zero credited bytes**. Doubling the Y coordinates by
unsigned left shift instead of signed multiplication changed GCC 2.7.2
allocation. The trial now reloads SP+70 and SP+78 with the stock register
pair in each direction (8002BFAC and 8002D0D8 in the ROM). Addition of a
value to itself worked in the isolated experiment. Unsigned multiplication
by two did not. Moving the scratch pointer assignment into the target
iteration and expressing the type-29 rejection as an early branch also
recovered the two nonzero tests and AND at 8002DE6C. Keep the latter
separate from the other type exclusions.

The two effect sites model [unchecked guest accesses](../12/omega12-low-access.md).
The allocation calls in the linked experiment are both eight bytes earlier
than stock. The new check reuses [the clone harness](../../../../tools/clone_stores.py)
at each actual call. It confirms the relative PCs and values of all three
stores with one slot and an empty writable pool. With the low page
protected, each stops on its first store at 0x680. The first path's +688
store requires the delay-slot form, which the second path does not use.
These checks verify the trial slices only. They do not establish ordinary
play exhaustion, hardware TLB outcomes or safe continuation after failure.

The next compiler lead is **loop-invariant motion**, before register
allocation. With the pinned cc1 `-dL` loop dump, inspect the three-target
loop around calls to transform_current_point. In the forward attack the
compiler moves vertex addresses 0–6 outside the loop. It treats vertex 7
as local. The long-lived pseudos for 4–6 end up materialized repeatedly.
Stock computes addresses 4–7 from the translation base into s2, s1, s3
and s4. The defense loop also differs at vertex 2. Forcing live inputs,
register clobbers and reordering point assignments disrupted neighboring
code. The second source-pointer load at 8002BCF8 and the callback return
blocks at 8002CB5C/64 remain open. A shared miss label with an empty
scheduling barrier recovered those return blocks in isolation but made
the combined body eight bytes too large to replay in place.

## Reproduction

Run from the repository root after setting the native compiler environment.

```sh
python3 tools/run_trace.py contact_bounds "$ROM" --compare
python3 tools/run_trace.py fire_freeze "$ROM" --compare
python3 tools/run_trace.py encounter_pose "$ROM"
python3 tools/trial.py "$ROM" combat decisions encounter_region segment_wp_8002b194 \
    segment_wp_80034888 segment_wp_80034f80 bridge_wp_802f1664 fortress_wp_802ed478 \
    segment_wp_80066eb0 segment_wp_8006c954
```

To reproduce the remaining mismatch, this command intentionally exits 1.

```sh
python3 tools/workbench.py --rom "$ROM" check global 8002BADC 8002E00C \
    experiments/omega11/global_8002BADC.c --ld experiments/omega11/collision.ld
```

The first command also runs without the compiler if `--compare` is omitted.
It uses the stock Fire setup and service substitutions described by
[the existing harness](../../../../tools/traces/stages/trace_fire_freeze.py). The new cases run
without stubbing collision, transformations, face tests or block helpers.
No original bytes, assets or extracted tables are needed in the repository.

## One region, four projection paths

The source audit found that 80069DBC and 8006B2BC in the resident
program saw 800A4C80 as a scalar and an array respectively. Follow the
record through 80066EB0. The first word chooses a 0x48-byte pose part.
[The shared test](../../../../src/n64/resident/world/encounter_region.c) consumes **five more words**
via the same pointer. Its two corners use double the local offsets and
a Y bias of 216. It adds the last word to projected X only with render
bit 0x10 clear. Earth, the shared encounter, Bridge and Fortress use
different pose tables and scales but pass this same layout.

Two independent consumers fix the stride at 24. 8006EA34 advances from
800A4DC8 by that distance on the non-12 selection. 8006E82C advances
from 800A4D98 when render bit 0x10 is clear. [EncounterRegion](../../../../src/n64/include/contact_bounds.h)
keeps these as single-record steps. The 0x18 input, 0x48 pose destination
and the four signed halfwords accepted by the strike test are separate
formats. This establishes the local reader contract without asserting
that every table in a scene is live or interchangeable.
