# Omega overlay follow-up

USA Rev. 0, GCC 2.7.2 at -O2. All addresses are stage-specific with
exclusive upper bounds. All results here are static.

## Prison 802ECE30–802ED4C8 (1,688 bytes)

This is the start of Prison text in file 9F. The pre-promotion census
has one closed range, no sharing and a following entry at 802ED4C8.
The clone sites in the same bank independently establish the entry.
The three integer arguments are the inherited +0x6F4, +0x6F8 and
+0x6FC words. They select a scene record, a moving trigger and a
scene trigger. All entries in the table use hexadecimal.

| Prison clone | Record | Moving trigger | Scene trigger |
|---|---:|---:|---:|
| 802EDCE8 | 0E | 0A | 02 |
| 802EDD30, 802ED2D0 | E1 | 11 | 04 |
| 802EDDB4, 802ED468 | 4C | 12 | 06 |
| 802EDE88 | 87 | 14 | 09 |

After waiting for the player and checking the controller lookups, the
process performs the original record-dependent arena rewind and file
loads, then moves the record by 218 units. Record E1 also moves back.
The first process schedules E1 and E1 schedules 4C. Clone results are
not consumed. As in the stock code the loads have no added error
handling. The call to 8007F19C passes 0x6B, which that wrapper forwards
in a0 to 8007F08C. The integer argument view avoids treating +0x6F8 as
a pickup pointer in this process. Updating the record before the local
distance resolved both remaining scheduling differences.

```sh
python3 tools/workbench.py check overlay_prison 802ECE30 802ED4C8 src/n64/overlays/prison/prison_passage.c --name overlay_prison_func_802ECE30 --dir build/check-prison-passage
```

## Bridge 802F02F8–802F053C (580 bytes)

The direct calls at 802F15E8 (matched 802F1538) and 802F070C
are in this same bank. There are no arguments or consumed results.
The ordinary return precedes the entry at 802F053C. Follow the same
animation base and view +0x44 as Bridge 802F1270. The loop uses the
saved absolute X distance for the player action 0x210 test, then
recomputes distance using live actor pointers after setup. Keeping
both checks in the loop condition recovered the short circuits.
The signed step clamps to the appropriate side. Subtraction and step
addition preserve 32-bit wrapping. The first iteration precedes
the wait and the frame-8 and frame-23 sound uses the current X.

```sh
python3 tools/workbench.py check overlay_bridge 802F02F8 802F053C src/n64/overlays/bridge/bridge_approach.c --dir build/check-bridge-approach
```

## Bridge 802EEAE0–802EF178 (1,688 bytes)

Same-bank clone at 802ED348 (ID 15 hex). The reachable region ends
at 802EF144 after the jump at 802EF13C back to 802EEE0C and its
delay slot. The 13 remaining words are the compiler's unreachable
restores, return and stack adjustment. The workpkg epilogue and
reference checks found no other owners or incoming references there,
and the next entry is the confirmed callback at 802EF178.

The two lists at 802F20A8 and 802F20C0 each hold ten signed
halfword IDs followed by -1. The first IDs are 90 and 91 hex.
The three parallel lists at 802F20FC, 802F2110 and 802F2124 each
have eight IDs followed by -1. Only the first list of the three
controls the trip count. These are data in the Bridge image.
The matched global functions 8003823C and 800382DC corroborate
the 0x48 region stride, index at +0x44 and the XYZ translation
from +0x0C..14 to the copied frame at +0x2C..34. The flags at
802F2200 are read as a halfword between calls. The process waits
two ticks after all five lists.

Using a plain compound statement for the position macro let the
compiler reduce repeated indexed halfword reads to the same walks as
the original. A do-while-zero wrapper changed loop optimization.
The temporary absolute distance before the 512-unit test also matters.

```sh
python3 tools/workbench.py check overlay_bridge 802EEAE0 802EF178 src/n64/overlays/bridge/bridge_region_frames.c --dir build/check-bridge-region-frames
```

## Bridge 802F088C–802F0ACC (576) and 802F059C–802F079C (512)

The matched Bridge event clones 802F088C at 802EDD88. Its restart
at 802F0AB0 targets 802F059C, also the restart target of maintained
802F1768 at 802F18BC. Both new functions have single closed ranges
through ordinary compiler epilogues. 802F059C restarts itself via
8007CB84 at 802F0698 and 802F0784. All three new restart sites set
a1 to the target as well as a0 to the entry field address.

The setup records both X limits, establishes the controller and sets
its step and timer for 802F02F8 and 802F059C. A chained assignment
to the two halves of the actor scale word reproduces the low then high
halfword stores. Retain the duplicate Z clear, clone calls with
ignored results, raw animation load and arena rewind branch. The
cycle's timer is an unsigned argument word and can wrap from zero if
the player stays in action 502 hex. Its interrupt path zeros the timer
and breaks before the wait.

```sh
python3 tools/workbench.py check overlay_bridge 802F088C 802F0ACC src/n64/overlays/bridge/bridge_action_start.c --dir build/check-bridge-start
python3 tools/workbench.py check overlay_bridge 802F059C 802F079C src/n64/overlays/bridge/bridge_action_cycle.c --dir build/check-bridge-cycle
```

## Bridge 802F0ACC–802F0D08 (572 bytes)

The matched same-bank 802F0174 installs this action or directly
restarts to it at 802F0224. The range closes at the ordinary return
before 802F0D08. The descending loop writes +0x38 of 19 records of
stride 0x48. Keeping its mode in a local set before the counter
recovers the order of the two immediates. After clearing the Bridge
guard at 802F0BD4, the code selects presentation 10 and sets bit 3.
It waits 180 ticks before clearing parameter bit 15 of Bridge pickup
record 0 and replacing its X. Compare the other three records in
global 8006D694. The animation scratch area is rewound after the
0x18 removal and 60-tick wait, followed by the file loads also seen
in 802ED554. No clone return is consumed.

```sh
python3 tools/workbench.py check overlay_bridge 802F0ACC 802F0D08 src/n64/overlays/bridge/bridge_action_end.c --name bridge_802F0ACC --dir build/check-bridge-end
```

## Bridge 802F18E0–802F1B00 (544 bytes)

The global call to 802F1B00 at 8002CB48 passes through the nonzero
byte test at 8002CB38 of 802C0C80. The matched stage dispatch clears
this byte at 80016118. Across all mapped text banks the direct byte
stores with low immediate 0C80 occur at global 80016118, 80016C1C,
80016FE0 and Bridge 802ED0D8, 802F08F4, 802F0BD4. Only 802F08F4
writes nonzero, in the Bridge start process above. The guarded
callee uses the very same Bridge controller at 802F2228. In particular
its 802F1D00 call passes 802F18E0 as a1 to install_action. The other
arm at 802F1D20 installs the already matched 802F1768. This supplies
an incoming action edge beyond the census's address-only evidence.

802F18E0 closes with the normal return before 802F1B00. The action
requests five units via 802F0174 and restarts at 802F059C. As in
802F1270, the frame count is little endian. In this loop the signed
step selects which X limit to test before moving. The current X test
allows the final step past a limit. Keeping the actor pointer and X
live from the selected branch removed a redundant pointer reload.

```sh
python3 tools/workbench.py check overlay_bridge 802F18E0 802F1B00 src/n64/overlays/bridge/bridge_recoil.c --dir build/check-bridge-recoil
```

## Temple 802EE650–802EE9B8 (872 bytes)

The after-return candidate has an independent incoming call. On the
load path of the matched global setup 8000E0E0 (stage ID zero,
802E72C8 clear), file A0 is loaded at 802ECE30, followed by the two
cache routines 8008EA30 and 8008E980 with end 802F1AE0. 8000E618
calls 802EE650 directly. The bank assignment is supported by this
fresh load. No inference about resident bytes on the reuse path is
needed. The function returns before the next Temple entry at 802EE9B8.

The start process initializes the two 256-byte flag arrays in
descending order and 400 halfword slots at stride eight. Indexed
writes through a local array pointer with a separate fill value
match the descending pointer loops without forming a C pointer below
the first element. Selector 5 moves the same Y entries as 802EF9BC,
by 870 units at once. The four clones at 802EFCC4 inherit IDs
137–13A hex in argument 6, depth 324 in argument 7 and delay 60 in
the actor word. The matched child reads those words accordingly.
The manager uses the Temple pickup table with count 7 or 4 by
signed difficulty. No clone return is dereferenced.

```sh
python3 tools/workbench.py check overlay_temple 802EE650 802EE9B8 src/n64/overlays/temple/temple_setup.c --dir build/check-temple-setup
```

## Prison 802EDBAC–802EE048 (1,180 bytes)

The matched global setup 8000FF28 sets stage ID 4. With 802E72C8
clear it loads file 9F at 802ECE30, calls 8008EA30 and 8008E980
with end 802F2720 and clears the tail at 802F26D0. At 800104A8 it
directly calls 802EDBAC. This proves an incoming Prison edge for
the after-return candidate on the fresh-load path. The reuse path
is outside that argument. The ordinary return precedes the confirmed
same-bank 802EE048. No incoming parameter is required.

This initializes the same pair of byte arrays as Temple. The
positive-count scan retains the last qualifying index, including
the original lack of a default assignment for an empty scan. Four
selector paths clone the Prison process 802ECE30 with the integer
arguments documented above. Selector 2 is read again after cloning.
Four texture acquisitions precede the five 0x56 clones. Their data
addresses are 0x58 apart but the middle two of the first three are
launched in reverse address order. Separate labels retained the
stock load sequences. Pickup count is ten and selectors 5 through
9 start 802ED5C8. Expressing that inclusive range directly matched
the unsigned halfword load at the end.

```sh
python3 tools/workbench.py check overlay_prison 802EDBAC 802EE048 src/n64/overlays/prison/prison_setup.c --dir build/check-prison-setup
```
