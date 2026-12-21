# Omega II · Resident actions and stage geometry

Static observations against USA Rev. 0. The census at 98372be has one
closed, unshared reachable range per entry below. The Shinnok action
loop also has a verified detached epilogue. No transfer from outside a
function enters its interior. Ends are exclusive. Reproduce with `make census` and
`python3 tools/trial.py "$ROM" UNIT` using the unit in each row.

| Entry | End | Unit | Bytes | Direct caller site |
|---|---|---|---:|---|
| 80024234 | 80024508 | page_sequence | 724 | 8000E028 |
| 80024F74 | 80025230 | stage_lighting | 700 | 800188C0 |

## Timed pages

Mode 2 in [8000E000](../../../../src/n64/resident/unclassified/8000/segment_wp_8000e000.c) takes this path.
The three words at 8009F670 are sequence 0x227, count 21 and pointer
8009F574. The table at that address contains 21 twelve-byte pages,
each with duration 10, and a total of 125 lines. The row stride is
0x18. Both sites at 80024378 and 80024460 pass line fields in the
same order as the [scrolling panels](../../../../src/n64/resident/ui/scroll_panels.c). Keep the
table reloads while setting up the three stack arguments.

Both class 0x101 clone results are ignored. The first child increases
the halfwords at 800C1F80. The second decreases them. The parent redraws
during the timed interval and the second child's life. It waits without
drawing between those phases. A discarded unsigned halfword read at
80024318 samples 800BF2EE only during the timed loop.

## Actor lighting

The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies stage lighting. The [geometry table](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
gives table E's address, count and stride. The call at 800188C0 tests
the render bit 0x1000 and passes the actor in the delay slot.

The nearest Y row wins, with the earlier record retained on a tie.
Within the row an exact X is on the left. Missing endpoints use the
other point twice. A zero span becomes one. Preserve both shifts before
each sum, the twelve default 0x80 stores and the order of the stores.
The word-sized table address and two byte offsets recover the original
operand order on this 32-bit target.

## Geometry dispatch and collision

| Entry | End | Unit | Bytes | Direct call sites |
|---|---|---|---:|---|
| 80024BA8 | 80024F74 | stage_collision | 972 | 80013200, 8001322C |
| 80025498 | 800258FC | stage_collision | 1,124 | 80024EE0 |

The first site passes the live player. The other iterates classes 2 and
3 and passes each found controller's actor. Both sites pass -0x1000 and
0x1000 in a1 and a2. The routine ignores those words. If the search for
a non-player ends with a non-null controller for a different actor,
stock keeps that controller. The fall installation at 80024E90 tests
the full word at +0x6B0, combining the attachment and airborne halfwords.
The earlier release branch clears only the first halfword.

The [geometry layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and 80002C7C–80002D68 establish the block, floor and rope strides. The
last table's stride 0x270 comes from the dispatch. Preserve the prior
rope result when an attached actor reaches the floor scan. A floor
test overwrites that result. If no floor is enabled, the final index
can reach the count with a prior hit intact. Therefore the flags load
uses a target address. In the packed layout that address would be +0x90
of the first rope when the floor index equals the count. A positive
rope result requires an existing rope in this scan. This identifies
the read without claiming that a particular level reaches the edge case.

The block test receives the block, actor and controller. It calls
actor_top_fixed twice and uses the same width for the X and Z extents.
In the 0x8000 variant both previous coordinates must be strictly inside.
The other branches retain the attachment adjustment and 0x4000 bottom
test before choosing the closer side, with a left-side tie. The rope
paths at 80025CAC and 80025D4C install +0x644 before 80025DF8 sets
+0x6B0. The [release routine](../../../../src/n64/resident/mixed/actor_lifecycle.c) clears both.
The bottom adjustment uses the global player's partner. Side contact
uses the passed controller's partner. Neither routine allocates a
controller or actor. 800258FC and 80025ED4 remain separate assembly
entries with no credit here.

## Player contact launch

Global 8004F468–8004F6A0 adds 568 bytes in contact_reactions.
The maintained callers [8006E578](../../../../src/n64/resident/unclassified/8006/segment_wp_8006e578.c) and
[8006EA34](../../../../src/n64/resident/unclassified/8006/segment_wp_8006ea34.c) install this entry through
8002E078 at 8006E65C and 8006EB18. They set controller +0x718 to 0
and 1 respectively. [8006E82C](../../../../src/n64/resident/world/scene_reactions.c) selects
the same entry in s5 on its airborne path. The existing D_8004F468
address alias remains valid.

The routine tests the low signed halfword, using one effect on zero
and four on nonzero. It checks exactly 1 for its sound and vertical
speed choices. Both clone results are discarded. The final controller
local is assigned on both paths. Binding it to v0 reproduces the eight
otherwise exchanged v0/v1 words. It is consumed before the next call
and never depends on an incoming register. Count this entry as
constrained C. The existing 8004F7F8 in the same unit still matches.

## Attachment path and derivative

| Entry | End | Unit | Bytes | Direct call sites |
|---|---|---|---:|---|
| 80026D40 | 8002732C | stage_path | 1,516 | 80024E30 |
| 80027878 | 80027D50 | stage_path | 1,240 | 80013E70, 80018250 |

The geometry dispatch passes a record, actor, controller and zero-based
index. Its stride agrees with the multiplication by 0x270 at 80027880.
The parser writes the count and pointer at 80002D54–80002D68. The
[Wind platform](../../../../src/n64/overlays/wind/wind_platform.c) disables the second record at
0x4B8, or 0x270 + 0x248. The Wind event in [wind_c.c](../../../../src/n64/overlays/wind/wind_c.c)
moves the third threshold at 0x74C, or 2 × 0x270 + 0x26C. The shape in
[stage_path.h](../../../../src/n64/include/stage_path.h) describes observed offsets. No claim
is made about the number of populated points per level.

[80026C28](../../../../src/n64/resident/world/segment_wp_80026c28.c) fills the cubic basis.
[80026C90](../../../../src/n64/resident/world/segment_wp_80026c90.c) multiplies a row by that
matrix, shifting each product before adding. Halving each resulting
weight rounds toward zero. [80026CFC](../../../../src/n64/resident/world/segment_wp_80026cfc.c)
then applies the weights to four signed coordinates per axis.
Together they implement fixed-point Catmull–Rom interpolation.
The position and derivative outputs occupy alternating words during
advancement. Attachment needs only the positions. Keep the common
scratch word at sp+0x60 and the repeated writes to it.

Attachment checks the global cooldown before the existing one-based
actor index. The two endpoints use parameters zero and 0x2000.
Preserve the redundant X comparisons, including the strict projected
position test. At 80027280 the two endpoint differences and first
absolute value remain even though both choices call 8002732C. The
record threshold and final Y check both follow the search.

At 80018250 the actor supplies index minus one, position and speed.
The call passes actor X and Z addresses, a local Y and no tangent.
80013E70 supplies all nine arguments including the tangent at 80111E74.
A forward step to another segment discards the overshoot. Leaving at
the top keeps it. Leaving at the bottom resets both index and fraction
and sets the cooldown to two. Both exit cases still evaluate the curve
and write the outputs. A disabled record or position below threshold
returns before evaluation. The optional three halfwords receive the
derivative, while the actor gets its X and Z components plus the result
of 80003158 shifted by a quarter turn. Only a positive return can be
incremented for flag 0x8000.

## Target selection and blocking geometry

| Entry | End | Unit | Bytes | Direct call sites |
|---|---|---|---:|---|
| 80025370 | 80025498 | stage_collision | 296 | 8002C920, 8002DBA8, 8002E7E8 |
| 8002E538 | 8002E884 | path_target | 844 | 8000BFA4, 8002A0DC |

All three calls to the block test pass two actor addresses and reject
on nonzero. Both actors' current Y coordinates must lie within the
enabled block. The opposite-side test uses their previous X coordinates
and includes either edge. On success the two edge values go to the
same stack word. The order depends on which actor was to the left.
Keeping the center and Y in locals before adjusting the bounds also
works for 80025498. Check the pair together with `python3 tools/units.py`.

Both selection calls supply an actor and 0x50. Selection tests the
player with a strict distance limit. The two class lookups skip null
results and use an inclusive distance limit. The path distance reads
+0xE1 as an unsigned byte of the supplied actor's +0xE0 position. Its
scale load uses the same 0x270 stride and +0x194 base as 80027878.
The address at 8002E724 uses -0xDC from the one-based index, exactly
0x194 - 0x270. Preserve the signed divide and both hardware exception
checks, plus the two calls of 80034498 with reversed arguments. The
second successful path writes both the selected controller and its
+0x6C4 halfword.

The full input and masked limit use s0 and s3 respectively. Both are
initialized locally. Without the bindings GCC assigns s3 to the actor
and s5 to the limit. Count 8002E538 as constrained C. All four callers
of 80052788 pass a third word. It is one at 8002E578 and 8002E8E0,
zero at 80052730 and 80052DDC. The definition now agrees with the
existing caller declarations. Its 136 bytes still match and receive
no additional credit.

## Shinnok action loop

Global 80048D90–8004903C adds 684 bytes in shinnok_actions.
[Enemy research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
identifies actor type 0x1D as Shinnok. With tag other than 0x40,
80003C20–80003C40 sets controller +0x6F0 and +8 to 80048D90 and
restarts. The default path executes at least one animation step. The
distance for the eight named cases is sampled before movement. Keep
the duplicate 80048CF0 call in case 8. GCC shares the first call and
keeps the eight-slot dispatch at 800AD6E0. Its independently checked
32 bytes are outside the code total. 80047E10 still runs in assembly.

The final reachable jump at 80049010 goes to 80048E6C. The detached
36 bytes at 80049018 restore ra and s4 through s0 at +0x2C through
+0x18, undo this routine's 0x30-byte frame and return with a delay
slot. The reference sweep found no incoming edge there. Only this
routine's own switch vector points into the interior from outside its
code. The next entry 8004903C has separate restart evidence at 800492AC.

The caller uses the full word from 8004B71C, sign-extended by the
shift pair at 8004B820 and 8004B828. Its definition and the two
remaining narrow declarations now agree with the other word callers.
The checked short locals remain narrow. No earlier match changes.
Use the actual 32-bit load address here because the lookup can
return -1. That selects a word 0xB4 bytes before the floor table.
The exact location depends on the active geometry.

* With selector below 8 the Fortress loader uses file 48 at 80012624.
  Its 54 blocks place the read at block 51's Y word.
* For the higher selectors the loader uses file 6F at 800127E8.
  The branch at 8001248C selects Shinnok file 96 for the non-8 case.
  The two blocks of file 6F put the floor table at package +0x84.
  A miss would read 0x30 before this package. At 800127AC–800127EC
  the preceding allocation is uncompressed file 6C of size 0x2F0.
  With the [eight-byte link](../../../../src/n64/resident/world/arena.c) the address is file
  6C +0x2C8. The source keeps the read even in this case. This
  identifies the address without claiming a miss actually occurs.

Recheck the file counts, tail references and switch relocation with
the clean input and two different empty workbench directories.

```sh
PYTHONPATH=tools python3 - <<'PY'
import os, struct
from layout import read_rom, rows
from packages import decode
from workpkg import tail_references
rom = read_rom(os.environ['ROM'])
for row in rows('config/files.tsv'):
    if row['id'] in ('48', '6F'):
        data = decode(rom[int(row['start'], 16):int(row['end'], 16)])[0]
        print(row['id'], struct.unpack_from('>I', data, 4)[0])
print(tail_references(rom, 'global', 0x80049018, 0x8004903C))
PY
for dir in build/check-shinnok-1 build/check-shinnok-2; do
    python3 tools/workbench.py check global 80048D90 8004903C src/n64/resident/unclassified/8004/shinnok_actions.c --dir "$dir"
done
```

## Stage 7 opponent setup

Global 80065668–80065C38 adds 1,488 bytes in debug_opponent.
The caller at 80011680 is in [80011070](../../../../src/n64/resident/world/stage_start_w1.c).
[Stage flow](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md)
identifies the two paths. In particular, 8000D120 sets the selector
to -1. The negative path clears 802C1A04, loads file 3C and sets up
the regions and the 0xB8-stride array also used by
[800366B4](../../../../src/n64/resident/combat/segment_wp_800366b4.c). Here the width is a signed
halfword rounded up to four and the palette count a full word.
Both paths play 22E. All clone results are ignored.

The test-character path uses a 0x1C stride from 8009AC0C. The 25
rows before 8009AEC8 all have aligned, nonzero primary destinations.
The secondary destination is tested before loading. Preserve the
selector reloads after calls. No additional bounds test or claim of
reachability of every row.

### Two groups of three stub calls

Count this as constrained C. The three calls of 80064AD4 are its only
direct references. They establish two argument words. The first is zero,
the word at record +0x14 or 0x10. The second is computed from the
32-bit result P of arena_bump_alloc at 80065754. The subsequent group
uses the same IDs and [80064AA4](../01/omega-fortress-encounters.md).
The table below includes the delay-slot instructions in each call's
argument calculation. Arithmetic is modulo 2³².

| Call | Entry | Second word |
|---|---|---|
| 80065764 | 80064AD4 | P |
| 80065790 | 80064AD4 | P + P |
| 8006579C | 80064AD4 | P + P + P |
| 800657A8 | 80064AA4 | 0x1010 |
| 800657D4 | 80064AA4 | 0x1010 + P |
| 800657E0 | 80064AA4 | 0x1010 + P + P |

The v0 register is **caller-saved**. Its persistence here depends on
the actual code. Each direct target consists solely of a return to ra
and a no-op delay slot. The reference sweep found no alternate entry
or transfer into the delay slots. From 8006575C through 800657E4 the
caller writes only a0, a1, v1, s0 and the link register. There are no
other paths through this sequence. The first instruction copies v0 to
s0. The later uses at 8006578C, 800657A0, 800657D0 and 800657E4
therefore all read P, independent of any uninitialized register or
stub return. The C binds P to v0, the selector to a0 and its byte
offset to v1. Removing the latter two bindings lets GCC reuse v0 for
the multiplication. The existing stubs stay void and receive zero new
credit. Retest both units if those bodies change.

```sh
python3 tools/trial.py "$ROM" debug_opponent
python3 tools/trial.py "$ROM" stubs
PYTHONPATH=tools python3 - <<'PY'
from layout import read_rom
from workpkg import tail_references
import os, struct
rom = read_rom(os.environ["ROM"])
for entry in (0x80064AA4, 0x80064AD4, 0x80065668):
    print(tail_references(rom, "global", entry, entry + 8))
for pos in range(0x9AC0C, 0x9AEC8, 28):
    print([hex(x) for x in struct.unpack_from(">7I", rom, pos + 0xC00)])
PY
```

## Fighter image decoder

Global 80065E00–8006635C adds 1,372 bytes in fighter_decoder.
The direct call at 8000332C is in the type-5 arm of 8000322C.
It passes the image-relative table, the stream at image +0xC, the
packed dimensions and the current output address from 800EEB8C.
The caller rounds the reservation to four columns and two rows.
The decoder divides the supplied dimensions as-is.

The [type-5 layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
agrees with the 0x68 model stride and the 6-bit selector. Each 4-bit
code chooses either an ordinary pattern class or one of three run
classes. A transparent run consumes the base plus the extra bits
plus one. The two row pointers advance together, even across block
rows. The ordinary path reads the pattern size from the selected
model's depth and the table's row count, then always emits two
big-endian words of four palette indices. Retain the one-unit
lookahead in both streams and the separate width read at 8006606C.

Count this as constrained C. Keeping the number of block rows and
then the pattern bit count per row in v0 orders the two multiplies.
All assignments and uses are local to this leaf. The pinned -g
profile also preserves the delay before the dictionary multiplication
at 800660B4. The width, run base, run width and ordinary base pointer
declaration order matters for the spills at sp+4 and sp+0xC.

The decoder assumes valid stock data. A bounded static scan of
aligned candidate headers found 117 distinct selected model records,
all with depth 4, 5, 6 or 8 and extra counts between 1 and 14. This
includes all four records at file 87 +0x14AC. These widths keep
the stream shift counts below 32. The scan does not trace calls
or establish safety on arbitrary input.

```sh
python3 tools/trial.py "$ROM" fighter_decoder
python3 tools/workbench.py check global 80065E00 8006635C src/n64/resident/render/fighter_decoder.c --debug --dir build/decoder-check
PYTHONPATH=tools python3 - <<'PY'
import os, re, struct
from layout import read_rom, rows
from packages import decode
rom = read_rom(os.environ["ROM"])
models = {}
for row in rows("config/files.tsv"):
    data = rom[int(row["start"], 16):int(row["end"], 16)]
    if row["flag"] == "1":
        data = decode(data)[0]
    for m in re.finditer(b"\x05\0\0\0", data):
        i = m.start()
        if i % 4 or i + 16 > len(data):
            continue
        off, h, w, first = struct.unpack_from(">iHHI", data, i + 4)
        if not (0 < h <= 512 and 0 < w <= 512 and not h % 2 and not w % 4):
            continue
        table = i + off
        if table < 0 or table % 4 or table + 108 > len(data):
            continue
        r, n = struct.unpack_from(">HH", data, table)
        code = first >> 26
        if r == 2 and code < n <= 64 and table + 4 + n * 104 <= len(data):
            key = row["id"], table, code
            models[key] = struct.unpack_from(">17H", data, table + 8 + code * 104)
assert len(models) == 117 and all(("87", 0x14AC, k) in models for k in range(4))
assert all(d in (4, 5, 6, 8) and 1 <= min(bits) <= max(bits) <= 14
           for d, *bits in models.values())
PY
```

## View transform

Global 80024754–80024878 adds 292 bytes in view_vector. Fourteen
direct sites include 800191E0 in [scene_model](../../../../src/n64/resident/render/scene_model.c)
and 800351B0 in [80035088](../../../../src/n64/resident/unclassified/8003/segment_wp_80035088.c).
The former passes a three-word array and a destination inside the
model transform. The latter passes two padded locals and adds the
matrix translation before calling. The shared declaration accepts
both layouts. Only the first three words of either vector are used.

The nine signed halfwords form three rows as in
[matrix_ops](../../../../src/n64/resident/math/matrix_ops.c). The full input is read before
writing the first output. Each row's single-precision sum is scaled
by 1/4096 **before** truncation to a signed word. Separate compound
assignments under the pinned -g profile reproduce the accumulator
in f12 and the gaps before the scale multiplies. Both workbench
and manifest checks passed. All 24 earlier functions in the units
below retain their original bytes.

```sh
for unit in scene_model controller segment_wp_80035088 segment_wp_800353d0 \
            segment_wp_80064fa4 segment_wp_800650ec segment_wp_80065200 view_vector
do
    python3 tools/trial.py "$ROM" "$unit"
done
```
