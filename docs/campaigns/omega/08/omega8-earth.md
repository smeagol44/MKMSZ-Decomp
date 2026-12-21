# Earth encounter restart at 8006A594

The global frame from 8006A594 through 8006A798 (exclusive) is 516 bytes.
The [setup](../01/omega-earth-encounter.md) and
[recovery](../02/omega2-earth.md#resident-8006b45c) restart it at 8006AC64 and
8006B7FC. Additional incoming restarts include 8006AF80, 8006B100,
8006B2A0 and 8006B428. It remains a resident process with no incoming
parameters. Both self-restarts write the target to a1. The existing
Earth scene supplies a current controller, player controller and
initialized encounter data.

The [previous two-word discrepancy](../../tasks/task7.md) was a scheduling issue.
With the [local action word](../../../../src/n64/resident/world/scene_pushes.c) bound to v0, GCC
2.7.2 -O2 materializes 0x300 at 8006A5B8 in the delay slot of the
facing branch. The other path ignores this value. On the setup path,
a1 receives 3 at 8006A5CC. The halfword store at 8006A5D4 remains
in the call delay slot. The register has an explicit initializer and
no incoming dependency. No change to the branch, 80067CD0 arguments,
table access, wait loop or restart sequence was necessary.

Recompile the three outputs in the original unit and the seven calling
units. All ten match in full. For an ablation, replace the register
declaration by `int action = 0x300;` in a temporary source and run
`tools/trial.py` for scene_pushes with `--src` and `--diff func_8006A594`.
The two constants trade places. The historical work-package test still
checks the assignment rule using the original fallback interval.

```sh
python3 tools/trial.py "$ROM" scene_pushes earth_encounter earth_recovery earth_approach \
    segment_wp_8006ae4c segment_wp_8006afa4 segment_wp_8006b118 segment_wp_8006b2bc
python3 tools/register_constraints.py
```
