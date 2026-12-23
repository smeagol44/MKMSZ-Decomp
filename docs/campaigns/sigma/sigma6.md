# Operation Sigma VI · Beyond Temple

The original campaign now runs in the stage lab from a new game through
Temple, Wind and Earth @@WATERHEAD@@ on one continuous input tape. The
original code decides everything except drawing, the sound driver and file
transfers. Every later stage starts, retries, loses a life and hands over to
the next one in the same lab. This report describes the shared rules, the
stages and what Aurora V has to change before it can load more than Temple.

Started from `5d3e198` (merge of #183). No native source changes.

| Table | Content |
|---|---|
| Tapes: [Temple](sigma5/temple-tape.tsv), [Wind](sigma6/wind-tape.tsv), [Earth](sigma6/earth-tape.tsv), [Water](sigma6/water-tape.tsv) | Pad input, played one after the other without a reset |
| Events: [Temple](sigma6/temple-run.tsv), [Wind](sigma6/wind-run.tsv), [Earth](sigma6/earth-run.tsv), [Water](sigma6/water-run.tsv) | What the lab sees on that tape, with step, position, health and experience |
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

The Temple lab and [`native/temple/stage.c`](../../../native/temple/stage.c)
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

The other replaced services do not decide anything in the part played here.
[`campaign-services.tsv`](sigma6/campaign-services.tsv) lists them one by one.

### 3. All overlays share one address

Every stage overlay loads at 802ECE30 and every stage ends by loading the next
one there. Anything derived from the code, such as translated blocks, decoded
instructions or the native entry table, must be dropped at each load. The lab
failed at Water to Fire, Fire to Prison, Prison to Bridge and Bridge to
Fortress until it did. [`native/temple/stage.c`](../../../native/temple/stage.c)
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
or a splash. A host build should pick zero and say so.

## The campaign, stage by stage

@@STAGES@@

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
* A stage marked placed was not played. The lab chose the situation, and it
  shows that the stage starts, retries and hands over, not that it can be
  finished on an input tape.
* Drawing, text, load times, sound and console slowdown were not observed.
  The tapes run with replaced sound requests, see rule 2.
* The service test covers 1,000 Temple steps from the entrance. The longer run
  behind the statement on all played steps used the scratch interpreter described
  below and is not in the repository.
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
4. Then Earth, which proves the texture groups, and Water.
5. Bridge and Prison share the resident boss code. Do them together.

Compare each step with the event tables before looking at the picture. The
[drawing order](../delta/delta14.md) is a separate study.

## Reproduce

```sh
python3 tools/run_trace.py campaign_run "$ROM" --check        # @@TIME@@
python3 tools/run_trace.py campaign_reference "$ROM" --check  # about 3 minutes
python3 tools/run_trace.py campaign_services "$ROM" --check   # about 3 minutes
python3 tools/semantics.py
```
