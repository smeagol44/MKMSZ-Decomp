# Task 10 · Wind 802F2DA8

The [Wind source](../../../src/n64/overlays/wind/wind_stage_events.c) now matches 2,148 bytes at 802F2DA8–802F360C (exclusive end). The clean comparison on this branch adds one function to ba213c5, from 1,607 to 1,608 and from 332,832 to 334,980 of 811,908 mapped CPU bytes. The README splits out the 11 functions with explicit register bindings, including this one. The previous table undercounted such functions by 692 bytes.

## Independent extent

* The resident restart in [func_80056D50](../../../src/n64/resident/combat/defeat_reactions.c) takes selector 8 to 802F2DA8. The address is formed at 80056ED4–D8, saved at 80056EE4 and installed in the delay slot of the restart at 80056EF0. The restart alone does not distinguish banks.
* Only Earth and Wind contain mapped CPU code at that address. In Earth it lies in the middle of the independently matched 802F2038–802F2F94. In Wind the preceding matched record callback ends at 802F2DA8. The new entry opens a 0x60-byte frame. Its calls at 802F324C and 802F35C0 target the Wind routine 802F3698, also called by matched Wind 802F4E2C. At 802F33A4 it hands the allocator the Wind entry 802ED5E8. This establishes the scoped code boundary without asserting that a particular gameplay route reaches it.
* The loop backedge at 802F35D0 leaves 2,096 bytes of reachable flow. The following 52 bytes restore the same ten saved registers at the same slots and undo the 0x60-byte frame. The next independently called and matched function starts at 802F360C. The census therefore moves 2,096 bytes out of weak flow and adds 52 matching bytes outside flow.
* The first counter test at 802F3120 uses s7 before assignment. A GCC output constraint captures that incoming register without emitting instructions. Its initial value is unknown.

## Scheduling

The six-edit [trial](../../../experiments/task8b/overlay_wind_802F2DA8.c) misplaced two flag stores. Restoring both to immediately follow their respective z stores gave 22 edits. Duplicating only the first y store into both arms gave four edits. Duplicating both y and z gave zero. Including the next flag store gave 18 edits. The shared suffix in the generated code can originate in two source branches. The matching source reuses Wind's 0x80-byte records and 0x48-byte region view.

The new diagnostic mode reproduces the match from the unchanged six-edit trial in seven compiler checks including the baseline. It tests shared prefixes of a straight-line assignment window following a braced if/else. It also groups delayed constant stores with earlier stores to the same record. The latter can change memory order. Review before using any trial. The final source uses the established record bases, region type and register input described above.

```sh
python3 tools/order_search.py overlay_wind 802F2DA8 802F360C \
    experiments/task8b/overlay_wind_802F2DA8.c \
    --ld experiments/task8b/overlay_wind_802F2DA8.ld \
    --first '    field_802F62B0.field44' --last '    controller_clone_alloc(0x103' \
    --join-prefix 3
python3 tools/workbench.py check overlay_wind 802F2DA8 802F360C src/n64/overlays/wind/wind_stage_events.c
```
