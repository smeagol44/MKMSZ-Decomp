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
