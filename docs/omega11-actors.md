# Omega XI · Actor ownership and controller classes

## The missing third occupant

Global [80063080–80063388](../src/moving_slots.c) adds 776 matching
bytes. The name describes the operation. Neither the static scan nor the
paired builds establish a live launch in the original game.

[Omega VII](omega7-loops.md) identified the independent PS1 boundary at
SLUS-00476 800814FC–800817E0. Both versions read the index from a
controller (+714 on N64 and +414 on PS1), set a global, poll at 30 ticks
and test bits 0x8000 on the controller and 0x2000 on a 184-byte record.
PS1 8008163C conditionally selects s4 and 80081654 loads its actor at
+3E0 before two removals. N64 800631CC and 800631FC use +6E0. Both
have two clone paths with a 60-tick wait. N64 jumps back at 80063358.
The ten detached epilogue words match the 0x30 frame, including its
single return. No other owner intersected the body in the intake census.
The reference scan excludes this body's own words and finds no external
transfer, address construction or pointer to the interval.

### Why this can match with the incoming register intact

The removal path needs **three concurrent classes**, 2, 3 and 4,
as seen from the polling process. [The audit](../tools/trace_moving_slots.py)
traces a0 backwards through direct predecessors, including branch delays.
Of 732 direct clone calls in mapped code, 719 have immediate classes,
none 4 or 0x73. The allocator reference scan agrees on the count.
The other 13 sites have the following bounds.

| Scope and call | Class source |
|---|---|
| Global 8000B970 | [Kind 29 companion](../src/segment_wp_8000b8a0.c) tries 2 and 3 |
| Global 8001318C | [Frame actions](../src/frame_loop.c) with nonzero entries in the 64-row table use 0x300 or 0x301 |
| Global 800367E8 and 80065B7C, Water 802ED3D4, Bridge 802ED2E0, Wind 802ED248, Fire 802ED114 | Table C index plus 0x180. At most eight records per stock [geometry file](../tools/trace_rope_contact.py) |
| Global 80071AD4 | [Spawn limit](omega10-scene.md) starts at two and the four observed writes choose one or two. 0x71 and 0x72 become 2 and 3 at 80071B68 |
| Global 80063288, 80063348, 800634D8, Earth 802F3FD0 | All four install [8002F264](../src/actor_spawn.c). Only 80063348 and [Earth](../src/earth_slots.c) can choose 4 |

The other observed halfword stores at +6D8 temporarily select 1 or 2
and restore the old class during player construction, or write 0x15,
0x12 or 0x57. The latter includes Fortress 802ED76C in its own bank.
[General fighter normalization](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
allows 0x73 to become class 4. The launch limit is the key distinction.

A successful class-4 request inserts a numeric actor word 0x23 immediately
after the current controller. Earth exits immediately and resumes the
predecessor scan. This poll waits 60 immediately. Both leave the new
child next. During normal dispatch its one-tick wait expires on that
pass. The [child](../src/actor_spawn.c) saves the stream and calls
[exit](../src/controller.c) at 8002F28C, before actor construction or a
wait. Exit transfers to the scheduler or spins if unlinked. No other
process can observe this placeholder at a later poll under that order.
A failed request adds nothing. Thus the identified launch paths cannot
supply a persistent third occupant, even if a caller of the poll turns up.

This argument assumes ordinary normal-mode dispatch, a valid Table C
index and intact engine state. It excludes unknown computed entry paths,
corruption, arbitrary class injection and a stall long enough to wrap the
signed wait. The probe uses real context transfers with interrupt wrappers
stubbed. With synthetic extra ticks 32768 the child still exits. At 32769
its wait becomes 32767. A new persistent class-4 producer would reopen the
analysis.

### What the withheld path actually does

A synthetic persistent third class permits removal. With no inhibit flag,
the greatest positive signed horizontal magnitude wins, with an earlier
class winning ties. Zero and the wrapped magnitude of 0x80000000 cannot
replace a zero maximum. In that case the stock code consumes s4 unchanged.
The empty constraint captures that register and the loop retains the last
selection. A separate barrier preserves coordinate reloads after selection.
For such injected cases the comparison requires live actors and the s4
fallback needs readable controller storage. No validity is assumed for an
arbitrary saved register. The probe varies the seed and checks both free
lists, including immediate reuse of the controller followed by child exit.

Word 801AE450 suppresses the 0x502 distance test in
[actor culling](../src/actor_culling.c). The view checks still run.
The [adjacent poll](../src/slot_probe.c) clears this word and tests only
class 2. Neither poll guarantees that an actor appears.

```sh
python3 tools/trace_moving_slots.py "$ROM"
python3 tools/loop_contracts.py "$ROM"
python3 tools/trial.py "$ROM" moving_slots actor_spawn slot_probe earth_slots controller actor_culling character_spawn segment_wp_800719f0
```
