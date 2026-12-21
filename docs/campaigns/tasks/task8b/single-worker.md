# Task 8B · Single-worker efficiency run (2026-12-16)

A controlled run with one worker and no subagents, to measure large-function reconstruction against quota use. Started from `main` at 5201839 (PR #29 merged): 1,516 of 1,518 maintained C functions match, 306,104 bytes, 37.70% of 811,908 mapped CPU bytes.

## Result

**No new exact function.** Matching bytes and coverage are unchanged. The one target, wind 802F2DA8 (2,148 bytes), went from 18 to 6 edits, and the source and labels are kept in [experiments/task8b](../../../../experiments/task8b/overlay_wind_802F2DA8.c).

| Measure | Value |
|---|---|
| Wall time | 09:14 to 10:30 UTC, about 76 minutes. This includes about 5 minutes of container setup, a 78 s `make verify` and a 4-minute `make test`. |
| Quota used | Not measurable. The session has no access to the five-hour allowance meter. |
| Functions attempted | 1. The brief allows only one function when quota can't be checked. |
| Exact matches | 0 (0 bytes) |
| Edit distance | 18 → 6 (`tools/workbench.py check`, linked at the stock address) |
| Concurrent workers | 1. Search scripts ran as local processes, with no agents. |

### Target selection

There were no open issues labelled `opus-escalation`. Open PRs #30 (Duet, global `segment_wp_*` functions) and #16, #20 and #22 (Astra, IDO and pipeline work) don't touch overlay_wind. 802F2DA8 is the only unfinished Task 8B target between 1,024 and 4,096 bytes that had source to resume from. Fortress 802ED6FC (4,716 bytes) and global 8005BFB0 (6,664 bytes) are over the 4,096-byte limit.

## What changed in 802F2DA8

* `ticks = 0x78` now comes after `controller_clone_alloc(0x103, ...)`. The compiled code still sets s6 before the `jal`, as the ROM does. With this order, `g_current_controller` gets a2 and the `li a0`/`la a1`/`li s6` sequence matches.
* `dx0` and `dx1` move into the record fill. With that, the 0x65B0 record and the call setup match.

The remaining 6 edits are two stores of 7: `62B0.field38` (sw 0x62E8) and `6330.field38` (sw 0x6368). The ROM stores them before the next `a->y` load. The experiment source gets the other code right only by writing these two statements in a different memory order, so **it must not be promoted as is**.

## Compiler discoveries (GCC 2.7.2 -O2)

* **Sets can be hoisted above calls.** Sched1 can hoist a constant set of a pseudo that lives across later calls above an earlier call (802F2DA8 `ticks`). If the ROM sets a callee-saved register just before a `jal`, try writing the assignment after that call. This is consistent with GCC 2.7 only pinning register sets that don't cross calls. That reading comes from memory of the GCC source, which was not available here. The codegen result is verified.
* **Sched1 priorities are visible in the dump.** `cc1 -dS` writes `;; insn[N]: priority = P` per block. A load adds 2 to the priority of its users. A store to a symbol plus offset that follows an `a->field` load depends on it, and the next `a->field` load depends on the store, because both are MEM_IN_STRUCT. Their relative order in the ROM is therefore the source order. Accessing a field as a non-struct `*(int *)` makes the store independent and lets it move freely (checked: every such store in 802F2DA8 sank to the end of the block).
* **`volatile` doesn't fix the order.** Making a single record field `volatile` changed nothing here, because the stores were already ordered.
* **Store order between loads is set by priority.** Between two dependent loads, the scheduler places a store with a longer chain (load, shift, add) after a store of a fresh constant. The ROM has the opposite order for record 62B0. An original construct that raises the constant store's priority, or lowers the other one, was not found. Inline helpers, a `Record80[7]` array, moving the 62B0 stores into both if/else arms and per-field `volatile` were tried.

## Tooling

`tools/order_search.py` (new, diagnostic) hill-climbs the order of the lines in one source window. It moves one line per step and keeps a move when `workbench.py check` reports no more edits. Each candidate is a complete file that the period compiler builds and that is compared as linked code, so an exact result proves itself. A non-exact order proves nothing about semantics, as with the 802F2DA8 near miss above. Each run took about 0.25 s per candidate, and 300 to 4,000 steps per seed. A 15-minute decomp-permuter run from the 7-edit source found nothing better.

```sh
python3 tools/order_search.py overlay_wind 802F2DA8 802F360C \
    experiments/task8b/overlay_wind_802F2DA8.c \
    --ld experiments/task8b/overlay_wind_802F2DA8.ld \
    --first '    field_802F62B0.field44' --last '    func_80001F8C(0x19' --seed 31 --steps 4000
```
