# Omega XIII · Mirror ownership, floor selection and paired effects

Run `python3 tools/run_trace.py model_companions "$ROM"` with the research
dependencies. The [probe](../../../../tools/traces/actors/trace_model_companions.py) executes
the N64 routines in a supplied engine state. Its 10 floor queries, 10
paired model runs and 11 mirror schedules use the clean image.
All addresses and field offsets below are hexadecimal. The assigned
names describe observed behavior.

## Where the blue effect comes from

The [canonical action notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md)
associate 8004AB0C with a blue tint. At the N64 implementation level
the [five wrappers](../../../../src/n64/resident/actors/actor_effects.c) request two localized
3D effects through [80044964](../../../../src/n64/resident/actors/segment_wp_80044964.c). The last
parameter controls how many times the vertical XY model changes before
removal. The fixtures inspect model data in memory. The final visual
appearance on screen remains untested.

| Class 100 entry | Installer | Initial RGB | Radius | XY steps |
|---|---|---|---:|---:|
| 80042B90 | 80042C78 | 0,32,64 | 80 | 13 |
| 80044AF8 | 800466C0 | 32,64,0 | 80 | 13 |
| 800472DC | 80047BC8 | 64,0,48 | 90 | 13 |
| 8004AB0C | 8004AB84 | 128,128,192 | 128 | 6 |
| 8004AB48 | 8004BA4C, 8004BB64 | 128,128,192 | 128 | 13 |

Each installer supplies position through controller +6F4, +6F8 and
+6FC. The middle slot, a pickup pointer elsewhere, holds a fixed-point
Y word here. The launcher now uses target-width conversions without
dereferencing a pointer to an incompatible type.

[8004B71C](../../../../src/n64/resident/world/segment_wp_8004b71c.c) takes width, X and Y in
integer coordinates. Among enabled rows at or below Y, the first with
the smallest eligible Y wins. Both X edges must lie within the inclusive
endpoints. Each edge uses width shifted right by one, so widths 40 and
41 both fit exactly from −20 to 20. Width 42 fails. The tests include
disabled ties, both limits, shifted misses and a full-word −1 result.
[The shared declaration](../../../../src/n64/include/floor_search.h) also corrects the narrow
return declaration in [actor drawing](../../../../src/n64/resident/render/actor_update.c).

The table base is 800C2568, row count 80290998, enable bytes 801AE580.
[The 184-byte view](../../../../src/n64/include/floor_search.h) exposes X, Y, the endpoint
count and eight-byte entries with signed X offsets. A row has room for
21 entries. The search assumes an ordered, valid range and reads only
its extremes. No interpolation occurs.

The launcher uses width zero. If a floor qualifies, it requests
[80060E68](../../../../src/n64/resident/render/model_effects.c) there for six steps of radius −8
and blue +4. After one tick, even when the floor query failed, it
requests 80061220 at the original Y for steps of radius −1 and blue
+2. Both children wait two ticks after each change. The five presets
run with all floors enabled and all disabled. For query Y 40 and rows
80, 60 and 39, the XZ plane samples 60 and the XY plane 40. Each wait
checks translation, plane, first corner and all eight RGB triples.
Both lists empty after the last removal. The children sample shared
settings at entry. The tests do not imply serialization across other
producers or guarantee allocation success.

## The mirror can outlive its launcher

The [fragment grid tests](omega13-model.md) isolate the first child.
Here a kind-10 launcher runs the mirror constructor 80060A3C, animation
advance 800304C0, [80060D14](../../../../src/n64/resident/actors/segment_wp_80060d14.c), grid and
XY branch with real palette and texture operations. Sound, shake and
random draws remain stubbed as in the grid probe. Each pass supplies
one extra tick.

Controller +714 initially holds the file 87 package. The inherited
offset F88 and index seven select the stream through +FA4. This is
distinct from selector six at +FA0 in the 8004AB84 path. By the handoff
to 80060D14, +6E0 holds the primary actor and +714 the mirror. Both
launchers set the shared X and Y words but only 800507D0 sets Z.
The companion uses Z plus 80, producing 20080 for 800507D0 and 10080
for 80052898 with distinct supplied actor and global Z.

The mirror preserves the list link and copies the primary's remaining
bytes +4 through +117 each frame. Its bounds pointer still targets
**the primary's** +108. It shifts X and +38 by the signed horizontal
offset times 512, sets render bit 10 and clears +FA. The probe compares
every payload byte after each of nine advances. The C copy now uses
a bytewise builtin and unsigned shifts for target wrap.

8004AB84 sets 800A1600 to two, while 8004BA4C and 8004BB64 set four.
Neither reaction launcher initializes it. The test supplies these two
values and overwrites the word with eight after the first pass. The
captured delays persist. The two-tick run removes the primary then the
mirror on pass nine, the four-tick run on pass 18. Two immediate
allocations return mirror then primary. Replacing the latter's texture
ID with 201 leaves the delayed release on the next pass targeting 200.
The fixture ends with one palette reference. Its longer lifetime needs
a separate teardown trace.

Three additional runs start at the class 100 helper entry with selector
six and the two-tick delay supplied by 8004AB84. They execute the +FA0
script through six frames, or interrupt it by removing the controller.
Uninterrupted, the helper returns both actors on pass six and releases
texture 200 on pass seven. Removal before pass three leaves the mirror
at the head of the active list and the texture busy. Removal just
before pass seven leaves only the supplied source actor listed and
**still leaves the texture busy**. All three end with the palette
reference present. These forced interruptions isolate two different
resource windows. They do not simulate the whole Ice action or show
that ordinary play cancels this controller in isolation.

| Free actors after source allocation | First protected write PC | Result |
|---:|---|---|
| 0 | 80060B08 | Primary missing, texture write at +9C |
| 1 | 80060C38 | Mirror missing, first payload write at +4 |
| 2 | 80061BD0 | Pair live, grid temporary missing on pass zero |
| 3 | 80061460 | Pair and grid live, XY temporary missing on pass one |

In separate runs with writable low memory and two slots, grid cleanup
removes the launching pair of controller and source actor before the
XY request. The mirror process still completes through pass ten. With
three slots the grid completes on pass 60. With four all three children
run. These are synthetic pool limits. The tests establish neither
hardware low-page behavior nor exhaustion during ordinary play.
80060A3C remains outside accepted C. Failure affects an actor used for
further construction, beyond the [limited store cases](../12/omega12-low-access.md).

## Isolating a live resource owner

Run `python3 tools/run_trace.py inventory_companion "$ROM"` alongside the
[original isolation control](../10/omega10-isolation.md). The new test
replaces one of the 32 synthetic sleepers with the class 0x100 helper
at 80060A3C, with the selector and animation from file 87 above. This
is an injected launch. The other 31 controllers still include a synthetic
player, and inventory inputs and delivery order are supplied. The palette
cache reset is enabled here. The hardware and presentation substitutions
from the original test still apply. This **does not** reproduce the late
callback using normal inputs or show a nested quit during a real move.

* **Release before drain.** Rejoining restores the effect on its two-tick
  wait with the cursor four words into the selected stream. After eight
  further passes the two temporary actors have gone, the source is listed,
  and the helper has released the texture once and returned to the pool.
* **Release after drain.** The same controller is still on the inaccessible
  saved chain with the cursor three words into the stream at 800144E8.
  Its +6E0 and +714 still point to the two temporary actors. Both already
  belong to the rebuilt free chain. The texture is busy and the palette
  active. Resume with only the two presentation calls supplied. Four
  dispatcher visits after the first title wait, immediately before
  80014308, the texture is free and the palette inactive. The cache count
  is still one. The saved chain has not changed. No local texture release
  occurred. The probe stops before title package loading.

This is the converse of the [Temple transition](omega13-stages.md).
A free backing slot with a residual cache count and a cleared cache with
a busy slot are both possible at different boundaries. Query both tables,
the actor chain and the controller generation before attributing a leak.
