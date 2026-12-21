# Omega II · Bridge and Fortress

Static USA Rev. 0 evidence. All ends are exclusive. Checks below use
GCC 2.7.2 at the project default and the unmodified big-endian input.
Every listed interval has a single closed flow and no shared bytes.
Entries and reachable lengths refer to the census before promotion.

## Bridge setup and moving floor

[Setup](../../../../src/n64/overlays/bridge/bridge_setup.c) at 802ECE78–802ED530 adds 1,720 bytes.
The [resident loader](../../../../src/n64/resident/world/stage_start_w1.c) for stage ID 8 loads
file 9B at 802ECE30 on the fresh path. It calls 802ECE78 at 80011F84.
This establishes the bank independently of the after-return candidate.
See also the [Bridge catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Bridge.md)
and the [Task 4 comparison](../../tasks/task4.md). The pickup manager receives the
ten records at 802F1EA8 after the resource load of file 27 hex. Only
the fresh path calls the reset and advances the selector. The duplicate
slot resets belong in both arms. Bit 3 on reuse can skip the creation
of the second actor in the loader. The list removal here passes the
stored pointer unchanged for comparison, without dereferencing it.
The first actor has already been written by the loader before entry.
None of the clone returns are consumed.

As in the Fire setup, the width is a rounded word and the palette
count comes from a word read. The four calls of [802EF1AC](../../../../src/n64/overlays/bridge/bridge_wp_802ef1ac.c)
inherit the two halfword modes, region and trigger pointers and the
slot index via controller +6F4 through +700. The region pairs at
802F2088, 2090, 2098 and 20A0 end in trigger pairs four bytes later.
In decimal these are (564,568) for (1,2), (572,576) for (3,4),
(580,584) for (5,6) and (639,635) for (57,58).

[The floor process](../../../../src/n64/overlays/bridge/bridge_lift.c) adds 1,020 bytes at
802EFCCC–802F00C8. Setup clones this entry at 802ED4EC. The backedge
to 802EFD08 is followed by 36 bytes from 802F00A4 restoring ra, s4
through s0 and the 0x40 frame. The conservative address sweep flags
802F00C7 at 8000BCD8. The apparent high half at 8000BCB4 is killed
by the load at 8000BCB8 and two more loads. The low immediate is
added to the return of 80015F80 in [8000BC54](../../../../src/n64/resident/ai/segment_wp_8000bc54.c).
This is a distance, with no incoming reference to the tail. The next
entry is the matched 802F00C8, cloned at 802EDC84.

Trigger event 8 in [802ED888](../../../../src/n64/overlays/bridge/bridge_event.c) sets 802F221C.
The process requires an exact Y and inclusive edges on floor 31.
Both legs move regions 559 and 724, set the floor step and OR flags
at +94 hex in the same [record](../../../../src/n64/include/bridge_floor.h) as the 0x800
setup write. Camera offsets differ between legs. Initial sound
80064EC8 writes the kind and active fields before the updates via
80080D40, using the [Task 13](../../tasks/task13.md) view. Each update uses the
same pre-call region base for distance and pan. The final write
reactivates scene trigger 23.

```sh
make census
python3 tools/workbench.py check overlay_bridge 802ECE78 802ED530 src/n64/overlays/bridge/bridge_setup.c
python3 tools/workbench.py check overlay_bridge 802EFCCC 802F00C8 src/n64/overlays/bridge/bridge_lift.c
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

[The adjacent processes](../../../../src/n64/resident/world/stage_opponents.c) were also assembled
and linked together. Their 0x48-stride view uses a signed halfword at
+38 hex and a frame word at +44. Neither consumes a clone return.

* 800701D8–80070488 (688 bytes). The census labels this address-only.
  The [Bridge event handler](../../../../src/n64/overlays/bridge/bridge_event.c) materializes this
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

[Panel numbers](../../../../src/n64/resident/inventory/panel_numbers.c) at 80074D90–80074FBC add
556 bytes. The [inventory display](../../../../src/n64/resident/mixed/segment_8007_w4.c) calls
this entry at 80072CB8. The words at 800A6324 and 800A6328 point to
the two labels. The two buffers begin eight bytes apart with five
printable positions followed by zeroes in the stock data. Indexing
the digits in descending order preserves the last byte of zero
termination. The signed value for the second label comes from the
same table as [the cap](../../../../src/n64/resident/inventory/segment_wp_80074fbc.c). No new bounds
or sign handling. Compare the [native text evidence](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md).

```sh
python3 tools/workbench.py check global 800701D8 80070488 src/n64/resident/world/stage_opponents.c
python3 tools/workbench.py check global 80070488 80070704 src/n64/resident/world/stage_opponents.c
python3 tools/workbench.py check global 80074D90 80074FBC src/n64/resident/inventory/panel_numbers.c
python3 tools/units.py
```

## Bridge contact and resident panel bar

[The contact response](../../../../src/n64/overlays/bridge/bridge_contact.c) at 802F1B00–802F1D70
adds 624 bytes. The [Bridge guard](../01/omega-passages.md) at 8002CB38
selects this call at 8002CB48. Its first argument comes from the
caller's saved word at SP+3C. A result of 8000 hex takes the early
return at 8002DFD8. The first argument passes through to 800665D0,
which loads signed halfwords at offsets 0, 2, 4 and 6. The pose
stride agrees with [802F1664](../../../../src/n64/overlays/bridge/bridge_wp_802f1664.c).
Both calls restore the original 802C1900 pointer. Only a 4000 hex
result retries on part zero. For the six listed player actions the
choice of [802F18E0](../../../../src/n64/overlays/bridge/bridge_recoil.c) or
[802F1768](../../../../src/n64/overlays/bridge/bridge_wp_802f1768.c) depends on that retry.
A signed nonpositive halfword at controller +654 goes directly to
the sound path, bypassing the byte write for action 101 hex.

The transfer scan flags two resident calls to numerical address
802F1D34. Both call the [Prison entry](../../../../src/n64/overlays/prison/prison_trigger_zoom.c).
8006DB28 runs inside the stage 4 arm of [8006D694](../../../../src/n64/resident/world/stage_exits.c)
and 8006F9F8 runs in the child of [Prison 802ED5C8](../../../../src/n64/overlays/prison/prison_wp_802ed5c8.c).
Apparent addresses at 8004875C and 80068E20 instead add constants
to a coordinate and a resource pointer respectively. Loads kill the
high-half values in both cases.

[The panel bar](../../../../src/n64/resident/ui/panel_bar.c) at 800749E8–80074D90 adds
936 bytes. Its only direct caller at 8007296C passes an unsigned
halfword from controller +654 followed by 47 and 22. The callee
uses the full first argument, so the caller declaration now uses int.
The three existing functions sharing that caller unit still match.
The signed halfword at the end of the resource lookup scales the
width after division by 166. A zero width skips both primitives.
As in [8001B57C](../01/omega-render.md), 8002018C returns the current
primitive pointer. All RGB triples are written before they are read
and alpha is 128. The two strips overlap by one coordinate. The
second reverses the color order. The established debug profile
reproduces the multiply delays. Keeping the adjacent ratio and width
expressions on one source line avoids an additional assembler nop.

```sh
python3 tools/workbench.py check overlay_bridge 802F1B00 802F1D70 src/n64/overlays/bridge/bridge_contact.c
python3 tools/workbench.py check global 800749E8 80074D90 src/n64/resident/ui/panel_bar.c --debug
python3 tools/workbench.py check global 800728B0 80073588 src/n64/resident/mixed/segment_8007_w4.c
python3 tools/workbench.py check global 80073E74 80074084 src/n64/resident/mixed/segment_8007_w4.c
python3 tools/workbench.py check global 800750F0 80075320 src/n64/resident/mixed/segment_8007_w4.c
```

## Fortress player motion

[802ED550–802ED6FC](../../../../src/n64/overlays/fortress/fortress_limit.c) adds 428 bytes.
The class 58 hex clone in the [Fortress boss](../01/omega-fortress-boss.md)
loads this address at 802ED790 and 802ED794 and calls 8002830C at
802ED7D8. Two apparent interior references have other explanations.
The resident call at 8006DB08 is the [stage 4 Prison path](../../../../src/n64/resident/world/stage_exits.c)
to 802ED57C. At 8004B3C4 the subtraction of 2A00 hex applies to
actor X loaded at 8004B3BC. It does not use the earlier high half.

The process waits for action 303 hex, selects stream word two and
starts signed motion according to render bit 4. Up to 35 waits follow.
The two sign paths retain separate comparisons to 55730 hex, then two
independent clamps run before stream word zero and the velocity reset.
Using the offset local first for the word's address, as in
[Earth](../01/omega-earth.md), retained the second base load at 802ED698
and 802ED6B0.

```sh
python3 tools/workbench.py check overlay_fortress 802ED550 802ED6FC src/n64/overlays/fortress/fortress_limit.c
```

## Resident enemy command interpreter

[80071500–800719C0](../../../../src/n64/resident/actors/enemy_commands.c) adds 1,216 bytes.
The class 70 hex clone at 8000E688 passes 80071500 in a1.
[Stage starts](../../../../src/n64/resident/world/stage_start.c), [Bridge](../../../../src/n64/overlays/bridge/bridge_process.c)
and [Fortress](../../../../src/n64/overlays/fortress/fortress_encounters.c) also install this process.
The [reset helper](../../../../src/n64/resident/unclassified/8000/utility.c) starts at the exclusive end.
All internal references found outside the entry come from the ten
ordered slots at 800AD7A0. The unsigned bound before 8007168C checks
ten entries. Slot 5 and the out-of-range arm share the epilogue at
8007198C. The workbench verified all ten local relocations and the
catalogued vector digest. Those 40 data bytes do not count as code.

* Each scan obtains the stream from 800C11E4 and computes two nested
  rectangles. Mode 2 bypasses the checks. Mode 1 accepts the entire
  outer rectangle, including the edges. Other modes exclude the
  strict interior of the smaller rectangle.
* Opcode 6 advances the [slot index](../../../../src/n64/include/actor_slots.h) even
  when the mask at 802C1140 fails. Opcode 9 skips seven words without
  advancing the index when the byte at 802F60A0 is set. The only
  opcode 9 in the ten registered streams occurs in the Wind stream.
  See the [Wind catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Wind.md).
  The resident linkage label identifies this address without assigning
  the byte to resident data. For 1 and the accepted path of 9 the
  [constructor](../../../../src/n64/resident/actors/character_spawn.c) receives the sentinel one
  through 800B9BDC. Only 1 sets 800A1690.
* A slot with first halfword -1 gets its quota from the record,
  concurrent limit from the first reset word and zero count and delay.
  Later eligible visits decrement the delay. The comparison at +4
  is signed. Only success from [800719F0](../../../../src/n64/resident/unclassified/8007/segment_wp_800719f0.c)
  spends quota, increments the count and rearms the delay from opcode
  4. The shift pair passes the type as a signed halfword.
  Assigning the index increment after the 800A1690 selection kept
  the first word advance out of the jump delay slot. All ten prior
  functions using the slot header retained their exact code.

This stock check uses the [stream registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
and [record widths](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md).
Each stream reaches its word sentinel and the largest reserves 20
records, within the 400 slots initialized by the stage code.

```sh
python3 tools/workbench.py check global 80071500 800719C0 src/n64/resident/actors/enemy_commands.c
PYTHONPATH=tools python3 - <<'PY'
import struct
from layout import read_rom
from workbench import region
rom, reg = read_rom("baserom.z64"), region("global")
sizes = {0:7, 1:7, 2:2, 3:2, 4:2, 6:8, 7:2, 8:1, 9:7}
starts = (0x2D40,0x2EB8,0x2F9C,0x30E4,0x33A8,0x361C,0x3890,0x3A54,0x3A7C,0x3C88)
for start in starts:
    p = 0x800B0000 + start
    slots = 0
    while (cmd := struct.unpack_from(">I", rom, reg.start + p - reg.vma)[0]) != 0xFFFF:
        if cmd == 9:
            assert start == 0x30E4
        slots += cmd in (0, 1, 6, 9)
        p += sizes[cmd] * 4
    print(hex(start), hex(p), slots)
PY
```

## Save status dispatcher

[8007AD84–8007AE18](../../../../src/n64/resident/save/save_status.c) adds 148 bytes.
The six direct callers include [8007816C](../../../../src/n64/resident/ui/pad_menus.c),
which calls it at 800781C8 and 800782DC. The latter tests the
return and retries on a nonzero response. The only outside interior
references are the ordered six-slot vector at 800AF070, verified
with the bounded dispatch at 8007ADA8. Cases 1, 4 and 6 call the
[message panels](../../../../src/n64/resident/ui/message_panels.c) without arguments.
The three other handlers take the caller's controller pointer.

The unsigned test of status minus one also supplies the zero result
for any value outside 1 through 6. Binding that initialized predicate
to the return register lets GCC share the range check with the switch.
Only the failing arm returns the predicate. All valid arms return the
selected callee's result. There is no dependence on incoming v0.

```sh
python3 tools/workbench.py check global 8007AD84 8007AE18 src/n64/resident/save/save_status.c
```

## Bridge trigger scan

[802ED5EC–802ED880](../../../../src/n64/overlays/bridge/bridge_scan.c) adds 660 bytes.
The [setup process](../../../../src/n64/overlays/bridge/bridge_setup.c) loads a1 at 802ED310 and
802ED314, then clones this class 15 hex process at 802ED318. The
census closes at 802ED850 after the jump to 802ED638. The remaining
48 bytes restore ra and s7 through s0, unwind the 0x40 frame and
return. The tail reference sweep is empty. The next independent entry
is the matched two-instruction stub called by the zero case.

The resident call at 800490AC reaches the [Fortress boss](../01/omega-fortress-boss.md).
Two apparent references to 802ED800 at 8002A8A4 and 80046DA0 each
subtract 2800 hex from actor X after a load at 8002A8A0 and 80046D98
respectively. The subtraction at 8004B3C4 is described above.

After each two-tick wait a fall beyond the lower limit plus 10000 hex
clears 800A5FA0 and calls [80035D34](../../../../src/n64/resident/unclassified/8003/life_transition.c) with 1.
Like the [Fire scan](../../../../src/n64/overlays/fire/fire_omega_802ee34c.c), this process restores
the window before traversing the list. Bridge uses inclusive XY bounds
without a Z check. The upper two bits of the low halfword select
the stub, a skip, [802ED888](../../../../src/n64/overlays/bridge/bridge_event.c) or
[802EDDCC](../../../../src/n64/overlays/bridge/bridge_trigger.c). Both post-scan comparisons use
the saved pre-reset flags. The second observes any clear from the first.

With GCC 2.7.2 the inline dispatch keeps the first two switch constants
outside both loops and leaves C000 hex inside. Separating the first
change test lets the compiler retain the window +10 hex address too.
The compiler loop dump reports 57 and 115 instructions at those passes.

```sh
python3 tools/workbench.py check overlay_bridge 802ED5EC 802ED880 src/n64/overlays/bridge/bridge_scan.c
```

## Bridge ranged attack

[802F0E84–802F1270](../../../../src/n64/overlays/bridge/bridge_ranged.c) adds 1,004 bytes.
[802F1538](../../../../src/n64/overlays/bridge/bridge_wp_802f1538.c) selects this routine at
802F1614 for distance greater than 190 and byte 802F220C clear.
The following [attack](../../../../src/n64/overlays/bridge/bridge_actions.c) starts at 802F1270.
The outside-reference scan finds three apparent interior addresses.
8003467C ORs bit 12 into the halfword loaded at 80034670.
80065C4C and 80065C58 are two writable pointers in
[80065C38](../../../../src/n64/resident/unclassified/8006/segment_wp_80065c38.c). That process is cloned
by the [Stage 7 TEST LAB path](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md)
through 80065668 and 80065BAC. Neither is a Bridge code entry.

* The record at 802F1E28 is the class 16 hex argument from setup.
  Its +3C word is the same 802F1E64 cleared on
  [action end](../../../../src/n64/overlays/bridge/bridge_action_end.c). The X correction uses
  the process actor after projecting part two using 802C19C8. Frame
  12 sets this word to 4, initializes the neighboring fields and
  starts sound 21C hex unless the queried state already equals 3.
* Starting at frame 14 and tick 21, [802F1664](../../../../src/n64/overlays/bridge/bridge_wp_802f1664.c)
  checks the record at 802F2150. Its first stock word is 2.
  Only a return of 8000 hex with player +654 nonzero advances the
  counter. The first and alternate qualifying contacts recompute X.
  The signed division by 512 retains the bias before shifting.
  [802F0D08](../../../../src/n64/overlays/bridge/bridge_wp_802f0d08.c) uses the resulting
  802F2204 minus 6C00 hex. The clone result is unused.
* Damage resets to 3 for actions 700 and 701 hex or 5 otherwise.
  The low half of the [damage result](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c)
  gates the action change. After the last wait, the signed difficulty
  index selects a signed halfword at 802F2168 for controller +6FC.
  The five stock values are 70, 70, 40, 15 and 4.
* Passing the X address into an inline helper let GCC keep Y and
  the remaining record accesses on the second base. Dropping each
  of the three initialized register bindings independently changes
  the emitted code. The two v0 locals in the helper have separate
  scopes. The contact delta is initialized before each use.

```sh
python3 tools/workbench.py check overlay_bridge 802F0E84 802F1270 src/n64/overlays/bridge/bridge_ranged.c
```

## Resident stage save

[8007A430–8007AA44](../../../../src/n64/resident/world/stage_save.c) adds 1,556 bytes. The only
external control entry is 80079988 in [state 2](../../../../src/n64/resident/ui/menu_dispatch.c).
The other references are exactly the nine bounded slots at 800AEFD8.
The workbench compared each local target and the catalogued digest.
The 36 data bytes are excluded. The [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies 800798A8 as the automatic stage-save flow.

The caller initially enters state 3, where [80079A00](../../../../src/n64/resident/ui/pad_menus.c)
already writes the menu controller. Every route to state 2 passes
through [80079C88](../../../../src/n64/resident/save/save_panels.c). That function either checks
for a nonnegative [available slot](../../../../src/n64/resident/ui/segment_wp_80079f04.c) or
sends control to state 1. State 1 returns 2 only after setting a
slot's used word to one. The new function obtains the index again,
then clears that word and records the pre-increment global sequence.
There is no new failure branch.

The [stage dispatcher](../../../../src/n64/resident/world/stage_dispatch.c) selects exactly the
following seven stage entries with calls into this menu. Records use
the absolute stage ID. Counter order follows the case bodies.

| Stage | Process | Call to 800798A8 | Counter word | Label address |
|---:|---|---|---|---|
| 1 | 8000F004 | 8000F068 | 800B9C1C | 800AECB4 |
| 3 | 8000E800 | 8000E858 | 800B9C20 | 800AECBC |
| 4 | 8000FF28 | 8000FFA4 | 800B9C24 | 800AECC4 |
| 2 | 8000F7D0 | 8000F80C | 800B9C28 | 800AECCC |
| 5 | 800108FC | 80010940 | 800B9C2C | 800AECD4 |
| 8 | 80011780 | 800117F4 | 800B9C30 | 800AECDC |
| 9 | 8001205C | 80012090 | 800B9C34 | 800AECE4 |

The switch vector sends 6 and 7 to 8007A5CC, also the out-of-range
path. Those paths retain incoming s2 as the third formatter argument.
The caller loads its six-slot vector address 800AEEC0 into s2 at
8007992C–30. Its dispatch leaves s2 unchanged at 80079988. The first
callee 80079F04 uses v0, v1 and a0 and preserves s2. Following the
[Wind precedent](../../../../src/n64/overlays/wind/wind_c.c), an empty output constraint captures
that value after the call. It emits no instructions. Capturing it at
entry instead moves the s2 save ahead of ra. This preserves the
unusual default path without claiming that the vector is a valid
string or that a normal stage uses it. The seven actual labels are
at most six characters, and their signed modulo-100 suffixes fit
the 16 bytes before the saved registers. 8008E880 spills a1 through
a3, passes a pointer to those variable arguments, terminates on a
nonnegative length and returns the length.

[SaveBuffer](../../../../src/n64/include/save_buffer.h) supplies both the 0x7C-stride
records and the word view. The ten inventory entries and eight
zero-extended halfwords go to the same arrays read by the restore
screen. The repeated +60 hex store precedes the [checksum](../../../../src/n64/resident/unclassified/8003/segment_wp_8003c748.c).
Three one-tick waits precede the [write](../../../../src/n64/resident/save/save_write.c).
On success a rising edge of button 2 returns 5. On failure the
[status dispatcher](../../../../src/n64/resident/save/save_status.c) runs and the caller gets 3.

```sh
python3 tools/workbench.py check global 8007A430 8007AA44 src/n64/resident/world/stage_save.c
```

## Resident two-pass text drawing

[Global 8001CA88–8001D1BC](../../../../src/n64/resident/render/glyph_text.c) covers 1,844 bytes.
Calls include 8001D508, 800206E0 and 80020CE4. The stock census closes
at the return delay slot in one interval with no open or shared bytes.
The transfer and address scan finds no external interior reference.
The matched message panels also supply text, XY position, spacing,
palette, base and alignment in this order. The Native HUD and UI wiki
records the need to preserve the live caller state around 8001CA88.
This reconstruction uses the original entry and argument layout.

The first pass counts the high byte of each mapped width plus spacing.
Unmapped bytes consume the base width alone. The second pass repeats
the mapping and makes base-specific Y adjustments, including the
distinct apostrophe and comma handling. It fills a kind-2 node through
8002018C, repeats the first RGB triplet and calls 8001EAE4 with key
zero. The original advances X independently of queue capacity. The
return value is the measured width. These are static observations.

```sh
python3 tools/workbench.py check global 8001CA88 8001D1BC src/n64/resident/render/glyph_text.c --dir build/check-glyph-text
```
