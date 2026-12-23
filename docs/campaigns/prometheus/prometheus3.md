# Prometheus III — independence

Aurora has one mode now, and it is faithful. The reference campaign from Temple
to Prison interprets 91,545,256 original MIPS instructions, down from 411,479,914
in the faithful mode of [Prometheus II](prometheus2.md). Its output is
identical, and no recorded game value is left anywhere.

It isn't zero. 61 functions that run in the campaign stay on the interpreter
[for the reasons below](#what-still-needs-the-interpreter).

## Result

| Reference campaign, 37,376 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 19,315,551,878 | 411,479,914 | 91,545,256 |
| Matched functions running as C | | 421 | 840 |
| Lifted at build, of 2,374 | | 2,333 | 2,360 |

| Temple route, 4,461 steps | Interpreter only | Prometheus II, faithful | Prometheus III |
|---|---:|---:|---:|
| Instruction fetches | 432,305,327 | 22,797,376 | 10,409,917 |

Measured with `tools/temple_execution.py` at f5ac6652, with Sigma VIII and
Omega XVIII merged. Prometheus II also reported 0 fetches for an optional fast
mode. That mode took a few words from a recording and was wrong on some routes.
It is removed, so its 0 isn't comparable with any figure here.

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

[layouts.tsv](../../../native/lift/layouts.tsv) holds one row for each of
1,747 functions. A row gives the original's frame size, where it saves each
register, the return address of each call, and what every saved register and
kept stack word holds at every call. The lifter builds the native function
around that row: its locals sit at the original's offsets in guest memory, and
registers are set at the points that the row names. A thread record written in
the middle of such a function has the original's words.

The [guide](../../../native/lift/README.md#exact-layouts) explains the format.

**Rows survive renaming.** A row is keyed by scope and address, and a
fingerprint of the lowered code without its names decides if it still applies.
Sigma VIII was the test: it renamed 2,295 functions and changed most files while
this work was open. 1,789 rows still applied after the merge. The other 69
functions had real changes in their code, so the build named each one and
ignored its row until it was derived again.

**Rows are derived, not written.**
[derive.py](../../../native/lift/derive/derive.py) runs each original function
beside a traced native build on generated state and during play. It keeps a
rule only if it holds in every run. If none does, it may leave out generated
runs that end with different memory in the two forms. A function with anything unexplained gets
no row. The rules state relations such as "this register holds local 3 shifted
right by 8". They hold no recorded game values.

**This is evidence, not proof.** A path that no run reached carries a marker.
If play reaches it inside a process, the run says so, and strict comparison
and `lockstep` fail.

## Other blockers removed

- 28 more functions convert to native code. Most belong to the WESS sound
  driver and have static locals, whose addresses now come from
  [ido_bss.tsv](../../../config/ido_bss.tsv).
- The build has no `fast` setting, and
  [leftovers.tsv](../../../native/lift/leftovers.tsv) has no recorded values.
  Words that come from another thread are marked `thread`.

## Verification

`lockstep` runs two complete machines, one on original instructions only and
one on native code, with nothing passed between them. After every step it
compares memory, stage state, the saved registers of all 65 process records and
the stack words that new processes read.

| Check | On | Result |
|---|---|---|
| `lockstep`, campaign, 37,376 steps | f5ac6652 | 0 differences |
| `lockstep --temple`, 4,461 steps | f5ac6652 | 0 differences |
| `lockstep`, all 70 stage and checkpoint starts | f5ac6652 | 0 differences |
| `lockstep --seed`, generated play in all eight stages, 24 runs | f5ac6652 | 0 differences |
| `lockstep`, the Fire route of seed 71 that the old fast mode got wrong | f5ac6652 | 0 differences |
| `lockstep --seed`, 40 more generated runs | f5ac6652 | 0 differences |
| Places without a derived rule reached in those runs | f5ac6652 | 0 |
| `lift_compare`, strict, Temple | f5ac6652 | 269,354 calls compared, 0 mismatches |
| `lift_compare`, strict, campaign | f5ac6652 | 5,660,384 calls compared, 0 mismatches |
| `lift_compare --assembly`, strict | 97a0a411 | 1,937,576 operand pairs, 0 differences |
| Native campaign output against main's, byte for byte | f5ac6652 | identical |
| `derive.py --check`, every row on a new seed | | seed 101: 92 of 1,857 differ, 201: 7 of 1,759, 301: 4 of 1,751 |
| `aurora --verify` for the campaign, Temple, solo and duel | 97a0a411 | `7dc16d36`, `b1087c80`, `f33831c0`, `6d82f43a`, as before |
| `temple_live` | 97a0a411 | exit 4,381, `2c02fb00`, as before |
| `campaign_run.py`, both sound modes, and `campaign_paths`, 70 cases against the interpreter | 97a0a411 | pass, identical |
| CTest, GCC and Clang Release, lifting required, no window | 97a0a411 | 16 of 16 on both |

The first round of the 97 runs, on an earlier table, found the 15 functions
that are now held for paired runs. The 40 generated runs are the independent
ones: no rule or hold was chosen with them. All of them had also passed on
97a0a411, before the last four holds.

`--check` is the hardest test and the reason for most holds. Each new seed
found fewer functions, but never none. A fourth would probably find a few
more. All that were found are held.

### What a hold does not do

A hold only takes the layout away. The function is then interpreted where it
can wait inside a process or write a word that a new process reads, and still
runs natively elsewhere. It is not a hard deny like
[lift_holds.tsv](../../../config/lift_holds.tsv). Of the 110 held functions 49 run
in the campaign: 42 only interpreted, 6 only natively and `draw_ui_text` both
ways. Neither the paired runs nor the comparison of single calls found a wrong
result in those native calls, but nobody has yet sorted the holds into faulty
layouts and faulty results. Mark's review pointed this out.

### Not tested

- A GPU, a real game window or audible sound. This machine has neither a GPU
  nor a sound device.
- Steam Deck, a browser, a console and a human playthrough.
- Fortress, Wind and the last routes as one continuous campaign. The stage and
  checkpoint starts and generated play above do cover them.

## What still needs the interpreter

Nine functions make up 91% of it. [interpreted.tsv](prometheus3/interpreted.tsv)
lists every function that is interpreted or held, with its instructions on
both routes, its native calls in the campaign and the first evidence. The [follow-up plan](#follow-up-plan)
groups them by cause.


- **14 matched functions that are not lifted.** Four return a structure, one
  takes variable arguments, one passes too few arguments since its callee moved
  into the same file, two have a static local that the lifter can't place,
  three controller probes read words with no known place, and three are
  [held](../../../config/lift_holds.tsv). None ran in the campaign.
- **Original code without recovered C, and builds without host stacks or
  `pycparser`.**
- **Verification.** The interpreter is the reference for every comparison.

## Follow-up plan

The next campaign can start from this branch. Nothing it needs is elsewhere,
except the owner's image.

### Before this can merge

From Mark's review of the draft:

1. **Sort the 110 holds.** Find out for each if only the layout is wrong or
   also the native result. Until the evidence clears it, the second kind needs
   a hard deny for dispatch and for direct native calls, with negative tests.
   Keep the three existing holds. A known failure to test with is
   `pickup_manager`: `lockstep "$ROM" --stage=3 --retry=6 --seed=103
   --steps=4000` differed at step 454 while it had its row. Test a function
   that is known to be right beside it, and Fire seed 71.
2. **Decide what a normal run does at an unproven place.** Today it prints a
   warning, uses zero for an unknown leftover word and goes on. Strict
   comparison and `lockstep` stop. No run here reached such a place, and that
   doesn't show that no route does. Test one that is newly reached.
3. **Repeat the checks on the final version**, with the shared-sound route, the
   installed package and the comparison with earlier matches.

### Groups by shared cause

| Group | Functions | Of the rest | Cause | What to try |
|---|---:|---:|---|---|
| **A.** Runs drift apart before the register differs | 18 | 19.8% | Inferred. A generated run where objects overlap reads or writes them in another order, so later arguments differ too. The generator compares memory only at the end of a run | Compare memory after every call and stop the run there (`generate.c`). Then check the group again |
| **B.** A saved register differs, arguments agree | 63 | 58.0% | Measured that a rule fails on a rare path. The cause is open for most. `enemy_command_interpret` keeps only the lower half of a word that the rule keeps whole, `pickup_manager` leaves another frame address in `$s0` | Add the failing seed to the derivation. Look at what is left function by function |
| **C.** A word of the stack frame differs | 23 | 14.5% | Inferred. The original stores the word on some paths only, or never sets it. The row treats it as always kept | Mark such words loose, or give the store a condition (`stack_slots` in `infer.py`) |
| **D.** A return address differs | 3 | 0.3% | Inferred. The compiler merged two equal calls, so one native call returns to two places | Let a call have a conditional address, as rules do |
| **E.** Play reached code that no log had | 3 | 1.3% | Measured | More state for these places. `--stale` derives them with more seeds |
| **F.** Not convertible yet | 14 | 0.0% | Measured, see the reason in the list | `lift.py`: returned structures, static arrays, one variadic function. Three are held for missing evidence |
| **G.** No rules fit at all | 13 | 5.4% | Measured. Among the causes are 64-bit values, two host-served functions that never run here, a frame too small for the native locals, and loops with a second copy of a register | One at a time |
| **H.** A layout exists, but the stack is too close to its end | 12 | 0.7% | Measured. They run where a new thread reads what is left, and their row gives such a word up, or they have no row | Keep those words too, for these functions only |

"Measured" means a run shows it. "Inferred" means that it's the likely cause
and nobody has confirmed it.

### What can run in parallel

- **Independent:** groups D, F and H, and single functions of C and E. Each
  worker takes different functions. F needs changes to `lift.py`, so give it
  to one worker.
- **One owner:** `infer.py`, `generate.c` and `derive.py`. A and B are mostly
  changes to them, and every change affects all rows. The same owner makes
  the final `layouts.tsv` and `held.tsv`. Others send a finding or a patch,
  never a row.
- **Start with A.** If the inferred cause is right, one change to the
  generator frees 18 functions with 20% of the remaining instructions,
  and removes the noise that hides real faults in B.

A worker needs this branch, Python with `pycparser` and `numpy`, GCC, gdb, the
image and 4 cores with 16 GB:

```sh
cmake -S native -B build/n -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DAURORA_LIFT=ON
cmake --build build/n
python3 native/lift/derive/derive.py "$ROM" /tmp/w --build build/n --check 401
python3 native/lift/derive/paired.py build/n/lift/lockstep "$ROM" /tmp/runs
python3 native/lift/derive/paired.py build/n/lift/lockstep "$ROM" /tmp/runs --culprits
```

To release a function, remove its line from `held.tsv` together with the
change that explains it, then run `derive.py --stale`, `--check` with two new
seeds, the 97 runs and at least 40 new generated ones.

### What cost the most time

| Step | Time on 4 cores | What would shorten it |
|---|---|---|
| Full derivation | 25 to 30 minutes, up to 4 GB a job | Keep the logs of unchanged functions, and derive only what changed. `--stale` does that for changed sources, not for a changed `infer.py` |
| `--check` of all rows | 5 minutes | Run it on the first table already. It found 92 faults that a paired run rarely shows |
| 97 paired runs | 6 minutes | Run them before any refinement. They stop at the first difference, so continuing past one would find several functions in one round |
| Finding the function behind a difference | 10 minutes by hand, 10 seconds now | `paired.py --culprits` |

What I'd do differently:

1. **Hold first, refine later.** Dropping every failing function took an hour
   and gave an exact result. Before that, several hours went into fixing the
   inference and deriving everything again.
2. **Split evidence from judgment.** Use some seeds to derive and others only
   to check, from the first day.
3. **Test the runtime apart from the table.** The most common difference came
   from `lift.c`, which skipped a register save on direct native calls. It
   looked like dozens of wrong rows.

### Approaches that failed

- Rules from a few long logs. They fit by accident. Many short runs from
  different states are better evidence.
- Taking any value that fits. A value from a branch that may be skipped, or
  from a local without a first value, fits until the branch is skipped.
- Four derivation jobs with four seeds each. They ran out of memory at 16 GB.

No matching source, manifest or research record changed.
