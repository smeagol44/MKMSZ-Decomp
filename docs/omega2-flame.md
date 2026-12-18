# Omega II · Fire and Wind processes

USA Rev. 0 static evidence. Ranges are half open. The pre-promotion
census on 98372be gives each of these clones one closed, unshared range.
Each final jump precedes the end of that range by eight bytes. The
adjacent detached return restores the entry's frame up to the following
established entry. I checked the tail opcodes, return position, back
edge, references and absence of overlap with other extents using the
helpers in tools/workpkg.py. Cross-bank and stale-register hits in the
reference scan are addressed individually below.

| Bank | Entry | Clone call | Reachable end | Back edge target | Full end | Bytes |
|---|---|---|---|---|---|---:|
| Wind | 802EDDF8 | 802ED2F0 | 802EDF10 | 802EDE20 | 802EDF30 | 312 |
| Fire | 802ED448 | 802ED14C | 802EDA30 | 802ED4CC | 802EDA64 | 1,564 |

## Wind contact

Wind's regular setup in wind_c.c launches this before the region
process 802EDF30. It checks trigger 27 at offset 0x654 in the
106-record geometry loaded on that route (see [Wind geometry](omega-wind-event.md)).
The player takes precedence over types 2–4. The first other contact
ends the search even when the latch and action test cancels its result.
Preserve the unsigned load of the latch and signed load of 802F60A0.

The reference scan reports 8000E570 building 802EDF2C, the delay slot of
the Wind return. This is in 8000E0E0, whose fresh path loads file A0
(Temple) and whose clone at 8000E578 targets the already matched Temple
802EDF2C. See stage_start.c and temple_segment.c. The Temple path
installs 802EDDAC after the wait. Wind uses file A2 and has its own
loader 8000F004. No additional reference was found.

## Fire sequence

The class 0x23 clone at 802ED14C is separate from the later class
0x23 clone at 802ED39C. The scanner clears 802F18C4 and case 3 of
802EE6CC sets it and the four following signed halfwords. This process
uses only the first three indices. Its three scripts at 802F17B0,
802F17C4 and 802F17F8 have respectively two, five and eight rows of
five signed halfwords ending with a zero continuation word. The two
0x80-byte particle records are shared with [802F08CC](omega-fire-effects.md).
Keep the increments before the tests, the second trigger's selection
between the two records and the ten-tick waits before sounding.

The selector is cleared before 800649F8 and 80080A88. These are WESS
calls, with no controller yield or selector write before the first
idle pass initializes the continuation. The setup uses mask 0x100
and byte 11. Each newly playing sequence calls 80064EC8 before
80080D40. The mask 11 and selected bytes in the 20-byte message
at sp+0x18 follow [Task 13](task13.md). The distance narrows to a
signed halfword before the shift and high clamp. The two update
paths preserve the same message, including the halfword at +8.
No first-send claim is made for the separate 802EEF98.

All twelve direct calls to 800627B0 in the census are in this bank.
Each sets sp+0x10 for a fifth integer, ignored by the callee. The
four here pass 9. The four in each of 802EFB68 and 802F02A8 pass 12
and three 4s. The five-argument definition still emits all 344 stock
bytes. The GCC debug profile for 802ED448 preserves the branch to
the two nops after the division result. Without it, the branch skips
both words. The old overlay linker alias is now supplied by the
manifest to avoid shadowing the function's own debug symbol.

Recheck the entries and changed or calling units with the pinned
tools, following [the build instructions](../README.md#build).

```sh
make census
for unit in wind_contact wind_c fire_sequence fire_omega_802ece30 segment_wp_800627b0
do
    python3 tools/trial.py baserom.z64 "$unit"
done
```
