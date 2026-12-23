# Task 8B · Single-worker round 2 (2026-12-16)

The second controlled run with one worker and no subagents. It started from `main` at bc46b06 (PR #33 merged), where 1,568 of 1,570 maintained C functions match: 319,072 bytes, 39.30% of 811,908 mapped CPU bytes. The brief allowed up to five unmatched functions of 1 to 4 KiB, preferring related ones, plus a short revisit of wind 802F2DA8.

## Result

**Five new exact functions, 6,940 bytes. All are in the wind overlay and live in the new unit [wind_stage_events](../../../../src/n64/overlays/wind/wind_stage_events.c).**

| Tree | Matching functions | Matching bytes | Share of 811,908 mapped CPU bytes |
|---|---:|---:|---:|
| `main` at bc46b06 | 1,568 of 1,570 | 319,072 | 39.30% |
| This branch | 1,573 of 1,575 | 326,012 | 40.15% |

| Function | Bytes | What it is | Key to the match |
|---|---:|---|---|
| overlay_wind_func_802ECE30 | 1,976 | Stage start: resets state, loads files, spawns the stage processes | Variable reuse, a volatile read, store order from `order_search.py` |
| func_802EE4D4 | 1,312 | Per-frame trigger scan that dispatches on `flags & 0xC000` | Variable reuse, unsigned switch operand |
| func_802F08EC | 1,424 | Region animation process | decomp-permuter split one statement |
| func_802F24D0 | 1,104 | Award-driven region process | Index loops, detached epilogue in range |
| func_802F4E2C | 1,124 | Grab sequence that fills six 0x80 records | Matched as written, `break` in the tick loop |

Both builds (assembly and mixed) still produce the original ROM, SHA-256 9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6. All digests from `main` are kept. The external SDK build was not run because `../ultralib` isn't in this container.

| Measure | Value |
|---|---|
| Wall time | 10:45 to 11:40 UTC by the container clock, about 55 minutes, including `make verify` after each match and one full `make test` (about 4.5 minutes). |
| Quota used | Not readable from the session. The user tracks it externally. |
| Concurrent workers | 1. decomp-permuter (4 local processes) and `order_search.py` ran as local scripts, with no agents. |

### Target selection

No open issues carry the `opus-escalation` label. The wind overlay had eight unmatched roots of 1 to 4 KiB, all in the Opus size class, none claimed by Duet or Astra. Two were skipped because they dispatch through a jump table, which the build can't place yet (see the roadmap): 802EE9FC (3,448 B) and 802EFEC8 (2,104 B). 802EF774 (1,012 B), a sibling handler, is under 1 KiB and also uses a jump table.

### 802F2DA8 revisit

802F4E2C fills the same six records in the plain order x, y, z, flag and matches directly. The same order in 802F2DA8 gives 22 edits. A 700-step `order_search.py` run from it reached 12. Round 1's 6-edit source in [experiments/task8b](../../../../experiments/task8b/overlay_wind_802F2DA8.c) stays the best, and the target was dropped for this round as the brief asked.

## Compiler discoveries (GCC 2.7.2 -O2)

All are verified by exact matches unless marked as inferred.

* **Splitting a statement changes register choice.** `i = func_80015F80(0x10) & 3;` written as `i = func_80015F80(0x10); i = i & 3;` moved `i` to a3 and fixed the last 19 edits of 802F08EC. decomp-permuter found it.
* **Reusing a local fixes register swaps.** In 802EE4D4 the half-extent local is reused for the trigger x. In 802ECE30, reusing `i` and `j` (the copy loop counters) for the closing region loop fixed the registers of both loops, because `j` gains references and priority. A fresh local gives a swapped pair in each case.
* **A switch on an unsigned value uses `sltiu`.** `switch ((u32)flags & 0xC000)` gives the ROM's `sltiu` in the decision tree; a signed operand gives `slti`.
* **A global struct's base can be kept in a register.** When several fields of one global (here `trigger_window`) are accessed in a loop, the address of the first field accessed is kept in a saved register. The other fields are offsets from it. Swapping the first two stores moved the base from +0xC to +0x8 as in the ROM.
* **Combine narrows a full-word load.** `n = *(int *)q; f(..., n, ...)` with a `short` parameter compiles to `lh 2(q)`. The ROM keeps `lw` into a saved register followed by `sll`/`sra`. Only a volatile read reproduced it in 802ECE30 (inferred; no plain form was found).
* **`while ((j = a[i++]) >= 0)` matches a sentinel loop.** It loads the first element from the base, then walks a separate pointer that starts at base + 2. Pointer loops gave other code and, as written with a function-scope `short *`, 16 bytes of unused frame.
* **Branches and ternaries differ.** `if (d <= 0) c->arg0 = 9; else c->arg0 = 6;` reloads `g_current_controller` in each arm and again for the next store, as in the ROM. The ternary keeps one load.
* **Write the early exit as a `break`.** In 802F4E2C, putting `result != 0x8000 && i < 0x14` in the loop condition gave `sltu`/`and` code (with a `u16` result) or 21 edits (with an `int` one). A `break` on the flag inside `for (i = 0; i < 0x14; i++)` gave the ROM's two branches.
* **A range test folds.** `x >= 3 && x < 9` on a short compiles to `lhu`, subtract 3, `sltiu 6`.
* **Straight-line store order.** In 802ECE30 the opening block stores fixed globals with no call in between. `order_search.py` found exact orders in two seeds. Both keep each global's own writes in order, so behaviour is unchanged. The order is a search result, not evidence of the original layout.
* **A handler argument already in a0 costs nothing.** 802EE9FC and 802EF774 read the trigger from a0. Passing `&scene_trigger[i]` matches with no extra instruction, which supports the one-pointer signature.

## Maintenance notes

* `Controller` in [actors.h](../../../../src/n64/include/actors.h) now names `field6D4` (a short at 0x6D4, written by 802EE4D4) in what was padding. All builds are unchanged.
* Function names must be unique across scopes. The wind stage start uses `overlay_wind_func_802ECE30`, like the earth and fortress entries at the same address.
* New labels went into `config/symbols.ld` and `config/overlay_wind.ld` under "Task 8B round 2". They are analysis labels, not original names. The 0x80-byte records are labelled at their start (802F62A4 + n * 0x80), which is the address passed to func_80039564. Round 1's experiment uses labels 0xC higher.

## Reproduction

```sh
make verify test ROM="$ROM"
python3 tools/workbench.py check overlay_wind 802ECE30 802ED5E8 src/n64/overlays/wind/wind_stage_events.c
```
