# Omega XII player process at 80028F3C

## Four shared call contracts

The [input helper declarations](../src/player_input.h) describe the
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
