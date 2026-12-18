# Omega II · Resident graphics and game flow

## Draw queue

All three entries in [draw_nodes.c](../src/draw_nodes.c) have contiguous,
unshared, closed ranges in the original census. The indirect call at
8001ECC0 in [8001EC20](../src/segment_wp_8001ec20.c) supplies the current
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

The [shared node](../src/draw_queue.h) retains the 0x58 stride used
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

[8001205C](../src/fortress_start.c) spans 3,496 bytes to 80012E04.
The census reports one closed, unshared interval between the return of
80011780 and the directly called 80012E04. The independent entry comes
from [80016080](../src/stage_dispatch.c). Case 9 materializes this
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
