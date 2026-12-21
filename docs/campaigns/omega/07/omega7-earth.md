# Omega VII · Stage processes

## Wind 802EDC70–802EDCEC · 124 bytes

[Wind setup](../01/omega-wind-encounter.md) passes the process address as a1
at 802EDA5C with class 0x50. The next-door 802EDCEC is a separate
process passed at 802EDA4C. The matched 802EDA98 ends at the entry.
The first 104 bytes form one closed loop without shared bytes or external
interior transfers. The final 20 bytes starting at 802EDCD8 are the
compiler epilogue after the back edge. They restore ra and s0 from
sp+0x14 and sp+0x10, undo this exact 0x18 frame and return. The full
function matches including that unreachable return, with no padding.

The void process reads no argument. The signed direction byte is set
to ±1 by the existing Wind event code. With a pending direction, the
process sets the flag before installing 802EDA98 on the player, then
waits twice for two ticks before clearing the direction. Both paths wait
two more ticks. The structured infinite loop lets GCC 2.7.2 -O2 hold
the constant one in s0 without a register constraint. A backward goto
changed the saved registers and timing of constant materialization.

```sh
python3 tools/trial.py "$ROM" wind_action_trigger wind_encounter wind_wp_802eda98 wind_wp_802edcec
```

## Fortress 802EF304–802EF564 · 608 bytes

[Initialization](../01/omega-fortress-init.md) on the file 9E path registers
this class 0x15 process at 802EF2AC. At 802EF24C it registers the next
entry, 802EF564, independently. The maintained predecessor ends at
802EF304. The first pair loads stage_awards before frame setup. Starting
at the old 802EF30C label would lose that input. The closed, unshared
564-byte loop body has no external interior transfer. Its compiler
epilogue at 802EF538 restores ra and s6 through s0 from the exact stack
slots saved on entry, then releases 0x38 bytes and returns. All 44 of
those bytes match. No jump table or padding is included.

This is a void process. It starts with the three bits at 3..5 of
stage_awards. Pending bits use shift counts 2, 1, 0. The last decrement
clears pending and there is no path that sets it again. The live-change
sentinel -2 never enters the C shift. The compiler schedules a hardware
shift into the 802EF358 branch delay slot even for the other path, where
its result is discarded. The loop compares the prior masked word to the
**unmasked** signed shift. The tied output in prior_awards keeps the word
copy at 802EF368. Every incoming value of state at the loop head has
already been masked with 7 at initialization or at 802EF524, or carried
unchanged over the no-change path. Its high bits are zero. Using a u16
cast instead produces an extra mask in place of the copy.

Cases 1 and 2 assign x and y. In case 4 the assembly does not rewrite
s4 and s3 before the six-word call at 802EF510. On first dispatch
[context resume](../../../../asm/context.s) loads s4 and s3 from controller
+0x28 and +0x24. The clone setup does not assign those slots. Later
dispatches can carry a prior pair through controller_wait. Empty GCC
outputs capture the two actual registers at case 4, including when
their initial values are unknown. The normal call convention preserves
them across [80035578](../02/omega2-continue.md) and 80035F38 if they return.
A native simulation would need explicit carried state. There is no
runtime reachability claim for the return paths. The two controller
clone results are ignored. The [8005EF5C hold](../../tasks/task11.md) remains
unchanged, and the caller never dereferences an allocation result.

```sh
python3 tools/trial.py "$ROM" fortress_init fortress_lifts fortress_awards
python3 tools/register_constraints.py
```

## Fire 802F0F58–802F10C8 · 368 bytes

In file 9D, matched setup at 802ECE30 launches 802EDCE0 at 802ED328
(class 0x1D). In that process, 802EDE94 and 802EDFB8 launch 802F0F58
(classes 0x2A and 0x2C). A third launch at 802EE148 constructs the
same a1 at 802EE10C/110 and sets class 0x2F at 802EE138. This chain
uses the Fire bank throughout. Matching the parent is unnecessary to
identify the callback. The entry follows fire_reset_pickups directly.
The single unshared body ends with a return and delay slot at the
Fire text limit (ROM 0xE5E18 exclusive).

This is a void process without register arguments. Before cloning,
the three paths store s3 (30 from 802EDDFC) at +0x6F4 at 802EDE2C,
802EDF50 and 802EE0D0. [Controller cloning](../../../../src/n64/resident/mixed/controller.c)
copies that count and the +0x6F8, +0x6FC and +0x700 words. The
+0x6F8 member uses the target's pointer-width spelling in the common
controller declaration. Here it is copied as a raw coordinate without
dereferencing it. With the observed count the post-decrement permits
31 waits. Only the original five trigger words, scale and 8009FBF0
are restored. +0x14 and +0x18 retain their final values and 800EEC1C
is cleared. This is static control-flow evidence. It makes no claim
about which launches succeed in play.

All units on this page use the existing overlay GCC profile.

```sh
python3 tools/trial.py "$ROM" fire_camera fire_omega_802ece30 stage_reset
```

## Earth 802F1ED8–802F1F00 · 40 bytes

[Task 8C](../../tasks/task8c-handoff.md) flagged an ambiguous resident address.
The matched [8006D694](../../../../src/n64/resident/world/stage_exits.c) now identifies its use.
In the stage 8 arm, case 1, 8006D8F0 computes 802F1EEC for a read,
mask and store of bridge_records[1].parameter. 8006D914 writes its x
at 802F1ED8. These are Bridge data, with base 802F1EA8, stride 0x30
and parameter at +0x14. Neither is a branch to Earth code.

Matched Earth [802F2038](../../../../src/n64/overlays/earth/earth_b.c) installs 802F2F94 as a
player action. Within that action, 802F358C/90 form a1 = 802F1ED8,
used at 802F3594 in install_action on the player controller. The clone
result store in the delay slot at 802F3598 remains unchecked and the
parent remains in assembly. The child takes no arguments and loops
on controller_wait(60). The 24-byte loop has a 16-byte detached
epilogue at 802F1EF0 with no static references (workpkg.tail_references).
It restores ra at sp+0x10 and undoes this function's 0x18-byte frame
before the next independent entry 802F1F00. The same PC in Water
already belongs to an unrelated 388-byte function.

```sh
python3 tools/trial.py "$ROM" earth_wait earth_b stage_exits water_palette
```

## Held · Fortress 802EFD2C–802EFD98 · 108 bytes

The [draft](../../../../experiments/omega7/fortress_trigger.c) matched in isolation.
Keep it outside production. The stream census below does not exclude
non-stream producers such as 800701D8, 80046F74 and 80047160. The gate
at 80056A8C tests only zero versus nonzero stage ID. The bank for every
possible nonzero-stage call is unresolved. Zero bytes credited.

[Task 8C](../../tasks/task8c-handoff.md) needed bank evidence for the resident
call. In the stock code at 80056AA4–80056AC8 the 0x12 or 0x1C test
reads actor +0x78. Controller +0x654 must be zero. The stage_id
word at 8009A910 selects Temple 802ECE5C when zero, otherwise
the jal at 80056AF8 targets 802EFD2C.

The [Randomizer enemy catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
identifies the two singleton records. To reproduce, walk the ten stock
stream pointers published in stage_start.c, fortress_start.c and
bridge_setup.c. [80071500](../../../../src/n64/resident/actors/enemy_commands.c) decodes the kind.
[800719F0](../../../../src/n64/resident/unclassified/8007/segment_wp_800719f0.c) puts it in args[0] for
[80071B20](../../../../src/n64/resident/actors/character_spawn.c). The [actor constructor](../../../../src/n64/resident/actors/actor_spawn.c)
writes that kind at +0x78. Only Temple (ROM B3A94, kind 0x12) and
Fortress (B4014, kind 0x1C) have either kind in these streams. Both
use opcode 6. [Fortress setup](../../../../src/n64/resident/unclassified/8001/fortress_start.c) selects
800B33A8 with stage selector below 8. Fortress has stage ID 9.
These facts identify the stream producer only. Other paths to the
resident call still need bank evidence.

In every other bank this PC is interior to a different census body.
In Fortress it follows the verified 802EF564 epilogue. The leaf takes
no arguments and the caller ignores v0. It ends at the delay-slot
store at 802EFD94, before the unclaimed 802EFD98 range. The four
stores use the [Fortress trigger](../../../../src/n64/include/fortress_lifts.h) at index
23 (23 × 0x3C = 0x564). As in the paired Temple routine, assigning
v1 to the base preserves it across the signed shift and X adjustment.
A plain pointer swaps registers. This constraint carries no incoming
state. The reserved resident caller remains unchanged.

```sh
PYTHONPATH=tools ROM="$ROM" python3 - <<'PY'
import os, struct
from layout import read_rom
rom = read_rom(os.environ['ROM'])
words = {0:7, 1:7, 2:2, 3:2, 4:2, 6:8, 7:2, 8:1, 9:7}
for base in (0xB2D40, 0xB2EB8, 0xB30E4, 0xB2F9C, 0xB361C, 0xB3890,
             0xB3A54, 0xB3A7C, 0xB33A8, 0xB3C88):
    p = base + 0xC00
    while True:
        op = struct.unpack_from('>I', rom, p)[0]
        if op == 0xFFFF:
            break
        if op in (0, 1, 6, 9):
            kind = struct.unpack_from('>I', rom, p + (20 if op == 6 else 16))[0]
            if kind in (0x12, 0x1C):
                print(hex(base), hex(p), hex(kind))
        p += 4 * words[op]
PY
python3 tools/trial.py "$ROM" temple_wp_802ece5c fortress_lifts fortress_start
python3 tools/register_constraints.py
```
