# The last three game functions

| Entry | Bytes | Name | What had held it |
| --- | ---: | --- | --- |
| 80073588 | 1,892 | [inventory_menu_process](../../../../src/n64/resident/ui/inventory_menu.c) | A shift by a second item ID, frame layout |
| 8006BE3C | 648 | [boss_spawn_dust_line](../../../../src/n64/resident/unclassified/8006/boss_dust_line.c) | Three incoming registers and an unchecked actor |
| 8004BD28 | 3,064 | [special_polar_blast](../../../../src/n64/resident/combat/polar_blast.c) | No draft. Two unchecked actors |

The names describe what the code does. They are not original symbols.

## Inventory menu

The process pauses play and shows either the items or the powers. One button
picks an item, a second press combines it with another one.
[Omega X](../10/omega10-resident.md) held it because the
combination test shifts a mask by an item ID that can exceed 31. The source
now writes that shift with [TARGET_SHIFT_COUNT](omega17-audio.md#the-shift-count).

**One form is inferred.** Stock leaves the second item ID in a register that
nothing reads, and a label before the result. A test of the second ID with the
same result on both sides reproduces that. The mask table only allows herbs
with a potion, so the two results could never differ in play.

## Boss dust line

The function raises one puff in front of the boss and then more at random
distances. Styles 42 and 45 hex set the distances and the count. **Any other
style uses whatever the caller left in s1, s6 and s4**, so the source captures
these three registers and the [inventory](../../../register-constraints.md)
lists them. Nothing in the image refers to this function.

## Polar Blast

This is the special that costs all mana. A square of light shrinks around the
hands, stays while the button is held and then spreads.

* At the sixth step of the spread, Prison's bridge boss reacts within
  0x12D00 and the Fortress boss within 0x25900.
* Fighters of types 2 to 5 get the frozen palette and state 0x610, at any
  distance. Within 0x13000 they are launched like after an uppercut. Beyond it,
  or with trait bit 0x200, they freeze where they stand.
* Actor types 0xC and 0x1D and actors with flag 0x100 are left alone.

The square is tested before it is listed, but two fields are stored before the
test. The blast itself is never tested.

## Unchecked records

The [probe](../../../../tools/traces/actors/trace_unchecked_boss_effects.py) runs
both effects on stock code with free records, with a writable low page and with
a protected one, 38 cases in all. It compares every low byte read or written
with the fields the source names, and checks positions, reactions and pace.

| Function | With an empty pool |
| --- | --- |
| Dust line | Writes the vertical speed at 0x18, for every puff |
| Polar Blast, one free actor | Writes 46 bytes of an actor at zero, first the type at 0x78. The reactions still happen |
| Polar Blast, none free | The same, and the model pointer and render flags of the square at 0x98 and 0x8C |

Neither an empty pool in play nor the console's behavior at address zero is
claimed. The [record rule](../15/omega15.md#the-record-rule) covers pinned N64
matching C only.
