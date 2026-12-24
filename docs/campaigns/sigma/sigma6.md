# Operation Sigma VI · Beyond Temple

The original campaign now runs in the stage lab from a new game through
Temple, Wind, Earth, Water and Fire, bosses included, on one continuous input
tape. The original code decides everything except drawing, the sound driver and file
transfers. Every later stage starts, retries, loses a life and hands over to
the next one in the same lab. This report describes the shared rules, the
stages and what Aurora V has to change before it can load more than Temple.

Started from `5d3e198` (merge of #183). No native source changes.

| Table | Content |
|---|---|
| Tapes: [Temple](sigma5/temple-tape.tsv), [Wind](sigma6/wind-tape.tsv), [Earth](sigma6/earth-tape.tsv), [Water](sigma6/water-tape.tsv), [Fire](sigma6/fire-tape.tsv), [Prison entry](sigma6/prison-tape.tsv) | Pad input, played one after the other without a reset |
| Events: [Temple](sigma6/temple-run.tsv), [Wind](sigma6/wind-run.tsv), [Earth](sigma6/earth-run.tsv), [Water](sigma6/water-run.tsv), [Fire](sigma6/fire-run.tsv) | What the lab sees on that tape, with step, position, health and experience |
| [`campaign-files.tsv`](sigma6/campaign-files.tsv) | Every file the run loads, with step and address |
| [`campaign-entry.tsv`](sigma6/campaign-entry.tsv) | Start and every retry point of all eight stages: position, files, processes |
| [`campaign-handoff.tsv`](sigma6/campaign-handoff.tsv), [`campaign-retry.tsv`](sigma6/campaign-retry.tsv) | What crosses a stage change and what a lost life keeps |
| [`campaign-services.tsv`](sigma6/campaign-services.tsv) | Which of the lab's replaced services change the game when they run in their original form |
| [`campaign-functions.tsv`](sigma6/campaign-functions.tsv) | Matched functions seen by the translated-block probe, per stage |
| [Ledger](../../../config/semantics/sigma6-campaign.tsv), [contracts](../../../config/contracts/sigma6-campaign.tsv) | Reviews added here |

## Accounting

| Measure | Before | Sigma VI |
|---|---:|---:|
| Exact functions and bytes | 2,277 · 757,136 (93.25%) | unchanged |
| Descriptive names | 1,336 | 1,467 (+131) |
| Established contracts | 1,783 (539,888 B) | 1,913 (615,856 B), +130 (+75,968 B) |
| Partial | 250 (94,028 B) | 262 (90,400 B) |
| Unclassified matched functions | 244 (123,220 B) | 102 (50,880 B) |
| Signatures | 276 | 288 (+12) |

Every matched function of all eight stage overlays (255) now has a review. The
102 left without one are resident.

Names describe what the code does. They are not original symbol names. The
bosses keep their kind numbers unless a stage names them.

## How the findings are supported

| Label | Meaning |
|---|---|
| Played | Seen on the campaign tape. The test sends only pad input after the lab's setup. |
| Placed | Seen in the lab after the test chose a stage, a retry point, a record or a transition. The behavior is stock, the situation is not proven reachable. |
| Read | Follows from the matching C and its callers. |

The lab has the limits of [Sigma V](sigma5.md#how-the-findings-are-supported).
It skips the title process, files arrive at once, frames never slow down and
the random seed is fixed. No emulator run was made. The tape is one route. It
was found by a search over inputs, so it is neither a human recording nor the
fastest way. Compare each stage up to its `stage` event. Later steps belong to
the menu of the next one.

## What Aurora V needs first

These rules are shared by the stages. The first three are wrong or missing in
the Temple implementation, where they do no harm.

### 1. Texture groups start gameplay

`func_80002DA8` looks like an image service. It only records where the stage's
texture package is. `launch_texture_groups` (80037CD0) reads that record during
setup and **starts one process per group**, with the entry taken from a table
in the overlay:

| Stage | Table | Groups |
|---|---|---|
| Temple | 802F1850 | One texture cycle |
| Earth | 802F599C | Texture cycle, **collapsing floors** (802F4AA4), texture cycle |
| Prison | 802F23D0 | **Gate panels** (802F111C), texture cycle, and at offset 2 the boss texture (8006C0D0) |
| Others | none | Texture cycle with period 4. The code also has a stage 8 case at 802F23F0, the third row of Prison. No Bridge code asks for it |

The Temple lab and [`native/temple/stage.c`](../../../absolute-zero/game/stage.c)
skip 80002DA8 together with the drawing. In Temple this removes one texture
cycle. In Earth it removes the collapsing floors, and Earth cannot be finished
as intended without them. The first difference on the tape is at step 18,405.
**Run 80002DA8 as original code.** The stage lab does.

### 2. Sound requests use the enemies' random numbers

The functions in front of the sound driver (800649F8 to 80065388) vary the
level and the pitch of each sound. `sfx_play_panned` and `sfx_play_tagged` draw
two numbers from the shared random state, `sfx_play_at_level` one, and two
others one more to choose the sound. Enemy decisions, gusts and boss attacks
use the same state. On the console a sound therefore changes what happens next.

The labs replace these functions, and Aurora IV gives sound its own random
state so that both agree. Both are reproducible, but neither follows the
console's sequence. With the original requests the random
state differs from step 48 of the Temple tape, an opponent from step 369 and
the player's position from step 445.

* `Stage(..., stock_sound=True)` runs the original requests in the lab and
  replaces only the driver behind them.
* The published tapes need `stock_sound` off. Switching the native game means
  recording new tapes, so it should be done once, before the next stage
  references are accepted.

The other replaced services decided nothing in Temple, Wind and Earth, where
each one that can run in the lab was put back alone.
[`campaign-services.tsv`](sigma6/campaign-services.tsv) lists them one by one.

### 3. All overlays share one address

Every stage overlay loads at 802ECE30 and every stage ends by loading the next
one there. Anything derived from the code, such as translated blocks, decoded
instructions or the native entry table, must be dropped at each load. The lab
failed at Water to Fire, Fire to Prison, Prison to Bridge and Bridge to
Fortress until it did. [`native/temple/stage.c`](../../../absolute-zero/game/stage.c)
accepts file A0 only. The other overlays are 9B (Bridge), 9C (Earth), 9D (Fire),
9E (Fortress), 9F (Prison), A1 (Water) and A2 (Wind).

### 4. One stage change for all

```text
stage exit ── transition_to_mapped_stage (80035FC0)
   removes stage items · stage = −next · awards kept · fade if arg0 is set
 └─ dispatch_stage_loader (80016080)
     ├─ file 5E, then the panel of the next stage. Declining both questions continues
     ├─ stage_start_<next>: overlay, resources, scene files, player
     └─ stage setup: clears the awards, sets retry point 1, starts the processes
```

| Kept | Removed or reset |
|---|---|
| Experience, lives, the inventory items that belong to the player, difficulty | Items 13 to 46, full health at the start, stage awards at the next setup, retry point 1 (Prison goes on to 2) |

The change takes 30 steps, 14 from Water, and control returns 159 to 231 steps
after it with the shortest menu input. The order is
Temple 0, Wind 1, Earth 3, Water 2, Fire 5, Prison 4, Bridge 8, Fortress 9.
Fortress hands over to 11, the ending: 8000E06C shows cards D and 2 and leaves
through the credit and game over path with no lives. The lab stops there.

[`campaign-handoff.tsv`](sigma6/campaign-handoff.tsv) keeps two numbers apart.
`next_id` is the stage number with which the loader is entered and `sampled_id`
the number left at the end of that step. They agree for the first seven changes.
In the placed change from Fortress, step 30 enters the dispatcher with −11,
8000E06C with 11 and then 80035578, the process for a lost life, still with 11.
The step ends with −1 and no lives. So −1 is what the ending leaves behind, not
the number of a next stage.

### 5. One retry for all

`stage_reload_with_fade` (80035F38) reloads the same stage. A lost life reaches
it through 80035578. Items, experience, awards and the retry point stay, one
life goes and health is full. The overlay and resource files stay in memory
and only the scene files are read again, so **overlay variables survive a
retry**. Boss areas of Water, Fire, Wind and Fortress are separate scene files
reached by the same reload at a higher retry point.

### 6. Local values without a first value

Three stage processes read a counter before they set it: 802F0E7C (gusts),
802EE920 (Water platform) and the source scan 802F1D70. Their first pass uses
whatever the register or stack held. It changes only the phase of an animation
or a splash. The original sets no value. A host build that starts from zero makes
an adaptation of its own, not original behavior, and should say so.

## The campaign, stage by stage

### Wind (stage 1), played

| Step on the tape | What happens |
|---:|---|
| 4,382 | Temple hands over. Control returns at 4,552, retry point 1 |
| 5,383 | Retry point 2 |
| 6,626 | First key (item 14). Retry point 3 |
| 7,302 | The key is used at trigger 42. Award 1, retry point 4, trigger 37 becomes active |
| 7,782 | Second key (item 16). Retry point 5, the avalanche runs |
| 8,160 | It is used at trigger 100. Award 2 opens block 19 |
| 8,469 | Third key (item 15), behind the plate door |
| 8,629 | Retry point 6 |
| 9,309 | It is used at trigger 101. Award 4 opens block 20, retry point 7 |
| 10,000 | Retry point 8. The seven falling platforms are behind |
| 10,773 | Retry point 9, reload into the boss area |
| 11,237 | The boss (kind 8, 332 health) is defeated |
| 11,605–11,715 | The player crouches at a pole, holds it through the storm and steps off |
| 11,904 | Stage 1 becomes 3 |

* **Gusts.** `wind_run_gusts` keeps a signed strength (8009A8F8) and a
  countdown. The updrafts lift only while 8009A8FC is 1: strength above 0x4000
  and countdown above 0. The random state decides when a gust comes.
* **Plate door.** The door behind trigger 27 stays open while something stands
  on the plate. After the first release only the player or a **frozen**
  opponent counts, so the third key needs a frozen monk on the plate. That
  needs the ice shot, which this route earned in Temple.
* **Platforms** fall once, 30 shakes after the player steps on. Platforms 14 and
  42 wait until the player has left to the right and arm themselves again when the
  player leaves to the left.
* **Avalanche.** The hit box moves right by 14 units per pass and deals 0x20. From
  retry point 5 on, the setup runs the same process without waits to place the pile.
* **Boss.** On the ground kind 8 uses the common enemy decisions. Two of them
  call the overlay: 8000C408 starts the flight, 8000C450 the ground push. In
  the air it has its own loop, `wind_boss_decide`, with grab, dive, push,
  suction and dash by distance. It answers ice with the push. An older ledger
  text called these two Fire routines. Only Wind creates kind 8.

### Earth (stage 3), played

| Step on the tape | What happens |
|---:|---|
| 11,905 | Wind hands over. Control at 12,086, retry point 1 |
| 13,039 | First key (item 17). Retry point 2 |
| 13,772 | It is used at trigger 22 on the lower level. Award 1, retry point 3 at 13,912 |
| 14,781–14,813 | Past X 6,951 the gate closes and the Earth boss starts. Retry point 4 |
| 16,042 | The boss is defeated: 100 experience. Retry point 5. The gate opens when the player is back at X 6,951 or less |
| 16,824 | Lift by the lever, second key (item 18) |
| 17,183 | It is used at trigger 23. Award 2, retry point 6 |
| 18,307 | Shaft and pillars. Retry point 7 |
| 18,405–18,621 | **The floor collapses** and moves the player to the last key's level |
| 18,809 | Third key (item 19) from a flying monk |
| 19,082 | The next collapse leads back. Retry point 8 |
| 19,654 | The key is used at trigger 24. Award 4 |
| 19,877 | Stage 3 becomes 2 |

* **Collapsing floors.** A list of 14 floors (802F597C) shares one process. When
  the player is within 586 by 200 units of one, the texture cracks for 60 ticks,
  then all 14 open for 240 ticks. Falling through 24, 30, 45, 46 or 51 moves the
  player to another place. The other nine are fatal. The process pauses while
  opponent class 2 exists. **Floors 45 and 46 are part of the only exit found.**
* **Pillars.** One process per record of 802F59CC. Crushers kill in the middle
  and deal (difficulty + 2) × 4 at the edge. Launchers throw a standing player
  up. They pause at both ends until the player is within 400 by 201 units, and
  two of them wait until no opponent is near.
* **Flying monks** (classes 0x50 and 0x52) can be hit only by ice and only while
  they fade in.
* **Boss.** The Earth boss lives in the resident program (80067D18 to 8006BCD0),
  not in the overlay. It walks up, then chooses by distance among four strikes, a
  grab and a ground slam. After two walk cycles without an attack it always slams.
  Heavy hits count once until it turns with more than half health. At zero health
  it keeps **1 health** when it stands close to a wall and faces it, or is turning,
  so that it does not fall into the wall.

### Water (stage 2), played

| Step on the tape | What happens |
|---:|---|
| 19,878 | Earth hands over. Control at 20,145, retry point 1. The player climbs five levels by rope |
| 21,557 | First key (item 20) at the top. Retry point 2 |
| 22,984 | It is used at trigger 40, ten levels down. Award 1 opens the door behind it for 240 ticks |
| 24,367 | Second key (item 21), over the moving platform. Retry point 3 |
| 26,432 | It is used at trigger 13. Award 2 starts the **flood** |
| 26,519 | The player has left the room through the closing door |
| 26,551 | On the rope the stage reloads at retry point 4 |
| 27,896 | Third key (item 22), across the raised pool's platform. Retry point 5 |
| 29,743 | It is used at trigger 43, reached by the long rope to the bottom. Award 4 opens the last gate |
| 30,046 | Retry point 6, reload into the boss area |
| 30,624 | The boss (kind 11, 332 health) is defeated |
| 30,938 | Stage 2 becomes 5 |

* **Pools.** Three pools share `water_update_level_and_platforms`. A word per
  pool (802F2EA0, 802F2E60, 802F2E6C) asks for lower, raise or draw. A platform
  rides on the surface and carries the player. A player in the pool while it rises
  drowns: the whirlpool process 802F205C holds the actor and ends in the drowning pose.
* **Door behind the first key.** 802F0A84 opens it, waits 240 ticks and closes it
  again until the second key is held. Trigger 41 opens it from the other side.
* **Platform.** It waits until the player stands on it, rises 1,104 units at 2 per
  step and then travels left and right. When the second key is taken it sinks
  where it is.
* **Flood.** Using the second key raises 802F2E90. The overlay routine 802EFD78,
  still assembly and read from its listing, runs a script of fixed length.
  Counted from the use, the left door starts to come down at step 70 and is shut
  at 154. At 164 the player is put into the hit reaction **wherever they stand**
  and a life is taken shortly after. The only way out found is trigger 75 in the rope shaft.
  It sets bit 1 of 802F2E74, and the script then waits until the player holds a
  rope, sets retry point 4 and reloads. The room is about 2,000 units
  long, so the player has to turn and run at once. On the tape the shaft is
  reached 87 steps after the use. The script counts waits while the player moves
  by step, so the wait charge of [Sigma IV](sigma4.md) decides whether it can be escaped.
* **Retry points 4 and 5** start with the first pool low and the second raised, so
  the way back over the shaft exists after a lost life. `water_update_level_and_platforms`
  places the levels from the retry point alone.
* **Boss.** A resident opponent of kind 11 with ordinary combat, in its own scene
  files. `boss_wait_for_defeat` waits 600 ticks after its health reaches zero,
  then 300 more, and changes the stage without input. The dying boss still
  hits a player who stands close.
* **Unused gate.** Door group 4 (block 59, asked for by 802F2E80, with a camera
  view of the draining pool) runs only if that word is 1. Nothing in the
  resident code or the overlay stores 1 there by address, and no data word
  points to it. The gate stayed shut on the tape.

### Fire (stage 5), played

| Step on the tape | What happens |
|---:|---|
| 30,939 | Water hands over. Control at 31,082, retry point 1 |
| 31,680 | Lever 0. Its platform goes down and up again in 256 steps, enough to ride it |
| 31,944 | First icon (item 23) on that platform. Retry point 2 |
| 33,216 | Second icon (item 24), two ropes below the main path. Retry point 3 |
| 35,396 | Lever 1 at the far end. Platform 1 opens the way back to the lower floor for 400 steps |
| 35,745 | Third icon (item 25). Retry point 4 |
| 35,835 | Lever 2 beside it. Platform 1 comes down again and platform 2 rises to the exit level |
| 36,249 | An icon is used at trigger 10. Award 7, the gate opens |
| 36,297 | Retry point 5, reload into the boss area |
| 36,760 | The boss (kind 12, 332 health) is defeated |
| 37,090 | Stage 5 becomes 4 |

* The rules of [Sigma III](sigma3.md) hold in play: three levers, jets, hot floor,
  bobbing platforms and the gate. The third icon lies on a lower floor that this
  route could reach only after lever 1.
* **The levers are races.** From lever 1 the player has to cross three platforms
  back before platform 1 has gone down and come up. From lever 2 platform 2 is
  within a jump of the exit level only near the top of its path. Both depend on
  the wait charge, like Water's flood.
* The requests of lever 2 were still pending when the gate was passed. They
  stayed at 2 through the boss area, which reuses the overlay without its setup.
* Hot floors, jets and fighters cost this route about 225 health. It used two
  healing items (item 4, +83 each) kept from earlier stages. **Inventory carried across stages is part
  of the difficulty.**
* The exit takes all of the stage's items, as in the other stages.

### Prison (stage 4), placed and read

* The stage is entered with an opening jump and an effect. It is the only stage
  that is already at retry point 2 when control returns.
* `prison_schedule_crushers` draws one of seven crushers every 6 ticks. Death,
  damage and push follow the same rule as Temple's columns and Earth's pillars.
* The gate panels run only through the texture groups, see above.
* **Boss (kind 1F).** It walks in from the background at Z 0x37226 on the first visit.
  Its code is resident and shared with Bridge: strikes, guard, heavy hit latch,
  and damage scaled by (6 − difficulty) / 4. Its defeat sets retry point 10,
  enables pickup record 2 and loads files 90 and 8E.
* The exit is a jump that lands running at X 0xA4D800 and starts the change with a fade.

### Bridge (stage 8), placed and read

* Three bosses share the resident code: `bridge_boss_start_of_kind` takes the
  kind (20 and 21 have a ranged attack each) and 802F221E tells which defeat it
  is: retry points 4, 6 and 8 and one bit of 802F2224 each. Each defeat enables one
  pickup record.
* The fourth (kind 22) is overlay code with a beam, an uppercut and a push. Its
  defeat sets retry point 10 and bit 8 of the same word.
* Files 8E and 91 (enemies) are dropped for a boss and loaded again after it.

### Fortress (stage 9), placed and read

* Retry points 8 and 9 are the amulet and the last boss in separate scene
  files. At 8, `fortress_wait_for_guards` waits until the guards have come and
  gone, sets 9 and reloads.
* The last boss was not played. `fortress_run_amulet_boss` stays partial.
* The change to stage 11 and the start of the ending ran from a placed transition.

## Side findings

* The six stage loaders and 80002DA8 are now established. The Temple loader's
  sequence holds for every stage.
* Two rows of the first Sigma campaign named the wrong stage: 8000C408 and
  8000C450 start the flight and the ground push of the **Wind** boss, not Fire's.
* The boss areas cannot be started cold. Wind 9 and Fortress 8 and 9 expect the
  overlay and resources of an earlier load of the same stage.
* Opponents near Earth's rope shaft are created and dropped again every other
  step while the player hangs between two spawn windows. That is the original
  behavior, so a native port should not smooth it away.
* Prison's gate panels and Earth's floors are the only gameplay found behind the
  texture groups. 80037CD0 names no other table, and every entry of them was read.

## Limits

* One route per stage was played. Other routes, both choices of a lever and
  most special moves were not.
* Prison, Bridge, Fortress and the ending were not played. The lab chose the situation, and it
  shows that the stage starts, retries and hands over, not that it can be
  finished on an input tape.
* Drawing, text, load times, sound and console slowdown were not observed.
  The tapes run with replaced sound requests, see rule 2.
* The published service test covers 1,000 Temple steps from the entrance. The
  statement on Temple, Wind and Earth rests on 21,176 steps in the scratch
  interpreter described below, which is not in the repository. Water and Fire
  were not tested this way.
* `campaign-functions.tsv` counts matched functions whose code was translated.
  It is not a census of what a stage can execute.
* The tapes come from a beam search over a private C copy of the interpreter.
  Only the tapes are kept. `campaign_run` checks them with Unicorn, which is
  the evidence used here.

## Next for Aurora V

1. Run 80002DA8 and the sound requests as original code and record the Temple
   tape again. Later tapes depend on this choice.
2. Take the overlay file from the stage table and drop the translated code and
   the entry table at every load.
3. Add Wind. It needs no texture group and exercises the stage change, the
   between-stage menu, a boss area and the ice shot in a puzzle.
4. Then Earth, which proves the texture groups, Water and Fire. Water's flood and
   Fire's levers are good tests of the wait charge.
5. Bridge and Prison share the resident boss code. Do them together.

Compare each step with the event tables before looking at the picture. The
[drawing order](../delta/delta14.md) is a separate study.

## Reproduce

```sh
python3 tools/run_trace.py campaign_run "$ROM" --check        # about 25 minutes
python3 tools/run_trace.py campaign_reference "$ROM" --check  # about 3 minutes
python3 tools/run_trace.py campaign_services "$ROM" --check   # about 3 minutes
python3 tools/semantics.py
```
