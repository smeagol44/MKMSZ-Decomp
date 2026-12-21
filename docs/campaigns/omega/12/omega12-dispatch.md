# Omega XII player process at 80028F3C

## Four shared call contracts

The [input helper declarations](../../../../src/n64/include/player_input.h) describe the
stock o32 argument and result words observed in the ROM. These are project
types. The history sample, for example, is compared as a whole word and
its signedness is immaterial. Inspect the listed callers including delay
slots in the stock CPU listing. The counts below are direct calls.

* **8002EAFC** receives the entry actor in a0 at 800293D8, 800294A0,
  80029B38 and 80029BC4. All four calls set a0 from s2 in the delay slot.
  The callee ignores that argument and selects the second semantic input
  halfword for controller type 1, the first otherwise. Bit 2 (mask 0x04)
  selects 0x8000 for run, clear gives 0x4000. This follows the stock
  horizontal locomotion path in [Player Actions and Special Moves](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Player-Actions-and-Special-Moves.md).
  No remapping patch is applied.
* **8002B9D4** selects a history table via 80032C5C and returns the word
  from 80032C2C. The index is local, wraps from 1 to 22, and leaves the
  table cursor alone. The old void definition happened to leave this word
  in v0. 80029E54, 80029F54, 8002A178 and 8002A29C store it to controller
  +688. At 8002B980 the polling path compares it with +688 and saves it
  at +6F4. The return is now explicit.
* **8002B0F8** indexes the actor-type table with the unsigned low half
  of a0, passes the selected word and zero to 8002BA04 and returns the
  sign-extended index on 0x4000, otherwise -1. See 80029EDC for the
  constant argument 2 and 8002B970 for the masked retry. Both consumers
  sign-extend the low half of v0. An earlier signed parameter caused the
  retry caller to emit sign extension instead of masking.
* **8002B948** receives count 5 in a0 and an index or -1 in a1 at 80029EEC,
  8002A004, 8002A238 and 8002A34C. Each iteration waits one tick, checks
  nonnegative indices via 8002B0F8 and samples history regardless of the
  check. A changed sample returns 0x8000. Otherwise polling ends at count
  exhaustion with 0x4000. This is a do-while with a 16-bit counter. An
  initial zero would wrap on the first decrement.

All eight functions in the four affected units compare exactly, including
the four remaining members of the history unit. Reproduce with

```sh
python3 tools/trial.py "$ROM" history segment_wp_8002eafc segment_wp_8002b948 segment_wp_8002b0f8
```

## Closing the 95-edit gap

[Delta III](../../delta/delta3.md) remains reproducible with the earlier trial at
`experiments/delta/player_dispatch.c`. Its 8,480-byte length hid a
one-word shift through most of the function. The new reconstruction
matches all 2,120 instructions and all 25 relocated slots. The 100-byte
vector is data and earns no code credit. The linked match and its input
contract have separate checks.

```sh
python3 tools/label_dispatch.py "$ROM" src/n64/resident/combat/player_dispatch.c \
    --name player_process --dir build/player
python3 tools/norm_diff.py "$ROM" build/player/player_process.elf --name player_process
python3 tools/trial.py "$ROM" player_dispatch
python3 tools/register_constraints.py
```

The table gives **single changes** to the new source under GCC 2.7.2
`-O2` with the normal assembler profile. The first differing location is
in the stock function. Raw edits come from the linked word alignment in
`label_dispatch.py`. Normalized edits suppress branch targets and serve
only to isolate the source of a discrepancy.

| Change | First location | Raw edits | Normalized | Effect |
|---|---|---:|---:|---|
| Unbind walker | 800294F0 | 8 | 8 | Introduce a controller copy and change both cursor loads. |
| Unbind runner | 8002966C | 9 | 9 | Move the controller out of v0 on the close-range exit. |
| Unbind moving_actor | 80029678 | 74 | 6 | The call merges with a later stop, losing 12 bytes and moving 23 slots. |
| Remove moving_actor input | 8002967C | 3 | 3 | The a0 setup moves after the counter clears. |
| Read input before setting +708 | 80029718 | 3 | 3 | Hoist the halfword load ahead of the velocity write. |
| Inline the four masked poll results into their tests | 80029EF4 | 12 | 12 | v0 and v1 trade roles. A single shared int suffices without a register binding. |
| Remove the actor input in the negative-X launch | 8002A688 | 54 | 3 | Share a0 setup in the 8002AED4 branch delay slot, losing four bytes. |
| Remove Delta III's inferred dead assignment | 8002A690 | 113 | 64 | Relocate the launch path and merge the velocity call. |
| Unbind turn_test or remove its input | 8002A948 | 10 | 10 | Test s3 directly. Eight incoming delay slots lose the copy. |

The three empty templates have only C-defined inputs. They emit no
instructions. In particular, a single v0 copy at the shared turn test lets
GCC fill the incoming delay slots itself. Expanding that assignment at
every incoming branch changed the allocation of the saved actor.

## Reading the recovered path

The descriptive name follows [MKMSZ-Ghidra](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv)
and is consistent with the locomotion in the stock image. It is a
research label. Existing callers also use linker aliases `pickup_action`
and `func_80028F3C` for precisely this entry. Pickup is just slot 22.

* Entry saves the actor once. A nonzero global gate falls through to slot
  0. With the gate clear, attachment at +6B0 diverts to the attached
  loop. Both paths retain +6DC. Only the indexed path samples a request
  for use, clears it and jumps. A valid selector is required at the jump.
* The input pointer at +638 supplies semantic controls. +68C carries the
  active direction here, even though [input history](../../../../src/n64/resident/platform/input_history.c)
  uses that slot as a pointer. +704 tests the direction against facing.
  The [forward](../../../../src/n64/resident/actors/actor_steps.c) and
  [backward](../../../../src/n64/resident/actors/actor_steps.c) helpers publish signed speed
  through +6F8. The selector passes through +6E4 and is copied to +680
  before +6E4 becomes an animation cursor. +67C captures the returned
  stream pointer. The exit computes the signed, shifted **address**
  difference before taking its magnitude. A subsequent stream change
  makes subtraction of pointers to a single C array an unsafe assumption.
* Either counter at 802ECCC8 or 800C11B4 can select the close-range
  step. The entry threshold is 13 during a walk and 17 during a run.
  [Actor separation](../../../../src/n64/resident/combat/actor_separation.c) increments the first.
  The dispatch checks both counters again at 13 after the separation
  tests. It clears both at the exit before clearing motion.
* With the [rope contact](../../../../src/n64/resident/combat/rope_contact.c) pairing, +644 links the
  participants. The partner's +668 is initialized relative to the first
  point, with +66C retaining the prior value. The attached loop copies
  before each step, including three explicit continuation waits. Its
  outer direction test masks the input. Continuations test the whole
  word for exact equality. Other users of +644 need separate contracts.
* The strike paths consume the high half of a changed history sample.
  [80015898](../../../../src/n64/resident/unclassified/8001/segment_wp_80015898.c) writes the event id in that
  half and a time sample in the other half. The earlier comparison at
  +688 is of the entire word. A second event with the same id and a
  different time can therefore take the changed-sample path.

## Production boundary

The [selector investigation](omega12-selector.md) covers recognized
producers, inherited requests and observed writes through replacement
and restart. Admission assumes a valid controller, input maps and stack
storage. A computed goto through a corrupted selector can escape the
table. No clamp, fallback, or alternate behavior has been introduced.
The eight-overlay runs and synthetic suffix checks cannot prove safety
for every sequence. The player process remains partially classified.
