# Omega · Resident launch reactions

| Entry | Exclusive end | Bytes | 800A1190 reaction index |
|---|---|---:|---|
| 800507D0 | 80050CAC | 1,244 | 8 (uppercut) |
| 80052898 | 80052C74 | 988 | 12 |

These two entries have contiguous, unshared flow ranges in b2a03e3.
Both are classified as addresses. Their roots can be checked directly
against the [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and the resident dispatch. The high byte of strike +8 is multiplied by
four at 8002CAA0–A8. The word at 800A1190 plus that offset is saved to
controller +0x6F0 and supplied in a0 at 8002CAD4 to 8002E078. A second
path at 8002DF10–28 uses the same index. Table words 800A11B0 and
800A11C0 give the two addresses above. A restart in maintained 800506A0
also selects 800507D0. The Bridge overlay, specifically 802EE55C–68,
loads 80052898 into a0 and calls 8002E078 with the victim in a1.
Neither process consumes incoming argument registers.

The common effect branch checks action 0x610, global 800A1620,
non-player controller, the byte at 800A130C plus actor type and then
progression or type 11. Both entries call 800572C4 and 80057478 before
those tests. In the first clone, 80061728 consumes the parent controller
from +0x714. The following clone temporarily uses the stream word for
offset 0xF88. The third, 80061220, overwrites a0 at 8006122C before
use and consumes the shared effect parameters. No clone result is
dereferenced by either entry.

The inline helper retains two distinct paths. The uppercut writes Z to
802C0FA4, saves and restores controller +0x70C and conditionally omits
the 80052E88 callback when +0x714 is 0xEDB00. Reaction 12 instead sets
802909F0 and passes 80052E88 unconditionally. Placing actor Z in the
controller before setting the global effect words recovers the stock
scheduling in both functions. Keeping separate calls on the uppercut
callback branch recovers the shared call and original delay slots.

The actor slot view is shared with stage_start.c. It still has eight
bytes and its first halfword remains at offset zero. Both reactions
decrement the unsigned halfword at +4 using signed actor +0xF8, as
seen in the 801AE724 view of 80053E8C. The second decrement on the
non-11 path and the 10,000-tick wait are retained. All six existing
stage_start entries rechecked exact.

```sh
make census
python3 tools/workbench.py check global 800507D0 80050CAC src/n64/resident/combat/launch_reactions.c --dir build/check-507D0
python3 tools/workbench.py check global 80052898 80052C74 src/n64/resident/combat/launch_reactions.c --dir build/check-52898
python3 tools/trial.py "$ROM" stage_start
python3 tools/trial.py "$ROM" launch_reactions
```
