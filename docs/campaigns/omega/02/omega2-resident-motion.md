# Omega II · Shared view and player processes

Static USA Rev. 0 evidence from the census on 98372be. All three
entries have one closed reachable range and zero shared bytes.
For the two processes the tools/workpkg.py checks confirm an
internal closing jump, adjacent detached restores of the entry
frame through a single final return, no references into the tail
and no overlap with other extents. Addresses are exclusive at end.

| Entry | Reachable end | Back edge target | Full end | Bytes | Entry evidence |
|---|---|---|---|---:|---|
| 80034458 | 80034498 | — | 80034498 | 64 | call 8000B0F0 |
| 800385A0 | 8003866C | 800385CC | 8003868C | 236 | Water 802ED0C4, 802ED780 and Wind 802ED540, clones 0x15 |
| 8003BAF0 | 8003BE60 | 8003BB28 | 8003BE94 | 932 | Bridge 802ED50C, Wind 802ED530 and Fire 802ED36C, clones 0x4D, 0x4D and 0x20 |

The comparison in decisions.c tests specifically for 0x4000. Computing
the side as a shifted halfword before comparing against the player's
render bit preserves the register order.

The threshold test at 800385A0 uses signed phase. Stage 1 adds a veto
from Wind's 802F60AC, written by wind_segment.c and cleared by
wind_stage_events.c. The symbol in the resident link map is bank-qualified.
Both paths set the same player resume address 800361E4 and clear
the adjacent halfwords after 8002E078. Keeping both blocks in
the source lets GCC reuse the player pointer when combining them.

Cases 4, 9 and 10 in trigger_switch.h supply the targets and divisors
used by 8003BAF0. Preserve the two independent transitions, including
sampling the destination while enabled and the baseline on either
change of direction. Each block's saved locals are initialized on
the transition out of state zero before any blend. The stock signed
divisions and their trap paths are retained. The weights use 8007133C
after clamping the angle. The two products are shifted separately.
An enabled flag during the return still follows the negative state
until it reaches zero.

Recheck using the pinned compiler and the stock image.

```sh
make census
for unit in segment_wp_80034458 segment_wp_800385a0 segment_wp_8003baf0
do
    python3 tools/trial.py baserom.z64 "$unit"
done
```
