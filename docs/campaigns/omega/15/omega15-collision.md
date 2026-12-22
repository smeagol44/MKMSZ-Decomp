# Omega XV · The strike test at 8002BADC

[Campaign report](omega15.md) · [Geometry and names](../14/omega14-collision.md)

`strike_test_volumes` is exact: 9,520 bytes, no word differs. It is in
[strike_volumes.c](../../../../src/n64/resident/combat/strike_volumes.c).
Omega XIV left 103 aligned edits. This page says what closed them and which
parts of the source are inferred.

## What the body does

The strike record is a pointer into the resident segment. Any other value
misses. Without a player controller the result is 8.

* **An opponent's strike** (current type is neither 1 nor 0x700) is tested
  against the player only. Contact is any of nine points of one volume inside
  the projected hull of the other, in both directions.
* **The player's strike** first offers the hit to the Earth, encounter and
  Bridge handlers. It then tests three targets, 2 to 4. On stage 3 one strike
  record also reaches targets 0x50 to 0x52. Here a squared distance below
  0x300000 can prove contact before the point tests.

A query (second argument 1) returns 0x8000 for contact without effects,
except those listed in [Omega XIV](../14/queries.md).

## Two compiler mechanisms

**Global eviction.** The last step of `find_reg` in GCC's `global.c` can give
a global pseudo a saved register that `local-alloc` already handed out, if the
local pseudos in it have a lower ratio of references to life. That is how the
controller reaches t1 and the source pointer is spilled. A variable bound to a
hard register marks that register as used and turns the step off. Every
earlier trial had such bindings. Removing them all was the turning point.

**Loop thresholds.** `loop.c` moves an invariant when `threshold * savings *
life >= insn_count`. The threshold falls by 3 with every move. In the
three-target loop, stock kept exactly four vertex addresses in registers.
That choice needs a loop 69 to 100 instructions longer than the one that
survives. So the original loop contained work that was deleted later.

## Inferred source

Three things in the file have no direct evidence in the emitted code:

| Element | What supports it | What is unknown |
| --- | --- | --- |
| `DISCARDED_FACING` | The source pointer is reloaded after a comparison whose operands are visible in the instruction order. The loop count needs 69 to 100 lost instructions. | The arms. Any unused work of that size gives the same bytes. The scaled strike values are a placeholder. |
| `DISCARDED_SOURCE` | A second reload of the source pointer. | The condition's purpose. |
| `unused[8]`, the empty `asm` at `miss` | Frame size, and a return block that stock keeps apart from the last one. | Whether the original had a debug macro, a local or another statement. |

None changes behavior. All are marked in the source. Do not cite the
discarded arms as evidence about the original program.

The `i >= 3` test inside `i < 3` is real. Stock contains the comparison.

## Unchecked effect child

Two `COLD_EFFECT` sites clone a particle child and write +680, +684 and +688
without testing the result. One final store is in a delay slot. The
`clone_stores` probe covers both sites filled, writable and protected.

## Evidence

The linked body equals the ROM, so the collision probes of Omega XI to XIV
now describe the maintained C. `fire_freeze --compare` compiles this unit
and requires byte equality. The overlay target 802F1B00 is reviewed for
Bridge only. Nothing here shows which strikes occur in play.
