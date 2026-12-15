# Task 7 · Large functions and draft rewriting

Baseline: merged PR #7 (9468a00). No gameplay or emulator automation was used. All three builds (assembly, mixed and external SDK) still produce the original ROM, SHA-256 9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6. All 697 earlier matches keep their recorded digests, and all 63 regression tests pass.

## Result

**856 of 860 maintained C functions match. They cover 116,664 of 811,908 mapped CPU bytes (14.37%), up from 73,100 (9.00%).** That is 159 new exact functions and 43,564 bytes. The all-game function denominator is still unknown.

| Source of the new matches | Functions | Bytes |
|---|---:|---:|
| Hand reconstructions of large gameplay and stage functions | 26 | 27,172 |
| Live exact drafts rewritten by tools/promote.py | 133 | 16,392 |
| Total | 159 | 43,564 |

Nine new functions are larger than 1 KiB: 8000E0E0, 8000E800, 8000F004, 8000F7D0, 8000FF28 and 800108FC in [stage_start.c](../src/stage_start.c), 8006D694 in [stage_exits.c](../src/stage_exits.c), 80008EC4 in [decision_ranges.c](../src/decision_ranges.c) and 80071B20 in [character_spawn.c](../src/character_spawn.c). Task 6 had solved only one case over 1 KiB.

Two new nonmatches stay in assembly: 8006A594 and 8006CD58 in scene_pushes.c. actor_list_insert and wess_tick_service are unchanged. The four explicit register bindings remain.

## Techniques that generalize

* **Restart and distance idioms.** 80008EC4 uses the existing RESUME_WITH_TARGET macro seven times and a ternary absolute value of the two actors' x >> 8 difference (PLAYER_WITHIN). With both idioms the first compile was 14 edits away.
* **Cross-jumping.** In GCC 2.7.2, two identical `controller_wait(1); goto done` tails merge into one. The original keeps both. Calling one of them through an int-returning view changes its RTL and gives an exact match. The original declaration is unknown, and the source comment says so.
* **Permuter at linked addresses.** [permute_setup.py](../tools/permute_setup.py) wraps the ROM slice and the linked candidate as raw .text, so relocations cannot hide address errors. For 80071B20 it found that the package selector is a `short`. That removed the last scheduling difference. [trial.py](../tools/trial.py) compiles one unit and diffs every manifest row against the ROM.
* **Shared stage code.** The trigger scan is reconstructed once for the earth, prison and fortress overlays in [stage_triggers.c](../src/stage_triggers.c), with each overlay's scope and labels kept.

## Rewriting the live drafts

`make scale-live` regenerated 350 exact drafts (32,632 bytes). Of these, 291 use the default GCC profile. [promote.py](../tools/promote.py) runs m2c again on the original words. The context is the maintained struct views plus the project's symbol names. It also includes 1,148 prototypes taken from the maintained units with pycparser. Unknown callees get `void` or `int` according to how their result is used, with argument types from m2c. The output must compile with the maintained headers and link to the stock bytes before anything else is considered.

* 219 drafts rewrote cleanly and matched exactly (17,424 bytes).
* Boundaries use the Task 6 ladder, fed back iteratively with newly accepted neighbours: 128 frame, 3 pointer-return, 1 bounded and 1 flanked-return were accepted (133 functions, 16,392 bytes).
* 85 weak and 1 open-review results are deferred. They average 12 bytes.
* 72 drafts did not rewrite cleanly: 36 still need m2c placeholders, 33 failed to build and 3 differ. The 59 IDO drafts were not attempted.

The rewritten functions stay in address-range units (segment_8000 … segment_8006, and earth, fortress, temple and water segments). The coverage map reports them as `unclassified_segments` until a subsystem is established. Prototypes for unnamed callees record observed argument use only. Some leave pointer/integer warnings that still need manual typing.

## Reproduction

```sh
make verify verify-sdk test ROM="$ROM" ULTRA=../ultralib
make scale-live ROM="$ROM" M2C=../m2c JOBS=4   # needs graphviz and pycparser in the venv
python3 tools/promote.py "$ROM" ../m2c -j 4     # add --write only on a clean checkout
python3 tools/trial.py "$ROM" decision_ranges
```

## Not done

The 8007C620 package decoder has a working draft but no match, so it was not integrated. Lossless re-encoding of the packages, SDK coverage and indirect-call ownership were not advanced in this task.
