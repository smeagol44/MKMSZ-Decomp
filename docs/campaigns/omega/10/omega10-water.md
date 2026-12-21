# Omega X · Water

These are descriptive names based on static analysis of USA Rev. 0.
The [Water catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Water.md)
and [Omega II](../02/omega2-wave.md) identify the bank and the fresh-load route.
No visual identification or live state is assumed. All ends are exclusive.

## Moving contact hazard · 802F1314–802F1A30

[Setup](../../../../src/n64/overlays/water/water_setup.c) launches eight class 0x4B children after a
successful texture acquisition. The first entry reference is at 802ED5C4.
[The child](../../../../src/n64/overlays/water/water_patrol.c) uses the four [inherited words](../../../../src/n64/include/water_patrol.h)
for two trigger indices, a horizontal range and a texture. A failed palette
or a null +6E0 exits the process at 802F13C0 or 802F1404. The
[selector](../../../../src/n64/resident/mixed/actors.c) writes +6E0 even on failure and
[exit](../../../../src/n64/resident/mixed/controller.c) cannot return to the caller. Neither clone at
802F1814 or 802F1928 consumes the result. The corresponding
[palette cycle](../../../../src/n64/overlays/water/water_palette.c) receives six and the affected actor.

The first [rectangle test](../../../../src/n64/resident/unclassified/8003/segment_wp_80034b6c.c) checks the player.
If that does not qualify, a class-two lookup and test can set bit 1.
No other path consumes the secondary controller. Both targets share a
consecutive contact count, but have separate 60-iteration cooldowns.
A qualifying hit requires at least four iterations and nonzero +654.
The [damage helper](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c) can lower the amount in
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

[The scan](../../../../src/n64/overlays/water/water_trigger_scan.c) described in [Omega VII](../07/omega7-water.md)
launches [the level process](../../../../src/n64/overlays/water/water_level.c) for geometry file 74
records 2, 17 and 18. It adjusts the corresponding trigger Y by 16.
The four-tick wait follows the mode read and precedes the other three
argument reads. The mode indexes the maximum heights at Water 802F2C64.
The minimum height is 32. The lower and raise commands come from
[trigger events](../../../../src/n64/overlays/water/water_event.c) and [geometry motion](../../../../src/n64/overlays/water/water_motion.c).

| Mode | Trigger | Event region | Max | Step | Initially at max |
|---|---|---|---:|---:|---|
| 0 | 16 | 132 | 1152 | 4 | selector other than 4 and 5 |
| 1 | 20 | 371 | 1152 | 4 | selectors 4 and 5 |
| 2 | 19 | 959 | 1136 | 2 | selector 3 |

The branch at 802EECA8 rejoins the mode-two test at 802EECFC, so mode
two also starts low on selectors 4 and 5. An attempted step beyond either
limit is undone and clears the corresponding command. The minimum state
hides the primary event region at Y = -128000. Trigger +38 selects paired
floor and box indices 35/69 or 36/70, using the [distinct tables](../09/omega9-stages.md)
at 800C2568 and 802E729C. The second platform stops beyond its left
boundary. The code compares exact shifted Y and inclusive X bounds twice,
before and after any player carry. Keep the repeated writes at 802EF224
and 802EF42C. No intervening call consumes those argument sets.
The 0x8000 request draws an untextured quad from the projected upper left
to the screen's bottom right unless clipped. The initial heights and
bounded steps keep the signed divisor positive on these routes.

The [20-byte update](../../tasks/task12.md) at sp+18 may retain more than unused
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

Run the [bounded stock probe](../../../../tools/traces/stages/trace_water_level.py) with
`python3 tools/run_trace.py water_level "$ROM"`. It reads the packed geometry
and bank, then checks 36 combinations of modes, selectors and commands.
It uses synthetic process, region, player and queue state, stubs waits,
status, synchronization and visibility, and executes the actual queue
copy. With status forced to 3, all 19 untouched bytes in the first message
survive. Three patrol cases check both parities and unsigned wrap. These
slices establish behavior under the supplied inputs, without asserting
which bytes or statuses occur in play.

## Selector-six setup · 802ECE30–802ED0F8

This [match](../../../../src/n64/overlays/water/water_selector_six.c) revisits the
[held Omega VII candidate](https://github.com/smeagol44/MKMSZ-Decomp/blob/f22696314d4c2c7aef2a5bc09472045d832062c1/experiments/omega7-water/README.md).
It uses the current declarations and the shared scene views. The sole
stock Water caller is [8000FE08](../../../../src/n64/resident/world/stage_start.c). Files 75, 98
and 97 are loaded in order. [80071B20](../../../../src/n64/resident/actors/character_spawn.c) uses
the inherited actor word as texture 0x21 and args[0] as kind 11. The
clone is published at 802ECF88. The unchecked +6D0 halfword store
follows at **802ECF8C**. Preserve it even though the child later clears
the field and writes the inherited three. [File 76](../../../../src/n64/resident/render/scene_parser.c)
has one positive frame count among 26 objects, 121 at index 11. Its
first face has value 0x81F. [80024508](../../../../src/n64/resident/render/scene.c) maps that to
file 77 +FC and the halfword at +FE selects texture 0x85. The process
sets mode two, requests frame playback, starts the Water scanner, queues
event 0x228 and requests the last two processes.

### Why the first clone has a slot

Earlier requests require **at least nine reachable nodes**. At most six
are live when the overlay requests the first clone.
It does not assume the full [65-node initialization](../../tasks/task13.md) remains
available throughout play. It applies to stock stage transitions with
intact records, the ordinary scheduler and no external state edits.
As in [Prison](omega10-prison.md), assume at most 32768 VI increments
between dispatch reset and each wait-one test. The original [0x8001
counterexample](../../../../experiments/delta5/README.md#water-signed-wait) still applies outside this domain.

1. **A lower bound after the last reset.** Stage advance at
   [80035FC0](../../../../src/n64/resident/world/segment_wp_80035fc0.c), the [front end](../../../../src/n64/resident/world/segment_wp_80014308.c),
   [load](../../../../src/n64/resident/ui/pad_menus.c) and [password](../../../../src/n64/resident/ui/password_screen.c)
   paths clear both the selector and 802E72C8. Neither save nor password
   supplies selector six. Water's first [ordinary setup](../../../../src/n64/overlays/water/water_setup.c)
   increments zero to one. Reload with 802E72C8 set skips that increment.
   The [Water writer census](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Water.md)
   leaves only the assignment of four at 802F0A18, motion increment at
   802F11A8 and pickup increment at 802F247C. The resident stores of six
   during Earth and Bridge events are scoped to those stages. A transition
   to Water clears the selector. This argument needs no particular order
   of Water's awards.
2. All three writers require a successful clone at 802ED46C, 802ED4BC
   or 802ED498 respectively. Each follows **eight** class 0x180–187
   requests at 802ED3D4 from the third geometry table in file 74.
   Between these calls no process runs, yields or returns a slot.
   [Clone](../../../../src/n64/resident/mixed/controller.c) on an empty head leaves it empty.
   Therefore a successful writer request proves that all eight earlier
   requests succeeded on that pass, giving at least nine distinct nodes
   even before counting the parent. Later exits recycle them. The same
   argument applies when the next stage load reuses resources.
3. **Preservation between the two setups.** Clone moves one free node
   into the active list. Remove, masked removal and exit return unlinked
   nodes to the free chain. Swap only permutes them. The direct root
   writes found by the probe below are confined to those scheduler
   routines, initialization and isolation. Two code paths use the
   isolate/rejoin pair. [Pages](../../../../src/n64/resident/ui/page_sequence.c) run during the
   ending or password route, outside this transition. They wait for
   each fade child. [Inventory](../09/omega9-pickups.md) saves both links,
   sets input mode 0x16 at 800736A4 and rejoins at 80073BC8 before
   requesting status children. The 47 use-table entries have no clone or
   wait path. [Retrace](../../../../src/n64/resident/runtime/retrace_input.c) suppresses new input
   events in that mode. Existing successors are in the saved list.

   A late Start release deserves separate treatment. In scheduler mode one,
   [80015428](../../../../src/n64/resident/runtime/segment_8001.c) can write input mode two. Even if such
   a release reached an already isolated menu, the eight [history targets](../07/omega7-resident.md)
   and seven predicates called at 8004A148 have no clone or wait path.
   [80049D14](../../../../src/n64/resident/platform/segment_wp_80049d14.c) installs actions on the saved
   fighter, then removes the input process. It does not execute the action.
   The two mode-two clone sites are [inventory](../../../../src/n64/resident/runtime/segment_wp_80014fc0.c)
   and [pause](../../../../src/n64/resident/runtime/segment_8001.c). A nested inventory overwrites the
   single saved pair. Inner rejoin clears saved_head. Outer rejoin then
   publishes a null head, so exit cannot find its target and cannot reach
   a subsequent load. [Pause](../../../../src/n64/resident/runtime/pause_menu.c) switches to restricted
   mode three before yielding. Resume removes the pause child, then
   inventory can rejoin. Losing that child in a same-pass rejoin leaves
   restricted dispatch without the class 0x400 pause process to clear it.
   Quitting instead can abandon the saved list, but leads through
   [800144E8](../../../../src/n64/resident/world/process_panels.c) to 80014308 and a **new selector
   reset**. Any subsequent qualifying route must witness nine nodes again.
   These are control-flow bounds, not reports of observed input races.

4. **Occupancy at 802ECF70.** [80016080](../../../../src/n64/resident/world/stage_dispatch.c)
   sweeps every linked process except itself at 800160AC. It can
   launch [80016768](../../../../src/n64/resident/world/process_panels.c), launches the Water
   loader, then exits. Allow two optional slots for the watcher or its
   [continue replacement](../../../../src/n64/resident/unclassified/8003/continue_panel.c) and one fade or
   redispatch child. The no-lives path removes the loader. Redispatch
   sweeps again. The loader sets scheduler mode zero and input mode six,
   requests the loading panel and waits 64. The panel creates no
   children. Input requests at 8001318C are inserted at the sentinel
   before dispatch. Their wait of one expires before the loader, and
   all 43 entry points self-remove in modes six and 0x1A. No further
   input process can be inserted mid-dispatch by the VI queue producer.
   After the wait the player uses file 87 primary stream zero, whose
   first word bypasses interpreter commands. The player clone and
   8005BFB0 cannot run before the overlay call. This gives loader,
   loading panel, player, 8005BFB0 and at most two optional processes.
   The class 0x71 request precedes texture groups and all other requests
   in the overlay. No later clone result is dereferenced here.

Run `python3 tools/run_trace.py water_startup "$ROM"` for the [probe](../../../../tools/traces/stages/trace_water_startup.py).
It checks the tables and resident call graph, direct root stores, wait
arithmetic, late release and nested restoration. Synthetic list cases
exercise the stock sweep with the owner first, middle or last, callbacks
through actual self-removal, and the setup slice starting at 802ECF24.
One case restricts the final list to nine reachable nodes. These tests
do not simulate asynchronous events or infer a gameplay peak.
