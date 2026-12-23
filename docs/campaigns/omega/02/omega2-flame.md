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
| Fire | 802EFB68 | 802ED3AC | 802F028C | 802EFB94 | 802F02A8 | 1,856 |
| Fire | 802F02A8 | 802ED3BC | 802F08AC | 802F02DC | 802F08CC | 1,572 |

## Wind contact

Wind's regular setup in wind_stage_events.c launches this before the region
process 802EDF30. It checks trigger 27 at offset 0x654 in the
106-record geometry loaded on that route (see [Wind geometry](../01/omega-wind-event.md)).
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
0x80-byte particle records are shared with [802F08CC](../01/omega-fire-effects.md).
Keep the increments before the tests, the second trigger's selection
between the two records and the ten-tick waits before sounding.

The selector is cleared before 800649F8 and 80080A88. These are WESS
calls, with no controller yield or selector write before the first
idle pass initializes the continuation. The setup uses mask 0x100
and byte 11. Each newly playing sequence calls 80064EC8 before
80080D40. The mask 11 and selected bytes in the 20-byte message
at sp+0x18 follow [Task 13](../../tasks/task13.md). The distance narrows to a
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
tools, following [the build instructions](../../../../README.md#build).

```sh
make census
for unit in wind_contact wind_stage_events fire_sequence fire_setup segment_wp_800627b0
do
    python3 tools/trial.py baserom.z64 "$unit"
done
```

## Fire contact pair

The class 0x24 and 0x25 clones share the center trigger from the middle
column at 802F16E4 and three independent mask bits from 802F18C2.
The first process checks the player. The second skips a missing type 2
controller. As with Water 802F26EC, it takes the actor from an existing
controller, with no intervening clone. The predicate checks overlap
inclusively and then health. The center waits and reactions differ.
The two damage halfwords at sp+0x3C and sp+0x3E stay live through the
entire loop. [8002E1FC](../../../../src/n64/resident/combat/opponent_queries.c) mutates its
input. The separate volatile coordinate words reproduce the original
stores and reloads. The word between the two boxes and damage is
unused. No original variable names or types are inferred.

Both bodies are **register-constrained**. The [scheduler](../../../../src/n64/resident/mixed/controller.c)
switches via the context at controller +8. [Context resume](../../../../asm/context.s)
loads s0 and s1 at context +0x10 and +0x14. Clone initialization
does not set those words (controller +0x18 and +0x1C), so their first
values are unknown. On waits the context switch saves and restores them.
The empty output constraint from [Task 10](../../tasks/task10-wind.md) captures
the incoming word. The paired input keeps its updated value live at the
loop boundary. Neither emits code. The linked prologues preserve the
incoming word. The type 2 lookup at 80028510–80028564 does not touch s1.

| Entry | Counter | All increments in execution order | Other binding |
|---|---|---|---|
| 802EFB68 | s0 | 802EFEE4, 802F0058, 802F01CC | s1 = 0x8000 |
| 802F02A8 | s1 | 802F05D4, 802F0700, 802F082C | s2 = 4 |

Any of the three increments can be first. All use unsigned wrap and
test the low three bits after increment. No assumed initial phase.
The tail scan flagged 8006FFD8 and 8007009C for 802F0288, and 800700A0
and 800700F0 for 802F08B8. At 8006FFD4, 80070098 and 800700E8 the
putative high half is overwritten by a load from 802ECD70. The adds
are offsets 0x288 and 0x8B8 within the loaded block used by the copies.
None materializes a Fire code address.

```sh
python3 tools/trial.py baserom.z64 fire_contact
python3 tools/units.py
```
