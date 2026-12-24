# Prometheus III — independence

Aurora has one mode now, and it is faithful. The reference campaign from Temple
to Prison interprets **0 original MIPS instructions**, down from 411,479,914
in the faithful mode of [Prometheus II](prometheus2.md). Temple interprets
0. The output is identical, and no recorded game value is left anywhere.

That is zero on two recorded routes, not in the whole game.
[Some functions](#what-still-needs-the-interpreter) keep the interpreter, and
[some places](#unproven-places) in native code have never been compared with the
original. The interpreter stays in every build as the independent reference.

## Result

| Reference campaign, 37,376 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 19,315,551,878 | 411,479,914 | 0 |
| Matched functions running as C | | 421 | 896 |
| Lifted at build, of 2,374 | | 2,333 | 2,360 |

| Temple route, 4,461 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 432,305,327 | 22,797,376 | 0 |

Measured with `tools/temple_execution.py` at 829c0e0e, with Sigma VIII,
Omega XVIII and Atlas II merged. The first checkpoint of this campaign, at
f5ac6652, interpreted 91,545,256 and 10,409,917. Prometheus II also reported 0
fetches for an optional fast mode. That mode took a few words from a recording
and was wrong on some routes. It is removed, and its 0 isn't comparable with any
figure here.

## The problem

The game reuses process records without clearing them. A new process finds the
saved registers and stack words of the one before it, and some game code reads
them. So a native function that waits, or that runs inside a process, has to
leave the same words behind as the original. A C compiler of today keeps other
values in other registers. Prometheus II therefore kept those functions on the
interpreter, or replaced the words with recorded values in its fast mode.

692 functions can wait inside a process and change a saved register. That is
too many for a list made by hand.

## Exact layouts

[layouts.tsv](../../../absolute-zero/lift/layouts.tsv) holds one row for each of
1,863 functions. A row gives the original's frame size, where it saves each
register, the return address of each call, and what every saved register and
kept stack word holds at every call. The lifter builds the native function
around that row: its locals sit at the original's offsets in guest memory, and
registers are set at the points that the row names. A thread record written in
the middle of such a function has the original's words. The
[guide](../../../byward/lift/README.md#exact-layouts) explains the format.

**Rows survive renaming.** A row is keyed by scope and address, and a
fingerprint of the lowered code without its names decides if it still applies.
Sigma VIII renamed 2,295 functions while this work was open, and 1,789 of 1,858
rows still applied. The other 69 functions had real changes in their code.

**Rows are derived, not written.**
[derive.py](../../../absolute-zero/lift/derive/derive.py) runs each original function
beside a traced native build on generated state and during play, and looks for
rules that hold in every run. A function with anything unexplained gets no row.
The rules state relations such as "this register holds local 3 shifted right by
8". They hold no recorded game values.

## What kept 110 functions back

The first checkpoint held 110 functions that had failed a comparison. No check
has found a wrong native result in any of them. 108 have a row now. These were the causes:

| Cause | Effect | Fix |
|---|---|---|
| A few seeds decided each row, and runs that refuted it were only counted | Rules that fit by accident, most of the holds | The derivation learns again from exactly the runs that refute a row, on as many seeds as asked (`--refine`) |
| Native locals had other addresses while the rules were learned | Code that reads a stack word nobody set took another path in the two forms | Once a function has a row, it is traced again with its locals in the original's places |
| Logs of play stopped early, yet everything after them counted as reached | Rows without a rule or a warning, wrong in play | Logs are chosen so that they cover every place that play reaches |
| Nothing compared arrays and records on the stack | A slot at the wrong offset, or words that native code leaves otherwise | The derivation compares the whole frame |
| A store in a call's delay slot looked as if it ran after the call | 19 functions gave up a stack word that has a simple rule | It reads registers from before the call |
| Rules for stack words assumed registers that native code sets at another time | Correct rules were replaced or given up | They are checked against the rules for registers |
| A rule wrote a word that native code keeps in the same place by itself | A counter of `water_patrol_contact_hazard` ran one ahead, on 4 of 97 routes | No such rule is derived, and the build refuses a row that has one |
| A callee that takes no size got one from a stale register, and wrote past the buffer | `prison_update_gate_panels` gave up a stack word | The generator takes a size only from an argument |

One more function had nothing to do with layouts. `__sinf` stores its argument
in its caller's frame, which kept it on the interpreter near the end of a
process's stack. Native code makes such stores now, as it did for saved
registers.

## The review's concerns

Mark's review of the draft named three.

### Holds are sorted, and deny by default

`derive.py --results` leaves the layouts out and compares what each function
does: calls, arguments, memory and result. 31 functions differed there on
generated state so far, the last two on a new seed for the final version. Each
was opened, and [all have a cause](../../../absolute-zero/lift/README.md#where-the-rows-come-from)
in the generated state or in the comparison. No fault in a native result is
known.

[held.tsv](../../../absolute-zero/lift/held.tsv) now has a `kind`. Only `layout`,
which needs that evidence, leaves a function native where nothing is left for a
thread. Any other kind, or none, means that no native body is built, so neither
dispatch nor a native caller can reach one. `test_lift_holds.py` tests both ways,
and `lift_fixture` calls a held function from native code. The three rows of
[lift_holds.tsv](../../../config/lift_holds.tsv) are unchanged.

### Unproven places

A place that no log reached has no rule. 42 functions still have one or more, 1,214
places in all. What happens there is [stated](../../../byward/lift/README.md#unproven-places)
and tested: play names the place once, counts it and goes on, `--verify`,
`--replay` and `--tour` run to their end and fail, strict comparison and
`lockstep` stop. **The remaining risk is in play:** a later process that reuses
the record may read one wrong word.

This campaign met the case for real. With its new row,
`enemy_looping_projectile_process` ran natively where it had been interpreted,
and one of 97 routes entered a loop that no log had reached. The run named the
place and stopped at the first wrong word. The generator now repeats a callee's
answers often enough to get through such loops, and the row has a rule there.

### Everything is repeated on the final version

See the next section. The 91.5 million of the first checkpoint stays in the
history as reported by its author. The figures here are again the author's,
measured at the revision in the [receipts](../../../tracker/records/campaign-execution.json).

## Verification

`lockstep` runs two complete machines, one on original instructions only and
one on native code, with nothing passed between them. After every step it
compares memory, stage state, the saved registers of all 65 process records and
the stack words that new processes read. It also names every recovered function
that the native machine had to interpret.

Everything ran on 829c0e0e, the last commit that changes native code.

| Check | Result |
|---|---|
| `lockstep --stage=3 --retry=6 --seed=103 --steps=4000`, the review's `pickup_manager` control | 0 differences |
| `lockstep --stage=5 --seed=71 --steps=2500`, the Fire route that the old fast mode got wrong | 0 differences |
| `paired.py`: the campaign, Temple, all 70 stage and checkpoint starts, 24 generated runs in all eight stages and Fire 71 | 97 of 97 match, 315,337 steps |
| `paired.py --seeds 25-29`, seeds that had no part in any rule | 40 of 40 match, 160,000 steps |
| Recovered functions interpreted in those 137 runs | none |
| Places without a derived rule reached in those 137 runs | 0 |
| `lockstep --shared`, both on one random generator with sound, 1,300 steps | 0 differences |
| `lift_compare`, strict, Temple and campaign | 261,259 and 5,576,706 calls compared, 0 mismatches |
| `lift_compare --assembly`, strict | 1,937,576 operand pairs, 0 differences |
| `absolute-zero --verify`, installed: campaign, Temple, solo, duel | `7dc16d36`, `b1087c80`, `f33831c0`, `6d82f43a`, as before |
| The same campaign and Temple with `AURORA_LIFT=off AURORA_THREADS=off` | the same digests from the interpreter alone |
| Installed package: `--check-audio`, `--tour` in its window, `launch.py --installed`, `window.py` | pass, tour `7dc16d36`, 0 unproven places, an existing save is untouched |
| `temple_live` at four presentation rates | exit 4,381, `2c02fb00`, as before |
| `campaign_run.py` in both sound modes, `campaign_paths`, `stage_paths`, `temple_run.py --retries` | pass, 70 campaign cases without a failure |
| CTest, GCC and Clang, lifting required | 19 of 19 on both |
| `make verify`: earlier matches | 2,374 of 2,374 functions match, both ROMs are identical to the original |

`derive.py --refine` checks every row on state from a new seed. Seeds 110 to 117
found 5, 3, 1, 0, 3, 2, 1 and 1 of 1,863 rows that differ. About half came from
states that the game can't have, such as an overwritten jump table. Others were
real: the row of `reaction_lifted_and_shaken` was wrong for a hit reaction that
lasts 58 steps or more. All but one have a new row that passes on these seeds.
`test_arena_create_opponent` keeps its row, because it only differs where a stub
returns what it can't return. **Another seed would probably find one or two more.**

### Not tested

- A real GPU, a display or audible sound. The window, the tour and the installed
  package ran under Xvfb with a software renderer and no sound device.
- Steam Deck, a browser, a console and a human playthrough.
- Fortress, Wind and the last routes as one continuous campaign. The stage and
  checkpoint starts and generated play above do cover them.

## What still needs the interpreter

[interpreted.tsv](prometheus3/interpreted.tsv) lists every function below with
its reason.

| Functions | When | Why |
|---:|---|---|
| 14 of 2,374 | always | No native form. Four return a structure, one takes variable arguments, one passes too few arguments since its callee moved into the same file, two have a static local that the lifter can't place, three controller probes read words with no known place, and three are [held](../../../config/lift_holds.tsv) for missing evidence |
| 7 | where they wait inside a process, or write a word that a new process reads | No layout: [held.tsv](../../../absolute-zero/lift/held.tsv) has the reason for each |
| 26 | at the very end of a process's stack | Their layout gives up a stack word, and a new process may read it there. Most are saved floating-point registers |

No route here ran any of them on the interpreter. Original code without
recovered C, builds without host stacks or `pycparser`, and every comparison
need the interpreter too.

## Follow-up plan

Nothing here blocks a review. In the order of what it would gain:

| Group | Functions | What to try |
|---|---:|---|
| Unproven places | 42 | Make the generator or a played route reach them. `game_frame_loop` and `__osLeoInterrupt` have the most. Each one that is reached turns a warning into a rule |
| Words of the frame given up | 26 | `infer.py` skips `sdc1`. Native code has no values for the registers that it stores, so the row would have to carry them |
| No layout | 7 | One at a time. Two have no fitting rule for a register that a loop steps, one has more locals than its frame holds, and four differ on rare state |
| No native form | 14 | `lift.py`: returned structures, static arrays, one variadic function |
| Wider play | | One continuous run through Fortress and Wind, and a human playthrough with the paired machine |

### To change a function or a row

```sh
cmake -S native -B build/n -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DAURORA_LIFT=ON
cmake --build build/n
python3 native/lift/derive/derive.py "$ROM" /tmp/w --build build/n --stale
python3 native/lift/derive/derive.py "$ROM" /tmp/w --build build/n --refine 201-203
python3 native/lift/derive/paired.py build/n/lift/lockstep "$ROM" /tmp/runs
python3 native/lift/derive/paired.py build/n/lift/lockstep "$ROM" /tmp/runs --seeds 40-44
python3 native/lift/derive/paired.py build/n/lift/lockstep "$ROM" /tmp/runs --culprits
```

It needs Python with `pycparser` and `numpy`, GCC, gdb, the image and 4 cores
with 16 GB. **Paired runs decide.** A row that fits all generated state can
still be wrong in play. Use seeds that no rule has seen: 1 to 29 were used
here for paired runs, 1 to 119 for generated state.

### Approaches that failed

- Rules from a few long logs. They fit by accident. Many short runs from
  different states are better evidence.
- More runs of the same kind. Only the runs that refute a row teach anything.
- Taking any value that fits. A value from a branch that may be skipped, or
  from a local without a first value, fits until the branch is skipped.
- Holding every function that fails and moving on. It gave an exact result in an
  hour, and hid that most failures shared a few causes in the derivation.
- Four derivation jobs with four seeds each. They ran out of memory at 16 GB.

No matching source, manifest or research record changed.
