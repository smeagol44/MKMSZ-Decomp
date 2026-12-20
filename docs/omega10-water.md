# Omega X · Water

These are descriptive names based on static analysis of USA Rev. 0.
The [Water catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Water.md)
and [Omega II](omega2-wave.md) identify the bank and the fresh-load route.
No visual identification or live state is assumed. All ends are exclusive.

## Moving contact hazard · 802F1314–802F1A30

[Setup](../src/water_setup.c) launches eight class 0x4B children after a
successful texture acquisition. The first entry reference is at 802ED5C4.
[The child](../src/water_patrol.c) uses the four [inherited words](../src/water_patrol.h)
for two trigger indices, a horizontal range and a texture. A failed palette
or a null +6E0 exits the process at 802F13C0 or 802F1404. The
[selector](../src/actors.c) writes +6E0 even on failure and
[exit](../src/controller.c) cannot return to the caller. Neither clone at
802F1814 or 802F1928 consumes the result. The corresponding
[palette cycle](../src/water_palette.c) receives six and the affected actor.

The first [rectangle test](../src/segment_wp_80034b6c.c) checks the player.
If that does not qualify, a class-two lookup and test can set bit 1.
No other path consumes the secondary controller. Both targets share a
consecutive contact count, but have separate 60-iteration cooldowns.
A qualifying hit requires at least four iterations and nonzero +654.
The [damage helper](../src/segment_wp_8002e1fc.c) can lower the amount in
place. The initial 0x20 is written just once, before the loop. On idle
passes the trigger advances by 16, reversing and undoing the step at either
bound. The actor follows its X coordinate.

The second trigger gates animation every other iteration. GCC spills the
untied general operand to sp+1C in the 0x68 frame. The only accesses there
are loads at 802F19C8 and 802F19EC followed by a store at 802F19F8.
All calls pass at most four words, so outgoing argument homes end at sp+10
exclusive. The sole address passed into the frame is sp+10 to the damage
helper, which accesses only the halfword there. No initial parity is known.
The final jump at 802F19F4 returns to 802F1534. The 13 detached restore
words at 802F19FC match GCC. The work-package tail checks found no references
to the delay slot or tail and no competing extent before 802F1A30.

## Trigger levels and platforms · 802EEB34–802EF784

[The scan](../src/water_trigger_scan.c) described in [Omega VII](omega7-water.md)
launches [the level process](../src/water_level.c) for geometry file 74
records 2, 17 and 18. It adjusts the corresponding trigger Y by 16.
The four-tick wait follows the mode read and precedes the other three
argument reads. The mode indexes the maximum heights at Water 802F2C64.
The minimum height is 32. The lower and raise commands come from
[trigger events](../src/water_event.c) and [geometry motion](../src/water_motion.c).

| Mode | Trigger | Event region | Max | Step | Initially at max |
|---|---|---|---:|---:|---|
| 0 | 16 | 132 | 1152 | 4 | selector other than 4 and 5 |
| 1 | 20 | 371 | 1152 | 4 | selectors 4 and 5 |
| 2 | 19 | 959 | 1136 | 2 | selector 3 |

The branch at 802EECA8 rejoins the mode-two test at 802EECFC, so mode
two also starts low on selectors 4 and 5. An attempted step beyond either
limit is undone and clears the corresponding command. The minimum state
hides the primary event region at Y = -128000. Trigger +38 selects paired
floor and box indices 35/69 or 36/70, using the [distinct tables](omega9-stages.md)
at 800C2568 and 802E729C. The second platform stops beyond its left
boundary. The code compares exact shifted Y and inclusive X bounds twice,
before and after any player carry. Keep the repeated writes at 802EF224
and 802EF42C. No intervening call consumes those argument sets.
The 0x8000 request draws an untextured quad from the projected upper left
to the screen's bottom right unless clipped. The initial heights and
bounded steps keep the signed divisor positive on these routes.

The [20-byte update](task12.md) at sp+18 may retain more than unused
padding. If event A2 already reports status 3, 802EED8C skips the
constructor and only offset 4 is written before queueing. Do not infer
mask 0x0B on this path. The pre-incremented counter at sp+5C likewise
retains its incoming bits unless the state is negative. No value is
assumed for either input. At most four argument words
are passed at each call here, with outgoing register homes below
sp+10. The first call is a one-argument wait and neither area is passed
to it. The empty constraints preserve both inputs. One unused spill
keeps the saved registers at sp+90 without changing these positions.
The jump at 802EF748 returns to 802EED28. The delay slot and 13 detached
restore words pass the same ownership and reference checks as the patrol.

Run the [bounded stock probe](../tools/trace_water_level.py) with
`python3 tools/trace_water_level.py "$ROM"`. It reads the packed geometry
and bank, then checks 36 combinations of modes, selectors and commands.
It uses synthetic process, region, player and queue state, stubs waits,
status, synchronization and visibility, and executes the actual queue
copy. With status forced to 3, all 19 untouched bytes in the first message
survive. Three patrol cases check both parities and unsigned wrap. These
slices establish behavior under the supplied inputs, without asserting
which bytes or statuses occur in play.
