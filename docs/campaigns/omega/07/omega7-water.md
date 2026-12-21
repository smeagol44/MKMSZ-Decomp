# Water trigger scan

The [scan](../../../../src/n64/overlays/water/water_trigger_scan.c) covers 802ED7A8–802EDC04
(exclusive) in Water, **1,116 matching bytes** at GCC 2.7.2 -O2.
This is static USA Rev. 0 evidence. The [overlay map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
and the [fresh-load path](../02/omega2-wave.md) identify file A1. The
[matched setup](../../../../src/n64/overlays/water/water_setup.c) passes this entry to the class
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
the player's shifted coordinates and calls the existing [event](../../../../src/n64/overlays/water/water_event.c)
and [trigger](../../../../src/n64/overlays/water/water_trigger.c) handlers. Only the trigger pointer
in a0 is required by those handlers.

The branch at 802ED9EC can bypass both history loads at 802EDA14 and
802EDA18. The comparisons at 802EDB98 and 802EDBB0 then retain the
previous s7 and s6. On a locked first pass these are the incoming
registers. [Resume](../../../../asm/context.s) restores them from controller +34
and +30 respectively. [Cloning](../../../../src/n64/resident/mixed/controller.c) leaves those words
alone. The empty output constraint preserves those bits without
assigning a guessed value. No claim about the first lock state follows.

The scan label keeps the switch constants in the inner loop. The two
compiler barriers retain the bound loads and the second trigger pointer
load, with v1 available for the vertical test. The offset register and
initial flag load have [target-specific bindings](../../../register-constraints.md).
Both negative byte offsets recover the same 80111E08 word from explicit
o32 addresses inside the window. A native implementation would need
explicit history and direct field access.

```sh
python3 tools/trial.py "$ROM" water_trigger_scan water_setup
python3 tools/register_constraints.py
```

## Water geometry coordinator

[802F0A84](../../../../src/n64/overlays/water/water_motion.c) adds **1,936 bytes** through
802F1214 exclusive at GCC 2.7.2 -O2. The class 0x15 registration
at 802ED4BC supplies 802F2C10 through +6F4. There is no incoming
argument register or result. The first 1,888 bytes are closed and
unshared at intake. The final jump to 802F0C4C and delay word precede
a 48-byte restore of the same 0x58 frame at 802F11E4. The work-package
tail checks found no outside reference or overlap before 802F1214.
The input table has exactly [six triples and a terminator](../02/omega2-motion-inputs.md).
Each child receives region, floor and wall lists in +700/+704/+708.
The [motion process](../../../../src/n64/resident/render/geometry_motion.c) loops indefinitely
with +6F8 as its Y word. Controller words and view addresses are o32
operations. The two bases for view updates are 80111E44 and 80111E18.
The [register constraints](../../../register-constraints.md) keep the first
cursor separate from later constants and order the view transition.

### Why an empty pool cannot reach a null child access here

The proof uses the completion word, independent of pool capacity.
[Cloning](../../../../src/n64/resident/mixed/controller.c) on an empty head returns zero and
leaves that head empty. From 802F0AD4 there is no yield, removal or
other allocator between the six clones and the first motion launch.

* Below selector 4 the process sets 802F2E7C to 2 and attempts to
  launch [8003ABF8](../../../../src/n64/resident/unclassified/8003/segment_wp_8003abf8.c) on child zero.
* Otherwise it waits for 802F2E7C to be zero, then sets it to 2 and
  attempts the same launch on child two. Setup zeroes the word at
  802ED158. The only other direct writer outside this coordinator
  sets it to **1** at 802F02D0. If the first wait sees that 1 there
  is no child to clear it and execution stays in the wait.

If any geometry allocation fails, every subsequent allocation up to
the first wait also fails. In particular no motion process acquires
the flag to clear it. The only address constructions for this completion
word are 802F0B70, 802F0BD8 and the later 802F0CB4. No literal pointer
occurs in the stock ROM. Fresh stage setup removes the previous list.
A failed launch therefore leaves the process waiting, even if another
process later frees slots. No child access or forwarding to a successful
motion clone can follow that failure. This preserves the stock wait
and proves no general allocator invariant.

```sh
python3 tools/run_trace.py water_motion "$ROM"
python3 tools/trial.py "$ROM" water_motion water_setup
```

The bounded stock test runs actual cloning through entry to the first
wait, using synthetic free lists of lengths 0–7 for selectors 3 and 4.
All 16 cases passed. Later scheduling and flag ownership are static
evidence, outside the scope of that test.
