# Operation Sigma V · Temple, start to finish

The original Temple now runs from a new game to its handoff to Wind in a
lab, with the original code deciding everything except drawing, sound and file
transfers. After the lab's fixed setup, one recorded pad tape plays the whole
stage by input alone. The 550 matched functions seen in the lab all have a
reviewed contract, and the Temple C gives the same results as the ROM on a 32-bit host
in 56 modeled scenarios. This report describes the stage as Aurora IV has to
reproduce it.

Started from `051e64e` (merge of #179). No native source changes.

| Table | Content |
|---|---|
| [Temple catalog](sigma5-temple-catalog.md) | Functions, gates, columns, triggers, floors, enemy slots, pickups |
| [`temple-tape.tsv`](sigma5/temple-tape.tsv), [`temple-run.tsv`](sigma5/temple-run.tsv) | The pad input of the full run (4,461 steps) and its 58 events, the last at step 4,381 |
| [`temple-reference.tsv`](sigma5/temple-reference.tsv) | Retry points, column motion, waves, boss finish, awards, bar and exit marker |
| [`temple-functions.tsv`](sigma5/temple-functions.tsv) | 550 matched functions seen by the translated-block probe, for the tape and with the placed scenarios |
| [Ledger](../../../config/semantics/sigma5-temple.tsv), [contracts](../../../config/contracts/sigma5-temple.tsv) | Reviews added here |

## Accounting

| Measure | Before | Sigma V |
|---|---:|---:|
| Exact functions and bytes | 2,277 · 757,136 (93.25%) | unchanged |
| Temple functions reviewed | 23 of 28, four of them partial | 28 of 28, all but one established |
| Matched resident functions observed in the lab, with a contract | not listed | 523 of 523 (501 established, 22 partial) |
| Established contracts, whole project | 1,707 (519,860 B) | 1,783 (539,888 B) |
| Partial | 250 (83,680 B) | 250 (94,028 B) |
| Unclassified | 320 (153,596 B) | 244 (123,220 B) |
| Descriptive names | 1,289 | 1,336 |

Temple's text (802ECE30 to 802F1850) was already matching C, so this campaign
adds no matched bytes. 47 functions received descriptive names. Ten more were
classified but keep their `func_` label, because the native projection selects
them by that name and native source is out of scope here.

## How the findings are supported

| Label | Meaning |
|---|---|
| Decoded | Read from the stock ROM by [`tools/sigma5_temple.py`](../../../tools/sigma5_temple.py), which fails if an overlay table disagrees with the scene file. |
| Played | Seen in the [stage lab](../../../tools/traces/stages/temple_lab.py) on the recorded tape. The test sends only pad input after the lab's setup. |
| Placed | Seen in the lab after the test moved the player, removed an enemy or set the boss's health. The behavior is stock, the situation is not proven reachable. |
| Host | Same result from the C and from the ROM code in a [modeled scenario](../../../tools/overlay_host_temple.py). |
| Read | Follows from the matching C and its callers. |

**The lab is not a console.** It replaces file transfers, texture uploads,
display lists, text and the sound driver. Files arrive at once, frames never
slow down and the random seed is fixed. It charges three ticks per 30 Hz step,
the rule measured in [Sigma IV](sigma4.md). No emulator run was made.

"By input alone" does not mean a full boot. The lab skips the title process,
initializes the pools, inventory, seed, difficulty and lives as a new game
would, and starts the stage loader. Before every step it also empties three
drawing lists, because the pass that empties them is replaced.
Steps below are 30 Hz frame steps.

## The stage from start to end

The handoff to Wind comes at step 4,381, about 146 seconds. **Compare up to
that step.** The tape has 4,461 steps: the 80 idle ones at the end already run
the opening menu of Wind's loader and add no event. It is one route, not the
fastest or the only one.

| Step | What happens |
|---:|---|
| 1 | Retry point 0 becomes 1. Input is locked. |
| 1–246 | The player leaps in from (−8187, −80). Scorpion appears, speaks one of two lines, laughs and leaves. Control starts at X −7122. |
| 299–314 | Gate 1 opens. |
| 741, 825 | Columns 3 and 4 fall on the upper level. |
| 935–950 | Gate 2 opens. |
| 1396–1503 | The player takes the bar at (1512, −114) over the pit, leaves it to the right and drops to the lower level. **Retry point 2.** |
| 1795–1810 | Gate 3 opens. |
| 1865, 1957 | Columns 1 and 2 fall on the lower level. |
| 2404–2641 | The final gate opens, all other opponents are removed, the player walks in, the gate closes and Scorpion (kind 0x12, 332 health) appears. **Retry point 3**, control returns. |
| 3027–3044 | Scorpion is defeated. **Retry point 4.** |
| 3054–3260 | Finish window, 200 steps (600 ticks). |
| 3340–3355 | The final gate opens again. |
| 3375–3421 | The map mechanism at (−7803, 1759) is used, facing left. The view cuts to the shaft and its cover rises 870 units. **Retry point 5.** |
| 3421–4381 | Back to the rope at X −3456, a climb of about 700 steps at 8 units each, then a jump to the right at the top. Stage 0 becomes 1. |

## Loading, retry and completion

```text
stage_start_temple (8000E0E0)
  ├─ first entry: overlay A0, clears 802F1A80–802F1ADF, images 64 and 5D, text 63,
  │               fighters 87 89 8A, pickups 60, file 66. Resets pickups, remembers the arena mark
  ├─ retry:       rewinds to the mark and loads only files 61, 62 and 65
  ├─ player at the start position of the retry point
  ├─ temple_setup_stage_processes (802EE650)
  │     ├─ all 256 wall and floor switches on, enemy slots cleared to −1
  │     ├─ corrections for the retry point, see below
  │     ├─ four columns, rope, map object, map mechanism, trigger scan, gate monitor
  │     └─ pickup manager with 4 records, or 7 at difficulty 0
  └─ temple_open_shaft (802EEF28), enemy commands, frame loop
```

| Retry point | Player X, Y | Facing | Differences at start |
|---:|---|---|---|
| 0 | −8187, −80 | right | Opening scene, then control at −7122 |
| 1 | −7775, 0 | right | None. All gates are closed again |
| 2 | 2130, 1923 | left | Slot 1 used up, shaft walls open |
| 3 | −6754, 1923 | left | All slots used up except the boss, gate 3 open, final gate closed behind |
| 4 | −5377, 1923 | right | Boss gone, slots 0 to 7 used up, gates 3 and 4 open |
| 5 | −5377, 1923 | right | As 4, shaft cover already up, exit process running |

* **A retry resets gates, columns and enemies.** Pickups keep their collected
  flag: only a new visit clears it.
* **Losing a life** under a column takes about 70 steps to the lost life and
  about 50 more to the reload. Two lives become one and the player returns at
  the current retry point with full health.
* **Overlay state survives a retry**, as in Fire. That covers the fall counter,
  the intro line, 802F1A82 and the sound records.
* **Completion** is action 0x308 inside trigger 1 at the top. The exit process
  waits 10 ticks and starts the shared transition. The transition removes the
  stage's items (13 to 46), so the map and the three difficulty 0 items do not
  leave Temple.
* **The difficulty is read twice.** Setup reads 802E7DC8 for the pickup count
  before the loader copies the option again. The menus have already copied it,
  so a native start must set it before setup.

## Processes

| Process | Period | Role |
|---|---|---|
| `temple_scan_scene_triggers` | 2 ticks | Tests all 33 triggers, owns the view limits, starts falls |
| `temple_monitor_gates` | 2 per gate | Opens a gate when the player is within 100 units in action 0x303, 0x305, 0x307 or 0x30E |
| `temple_run_final_gate` | 2 | Boss entrance, waits for the finish window, reopens |
| `temple_run_crushing_column` ×4 | 1 | See below |
| `temple_map` | 2 | Map object, award of item 13, then area sounds for the rest of the stage |
| `temple_move_map_trigger_regions` | 6 | Map mechanism and shaft cover |
| `temple_wait_for_trigger_13_action` | 1 | Catches the bar while jumping right past X 1247 |
| `temple_open_shaft` | 180 | Once the player is below Y 112, or from retry point 2 on, switches the shaft's walls and floor layer and raises the height that enemy spawns probe from |
| `temple_watch_exit_triggers` | 60, then 2 | Shows the exit actor in the shaft and starts the transition |

Class 0x15 is shared by all of them, so a lookup by class cannot tell them
apart.

## Mechanisms

### Gates

A gate copies 16 recorded steps, one every two ticks, then turns its wall
block off and sets its bit in 802C1140. Input stays locked for those 15 steps.
Enemy slots 0, 2, 5 and the boss depend on a gate bit. The final gate opens only
when controller slots 2 and 3 are empty. It then marks slots 0 to 7 used and
removes the remaining opponents.

### Columns

| Phase | Measured |
|---|---|
| Trigger | The player's box edge comes within 100 units of the column's X while the feet are within 4 units of its floor |
| Warning | 10 ticks |
| Fall | 324 units in 7 steps: 16, 32, 48, 64, 80, then 84 units |
| Down | At least 60 ticks, 21 steps measured, and until the player's edge is 100 units away |
| Rise | 8 units per step, 41 steps. It overshoots by 4 units and settles |

* A player whose center is within 100 units is **killed at any health**
  (action 0x502). An opponent there is removed and its slot count drops.
* Anyone else touching it takes (difficulty + 2) × 4: 8, 12, 16, 20 or 24.
  Each fall strikes one target once and pushes it away from the column.
  In play the push from column 1 can carry the player toward column 2.
* **All four columns share the code but not the start.** Three begin 60 ticks later.

### Falls and the bar

* Triggers 14, 22 and 27 are fall zones. The scan counts the passes a player
  spends inside, off the rope, and starts the fall after 21. In zones 22 and 27 the
  fall is immediate while the player is in the first five words of animation 30.
* Catching the bar turns trigger 13 off. An up-left jump goes back and turns
  it on again when the player lands. Leaving to the right turns zones 22 and
  27 off, lowers floor 9 by 55 units and shakes the floor's vertices three times.
  That is what makes the drop safe.
* The drop never undoes itself. A retry from point 2 starts below.

### Map and exit

The mechanism works only while standing (action 0x303), facing left, inside
trigger 0. The use button requests action 0x30C. The view is pinned to the
shaft for about 45 steps, during which input is locked. The exit actor appears
while the player is inside the shaft region and leaves with it.

## Enemies

Nine slots in one command stream, listed in the
[catalog](sigma5-temple-catalog.md#enemy-slots). Rules seen in the lab:

* **One fighter per slot is alive.** Slots 0 to 5 hold three each, 6 and 7 one,
  and the boss one. The next one of a slot comes 400 steps after the last
  (200 passes of the stream), when its position is outside the view but within
  1,000 units of it.
* **Kind 2 turns into kind 1** on a hit that starts 800572C4, which drops an
  object of type 0x207. Health carries over.
* **Scorpion ignores the view test** and appears as soon as gate 4 sets bit 8.

### Defeating Scorpion

At zero health the staged defeat 80056A8C runs. Temple's part places wall
block 5, 128 by 64 units, 58 units in front of him. It keeps the player at
finishing distance. For 600 ticks (800C11B2 at 2) the player can perform the
scripted uppercut: forward, down, forward, high punch, within 60 ticks and 141
to 164 units away. The lab entered it by input alone, after setting the boss's health to zero.
It ends the window early and the wall goes when he falls. Without it the
window runs out. Both lead to the same retry point and gate.

## What Aurora IV needs

The list below comes from a probe that records the blocks Unicorn translates
and keeps those inside matched functions. It is a work list. It is not a census
of everything that executes, and its byte counts are translated blocks, not
proof that each instruction ran.

| Matched functions observed | Tape, to step 4,381 | With the placed scenarios |
|---|---:|---:|
| Resident, run as stock | 446 · 107,568 B translated | 470 · 116,012 of 157,828 B |
| Resident, replaced by the lab at entry | 53 | 53 · 15,304 B in full |
| Temple | 25 · 16,364 B translated | 27 · 17,736 of 18,888 B |

Only the call to a replaced function was seen, so its behavior needs other
evidence. What those functions call in turn is missing from the list. Another
696 translated bytes fall outside matched functions, for example in 8007CA64.

The native projection at `051e64e` selects 144 of the 523 resident functions
(32,756 B), none of them replaced. The largest groups still missing:

| Group | Functions (replaced) | Bytes | Needed for |
|---|---:|---:|---|
| Enemy decisions | 59 | 12,856 | The real opponent loop in place of the scripted sparring |
| Collision and scene geometry | 20 (3) | 17,452 | Floors, walls, gates, columns and the rope |
| Stage setup and encounters | 15 (1) | 10,684 | Loader, retry, enemy commands |
| Combat reactions and effects | 39 | 13,972 | Stock reaction table, blood, weapon drop |
| Strike contact | 1 | 9,520 | 8002BADC, all volumes |
| HUD, text and glyphs | 6 (3) | 8,264 | Health, retry and stage text |
| Actor lifecycle and rendering | 24 (2) | 11,948 | Pools, lists, draw order, lighting |

Suggested order, each step checked against `temple-run.tsv`:

1. **Stage world.** Scene file parser, floors, blocks, triggers, view limits.
   Check: walk the upper level without enemies.
2. **Gates and columns.** Their processes are already portable C. Check the
   column table step by step.
3. **Enemy commands and decisions**, with the wait charge and reaction table
   from [Sigma IV](sigma4.md#suggested-order).
4. **Bar, pit, retry points**, then boss, map and exit.
5. **Whole-stage tape.** Feed the pad tape to the native core. The first
   differing event shows where behavior leaves the original.

### Running Temple's C on a host

`python3 tools/overlay_host.py "$ROM" --stage temple` compares 24 production
units with the ROM code from the lab's own stage memory.

| Check | Result |
|---|---|
| 56 scenarios, with zero and with nonzero incoming registers and stack | Same calls, arguments and guest writes |
| Temple text executed by them | 18,036 of 18,976 bytes. Most of the rest follows calls that never return. |
| Nine deliberate errors and both Temple byte-order forms below | All 11 noticed |
| Incoming registers or stack bytes that matter | None. Fire needs four captures, Temple none |

These are modeled scenarios with replaced services, on ILP32 only. They are
evidence for a port and not a port.

**Three places depend on N64 byte order** and fail on a PC unless changed. The
host comparison found the two in Temple, and a search for the same form found the
resident one:

| Site | Original form | Effect on a little-endian host |
|---|---|---|
| Column start, [temple_crushing_column.c](../../../src/n64/overlays/temple/temple_crushing_column.c) | Reads the second halfword of `stream`, which setup writes as a whole word | Columns 2 to 4 start 60 ticks early |
| Fighter spawn 80071B20, resident, [character_spawn.c](../../../src/n64/resident/actors/character_spawn.c) | Reads the second halfwords of `records` and `args[1]` | Read, not run: every fighter would get slot 0 and mode 0, so the slot counts break |
| Final gate, [temple_gates.c](../../../src/n64/overlays/temple/temple_gates.c) | Reads `step.pair.lo` of a word written whole | The closing animation is skipped |

The other blockers are Fire's: 64-bit pointers in integer words, big-endian
stage files and what to do when a pool is full. See
[Sigma III](sigma3.md#portability-assessment).

## Side findings

* The same halfword form also occurs in three Prison sites, and two scene drawing
  routines select a byte of `flags` the same way.
* **Quick jumps make enemies react.** 8002B08C counts directional jumps less
  than 65 ticks apart. From 11 on, at any difficulty above 0, the enemy
  reaction 80008CB0 skips its level chance. Whether it then reacts still
  depends on approach, trait and distance. The C has no line that resets the count.
* `func_802EEED0` has no caller or table entry in the code and data searched. It keeps its label.
* Trigger 12 is not used by Temple's code.
* [fight_lab.py](../../../tools/traces/combat/fight_lab.py) writes its level option
  as a word over a halfword, so any level above 0 would read as 0. Its
  published tables use level 0 and are not affected.

## Limits

* One route was played. Other routes are covered only by placed scenarios.
* Drawing, text, sound content, load times and console slowdown were not observed.
* 41,816 bytes of the resident functions that ran as stock were not translated in any scenario.
* The map object ran in its normal loop. That does not show that an actor is always free for it.
* The finish at 80056780 calls a different overlay routine outside stage 0. Only Temple's was run.
* The credit screen and game over were not run. 80035578 stays partial.
* Pause, inventory use and special moves during the stage were not combined with its scripts.
* Actor or controller exhaustion was not tested here. See [Omega XI](../omega/11/omega11-temple.md).

## Reproduce

```sh
python3 tools/sigma5_temple.py "$ROM"
python3 tools/sigma5_temple.py "$ROM" --markdown | cmp - docs/campaigns/sigma/sigma5-temple-catalog.md
python3 tools/run_trace.py temple_run "$ROM" --check        # about 60 s
python3 tools/run_trace.py temple_reference "$ROM" --check  # about 45 s
python3 tools/run_trace.py temple_functions "$ROM" --check  # about 70 s
python3 tools/overlay_host.py "$ROM" --stage temple
python3 tools/overlay_host.py "$ROM" --stage temple --mutants
```
