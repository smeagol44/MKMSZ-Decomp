# Resident action helpers

The four initial entries have independent [boundary evidence](task8c-handoff.md#evidence-standard-used)
in both US builds. No live invocation or historical symbol name is inferred.
All intervals are exclusive at the end. Both versions have discrete prologues
or leaf bodies with the same distinctive operations in the same neighborhood.

| N64 global | PS1 SLUS-00476 | Bytes on N64 | Operation |
|---|---|---:|---|
| 8003433C–800343E8 | 80046D58–80046E18 | 172 | Nearest eligible controller facing |
| 80034550–80034578 | 80046FAC–80046FD4 | 40 | Wait indefinitely in 4096-tick blocks |
| 8003CBF4–8003CCA8 | 80064934–800649E4 | 180 | Age-gated action dispatch |
| 8004A7B0–8004A888 | 80073258–8007332C | 216 | Two-mask input record scan |

A full-body scan with `workpkg.tail_references`, skipping each body's own
ROM range, found only the eight words at 800AD6C0–800AD6DF for the
8003CC6C switch. Its existing [placement](../config/switches.tsv) verifies
with the new C. No other owner overlapped these ranges in
`workpkg.occupied` before promotion.

## Corroboration and contracts

* The [Omega VIII lead](omega8-projection.md) follows a complete return and
  precedes the current actor's facing test that chooses +E0 or +2C using
  controller bit 0 at +6BC on N64 and +3BC on PS1. The new
  [scan](../src/nearest_facing.c) requires a finite controller list and
  live actors for comparisons. Only types 2–5 with action other than
  0x502 participate. Starting with a strict 0x20000 cutoff preserves the
  first tie. Both builds wrap subtraction and signed negation. In particular
  the 0x80000000 difference stays negative and wins. X equality expects
  render bit 4 clear. A separate facing local left four different words.
  Reusing the delta after saving the distance and shifting the comparison
  in its own statement recovers the N64 register allocation.
* The [wait loop](../src/controller_park.c) sits between the one-call stream
  offset wrapper and removal of the controller's attachments. Both frames
  save ra at sp+10, call the wait helper with 0x1000, jump back to that
  call and have the same four dead restore/return words. N64 has a padding
  nop before the frame. Its 24-byte frontier ends at 80034568. The
  16-byte extension passes the [loop checks](omega7-loops.md) with back
  edge 80034560 to 80034558, one final return and no delay or tail
  reference. The caller must be a schedulable controller.
* The [timed dispatcher](../src/timed_action.c) follows a mode-zero action
  call and precedes a comparison selecting argument two or three by actor
  identity. Both builds pass the current controller's actor as the unused
  second argument to the [elapsed-time leaf](../src/segment_wp_8004aa28.c).
  N64 8003CC28 is its only static call. The leaf reads the timestamp
  through a0, takes the low 16 bits of frame minus timestamp, or returns
  0x780 if the timestamp is zero. The dispatcher requires a live current
  controller and timestamp. Above the unsigned limit it maps kind 8 and
  up to zero. Only 0 and 1 reach the [installer](../src/segment_wp_80049d14.c),
  which requires a linked target and valid action entry.
* The [record scanner](../src/check_input_records.c) follows the four-type
  action search and precedes the two-input history test. Both versions
  stride by 44 and end at a zero first mask. The [shared layout](../src/action_trigger.h)
  also occurs in [8004A0E0](../src/segment_wp_8004a0e0.c). This scanner
  ignores kind and directly calls +C on the first accepted sequence,
  unless a nonnull +8 test returns 0x4000 and ends the controller. Require
  a terminated table with valid callbacks and bounded sequence data.
  Keeping a copy of the side argument preserves GCC's two low-half masks.

## Replay

```sh
python3 tools/trial.py "$ROM" nearest_facing controller_park timed_action check_input_records \
    segment_wp_8004aa28 segment_wp_8004a0e0 segment_wp_8004a888 segment_wp_80049d14
python3 tools/action_contracts.py "$ROM" "$PS1_ZIP"
```

The [probe](../tools/action_contracts.py) exercises 54 paired calls with
synthetic records. It executes stock list traversal, switch tables,
elapsed-time subtraction and zero-limit input checks. Waits, test and
entry callbacks, controller exit and installation are intercepted. These
checks establish neither scheduler behavior nor use by a live stage.

## Player approach reaction

Global 80044598–800447BC adds 548 bytes with direct installation evidence.
The [canonical enemy analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
identifies Fortress selector 0x1B and the normalization of process types
0x71–0x74 to 2–5. The [slot launcher](../src/segment_wp_800719f0.c)
and [spawn process](../src/character_spawn.c) show those writes.
[Fortress 802F11F4](../src/fortress_wp_802f11f4.c) independently scans
types 2–5 for an actor of kind 0x1B.

* Resident [80056D50](../src/action_dispatch.c) restarts kind 0x1B at
  [80044874](../src/segment_wp_80044874.c). That controller clones
  800447BC at 800448B4, sets action 0x303 after its optional animation,
  then keeps yielding. It can request the same child again at 80044940.
  On the installation path the child already exists. It waits for player
  action 0x303, [installs 80044598](../src/player_status.c) on the
  player and exits. The parent stays linked in this sequence.
* The [reaction](../src/approach_reaction.c) requires a live player and
  at least one other active type 2–5 controller with a live actor,
  retained across waits. It picks by ascending type. Multiple opponents
  can make the chosen controller differ from the parent. The stock code
  has no fallback if there is no such slot. Nothing in this analysis
  guarantees arbitrary external removal or reuse is safe.
* Wait for both 20 one-tick iterations and target action 0x303. After a
  facing update, apply signed velocity ±0x50000 until wrapped signed
  horizontal magnitude is at most 0x6E00. The reaction stops the actor,
  plays phases 3 and 3 separated by 20 ticks, faces the other actor
  toward the player and installs [800443B0](../src/segment_wp_800443b0.c)
  on it. Equal X sets the other actor's bit 4. PS1 8006CA38 independently
  has the type search, waits, 0x6E01 strict comparison and target update.

The same probe also drives 16 N64 combinations of slot, direction and
readiness tick. It seeds the list, runs 80056D50, 80044874, 800447BC
and 80044598 as separate slices and checks both installations, direction,
speed, exact distance threshold, waits and phase calls. It uses stock
cloning, removal, lookups, velocity stores and reaction installation.
Context transfers, waits, the 80053028 setup, facing, stream, animation
and sound helpers are intercepted. No competing process unlinks the
target in this experiment. A successful run does not prove pool capacity.

```sh
python3 tools/trial.py "$ROM" player_status approach_reaction action_dispatch \
    segment_wp_80044874 segment_wp_800443b0
```
