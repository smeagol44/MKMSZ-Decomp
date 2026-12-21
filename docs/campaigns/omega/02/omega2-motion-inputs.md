# Omega II · Motion inputs and preserved registers

Static USA Rev. 0 evidence. The 98372be census assigns each entry
one closed interval with no shared bytes. Both are register-constrained
and use the empty GCC output form described in [Task 10](../../tasks/task10-wind.md).

## 80033914–80033BB4 · 672 bytes

The direct calls at 80006A6C, 8002A64C and 8002A678 set a0 to
1, 0 and 1 in their delay slots. Each of the two low-halfword cases
sets a distinct action and uses different arguments for 80033FC8.
The other controller is checked for null. The distance check uses
the difference of the two X words, reversed if negative. Preserve
the separate 0x200 override. The 0x8000 result and a subsequent
0x4000 from 80033BB4 gate the stream advance and 800341AC.

The entry loads its controller in a1 and actor in s0. The empty
constraint keeps these available when capturing the low half of
incoming v1. Both known choices overwrite it with the result of
80033FC8 at 80033B10. For any other low halfword the jump delay slot
at 8003394C masks the unchanged v1 and the comparison at 80033B1C
uses that value. No initial value is inferred for this path.
The final return and its delay slot end the range.

## 8003A694–8003A990 · 764 bytes

The reachable interval ends at 8003A960. The jump at 8003A958
returns to 8003A7F8. The adjacent 48-byte restore of the 0xD8-byte
frame has one final return, no references or overlaps under the tail
checks in tools/workpkg.py.

Each parent takes triples of pointers from the table supplied in
its controller +0x6F4. A zero first pointer terminates the table.
The three lists go into +0x700, +0x704 and +0x708 before cloning.
Read each as signed big-endian halfwords until -1. The initial ROM
tables give these bounds per child.

| Bank and clone call | Parent table | Triples | Max regions | Max floors | Max walls |
|---|---|---:|---:|---:|---:|
| Fire 802EDD54 | Fire 802F1738 | 3 | 2 | 1 | 1 |
| Fire 802EDD54 | resident 800A43EC | 1 | 1 | 0 | 1 |
| Fire 802EE284 | Fire 802F1768 | 1 | 1 | 0 | 1 |
| Water 802F0B04 | Water 802F2C10 | 6 | 2 | 0 | 1 |

See fire_omega_802ece30.c and segment_wp_80065428.c for the Fire
setup. Water supplies its table at 802ED4C0. Each list fits the
observed space between the local copy areas at sp+0x10, sp+0x40,
sp+0xA0 and the first saved register at sp+0xB0. These capacities
record the space available, without inferring the original dimensions.

The child copies positions from the 0xB8-, 0x3C- and 0x48-byte
records. Every two ticks it applies the three offsets to these
initial positions. At 8003A810, the first unsigned Y difference
subtracts the incoming s0, which survives the three copy loops.
The context at controller +8 restores s0 from controller +0x18,
a word left untouched by clone setup. Its first value is unknown.
The delay slot at 8003A818 then saves the new Y even for an empty
region list. Later iterations use that saved value. Only the floor
loop stores the difference at +0xB4 and sets mask 0x77 at +0x94.
There is no assumption here that the parents' clone results can
be dereferenced after allocation failure.

```sh
make census
python3 tools/trial.py baserom.z64 reaction_choice
python3 tools/trial.py baserom.z64 geometry_motion
```
