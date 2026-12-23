# Task 12 — PS1-assisted N64 matching

Baseline 099d412. Use the [Task 3 scoped pairs](../../../ps1/task3/large-backlog.tsv) and the [local query command](../../../ps1/ghidra/README.md#agent-query-interface). PS1 observations are static leads. The N64 call sites, access widths and original code bytes decide the implementation. Each range below was contiguous with zero open edges and zero shared bytes before promotion.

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
* Fire's PS1 counterpart supports seven iterations, a 0x3C stride and the sound update. The N64 build needs repeated stack reads and separate branches for the two reactions. Stock immediately uses the clone result, as in prison_crusher.c. Pool exhaustion has not been tested.
* Bridge's PS1 output helped distinguish the two parallel indices, the 0x48 and 0x3C strides and the one-based active index. The N64 process reads controller fields rather than five formal parameters. The two sound paths issue separate calls in C to preserve scheduling.
* N64 80080D40 reads a 20-byte message. The local union includes the entire message, although only some bytes have observed writes. Neither cross-platform similarity nor a successful match proves initialization of the remaining bytes.

## Promotion limits and replay

The first stage revision (#62) promotes Earth alone. The Bridge follow-up below supersedes its sound hold. Its draft went from 79 edits to 17, 11 and zero. With the first three resident matches this adds 3,068 maintained bytes. All eight trials cover the 7,672 reachable bytes plus the 76 detached bytes. At that checkpoint 4,680 bytes were excluded.

* Fire and Bridge initially had unresolved message initialization, including a path around setup in Fire. Fire also uses an unchecked clone. No guard or additional writes were introduced.
* 80047E10 (876 bytes, PS1 800706A0) went from 58 edits to 33, 12, 7 and zero. The three phases and selector are comparable. N64 writes offsets 0x684 and 0x688 where PS1 uses 0x384 and 0x388. The trial uses partial word views and assumes a successful clone.
* 80044CB4 (728 bytes, PS1 8006D1B4) went from 45 edits to 13, 6 and zero. Both versions branch at 501 and change palettes. N64 scheduling required moving the counter initialization, using conditional expressions and binding the palette base to register 2 in the trial. The clone result is dereferenced immediately.

Run from the repository root with the standard toolchain and local stock ROM.

```sh
d=experiments/task12
python3 tools/workbench.py check global 80044CB4 80044F8C $d/global_80044CB4.c --dir build/task12-clean/80044CB4
python3 tools/workbench.py check global 80047E10 8004817C $d/global_80047E10.c --dir build/task12-clean/80047E10
python3 tools/workbench.py check overlay_fire 802EEF98 802EF538 $d/overlay_fire_802EEF98.c --dir build/task12-clean/802EEF98 --ld $d/overlay_fire_802EEF98.ld
```

## Structural follow-up

Mark checked the next three rows for conflicts. All three N64 ranges were closed, contiguous and unshared. Each has independent direct calls and no external transfer to an interior instruction in the flow census.

| N64 entry | Call sites | Scoped PS1 lead | Bytes | Assisted edits |
|---|---|---|---:|---|
| Temple 802EE9B8 | 802EEE38, 802EEE94 | temple 80132BD4 | 668 | 0 |
| Wind 802F2A68 | 802ECF14 | wind 80137258 | 580 | 65 → 0 |
| Global 80003E68 | 80003E4C, 80007FDC | resident 80016714 | 808 | 19 → 12 → 0 |

Before inspecting PS1 output, all three unmodified N64 workbench drafts failed compilation. After comparison and manual N64 reconstruction all three first typed drafts compiled, one immediately exact. This measures the combined workflow. A manual N64-only control would be needed to separate the PS1 contribution.

* Temple's duplicate switch labels resolve into sequential state tests. PS1 also shows the fallthrough from -1 to 1. N64 uses two persistent addresses 0x18 apart. Each 20-byte transfer fits before the next object. These are external overlay records with no new stack storage or assumption of zero initialization.
* Wind shares the seven parallel updates. N64 confirms the 0x48 stride, signed halfword load every four bytes and seven 0xB8 records. All seven tables have a sentinel at pair four in stock. Using the pair layout from wind_stage_events.c fixed the loop schedule. Both clone results are discarded.
* Global shares the four calls to the 80005D74 counterpart and distance thresholds. The N64 signed halfword loads at +0x6D2 replace two padding bytes in the controller view. PS1 uses +0x3D2. The restart paths use the existing N64 macro. Keeping the horizontal difference inline fixed register allocation.

## Bridge follow-up — which bytes reach the sound engine?

This adds 1,636 bytes, including the verified 52-byte detached return above. The three remaining trials total 3,044 bytes outside coverage. All addresses below refer to N64. These checks are static, with no claim about playback or the values of unused stack bytes.

* In Bridge, setup at 802EF1FC dominates both sends (802EF21C and 802EF554). The buffer occupies stack offsets 0x20–0x33. The state pair at 0x10 and the halfword at 0x38 are outside it. The maintained 80064EC8 writes the word 11 and fields at +4, +5 and +8 (halfword). The first send overwrites both bytes with zero. The loop either zeros both or assigns the distance-dependent byte and the 800650EC result. Neither path replaces the mask or halfword.
* Setup passes the pointer through 80080A88 and the fifth argument of 8007EC4C to 8007E90C. The latter reads the mask at 8007E9C0. For mask 0x0B its only payload loads are 8007E9E4, 8007EA0C and 8007EA5C. The pointer is read-only on this path.
* Queue opcode 11 is separate from the coincidentally equal mask. 80080D40 submits four bytes and then 20. On success 80084628 uses the unsigned byte copy at 800845A0. The 80084718 dispatcher indexes 800A8050 by four times the opcode. The stock pointer at 800A807C selects 80080D8C, which reads four and 20 bytes and passes the latter through 80080DC8 to 80080ADC.
* 80080ADC checks the word at +0. Bits 1, 2 and 8 (mask values) enable the +4 and +5 bytes and the +8 halfword at 80080B2C, 80080B94 and 80080C10/1C. The +6, +10, +12 and +16 reads require masks 4, 16, 32 and 64 respectively. None is set. The source retains the entire 20-byte transfer without filling or interpreting the unused bytes.
* Fire can skip setup before its first send. Its mask cannot be inferred from Bridge. The allocation holds are unchanged.
