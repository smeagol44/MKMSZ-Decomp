# Collision, cold effects and the Fire power gate

**8002BADC stays in assembly.** The [C comparison](../../../../experiments/omega11/global_8002BADC.c)
has both collision directions and the ordered sequence of all 108 direct
call targets. It emits 9,140 of the expected 9,520 bytes **by length**.
It differs at 2,332 word positions with an aligned edit score of 801.
No part earns coverage. Even the stack frame differs (D8 versus E0).
The geometry, arithmetic widths, field interpretations, stack layout and
the paths not exercised below are draft hypotheses. Shared headers and
the local [trial symbols](../../../../experiments/omega11/collision.ld) let the
next investigation start from a linked body. The callback at 802F1B00
is scoped to Bridge. The trial does not establish another overlay's ABI.

## What the two child requests mean

Both sites identified in [Omega II](../02/omega2-clone-stores.md) request a
class 0x28 emitter at 8003FDD0. On the action-30 path against actor kind
12, 8002DC54 sets up **five** attempts and continues searching. The
tagged-source path at 8002DF84 requests **eight** and counts a contact.
They pass the target controller in +684 and −0x3C00 in +688. Neither
checks its returned controller before the +680 count write.

[The emitter](../../../../src/n64/resident/combat/segment_wp_8003fdd0.c) needs that target's actor
when it first runs. It captures X, adjusted Y and Z once. Its own
children at 8003FC04 get the three words through +6F4, +6F8 and +6FC.
A failed particle allocation still consumes an attempt and a nine-tick
wait. The sibling [8003FD30](../../../../src/n64/resident/combat/clone_effect.c) instead rereads the
owner's actor and position every time and uses the new child without
a check. Substituting one helper for the other would change both motion
and allocation behavior.

## Which route is available?

The [Wiki move records](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md)
and the stock descriptor pairs at 800B0F40 and 800B1088 distinguish
Ice Blast from Freeze on Contact. The [probe](../../../../tools/traces/stages/trace_fire_freeze.py)
starts with enough meter and even gives the player 20,000 XP. At stage
ID 5, 80074FBC clamps this to 3,350, tier six. The regular 8005A9AC
gate rejects Freeze on Contact, which needs tier eight and 128 meter.
The grounded Ice Blast gate 8004A304 accepts the setup.

For Ice Blast we then start the normal 8004AB84 action, with the player
and a stationary type-12 opponent constructed from the stock packages.
This is not a replay of the input recognizer. The opponent decision is
parked and the test supplies positions, target links and action state.
The player briefly tags **its own actor** 0x700 for the preflight
check at 8004B584. It clears that tag before 8004CBC4 transfers the
staged actor to a class 0x700 controller. The test checks the recipient,
target links, actor tag and release of the parent's +648 reference.

| Separation in pixels | Through dispatch 11 |
|---:|---|
| 40, 160 | The player is still class 1 at contact on pass 7. The impact child 8004BB64 and eight-attempt emitter both start that pass. |
| 300 | Launch 8004B82C on pass 8. Class 0x700 tests contact from pass 9. The impact and emitter start on pass 10. |
| 520, 700 | Same launch, no emitter yet. No claim about later passes. |

HP stayed at 332. The comparison reruns all five cases with the
locally compiled C body in a fresh CPU model. Call order, observed
launches, contact classes and tags, emitter counts and ending HP agree.
This checks those observations only. The second clone is therefore
relevant even without the higher-tier move. A proof for the first site
alone would not permit promotion.

## Conditional stress experiment

For the *separate* five-attempt case we deliberately install 8005A7B4,
bypassing the failed gate. A limited set of stock services launches
the stage encounter. Real spawn code starts the kind-12 opponent at
(61, −54). The test relocates both participants to selected positions
at floor Y 54, sets the delay and RNG seed, supplies held HP and runs
the scheduler with two extra ticks. It executes stock actor movement,
contact and separation, the AI, real controller and actor allocators,
animation and texture logic. Sound, presentation, display and upload
services are modeled. See the script for the exact setup. This is a
partial scene without hardware timing or a complete stage population.

At X 818 and 854 the first separation moves the opponent to 857.
Repeated contact fills all 65 slots with no artificial reservations.
The fifteenth request has no child. The test stops at 8002DC64
**before** the first dependent store. There are 29 free actors.
Putting the opponent at 853 or 855 instead gives two contacts in
the test interval. Six of ten controlled cases run out of controllers.
One different RNG seed on the left gives four contacts and no exhaustion.
These are sensitivity tests, not gameplay frequencies. Neither the
setup nor an ordinary console failure is established. A useful next
test is to record which actor kinds and tags actually coexist with a
usable power in late-stage play, then replay the reachable branch with
measured population and exact input timing.

The [afterimage trial](../../../../experiments/omega11/global_8005A198.c) matches
580 bytes in isolation. It copies the whole player actor through the
allocation result. The ring fades 128 by 20 per iteration, so up to
six copies survive between steps and the next allocation can transiently
require a seventh. A 27-tick request runs 32 iterations in complete
groups of eight unless cancelled. The [action](../../../../src/n64/resident/combat/freeze_contact.c)
can shorten the request but the test happens only between groups.
No universal actor reserve has been proved.

## What the comparison actually covers

The [paired probe](../../../../tools/traces/stages/trace_fire_freeze.py) installs the draft only
in fresh CPU models. For the five Ice Blast placements it compares event
sequences and final opponent health. For the ten higher-tier stress cases
it locates both requests by call target in the linked draft, checks the
result register and count store, and stops before the same invalid access
as the stock model. Contact positions, per-dispatch X positions and counts
after the opponent appears, observed particle and emitter activity, peak
controller count and final free actor count agree up to the stopping
points. This does not test what runs after an unsuccessful request.

For the opposite direction a stock type-2 controller issues a **synthetic
query** against the player. Two independent worlds use the same sequence
of 13 X offsets, two facing values, five angles and two vertical offsets.
At −108 all 130 queries return 0x4000. At +8 the 110 hits return 0x8000
and the 20 misses return 0x4000. The two bound pairs, two nine-point
arrays and two plane tables agree byte for byte across these 260 queries.
This checks both outcomes and the intermediate geometry for this fixture.
It leaves the real attack descriptor, damage, guard, experience,
reaction and subsequent scheduling paths open. The numbers describe
parameter combinations, not 260 independent gameplay encounters.

## Reproduction

```sh
python3 tools/run_trace.py fire_freeze "$ROM" --compare
python3 tools/workbench.py --rom "$ROM" check global 8005A198 8005A3DC experiments/omega11/global_8005A198.c
# The next command intentionally reports a difference and exits 1.
python3 tools/workbench.py --rom "$ROM" check global 8002BADC 8002E00C \
    experiments/omega11/global_8002BADC.c --ld experiments/omega11/collision.ld
```
