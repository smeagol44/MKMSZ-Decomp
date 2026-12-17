# Task 12 — PS1-assisted N64 matching

Baseline 099d412. Use the [Task 3 scoped pairs](../ps1/task3/large-backlog.tsv) and the [local query command](../ps1/ghidra/README.md#agent-query-interface). PS1 observations are static leads. The N64 call sites, access widths and original code bytes decide the implementation. Each range below was contiguous with zero open edges and zero shared bytes before promotion.

| N64 resident | Direct call | PS1 resident | Bytes | First compiling draft edits |
|---|---|---|---:|---:|
| 80004390 | 80004E84 | 80016CA4 | 536 | 0 |
| 8003CFF4 | 8000C5E0 | 80064D34 | 860 | 18 |
| 80055800 | 800557E8 | 8006032C | 792 | 2 |

Edits are workbench sequence differences after initial manual typing and reconstruction. All three original N64 workbench ctx drafts had unresolved expressions. These counts measure convergence, not a controlled time saving.

* 80004390 shares the difficulty fork with N64 800045A8. PS1 shows the two restart choices after the table lookup. N64 uses its own restart macro and stack offset 0x620.
* 8003CFF4 shares the two indexed accesses at +44 and +48 hex and the conditional waits of 25 and 45. Splitting the waits and ordering the flag update before the controller change resolved the remaining differences. The platforms have different call counts.
* 80055800 shares the nested four-element update with short counters. PS1 has a threshold check absent on N64. The N64 callees 80034740, 80055B18 and shinnok_amulet take no arguments. Removing the spurious argument and testing the actor field directly restored the final schedule.
