# Omega · Wind trigger dispatch

Wind 802EE9FC–802EF774 adds 3,448 matching text bytes. The census at
b2a03e3 finds a single closed interval with no shared bytes. The direct
call at Wind 802EE95C in the maintained scanner 802EE4D4 passes the
selected 0x3C-byte scene trigger in a0 for flag class 0x8000. The scanner
performs the player bounds tests. The callee dispatches bits 4–11 at
802EEA34. The linker check independently compares all 69 ordered slots
at Wind 802F66C0, with 31 distinct targets including the common exit.
The switch data contributes no text bytes.

## Static inputs and bounds

The Wind path in stage_start.c loads file 0x7F or, for selector 9,
file 0x86 as the second input to 80002588. At 80002C68–80002D28 the
geometry parser checks magic 0x00112233 and reads four counted tables
with strides 0x3C, 0xB8, 0xB8 and 0x3C. The first table is published
at 802E729C. The fourth is published at 801114F4 with the count at
**802E8228**. The signed displacement at 80002D28 subtracts 0x7DD8
from 802F0000. This resolves the conflicting 802F8228 spelling in
the Wind registry.

| Geometry file | First wall record | Wall count | First trigger | Trigger count |
| --- | --- | ---: | --- | ---: |
| 0x7F | +0x08 | 58 | +0x4394 | 106 |
| 0x86 | +0x08 | 0 | +0xCC | 5 |

In 0x7F the following are zero-based source rows. They establish the
initial data, without claiming that every branch is reached at runtime.

* Rows 59 and 61 use case 21. They target triggers 52 and 60 and
  store to the last wall record at 57 × 0x3C + 0x14 = 0xD70.
* Cases 22 and 23 divide by the width in rows 64–69. The initial
  divisors are 2056, 1708, 2030, 2036, 2166 and 4390. Keep the
  two signed divisions in case 22, including the reload after the
  first sound-byte store.
* Rows 76, 77, 95 and 96 select case 24 with parameters 2, 4, 6
  and 7. The latter three are gated by award bit 0, Wind 802F60A0
  and all three award bits respectively. Row 105 selects case 29
  for state 8. Row 24 selects case 2 for state 9. The original
  conditional and unconditional transitions remain distinct.
* Row 6 uses case 7 and updates trigger 37. The 66 positive halfwords
  at Wind 802F5FEC terminate with -1. The smaller file 0x86 has only
  cases 64 through 68.

Case 4 hands its two arguments to the platform process described in
[the platform notes](omega-wind-platform.md). All clone calls in this
dispatcher ignore the allocator result. Case 13 evaluates both action
tests and retains the fallback phase. Cases 67 and 68 preserve signed
distance scaling and the paired velocity writes at +0x14 and +0x58.

The 20-byte setup view passed to 80080A88 initializes the mask 0x100
and byte 11 as required by the [setup consumer](../../tasks/task13.md). The updates
through 80080D40 use three distinct 20-byte ranges beginning at Wind
802F6990, 802F69A8 and 802F69C8. All three lie inside the Wind clear
at 802F6860–802F6A20 on a fresh load. Reentry can preserve prior data.
Only byte 4 changes here. No new initialization, mask or first-send
assumption was added.

## Compiler notes

Scoring disassembly separately for each ordered jump target made
register differences visible even when a preceding arm changed length.
The working integer is reused across motion and sound arms. Keeping
multiply and shifts separate in the last two arms restores GCC's
individual player pointer reloads. Using the record value for the
accepted selector assignments preserves each conditional store.
A single-word member view retains the signed int declaration for
80111E24 and orders its store before the otherwise unused angle stores
in case 2. No original C layout beyond that word is implied.

```sh
make census
python3 tools/workbench.py check overlay_wind 802EE9FC 802EF774 src/n64/overlays/wind/wind_event.c
PYTHONPATH=tools python3 - <<'PY'
import struct
from packages import decode
from workbench import ROM_ENV, goal, read_rom

rom = read_rom(ROM_ENV)
for file_id in (0x7F, 0x86):
    start, end, flag = struct.unpack_from('>3I', rom, 0xA5010 + 12 * file_id)
    assert flag == 1
    data = decode(rom[start:end])[0]
    assert struct.unpack_from('>I', data)[0] == 0x112233
    cursor = 4
    for stride in (0x3C, 0xB8, 0xB8, 0x3C):
        count, = struct.unpack_from('>I', data, cursor)
        first = cursor + 4
        cursor = first + count * stride
        assert cursor <= len(data)
        print(hex(file_id), hex(first), count, hex(stride))
    for i in range(count):
        row = struct.unpack_from('>15i', data, first + i * 0x3C)
        if row[6] & 0xC000 == 0x8000:
            print(i, (row[6] >> 4) & 255, row[3], row[7], row[11])
indices = goal(rom, 'overlay_wind', 0x802F5FEC, 0x802F6072)
values = struct.unpack('>67h', indices)
assert all(i > 0 for i in values[:-1]) and values[-1] == -1
PY
```
