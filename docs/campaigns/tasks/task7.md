# Task 7 · Large functions and draft rewriting

Baseline: merged PR #7 (9468a00). No gameplay or emulator automation was used. All three builds (assembly, mixed and external SDK) still produce the original ROM, SHA-256 9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6. All 697 earlier matches keep their recorded digests, and all 65 regression tests pass.

## Result

**887 of 891 maintained C functions match. They cover 124,300 of 811,908 mapped CPU bytes (15.31%), up from 73,100 (9.00%).** That is 190 new exact functions and 51,200 bytes. The all-game function denominator is still unknown.

| Source of the new matches | Functions | Bytes |
|---|---:|---:|
| Hand reconstructions of large gameplay and stage functions | 27 | 27,856 |
| Live exact drafts rewritten by tools/promote.py | 163 | 23,344 |
| Total | 190 | 51,200 |

Nine new functions are larger than 1 KiB: 8000E0E0, 8000E800, 8000F004, 8000F7D0, 8000FF28 and 800108FC in [stage_start.c](../../../src/n64/resident/world/stage_start.c), 8006D694 in [stage_exits.c](../../../src/n64/resident/world/prison_bridge_boss.c), 80008EC4 in [decision_ranges.c](../../../src/n64/resident/ai/decision_ranges.c) and 80071B20 in [character_spawn.c](../../../src/n64/resident/actors/character_spawn.c). Task 6 had solved only one case over 1 KiB.

8006CD58 matches once its callee 8006E15C takes a single argument, as the stock caller passes it. The original never loads a1 there. Four nonmatches remain in assembly:

| Function | Remaining difference |
|---|---|
| 8007C620 package decoder ([package_decoder.c](../../../src/n64/resident/resources/package_decoder.c)) | 2 edits. The `words = 1` constant is scheduled one slot later. A 20-minute permuter run did not improve it. |
| 8006A594 | 2 edits. The 0x300 action constant and the a1 argument are in swapped schedule slots. Source reorderings and a 20-minute permuter run did not fix it. |
| actor_list_insert | Unchanged at 45 edits. Inline helper and signed/unsigned copy hypotheses did not reproduce the 32-byte frame. |
| wess_tick_service | Unchanged at 4 edits (v0 vs t9). Explicit temporaries, early returns, return types and declaration types made it worse. |

The four explicit register bindings remain. No new evidence justified another ablation beyond Task 6's.

## Techniques that generalize

* **Restart and distance idioms.** 80008EC4 uses the existing RESUME_WITH_TARGET macro seven times and a ternary absolute value of the two actors' x >> 8 difference (PLAYER_WITHIN). With both idioms the first compile was 14 edits away.
* **Cross-jumping.** In GCC 2.7.2, two identical `controller_wait(1); goto done` tails merge into one. The original keeps both. Calling one of them through an int-returning view changes its RTL and gives an exact match. The original declaration is unknown, and the source comment says so.
* **Permuter at linked addresses.** [permute_setup.py](../../../tools/permute_setup.py) wraps the ROM slice and the linked candidate as raw .text, so relocations cannot hide address errors. For 80071B20 it found that the package selector is a `short`. That removed the last scheduling difference. [trial.py](../../../tools/trial.py) compiles one unit and diffs every manifest row against the ROM.
* **Shared stage code.** The trigger scan is reconstructed once for the earth, prison and fortress overlays in [stage_triggers.c](../../../src/n64/multi_scope/stage_triggers.c), with each overlay's scope and labels kept.

## Rewriting the live drafts

`make scale-live` regenerated 350 exact drafts (32,632 bytes). Of these, 291 use the default GCC profile. [promote.py](../../../tools/promote.py) runs m2c again on the original words. The context is the maintained struct views plus the project's symbol names. It also includes 1,148 prototypes taken from the maintained units with pycparser. Unknown callees get `void` or `int` according to how their result is used, with argument types from m2c. m2c's expansion of the shared restart sequence becomes `RESUME` or `RESUME_WITH_TARGET` from restart.h. The output must compile with the maintained headers and link to the stock bytes before anything else is considered.

* 248 drafts rewrote cleanly and matched exactly (24,232 bytes).
* Boundaries use the Task 6 ladder, fed back iteratively with newly accepted neighbours: 157 frame, 3 pointer-return, 1 bounded and 1 flanked-return were accepted. That is 163 functions and 23,344 bytes, including 30 recovered by folding restarts.
* 85 weak and 1 open-review results are deferred. They average 12 bytes.
* 43 drafts did not rewrite cleanly: 36 still need m2c placeholders, 3 failed to build and 4 differ. The 59 IDO drafts were not attempted.

The rewritten functions stay in address-range units (segment_8000 … segment_8006, and earth, fortress, temple and water segments). The coverage map reports them as `unclassified_segments` until a subsystem is established. Prototypes for unnamed callees record observed argument use only. Some leave pointer/integer warnings that still need manual typing.

## Reproduction

```sh
make verify verify-sdk test ROM="$ROM" ULTRA=../ultralib
make scale-live ROM="$ROM" M2C=../m2c JOBS=4   # needs graphviz and pycparser in the venv
python3 tools/promote.py "$ROM" ../m2c -j 4     # add --write only on a clean checkout
python3 tools/trial.py "$ROM" decision_ranges
```

## Packages and indirect calls

`make packages` now re-encodes every decoded flag-1 stream in memory with [the host codec](../../../tools/packages.py). All 58 streams reproduce their stored bytes exactly. In 26 of them the bytes after the end code are also zero. Lossless rebuilding of package contents from decoded data is therefore feasible. No decoded asset is written or committed. tests/matching/test_task7_packages.py checks the codec without a ROM.

The coverage report gives both jalr sites in 80008EC4 their stock targets. They call `field_8009A73C[actor->field78]` when the slot is nonzero. The 36 words before the first value that is neither zero nor a resident code address hold 10 distinct code addresses. The table length is not otherwise established, and the table is writable.

## Not done

SDK coverage and executable ownership were not extended beyond Task 6. The remaining drafts, the four nonmatches and the register bindings are listed in the [roadmap](../../roadmap.md).
