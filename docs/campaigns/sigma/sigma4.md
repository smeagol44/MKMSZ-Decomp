# Operation Sigma IV · Combat and animation fidelity

The owner tested Aurora III and reported very slow enemy attacks, slightly
slow player animations and wrong hit reactions, with excellent movement and
presentation. This campaign measured the original N64 behavior and traced
each report to its cause. **The main cause is one number.** The native
scheduler charges one tick to every wait where the original charges three.
The wrong reactions have a second cause: one host reaction replaces the
original table of hits and blocks.

It changes no native source. Integration belongs to Aurora IV. It also adds
matching C for the floor contact routine 80025ED4 (3,228 bytes).

Started from `129359c` (merge of #177). Ledgers:
[`sigma4-combat.tsv`](../../../config/semantics/sigma4-combat.tsv) and its
[contracts](../../../config/contracts/sigma4-combat.tsv).

## Accounting

| Measure | Before | Sigma IV | Change |
|---|---:|---:|---:|
| Exact functions | 2,276 | 2,277 | +1 |
| Matching C bytes | 753,908 (92.86%) | 757,136 (93.25%) | +3,228 |
| Established contracts | 1,703 | 1,707 | +4 |
| Partial | 248 | 250 | +2 |
| Unclassified | 325 | 320 | −5 |

## What explains each report

| Report | Cause | Evidence |
|---|---|---|
| Enemy attacks extremely slow | Every wait is charged 1 instead of 3. Enemy approach, wind-up, strike and recovery are mostly waits | Stock kind 0 sweep approach: 24 steps. The same code charged 1: 59 |
| Player animations slightly slow | Same cause, but only strikes, landings and recoveries wait. Walking, running and jump arcs do not, which hides part of it | Punch 10 steps, native 15. High kick 11, native 27. Landing 1, native 3 |
| Hit reactions often wrong | One custom reaction plays for every hit. Stock selects by the strike record | Native fights show one light stagger, 66 player and 65 enemy hits. Stock would play at least six different ones |
| Movement feels right | Position, gravity and the animation rate run once per step on both sides | 746 of 900 solo ticks already agree on the action, 890 with the charge corrected |

### The charge

[`controller_dispatch`](../../../src/n64/resident/mixed/controller.c) subtracts `scheduler_extra + 1`
from each wait. The frame loop at 80012E04 spins until
`scheduler_extra` reaches 2, so a step at the nominal cadence charges
**3**. `controller_wait(n)` therefore lasts ⌈n / 3⌉ steps, and
`controller_wait(1)` one step.

[`process.c`](../../../absolute-zero/practice/process.c) leaves `scheduler_extra` at
zero, and the solo wait loop in [`engine.c`](../../../absolute-zero/practice/player.c)
counts single ticks. The comparison in [`stock.py`](../../../absolute-zero/tests/stock.py)
applies the same rule to the stock instructions (`self.wait -= 1`). Both sides
shared the assumption, so 931 agreeing snapshots could not reveal it.

## How it was measured

| Method | What it runs | Limit |
|---|---|---|
| [Fight lab](../../../tools/traces/combat/fight_lab.py) | The stock frame loop, retrace callback, input queue, both fighters, decision engine, contact, reactions and separation, in Unicorn | Sound, decoding and drawing are stubs. Exactly two retraces per step. A flat lane |
| [Emulator fights](../../../tools/runtime/cadence.c) (`--fight`) | The whole stock ROM in headless mupen64plus. Eight fights in the first stage, played by [seeded pads](../../../tools/runtime/fight_pads.py), seeds 1 to 8, 8,000 retraces each | No calibrated drawing cost. Not a console |
| [Native comparison](../../../tools/traces/combat/trace_native_cadence.py) | Temporary builds of the native core, unchanged and with the charge set to 3 | The core only, no window |

The owner approved the emulator runs for this campaign only.

**The lab agrees with the running game.** Every strike, reaction and guard in
the emulator logs was matched step by step, by action and animation cursor.

| Side | Follows the lab to the end | Follows it until interrupted | Differs |
|---|---:|---:|---:|
| Player | 500 | 25 | 9 |
| Enemy (kinds 0 and 1) | 104 | 16 | 19 |

That is 645 of 673. Interrupted means lost health, defeat or a new strike.
Of the 28 that differ, 12 are enemy jump kicks (0x200), mostly from heights
the lab did not sample. All 31 guards agree, and 99 of 104 hit reactions. The logs held
two retraces per step in every play step.

Distance is weaker evidence. 473 player and 109 enemy sequences also travel
within two pixels of the lab. Close fighters push each other, which the
single-reaction tables exclude.

```sh
gcc -O2 -rdynamic -I/usr/include/mupen64plus tools/runtime/cadence.c -o cadence -ldl
./cadence CORE.so RSP.so "$ROM" 8000 1.csv --fight $(python3 tools/runtime/fight_pads.py 1 8000)
python3 tools/run_trace.py fight_log "$ROM" 1.csv --rest
```

### Reference tables

`python3 tools/run_trace.py fight_reference "$ROM" --check docs/campaigns/sigma/sigma4`
reproduces all four in about a minute. They hold derived numbers only.

| Table | Rows | Content |
|---|---:|---|
| [moves](sigma4/moves.tsv) | 25 | Pad input to action sequence, first strike, travel and height |
| [exchanges](sigma4/exchanges.tsv) | 60 | Player attacks against a standing or guarding opponent, near and far |
| [attacks](sigma4/attacks.tsv) | 157 | Enemy attacks of 21 kinds: strike step, end, the same with charge 1, table indices, damage |
| [reactions](sigma4/reactions.tsv) | 346 | Each entry of the reaction table on standing, crouching and enemy victims |

A step is one frame-loop pass, 1/30 second. `hit` and `block` are indices
into 800A1190, where blocks start at 0x40. "Outside the lab" means the
process needs a rope, projectile, stage or boss state that the lab does not
supply. The attack and reaction tables force a process. They show what it
does, not that play reaches it.

The character file of each kind comes from its pointer slot at 800B14C0 and
the stage code that loads a file into that slot.

## Correcting the charge

The same pads against both native builds, four fights of 2,400 ticks:

| Sequences that follow stock | Unchanged | Charge 3 |
|---|---:|---:|
| Player moves alone | 4 of 16 | 16 of 16 |
| Player strikes in fights, whole or interrupted | 23 of 147 | 156 of 176 |
| Enemy strikes in fights, whole or interrupted | 2 of 72 | 99 of 102 |
| Hit reactions, the custom light stagger | 131 of 131 | 0 of 200 |
| Guards | 0 of 17 | 0 of 12 |

> **Do not ship the charge alone.** The custom reaction waits 8 single ticks,
> which happens to equal the stock light hit. With the charge at 3 it lasts 4.
> The charge and the stock reaction table must land together.

The "131 of 131" says each native reaction follows *a* stock sequence. It does
not say that it is the one stock would choose.

## The original rules Aurora IV needs

### Order inside a step

1. The input queue may install a player request.
2. `controller_dispatch` runs every process whose wait expired.
3. `actor_update_stage_contacts` resolves floors and blocks, **then** adds gravity.
4. `actor_update_and_draw_list` moves each actor by 3/256 of its velocity.

Aurora moves before it resolves contact and gravity. A jump then lasts 26
steps, not 25.

### Hits

* A strike record holds a hit index and a block index. 8002BADC picks one,
  applies damage or chip and installs that table entry on the victim.
* A landed or blocked strike adds two steps to standing kicks and sweeps,
  and ends the strike window of crouching attacks early.
* Close high punches, kicks and sweeps become 0x10A or 0x109 with a
  recovery of 9 or 10 steps (0x116). A close low punch is a throw.

| Entry | Stock victim | Steps | Push, pixels | Rise |
|---|---|---:|---:|---:|
| 00 | Light stagger | 13 | 183 | 0 |
| 01 | High hit | 8 | 108 | 0 |
| 02, 03 | Hit in place | 8 | 6 | 0 |
| 04 | Sweep, knockdown and rise | 27 to 31 | 6 | 0 |
| 05, 06, 07 | Crouching strikes | 4 | 43 to 59 | 0 |
| 08 | Uppercut | 41 | 144 | 282 |
| 09 | Close hit | 8 | 41 | 0 |
| 0A | Launch and knockdown | 32 | 138 | 79 |
| 0C | Roundhouse launch | 30 | 259 | 84 |
| 40 | Block in place | 4 | 6 | 0 |
| 41, 46, 4A, 51 | Block | 12 | 97 | 0 |
| 42 | Block, uppercut | 16 | 216 | 0 |
| 43 | Block, sweep | 8 | 72 | 0 |
| 47 | Block, close | 12 | 154 | 0 |

### Enemy decisions

The [decision engine](sigma.md) chooses by distance, height and level. In the
emulator fights the enemy began about 4 to 10 attacks a minute. The median
time between attacks was 93 to 248 steps, including time spent walking or hit. An enemy starts to
guard about two steps after the player begins a strike, through a check that
runs inside its idle and walking loops.

### Remaining approximations

| Aurora III | Original | Effect |
|---|---|---|
| One reaction, one block, fixed push | Table 800A1190 | Wrong pose, length, push and no knockdown |
| `enemy_poll_reactions` returns nothing | Guards against a started strike | The enemy only guards on its third choice |
| Pause of 12 ticks, guard of 14 | `enemy_decide` 80003B54 | Regular, predictable rhythm |
| Fixed distance of 74 pixels | `actor_separation_process` 8004DBF0 | Different push and crossover |
| Flat contact stand-in | `strike_test_volumes` 8002BADC | Matching C exists since Omega XV |
| Host floor | 80025ED4 | Matching C exists since this campaign |
| 100 health each | 166 for the player, 83 for kinds 0 and 1 | Fights end after a different number of hits |
| Combos and throws disabled | Enabled | Close attacks never appear |
| `spar()` idle rate taken whole | Halved | Idle animation at half speed |

### Suggested order

1. Charge 3 in both schedulers together with table 800A1190. Change
   `stock.py` in the same commit, or it will report the correct core as wrong.
2. The step order above.
3. The stock strike test, then real health and close attacks.
4. Guard polling, then the whole decision engine.
5. Separation, then the floor routine for lanes that are not flat.

After each step run `python3 tools/run_trace.py native_cadence "$ROM"`. It
patches four places by exact text and stops with a message when that text
has changed.

## Floor contact 80025ED4

[Task 14](../tasks/task14.md) had the exact length with 81 of 807 words
different. The match needs no register binding. Four forms closed it:

* **Reuse one variable for a distance and its shifted value.** `dist = sqrt(…);
  if (dist < N) { …; dist = sqrt(…); dist >>= 2; }` settled the saved registers.
* **Use the plain comparison of two absolute values** for the nearer end,
  with the chained store repeated in each arm.
* **Keep one store order in every landing block**: the depth pair, the
  height pair, then the step and speed.
* **Name the comparison before the second test**: `far = depth + 16 < ABS(…)`.

The [source](../../../src/n64/resident/combat/floor_contact.c) keeps three
original oddities. Exact bytes do not explain them, so each was checked on
its own.

### The entry after the last point

The height search ends at the count when no point lies to the right of the
actor, and stock then reads the entry there. This happens at the exact right
end, in the 32 pixel grab margin, and for carried or hanging actors, which
skip the horizontal limits.

[`floor_records.py`](../../../tools/floor_records.py) reads all twelve
collision files that stage code loads:

| Fact | Result |
|---|---|
| Floors | 325 |
| Stored points | 2 on 319 floors, 3 on five, 4 on one |
| Entry after the last point | Offsets of zero on every floor, so the height is the floor's own |
| Recognized stores to a floor record | 96, at +00, +04, +08, +94 and +B4. None reaches the count at +0C or the points |

Five entries therefore bound every access, and `ContactFloor` declares five.
None of them lies in the unexplained part of the record. The store search
follows registers, stack slots and arguments from the table pointer
800C2568. It does not follow a pointer kept in other memory, or a DMA.

### Two stale stack reads

* **The copy at 800265E0.** The standing path copies `delta.x` to `dir.x`,
  and `delta` is unwritten unless a pull ran first. 111 instructions can
  follow the copy. None of them loads the word, calls a function or forms a
  stack address, so nothing can observe it.
* **A pull toward the exact center.** The vector routine leaves its output
  unwritten for a zero vector. Stock then multiplies the stale direction by a
  distance of zero.

### Comparison with stock

`python3 tools/run_trace.py floor_contact "$ROM"` runs 4,131 synthetic cases
on seven stock floors with two, three and four points, and on copies of four of
them whose next entry is not zero. They cover both ends, one pixel either
side, the grab margin and far outside, for free, carried and hanging actors.

| Check | Result |
|---|---|
| Stock with two different stack fills | Same result, records and calls. The fill reaches the copy in 650 cases |
| Reads of the entry after the last point | 253 free, 165 carried, 110 hanging. None goes further |
| Production C as a 32-bit host program with array bounds checks | 4,131 of 4,131 agree, with zeroed and with patterned automatic storage |
| Control with four declared entries | The bounds check stops the program |
| Stock instructions executed | 782 of 807 |

The cases show what the routine does with these inputs. They do not show
which inputs occur in play.

**Limit for a native build.** This source is a matching representation. A
native version should drop the copy at 800265E0, give the direction a value
before the pull, and use the floor's own height when no point lies to the
right. It should not carry over the 0xB8-byte layout.

## What this does not show

* No console was measured. Drawing cost is not modeled, so slowdown on real
  hardware remains open. Slowdown stretches movement but not waits.
* The emulator fights cover two enemy kinds in one stage. The other kinds rest
  on forced attacks in the lab.
* The lab uses a fixed random seed and flat ground. It does not cover ropes,
  moving floors, bosses or projectiles.
* The corrected native build is a measurement, not a proposed patch. No
  person has played it.

## Verification

| Check | Result |
|---|---|
| `make n64-check` against the `129359c` report | All three ROMs have SHA-256 `9c18254a…ffc6`. 2,277 of 2,277 match. All 2,276 earlier rows are unchanged |
| `fight_reference --check` | All four tables reproduce |
| Unit tests, one process per file | 567 run, 566 pass, 1 skipped because MinGW is not installed here |
| `floor_records.py`, `floor_contact` | As described under [floor contact](#floor-contact-80025ed4) |
| `make quality` | 99 signature groups and 59 object groups, as before |
| `prism_report.py` | Six rows change their name or subsystem. No class changes |
| Native tests without the SDL application | 7 of 7 pass. No file under `native/` changed |

Not run: a console, the native application window, and any PS1 code beyond
the paired report.
