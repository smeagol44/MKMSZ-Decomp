# Water selector 6 setup · held, zero coverage credit

GCC 2.7.2 -O2 reproduces the 712 bytes in the Water bank at
802ECE30–802ED0F8, with no register pins. The 8f14f4a census has one
closed, unshared extent at the text start, ending after the return delay
slot. [8000F7D0](../../src/stage_start.c) loads A1 on fresh entry and
calls through 8000FE08 only for selector 6. No argument register or
return value is consumed. [80071B20](../../src/character_spawn.c)
interprets the copied +6E0 value as a texture selector. The region stride
is 0x48 as in [800380EC](../../src/segment_wp_800380ec.c). The indexed
load through region +4 and the sound-message address use o32 word views.

**Blocking contract.** 802ECF70 allocates class 0x71, then 802ECF88 stores
a halfword through that result at +6D0 before testing any condition.
[Task 13](../../docs/task13.md) establishes the allocator can return null.
Other clones in this function have no result dereference. A successful
first clone on every supported entry path remains to be proven.

## Partial capacity argument

- [80016080](../../src/stage_dispatch.c) removes all other linked
  controllers. It can launch 80016768 before launching 8000F7D0. The
  latter starts with [80016D1C](../../src/stage_view_init.c), setting
  scheduler mode 0 and input mode 6. For an unchanged selector 6 the
  selector-zero movie path is skipped. The only explicit wait before
  setup is 0x40 after launching [8000D940](../../src/stage_loading_panel.c).
  This loading panel spawns no further processes.
- 80016768 may launch 80035578, which sets input mode 1A. Its no-lives
  path removes the Water loader. Its other path can add a fade and
  a new dispatch. A new dispatch clears the previous list again.
- [8002ECF4](../../src/segment_wp_8002ecf4.c) advances the player stream
  before cloning the player. File 87 starts with offset 0x2EC whose word
  is 0x36C08. This bypasses the indirect command at 80030700 for stream
  (0, 0). The other clone at 8000FDDC launches 8005BFB0. Neither child
  runs between those calls and setup on the ordinary cooperative path.
- The main loop can also clone input processes at 8001318C before
  dispatch. The [queue](../../src/segment_wp_80015d90.c) has 16 slots.
  For normal waits these children run ahead of the loader. In the
  bounded checks all 43 distinct non-null table callbacks reached
  self-removal without spawning or waiting in either tested mode.

The callback result alone cannot bound live slots across dispatches.
With a synthetic 0x8001 accumulated retraces the actual signed-halfword
update at 80028664 leaves a fresh wait of 1 positive (32767) while a
wait of 64 becomes negative (−32706). This tests arithmetic only. It
does **not** establish a reachable stall or pool exhaustion. A complete
bound must account for the retrace interval, pending callbacks and list
ownership across transitions, including isolation and rejoin.

## Reproduce from the repository root

Use the research dependencies and the clean USA Rev. 0 ROM. The check
executes bounded stock instruction slices on synthetic memory, stops at
entry to self-removal or the signed wait branch and models no interrupts.

```sh
d=experiments/omega7-water
python3 tools/workbench.py check overlay_water 802ECE30 802ED0F8 \
    "$d/overlay_water_802ECE30.c" --ld "$d/links.ld"
PYTHONPATH=tools python3 "$d/check.py" "$ROM"
```
