# Omega IX · How the stages dispatch scene triggers

The scope is USA Rev. 0. All names are descriptive. The [ledger](../../../../config/semantics/stages.tsv) records limits per entry and the [contracts](../../../../config/contracts/stages.tsv) identify checked field offsets and calling conventions. The evidence here is static. A geometry record and a callback prove a possible route. They do not show that a player took it.

## What a stage installs

The stage loaders in [stage_start.c](../../../../src/n64/resident/world/stage_start.c) and [fortress_start.c](../../../../src/n64/resident/unclassified/8001/fortress_start.c) select the overlay and geometry. The [parser](../../../../src/n64/resident/render/scene_parser.c) reads tables of 60, 184, 184 and 60-byte records in order. The fourth table supplies the scene pointer at 801114F4 and count at 802E8228. The first also has stride 60 and supplies 802E729C. Its collision boxes have a common coordinate prefix. Keep the two tables distinct.

Run `make census` and compare `build/process_entries.tsv` by scope and clone site. The listed sites belong to the indicated setup functions. They establish the scanner as a process independent of the pickup manager. Counts below refer to the main geometry before runtime updates. The four smaller geometry packages 41, 6F, 7A and 86 contain 5, 2, 2 and 5 table D records. No extrapolation of the main-stage triggers to those routes is intended.

| Stage | Bank | Geometry | Count | Setup | Clone site | Scanner |
|---|---|---|---:|---|---|---|
| Temple | A0 | 65 | 33 | 802EE650 | 802EE900 | 802EF084 |
| Wind | A2 | 7F | 106 | 802ECE30 | 802ED500 | 802EE4D4 |
| Water | A1 | 74 | 97 | 802ED0F8 | 802ED43C | 802ED7A8 |
| Earth | 9C | 35 | 25 | 802EFBE4 | 802EFDD8 | 802F0018 |
| Prison | 9F | 4E | 24 | 802EDBAC | 802EDEC0 | 802F1E44 |
| Fire | 9D | 3A | 102 | 802ECE30 | 802ED35C | 802EE34C |
| Bridge | 9B | 2C | 35 | 802ECE78 | 802ED318 | 802ED5EC |
| Fortress | 9E | 48 | 21 | 802EEF50 | 802EF28C | 802F0978 |

Fortress also requests the scanner at 802EEEBC from 802EEDD0. The ordinary setup launches lifts, encounters and the award watcher. Water setup clones the splash child twice with different controller arguments, as detailed in the [Water report](../01/omega-water.md). The requests made by setup code do not prove successful allocation.

## Position and dispatch

The [canonical geometry layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md) agrees with the scene parser and the scanner loads. Two details in the [function registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md) need qualification for Wind. The count is 802E8228 in the matched code and linker symbols. The registry's 802F8228 differs by 0x10000. Wind 802EE4D4 performs the iteration. It calls 802EE9FC with **one** trigger, as the [Wind evidence](../01/omega-wind-event.md) also documents.

The [shared view](../../../../src/n64/include/scene_trigger.h) names the depth word because Fire and Wind compare it with actor Z shifted right by eight. The Wind sources and two Fire effect processes copy it into their Z coordinate. Normal player containment includes both X edges and both Y edges, from Y minus height through Y. Temple additionally tests other controllers at trigger 22 with strict inequalities. Temple's two special overlap tests use the player's bottom shifted right by eight minus 0xD8. Its fixed record 13 variant is called at 802EE03C. The indexed version receives 6 and 1 from 802EF890. The Prison version uses unadjusted player Y and returns 0 or 1 to 802F1AD0 and 802F1C6C.

The four scanners below use flags masked with 0xC000. Read their calls in `build/flow.tsv` within the named bank. Route zero calls a distinct empty target for a nonzero flag word. Route 0x4000 makes no call. Route 0x8000 dispatches a local event and 0xC000 updates window or view state. Both dispatchers extract bits 4 through 11. Stage-specific subtype meanings differ.

| Stage | Empty call | Event call | Window call | Depth test |
|---|---|---|---|---|
| Bridge | 802ED7B4 | 802ED7C4 | 802ED7D4 | XY only |
| Water | 802EDB54 | 802EDB64 | 802EDB74 | XY only |
| Fire | 802EE5E0 | 802EE5F0 | 802EE600 | Half the smaller dimension, except low 12 bits equal to 0x50 |
| Wind | 802EE94C | 802EE95C | 802EE96C | Half the smaller dimension |

Fire uses the larger dimension in nine main-geometry records. Water prepares three 0x8030 records before entering its recurring scan. Temple has a separate flag-priority chain. Do not infer one global event enum.

The window at 80111E08 has independent horizontal and vertical bounds and modes. See the default copies in [Bridge](../../../../src/n64/overlays/bridge/bridge_scan.c), one-sided updates in [Wind](../../../../src/n64/overlays/wind/wind_trigger.c), and temporary two-axis pin and restore in [Temple](../../../../src/n64/overlays/temple/temple_trigger_move.c). Positions at +3C and +40 also appear as 80111E44 and 80111E48. The view through these words is a checked prefix, not proof of the original struct size. Water subtype 15 uses X mode 2. The Fire camera child restores the old X bounds and both modes but leaves the Y bounds alone.

## Table callbacks

The [three table scanners](../../../../src/n64/multi_scope/stage_triggers.c) ignore zero flags and flags with bit 15 set. A set bit 4 chooses slot 0. Otherwise the first set bit from bit 5 up chooses the slot. Preserve the original precondition that a qualifying bit and table entry exist. In the initial four packages inspected below every eligible record selects a defined slot. This says nothing about arbitrary runtime mutations.

| Bank | Table | Indirect call | Slots selected by initial flags |
|---|---|---|---|
| Earth | 802F5DA8 | 802F01DC | 0, 1, 2, 3, 4, 5, 7, 8, 9 |
| Prison | 802F26A8 | 802F2010 | 0, 2, 3, 5, 6, 7 |
| Fortress | 802F174C | 802F0B64 | 0, 2, 3 in 48 and 2, 3 in 6F |

Each call copies the loop index from s0 to a0 in its delay slot. The caller consumes no result. This fixes the maintained callback type for slot 5 at 8003B004 and Earth slots 7 through 9 to `void(int)`, even though those four targets ignore the index. The full-image aligned pointer scan found the three slot-5 references and one reference each for Earth slots 7 through 9. No direct JAL to any of these four was found. See also the [earlier table evidence](../../tasks/task8c-handoff.md).

Slot 0 pins both X bounds at the selected trigger's center. Slots 2 and 3 update the lower and upper bound respectively. Earth slot 4 locks Y relative to a floor record. Slot 5 advances Earth selector 6 or delegates to the Prison handler. Prison slot 6 sets the maximum Y and handles the threshold crossing. Its slot 7 starts the [zoom process](../02/omega2-prison.md) for records 20–23. The child reads an index and target scale from inherited words. Its blend saturates at 255/256.

Earth records 22, 23 and 24 select slots 7, 8 and 9. Each replaces the halfword at 800C2406 with 1, 2 or 4. The scanner clears that mask every pass. The [item handlers](../../../../src/n64/resident/inventory/status_callbacks.c) test these bits for inventory IDs 17, 18 and 19 before setting the same bits at 802C0D54. The [pickup callback](../../../../src/n64/multi_scope/awards.c) instead requests insertion at index plus 17. This separates eligibility, use and collection. The Earth names follow the [pickup catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Pickups-and-Item-Randomization.md).

## Other recovered behaviors

* The [fall action](../01/omega-fall.md) takes its mode from controller +714. The four [stage gates](../../../../src/n64/include/stage_fall.h) use the same short-gap test with different counter thresholds and timestamp widths. Earth additionally disables records 13 and 7. For mode −1 the action skips the width clamp and changes effects. The child adds the full width to the left edge, which can differ by one from the scanner's symmetric half-width test. Static flags in the Prison and Fortress packages do not select the fall slot.
* The registry identifies the Earth monk flight tick at 802ED7A4. The health restore, actor-bound checks and requests to 802ED364 are visible in the [N64 match](../../../../src/n64/overlays/earth/earth_wp_802ed7a4.c). The [PS1 comparison](../../../../ps1/task3/README.md) independently supports six bound-getter calls. It does not establish the full behavior of the child. Earth 802F05F4 still writes the rope companion's flags without a null guard. The registry documents the missing-companion fault on that route.
* In Temple 802EE1BC, directly assigning the two active fields at records 22 and 27 shortened the output from 1,172 to 1,168 bytes in a GCC trial. Byte addressing with the known stride and +14 hex retains stock scheduling. The three resident X callbacks must load the coordinate before setting the mode to reproduce the stock register order. The unsigned left shift preserves the low 32 bits for negative coordinates.

## Recheck the private data

Run from the repository root with the stock image path in `ROM`. This reads geometry in memory and checks only the derived facts.

```sh
PYTHONPATH=tools python3 - <<'PY'
from layout import rows, read_rom
from packages import decode
import os
import struct

rom = read_rom(os.environ["ROM"])
files = {int(r["id"], 16): (int(r["start"], 16), int(r["end"], 16))
         for r in rows("config/files.tsv")}

def word(data, pos):
    return struct.unpack_from(">I", data, pos)[0]

def records(file_id):
    start, end = files[file_id]
    data = decode(rom[start:end])[0]
    assert word(data, 0) == 0x112233
    p = 4
    for stride in (60, 184, 184, 60):
        count = word(data, p)
        base = p + 4
        p = base + count * stride
        assert p <= len(data)
    return [word(data, base + 60*i + 24) for i in range(count)]

ids = (0x65, 0x7F, 0x74, 0x35, 0x4E, 0x3A, 0x2C, 0x48, 0x41, 0x6F, 0x7A, 0x86)
flags = {i: records(i) for i in ids}
assert [len(flags[i]) for i in ids] == [33,106,97,25,24,102,35,21,5,2,2,5]
assert sum(f & 0xFFF == 0x50 for f in flags[0x3A]) == 9
assert sum(f & 0xFFFF == 0x8030 for f in flags[0x74]) == 3

for geom, bank, table, call, expected in (
    (0x35, 0x9C, 0x802F5DA8, 0x802F01DC, {0,1,2,3,4,5,7,8,9}),
    (0x4E, 0x9F, 0x802F26A8, 0x802F2010, {0,2,3,5,6,7}),
    (0x48, 0x9E, 0x802F174C, 0x802F0B64, {0,2,3}),
    (0x6F, 0x9E, 0x802F174C, 0x802F0B64, {2,3}),
):
    bias = files[bank][0] - 0x802ECE30
    assert word(rom, bias + call) == 0x0040F809
    assert word(rom, bias + call + 4) == 0x02002021
    assert word(rom, bias + table + 5*4) == 0x8003B004
    slots = {}
    for index, f in enumerate(flags[geom]):
        if not f or f & 0x8000:
            continue
        bits = f >> 4
        assert bits
        slot = (bits & -bits).bit_length() - 1
        slots[index] = slot
    assert set(slots.values()) == expected
    if geom == 0x35:
        assert [slots[i] for i in (22, 23, 24)] == [7, 8, 9]
        targets = (0x802EFFDC, 0x802EFFF0, 0x802F0004)
        assert tuple(word(rom, bias + table + 4*i) for i in (7,8,9)) == targets
    if geom == 0x4E:
        assert [i for i, k in slots.items() if k == 7] == [20,21,22,23]
        assert word(rom, bias + table + 7*4) == 0x802F1D58
assert [word(rom, 0xA6E68 + 4*i) for i in (17,18,19)] == [0x800720F0,0x8007213C,0x80072188]
PY
```

The resident imports at 802EE34C and 802ED6FC keep their address labels.
The Fire and Fortress bank definitions have descriptive names. The raw
addresses alone do not identify a loaded bank at every resident call.
