# Omega X · Water

These are descriptive names based on static analysis of USA Rev. 0.
The [Water catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Water.md)
and [Omega II](omega2-wave.md) identify the bank and the fresh-load route.
No visual identification or live state is assumed. All ends are exclusive.

## Moving contact hazard · 802F1314–802F1A30

[Setup](../src/water_setup.c) launches eight class 0x4B children after a
successful texture acquisition. The first entry reference is at 802ED5C4.
[The child](../src/water_patrol.c) uses the four [inherited words](../src/water_patrol.h)
for two trigger indices, a horizontal range and a texture. A failed palette
or a null +6E0 exits the process at 802F13C0 or 802F1404. The
[selector](../src/actors.c) writes +6E0 even on failure and
[exit](../src/controller.c) cannot return to the caller. Neither clone at
802F1814 or 802F1928 consumes the result. The corresponding
[palette cycle](../src/water_palette.c) receives six and the affected actor.

The first [rectangle test](../src/segment_wp_80034b6c.c) checks the player.
If that does not qualify, a class-two lookup and test can set bit 1.
No other path consumes the secondary controller. Both targets share a
consecutive contact count, but have separate 60-iteration cooldowns.
A qualifying hit requires at least four iterations and nonzero +654.
The [damage helper](../src/segment_wp_8002e1fc.c) can lower the amount in
place. The initial 0x20 is written just once, before the loop. On idle
passes the trigger advances by 16, reversing and undoing the step at either
bound. The actor follows its X coordinate.

The second trigger gates animation every other iteration. GCC spills the
untied general operand to sp+1C in the 0x68 frame. The only accesses there
are loads at 802F19C8 and 802F19EC followed by a store at 802F19F8.
All calls pass at most four words, so outgoing argument homes end at sp+10
exclusive. The sole address passed into the frame is sp+10 to the damage
helper, which accesses only the halfword there. No initial parity is known.
The final jump at 802F19F4 returns to 802F1534. The 13 detached restore
words at 802F19FC match GCC. The work-package tail checks found no references
to the delay slot or tail and no competing extent before 802F1A30.
