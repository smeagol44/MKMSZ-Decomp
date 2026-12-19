# Water trigger scan

The [scan](../src/water_trigger_scan.c) covers 802ED7A8–802EDC04
(exclusive) in Water, **1,116 matching bytes** at GCC 2.7.2 -O2.
This is static USA Rev. 0 evidence. The [overlay map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
and the [fresh-load path](omega2-wave.md) identify file A1. The
[matched setup](../src/water_setup.c) passes this entry to the class
0x15 clone at 802ED43C. The process uses controller state and takes
no argument registers. No return value is consumed.

The intake census at 8f14f4a has a single closed, unshared 1,068-byte
range. The unconditional jump at 802EDBCC goes to 802ED9AC. Its delay
word is followed by exactly 12 epilogue words at 802EDBD4. These restore
the same saved registers, release 0x48 bytes and end with the sole
return and delay slot. The work-package checks found no outside
reference to the delay word or tail and no overlapping ownership.
The next entry is the matched eight-byte callback called at 802EDB54.

The first pass compares the low half of the flags at +0x1A against 0x8030.
It launches 802EEB34 with controller words +6F4 through +700. The child
uses the second word as a region index (stride 0x48), the third as a
trigger index (stride 0x3C), and the last as a pointer to state. The
parent ignores clone results. The loop tests active triggers against
the player's shifted coordinates and calls the existing [event](../src/water_event.c)
and [trigger](../src/water_trigger.c) handlers. Only the trigger pointer
in a0 is required by those handlers.

The branch at 802ED9EC can bypass both history loads at 802EDA14 and
802EDA18. The comparisons at 802EDB98 and 802EDBB0 then retain the
previous s7 and s6. On a locked first pass these are the incoming
registers. [Resume](../asm/context.s) restores them from controller +34
and +30 respectively. [Cloning](../src/controller.c) leaves those words
alone. The empty output constraint preserves those bits without
assigning a guessed value. No claim about the first lock state follows.

The scan label keeps the switch constants in the inner loop. The two
compiler barriers retain the bound loads and the second trigger pointer
load, with v1 available for the vertical test. The offset register and
initial flag load have [target-specific bindings](register-constraints.md).
Both negative byte offsets recover the same 80111E08 word from explicit
o32 addresses inside the window. A native implementation would need
explicit history and direct field access.

```sh
python3 tools/trial.py "$ROM" water_trigger_scan water_setup
python3 tools/register_constraints.py
```
