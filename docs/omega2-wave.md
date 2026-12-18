# Omega II · Water and Temple

These results use static analysis of USA Rev. 0 and GCC 2.7.2 at -O2.
The [overlay map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
identifies the files. Each entry has a single contiguous, closed, unshared
reachable range in the initial census at 98372be. All ends are exclusive.
No emulator or live allocation evidence is claimed.

| Bank | Start | End | Incoming site | Bytes |
|---|---|---|---|---:|
| Water | 802ED0F8 | 802ED7A8 | 8000FDF8 direct call | 1,712 |
| Water | 802F1ED8 | 802F205C | 802F1814 and 802F1928 clones | 388 |
| Temple | 802EEF28 | 802EF084 | 8000E6B8 clone | 348 |

## Water setup and palette cycling

The fresh-load path in [8000F7D0](../src/stage_start.c) loads A1 at
8000F8C4. Its call at 8000FDF8 selects the new setup when the selector
differs from six. On first entry it clears awards, increments the selector
and calls the pickup reset. The selector-three override comes later.
Compare the [Water catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Water.md)
and [pickup table](../src/stage_reset.c). The manifest counts neither data
nor callees still in assembly.

[The setup](../src/water_setup.c) retains both descending fills, the signed
narrowing of the rounded width as in [800366B4](../src/segment_wp_800366b4.c),
the 0xB8 stride and all eight word copies. [The shared layout](../src/moving_record.h)
also covers the two halfwords set by Temple. Water subtracts 1000 from
the Y words of regions 833 and 834. The nine pickup records begin at
802F2984. The cloned splash processes share a controller argument and
differ in the first word, as [previously observed](omega-water.md).
The palette ID is written after starting the 0x49 process. A negative
texture result skips exactly the eight 0x4B clones. No clone return is used.

The first of those eight sites at 802ED5C4 passes 802F1314. Its two
[palette process](../src/water_palette.c) launches inherit the count six
at +6F4 and an actor at +6F8, respectively the player and the actor
read at 802F1918. The first wait precedes the signed palette read.
Every step re-reads the active halfword at offset 2, stride eight, as in
[descriptor binding](../src/descriptor.c). The actor table is the
80290A00 view of handles at 80290600, starting at handle 0x80.
For example, exhausting the scan in 8001C81C leaves v0 zero at 8001C868,
and 80003138 and the empty 80017F68 leave that register unchanged.
The signed index for handle zero is -128, giving 80290602. Keep the
target-specific table view and both releases even on this path. This
does not establish that exhaustion occurs in gameplay.

## Temple delayed region changes

On the fresh-load route, 8000E20C loads A0 at 802ECE30. After the
[setup](../src/temple_setup.c), the pair at 8000E6B0 and 8000E6B4
supplies 802EEF28 to the class 0x15 clone. [The child](../src/temple_late.c)
polls every 180 ticks. It requires a player controller and either a Y
above 0x7000 or selector at least two. It reverses the setup clears at
6, 7, 14 and 15, changes the +0x38 halfwords of 16 regions, activates
trigger 14 and deactivates trigger 19. Keeping the 0x78300 value in a
local before the loop reproduces the saved register.

At 802EF058 the unconditional back edge targets 802EEF6C. The 36
bytes from 802EF060 to the next entry consist of the restore sequence,
stack release and sole return with its delay slot. The workpkg checks
for epilogue words, overlapping intervals and outside references to
the tail and preceding delay word passed. The two Water entries have
ordinary returns without extensions.

## Reproduction

With the normal local setup and authenticated ROM, run the following.

```sh
make census
for unit in water_setup water_palette temple_late segment_wp_800366b4
do
    python3 tools/trial.py baserom.z64 "$unit"
done
python3 tools/units.py
```
