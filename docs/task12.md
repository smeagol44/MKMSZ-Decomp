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

## Stage callbacks

| N64 scope and entry | N64 root | PS1 image and entry | Reachable bytes | Detached bytes | Initial edits |
|---|---|---|---:|---:|---:|
| Earth 802ED7A4 | call 802EE584 | earth 80131A04 | 880 | 0 | 79 |
| Fire 802EEF98 | clone 802ED38C | fire 80133500 | 1,416 | 24 | 130 |
| Bridge 802EF1AC | clone 802ED3B8 | bridge 80133500 | 1,584 | 52 | 41 |

Fire's first comparison used the reachable range only. Bridge's used the extended range. In the pre-promotion census, the Fire and Bridge intervals were contiguous and closed. The ownership map classified 802EF520–802EF538 and 802EF7DC–802EF810 in their respective banks as detached returns. Both start after unconditional jumps back into their loops. The work package epilogue, reference and overlap checks found only restore/return sequences, no independent delay-slot or tail references, and the next entries exactly at the extended ends.

* Earth uses the same signed direction tests and three horizontal margins as PS1. Calling the bound getters before reading the actor coordinates and grouping the absolute distance and vertical tests restored the N64 schedule.
* Fire's PS1 counterpart supports seven iterations, a 0x3C stride and the sound update. The N64 build needs repeated stack reads and separate branches for the two reactions. Stock immediately uses the clone result, as in prison_b.c. Pool exhaustion has not been tested.
* Bridge's PS1 output helped distinguish the two parallel indices, the 0x48 and 0x3C strides and the one-based active index. The N64 process reads controller fields rather than five formal parameters. The two sound paths issue separate calls in C to preserve scheduling.
* N64 80080D40 reads a 20-byte message. The local union includes the entire message, although only some bytes have observed writes. Neither cross-platform similarity nor a successful match proves initialization of the remaining bytes.
