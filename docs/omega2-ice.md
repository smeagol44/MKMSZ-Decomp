# Omega II · Bridge and Fortress

Static USA Rev. 0 evidence. All ends are exclusive. Checks below use
GCC 2.7.2 at the project default and the unmodified big-endian input.
Every listed interval has a single closed flow and no shared bytes.
Entries and reachable lengths refer to the census before promotion.

## Bridge setup and moving floor

[Setup](../src/bridge_setup.c) at 802ECE78–802ED530 adds 1,720 bytes.
The [resident loader](../src/stage_start_w1.c) for stage ID 8 loads
file 9B at 802ECE30 on the fresh path. It calls 802ECE78 at 80011F84.
This establishes the bank independently of the after-return candidate.
See also the [Bridge catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Bridge.md)
and the [Task 4 comparison](task4.md). The pickup manager receives the
ten records at 802F1EA8 after the resource load of file 27 hex. Only
the fresh path calls the reset and advances the selector. The duplicate
slot resets belong in both arms. Bit 3 on reuse can skip the creation
of the second actor in the loader. The list removal here passes the
stored pointer unchanged for comparison, without dereferencing it.
The first actor has already been written by the loader before entry.
None of the clone returns are consumed.

As in the Fire setup, the width is a rounded word and the palette
count comes from a word read. The four calls of [802EF1AC](../src/bridge_wp_802ef1ac.c)
inherit the two halfword modes, region and trigger pointers and the
slot index via controller +6F4 through +700. The region pairs at
802F2088, 2090, 2098 and 20A0 end in trigger pairs four bytes later.
In decimal these are (564,568) for (1,2), (572,576) for (3,4),
(580,584) for (5,6) and (639,635) for (57,58).

[The floor process](../src/bridge_lift.c) adds 1,020 bytes at
802EFCCC–802F00C8. Setup clones this entry at 802ED4EC. The backedge
to 802EFD08 is followed by 36 bytes from 802F00A4 restoring ra, s4
through s0 and the 0x40 frame. The conservative address sweep flags
802F00C7 at 8000BCD8. The apparent high half at 8000BCB4 is killed
by the load at 8000BCB8 and two more loads. The low immediate is
added to the return of 80015F80 in [8000BC54](../src/segment_wp_8000bc54.c).
This is a distance, with no incoming reference to the tail. The next
entry is the matched 802F00C8, cloned at 802EDC84.

Trigger event 8 in [802ED888](../src/bridge_event.c) sets 802F221C.
The process requires an exact Y and inclusive edges on floor 31.
Both legs move regions 559 and 724, set the floor step and OR flags
at +94 hex in the same [record](../src/bridge_floor.h) as the 0x800
setup write. Camera offsets differ between legs. Initial sound
80064EC8 writes the kind and active fields before the updates via
80080D40, using the [Task 13](task13.md) view. Each update uses the
same pre-call region base for distance and pan. The final write
reactivates scene trigger 23.

```sh
make census
python3 tools/workbench.py check overlay_bridge 802ECE78 802ED530 src/bridge_setup.c
python3 tools/workbench.py check overlay_bridge 802EFCCC 802F00C8 src/bridge_lift.c
PYTHONPATH=tools python3 - <<'PY'
from layout import read_rom
from workpkg import tail_references
print(tail_references(read_rom('baserom.z64'), 'overlay_bridge', 0x802F00A0, 0x802F00C8))
PY
```

Two additional Bridge processes 802EE0DC and 802EE638 remain assembly.
Both consume the result of a clone of 800604CC as a destination for
the actor word. The available pool evidence does not guarantee success.

## Resident stage processes and text

[The adjacent processes](../src/stage_opponents.c) were also assembled
and linked together. Their 0x48-stride view uses a signed halfword at
+38 hex and a frame word at +44. Neither consumes a clone return.

* 800701D8–80070488 (688 bytes). The census labels this address-only.
  The [Bridge event handler](../src/bridge_event.c) materializes this
  entry in a1 at 802EDA60, 802EDB24 and 802EDCE8. The first two
  converge at 802EDD18 via jumps at 802EDA98 and 802EDB5C. The third
  falls through. All three issue the same class 15 hex clone, with
  +6F4 set to 21, 20 and 21 hex respectively. The child narrows this
  word into the actor at +78. Preserve the duplicate Z clear, optional
  arena rewind, both resource loads and explicit restart to 8006F588.
* 80070488–80070704 (636 bytes). Prison 802F0EC4 passes its own
  controller at +6F4 in the clone's delay slot. The parent waits at
  802F0F7C until that word is clear. This child retains the incoming
  pointer before overwriting its own argument. It clears the parent
  on the twelfth iteration, independently of the returned animation
  frame. The loop compares that frame against the little-endian count.
  The final backedge to 800706BC and its delay slot precede a
  48-byte unreachable tail from 800706D4. This restores ra and all
  eight saved registers and reverses the 0x38-byte frame. The tail
  reference sweep found no incoming references or other owners.

[Panel numbers](../src/panel_numbers.c) at 80074D90–80074FBC add
556 bytes. The [inventory display](../src/segment_8007_w4.c) calls
this entry at 80072CB8. The words at 800A6324 and 800A6328 point to
the two labels. The two buffers begin eight bytes apart with five
printable positions followed by zeroes in the stock data. Indexing
the digits in descending order preserves the last byte of zero
termination. The signed value for the second label comes from the
same table as [the cap](../src/segment_wp_80074fbc.c). No new bounds
or sign handling. Compare the [native text evidence](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md).

```sh
python3 tools/workbench.py check global 800701D8 80070488 src/stage_opponents.c
python3 tools/workbench.py check global 80070488 80070704 src/stage_opponents.c
python3 tools/workbench.py check global 80074D90 80074FBC src/panel_numbers.c
python3 tools/units.py
```
