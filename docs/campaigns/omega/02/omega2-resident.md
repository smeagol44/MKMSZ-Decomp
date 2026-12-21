# Omega II · Resident graphics and game flow

## Draw queue

All three entries in [draw_nodes.c](../../../../src/n64/resident/render/draw_nodes.c) have contiguous,
unshared, closed ranges in the original census. The indirect call at
8001ECC0 in [8001EC20](../../../../src/n64/resident/render/draw_buckets.c) supplies the current
node in a0 and indexes 8009F708 by the unsigned halfword at +0x48.
The first three words of this resident table (ROM 0xA0308) identify
the entries independently of the compiler. The dispatcher is itself
called at 80018C28. Each leaf returns immediately before the next entry.
The last ends at the independently called 8002018C.

| Kind | Start | Exclusive end | Bytes | Operation |
|---:|---|---|---:|---|
| 0 | 8001ED00 | 8001F4B8 | 1,976 | Textured quad |
| 1 | 8001F4B8 | 8001F7A8 | 752 | Disable texture, emit quad, re-enable |
| 2 | 8001F7A8 | 8002018C | 2,532 | Clipped textured rectangle |

The [shared node](../../../../src/n64/include/draw_queue.h) retains the 0x58 stride used
by the depth queues. 800008E4 takes the command cursor from the first
word of a 20-byte slot. 80001228 writes the first two command words
through the same pointer. Six existing functions now use the shared
declarations and retain their previous hashes.

* Kind 0 either reads an eight-byte record through the signed texture
  selector or scans four vertices for texture bounds. Keeping the bias
  subtraction separate from the indexed address reproduces GCC's
  separate add. The 0x100 and zero initial limits remain in the scan.
* The shared tile loader checks the slot and all four bounds. A smaller
  rectangle in the current tile needs no reload. The palette lookup
  goes through a signed halfword in the eight-byte handle before
  indexing 802E73E0. Only changes to the palette selector trigger it.
* The two textured paths use the same cached mode and combiner as the
  untextured quad. Keep the two identical mode cases distinct. The
  rectangle uses a narrowed X test and a full-width Y test for the
  origin adjustment. This asymmetry agrees with the scissored texture
  rectangle interface in the pinned ultralib GBI header. The implementation
  here is based on the N64 code, with no SDK header dependency.

See the [function registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and [native HUD notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md)
for the independent gameplay evidence for kind 2. These checks are
static. The existing texture record at +8 supplies the DRAM image width,
including the halved-width case. Keep both common helpers inline and
each command emission in a plain block to reproduce the scheduling.
The three functions match together at GCC 2.7.2 -O2 without fixed
registers, including the contiguous-link check.

## Fortress startup

[8001205C](../../../../src/n64/resident/unclassified/8001/fortress_start.c) spans 3,496 bytes to 80012E04.
The census reports one closed, unshared interval between the return of
80011780 and the directly called 80012E04. The independent entry comes
from [80016080](../../../../src/n64/resident/world/stage_dispatch.c). Case 9 materializes this
address at 80016284 and jumps to the type 0x15 clone at 800162D0.
See the stock stage IDs in the [stage flow notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md).

* Keep the two input reads and the wait after creating the loading panel.
  On fresh setup only selectors below 8 load bank 0x9E at 802ECE30,
  maintain caches up to 802F1780 and clear 802F1770–802F177F. Separate
  end labels retain both address calculations. The call at 802EEED4
  resets pickups. The later 802EEF50 and 802EEDD0 calls correspond to
  distinct Fortress entries. The latter branch itself loads no overlay.
  Resumption rewinds to the saved arena cursor.
* At the actor initialization point, 8000D080 calls 80024520, rebuilding
  the 80 links starting at 8010BD20 (last link 80111388 is zero). The
  first two allocations take the list root and the scene actor. On
  normal return through 8002EC78 → 8002ECF4 → 8002EF3C, 8002FCDC has
  taken one more through 800281A0 and the result is installed as
  player_actor. In particular, the animation step at 80030484 uses
  primary slot zero. Stock file 0x87, loaded on both fresh paths and
  retained across the rewind, has word +0x2EC at ROM 0x748920. The word
  there is +0x36C08, an immediate frame per the
  [script grammar](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md).
  Thus this step skips the interpreter's actor-creating control cases.
  Selector 9 loads 0x68 and 0x69 and parses the scene without an actor
  allocation or controller wait. Its additional actor is the fourth
  since the reset. All direct clone results in the new routine are
  ignored. This reasoning covers the actor accesses on these paths.
  It makes no claim about controller exhaustion in existing callees.
* Preserve the mask 0x100 and the single byte at +11 in the global
  sound setup for 80080A88. Selector 8 uses the signed low byte of the
  volume halfword. Separate calls in the source let GCC merge the
  tails while retaining the pointer through the alternate paths.
  The 0x30 bytes of unused stack space have unknown purpose.
* The two calls to 800707B4 set a0 to one, as does 80015A14. All ten
  direct calls to 80000A48 clear a0 in the delay slot. Both callees
  ignore the passed word and return an int. The definitions and the
  old stage declarations for 80000A48 now agree on those slots.

GCC 2.7.2 -O2 matches without register constraints. Rechecked the
20 functions in these five translation units, including the four
contiguous groups. Evidence is static, with no game execution.

## Sprite inputs to the draw queue

The following five direct targets have closed single intervals with no
shared bytes. The return delay slots are included. The last entries
in each adjacent group meet 8001ACF4, 8001EAE4 and 800202CC, which are
independently called.

| Entry | Exclusive end | Bytes | Direct call sites |
|---|---|---:|---|
| 8001A8E0 | 8001AAE8 | 520 | 80018C14 |
| 8001AAE8 | 8001ACF4 | 524 | 80018C00 |
| 8001DC00 | 8001E578 | 2,424 | 80018B04, 8001AACC, 8001ACD4 and Water 802F07D0 |
| 8001E578 | 8001EAE4 | 1,388 | 800203F8, 80073DB8, 80073E5C and 8001A884 |
| 8002019C | 800202CC | 304 | 8001DC30, 8001E5A8, 8000281C and 80018E44 |

The [shared 0x50-byte input](../../../../src/n64/include/sprite.h) combines the existing
0x20-byte position area with the four color records and render settings.
The three previously matched rectangle callers use this same view.
The [two actor paths](../../../../src/n64/resident/render/actor_sprite.c) build it from the actor's
+0x7C bounds and install a translation through 80024754 and 80071088.
The first uses black with alpha 0xC0 and the second uses actor channels
with alpha 0x40. The signed word at actor +0x0C is left unnamed.

* [8001DC00](../../../../src/n64/resident/render/sprite_bands.c) uses the texture's draw width
  rounded up to eight and a budget of 1800. Its signed vertical span
  may go in either direction. The zero-height return precedes the
  step division. Retain the 5-bit fraction and the additional midpoint
  split when the last portion would occupy at least 2048. The key
  calculation uses the last full-width depth, before narrowing to
  the 16-bit vertex coordinate. 8001EAE4 queues the resulting kind 0
  node. Keeping the width temporary short and reusing it for the crop
  offset reproduces the frame and register allocation.
* 8001E578 emits kind 2 rectangles to 8001EBB8. The signs and
  starting coordinates remain separate from the ordered texture bounds.
  The four cases cover the full 0x30 mask. Use the packed width's upper
  byte except for the 256 special cases and a zero upper byte.
  [Native HUD research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md)
  describes the glyph caller. The scope of use beyond these specific
  callers remains open.
* [8002019C](../../../../src/n64/resident/render/color_scale.c) touches only the three RGB bytes per
  color. The fourth is neither read nor cleared. If doubling overflows
  a channel, scale all three by a common 16.16 factor using the largest
  original channel. On that path the maximum is at least 128. The first
  reads are volatile to preserve the second set of loads. The assignments
  of the cursor, numerator and quotient to a1, t0 and a2 make this
  **304 bytes of constrained C**.

All eight affected functions and both contiguous groups match at
GCC 2.7.2 -O2. These are static checks.

## Native pause

[80016300–80016768](../../../../src/n64/resident/runtime/pause_menu.c), 1,128 bytes, GCC 2.7.2 -O2.
The shared dispatcher [80015088](../../../../src/n64/resident/runtime/segment_8001.c) supplies the
callback to the class 0x400 clone on the state 2 path. See the
[Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
entry for 80015088 and 80016300. This identification does not resolve
the stage-specific entry gate.

The callback saves the process state, installs 0x1B and scheduler mode 3
and waits two ticks before entering its input and draw loop. Preserve the
individual reads of 800BF2EE, including the final read before the
one-tick wait. Initial previous bits suppress all rising edges. The
0x800 edge restores state and mode 1. The 0x100 edge selects page one.
Both selection pages clamp the same cursor. Confirmation on page two
at row zero installs state 6, removes the masked controllers and starts
the 800144E8 clone. The two paths to 80028564 retain the stock call
shape.

The census's 1,076-byte body ends with a jump back to 8001639C and a
delay nop. Checked the additional 13 compiler words against ROM with
the work-package tail rules. They restore ra, fp and s7–s0, pop the
0x48 frame and return via jr ra and nop. No references to the delay
word or return tail, no ownership overlap, next independently identified
entry 80016768. The whole interval matches including this epilogue.

## Actor integration and draw dispatch

[80017F80–80018CBC](../../../../src/n64/resident/render/actor_update.c) adds **3,388 constrained
bytes** in one closed, unshared range. 80014258 passes 802C1968 and
the address of active_actors. Only the latter is consumed. The first
word of each actor is the next link. The 0xD0 frame returns through
80018CB4 and its delay slot immediately before the independently
called 80018CBC. The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and [projectile motion notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md)
identify this loop and its local velocity calculation.

* Save the original low flags and transform the velocity with the
  negated middle angle. The ordinary path snapshots position before
  integrating and preserves both arithmetic shifts after the rotation,
  including the optional input halving. The path branch passes actor
  +DC minus one as the path index and writes the new parameter through
  +E0. For non-player floor updates, stop at the **first** non-null
  controller in classes 2 through 5 even when its actor differs.
* 80018230 passes sp+98 as the Y output to 80027878. The 800278D0–FC
  inactive and below-minimum exits return zero without a Y store. At
  either end of the path the helper can also report zero **with** a
  Y store, through the sixth argument at 80027CE4. Positive returns
  write that same output. 80018268 reads it on success. On failure
  the player receives 0x01000000, but the matching non-player
  controller receives the word at 80018380 regardless of whether
  the helper wrote it. The empty memory-output constraint captures
  the initial contents of precisely sp+98 once, outside the loop.
  The slot therefore retains any previous actor's last output, or
  the incoming bits if never written. It is a 32-bit MIPS int with
  no trap representations. The bypass only copies it into floor_y.
  No constant, new load, store, or callee write is assumed.
* Projection uses the saved position. The sprite path tests the low
  half of the swapped screen pair, checks clipping and dimensions and
  can request a texture upload. Preserve the cached bounds across
  the full 0x118 player copy, the six restored fields, the independent
  crop and flip tests and both Stage 9 height tests. The two secondary
  draw calls at 80018C00 and 80018C14 pass 3 and 6 respectively in
  a1. Their callee views now include this unused word. The loop ends
  by flushing the queue and adding the sync and end commands.
* The two empty register-input constraints retain the lifetime of the
  packed pairs. The initial pair is otherwise overwritten without
  use. Bind dy, shift and the shared arithmetic temporary to s3, a1
  and v0. Separate scale statements in the established GCC 2.7.2
  -O2 -g profile preserve the gaps before mult. The full linked
  function and both secondary sprite routines match, including
  their contiguous group. Evidence is static.

## Character selection

[8000D468–8000D8DC](../../../../src/n64/resident/ui/character_select.c) adds two constrained
functions and 1,140 bytes. The [stage dispatcher](../../../../src/n64/resident/world/stage_dispatch.c)
constructs 8000D6B0 at 800162B4–B8 for the class 0x15 clone in case 10
with a negative 800C1F64. In turn 8000D86C–70 builds 8000D468 for
the class 0x15 clone at 8000D89C. The stock heading at 800AA158 reads
“SELECT CHARACTER”. These findings establish the static route only.

* 8000D468 resolves the [Omega hold](../01/omega.md) using the
  [incoming-register precedent](../../tasks/task10-wind.md). s7 is saved but
  never assigned before the first XOR at 8000D4B0. Capture the full
  incoming unsigned word with an empty GCC output constraint and a
  memory clobber to keep the saves in order. Each pass compares
  the first volatile pad sample to that previous word and tests
  the second sample for the current bits. The latter is carried to
  the next pass. The selection wraps at 25, while the draw loop
  traverses all 27 non-null entries and starts column two at index
  15. Preserve both difficulty adjustments and digit rewrites through
  entry 26. 802E7DC9 is the low byte of the big-endian difficulty
  halfword.
* The 532-byte closed loop jumps to 8000D4A0 with a delay nop.
  The additional 13 compiler words match the stock epilogue through
  8000D6B0 exclusive. The work-package tail checks find no references
  to the delay word or tail and no overlap. The tail restores ra, fp,
  s7–s0 and the 0x38 frame before jr ra and nop.
* 8000D6B0 has one closed 556-byte extent up to the independently
  rooted 8000D8DC. It loads files 0x5F and 0x87, updates the view and
  actor list and clears the player globals. Unlike the neighbouring
  8000D260, the second palette call uses the wrapping sum of 800B15D8
  and the word at 80291C10. Keep the former in a0. Both linked routines
  and their contiguous group match with GCC 2.7.2 -O2.

## Retrace and input

[80015950–80015D90](../../../../src/n64/resident/runtime/retrace_input.c) is one closed, unshared
1,088-byte callback. 800147AC–B0 supplies its address to 80000F3C in
[800145D8](../../../../src/n64/resident/platform/input_setup.c), which installs it at 800B43C0. The
return and delay slot at 80015D88–90 directly precede the separately
called event queue helper. The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies the clocks at 802ECD44, 802E7DC0 and 800B7580. Only the
last has the mode and process-state gate. The scaled value preserves
the word product and signed division by 60.

The low half at 800BF2EE and high half at 800BF2EC share a word.
The callback applies the two state-dependent maps or clears the
halves in state 0x19. The playback branch swaps bytes. The capture
branch stores the low half and uses mask 0x7FF on reset. Preserve
the separate reads through both views, the two history words and
both queue calls. The first call uses base 32 after filtering rising
edges with both history words. The second uses base zero and a fresh
read after the call. Count and playback index increments wrap.

This is constrained C. Bind the ignored argument to a0, the swap
temporaries to v0 and v1 and the input words to t1 and a2. Empty
register inputs retain the argument, mask and sample at the observed
points. The callback and registrar match at GCC 2.7.2 -O2.

## Scene parser

[80002588](../../../../src/n64/resident/render/scene_parser.c) occupies 2,080 bytes between the
existing matches 80002540 and 80002DA8. Its sole census interval
has no shared bytes or open edges. There are 15 direct calls,
including Temple at 8000E478, Fire at 80010DAC and three Fortress
calls at 8001264C, 80012810 and 800129B4. These pass the scene,
optional geometry, object-table destination, vertex-table destination
and count-table destination. Keep the existing Bounds pointer interface
of the stage callers. The parser itself walks 0x48-byte objects.
See the [scene layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md#stage-scene-file-and-camera-cell-tree-2026-12-11).

* The two accepted magic values use 32 and 18 bytes per animation
  record respectively. Mesh links use a zero-based index and -1 for
  newly supplied quads. 8000353C replaces their corner positions
  with indices into the deduplicated vertex arrays. The separately
  shared 16-byte color records use one-based links, with zero for
  new records. A chained link calls 80003138 and uses object 16's
  pointer if it returns. Preserve the +3 bit 1 test before passing
  the signed face halfword at +14 to 800240F0.
* The 00112233 geometry stream has counted tables with 60, 184, 184,
  60 and 24 bytes per record before the final count and pointer.
  The fourth is the scene trigger table. A non-null stream reaches
  8001CA60 even on a magic mismatch.
* Constrained GCC 2.7.2 -O2 match. The volatile loop counter preserves
  the repeated sp+10 reads. The empty input on the extra records
  retains their base across the color pass. The empty memory barrier
  preserves the order in which the geometry pointers are installed.
  The branch at 800025D8 reaches 80002A90 without assigning s1 on
  unsupported magic. On the supported path s1 is scene + 0x18 at
  80002628 and remains so through 80000A48. The empty input after
  the call and empty output at the join preserve these alternatives.
  This retains the stock dependency on a valid pointer for any
  malformed scene reaching the later loops.

The following static check covers the 17 scene package IDs used by
the stage and auxiliary callers. All have the first magic. Each
non-empty reused mesh refers to an earlier object and there are no
chained extra links. No runtime test or claim of support for malformed
input is implied.

```sh
PYTHONPATH=tools python3 - "$ROM" <<'PY'
import struct, sys
from layout import read_rom
from packages import decode
rom = read_rom(sys.argv[1])
for key in "28 2E 31 36 3D 44 4A 52 56 59 61 68 6B 70 76 7B 82".split():
    start, end, flag = struct.unpack_from(">3I", rom, 0xA5010 + int(key, 16) * 12)
    assert flag == 1
    scene = decode(rom[start:end])[0]
    magic, objects, faces = struct.unpack_from(">3I", scene)
    assert magic == 0xAABBCCDD
    total = frames = extras = 0
    for i in range(objects):
        offset = 0x18 + 72*i
        count, ref = struct.unpack_from(">ii", scene, offset)
        frames += max(0, struct.unpack_from(">h", scene, offset + 58)[0])
        link, = struct.unpack_from(">i", scene, offset + 64)
        if ref == -1:
            total += count
        elif count:
            assert 0 <= ref < i
        if link:
            assert 1 <= link <= objects
            assert struct.unpack_from(">i", scene, 0x18 + 72*(link-1) + 64)[0] == 0
        else:
            extras += count
    assert total == faces
    assert 0x18 + 72*objects + 32*frames + 36*faces + 16*extras <= len(scene)
PY
```
