# Fortress encounters and rewards

**Static and implementation evidence.** The [encounter process](../../../../src/n64/overlays/fortress/fortress_encounters.c)
adds 3,024 bytes at ROM 000C32A8. The Fortress file 9E clone at
802EF29C supplies the complete entry 802EFDA8, including the two
instructions that read the progression halfword before frame setup.
The +8 label 802EFDB0 in the external comparison is inside this
body, as [Task 3](../../tasks/task3.md) found. The census reaches the full
interval ending at 802F0978 exclusive. No open edge, shared bytes
or detached epilogue.

## Evidence for the row layout

[The shared table](../../../../src/n64/include/fortress_encounters.h) begins at 802F15B8.
A 0x18 stride indexes the encounter coordinates, two region pairs
used by the initializer, the trigger byte selector and the resource
arguments. The slot at +10 hex is a pointer to an address word. All
three stock pointers are nonzero and aligned. The process uses the
same slot to rewind on exit, even when a matching stage selector
skipped the entry load. The contents on that path come from outside
the local setup branch. The code leaves this behavior intact.

| Index | Entry trigger | Asset file | Address slot | Stub ID |
|---:|---:|---:|---:|---:|
| 0 | 51 | 31 | 800C25B8 | 22 |
| 1 | 52 | 29 | 800C255C | 24 |
| 2 | 53 | 28 | 801AE714 | 23 |

The first two entry tests and the third use opposite horizontal
ranges. Only the first two test controller +6B2 on entry. Both
animation loops use the first region ID at 802F15AC as their frame
count source across all three encounters. The sound helper receives
the word at region +30 hex even though the helper uses that argument
as an X coordinate.

Class 2 and 3 lookups test for a controller before reading the
associated actor. The process follows the original pointer after
the successful search. The later type test does not prove identity
or continued ownership. The C retains the original lookup, waits,
third-room cleanup and reload order. Clone results are ignored.
The allocation path uses the numeric [arena](../../../../src/n64/resident/world/arena.c) contract.
Reward records keep the actor's fixed-point X and clear only bit
0x8000 of the parameter. No claim of runtime safety or success.

## Bare-return call views

The calls at 802F02C4 and 802F06F8 set one word for 80064ABC.
The calls at 802F02E0 and 802F0708 set two for 80064AA4.
The pairs at 8006AA70/8006AA80 and 8006BC30/8006BC40 have the
same shapes and use the same second word from 802E7270. The
additional direct calls at 800657A8, 800657D4 and 800657E0 set
both words for 80064AA4. The updated [stubs](../../../../src/n64/multi_scope/stubs.c)
accept those words and remain bare returns. Fortress consumes no
return value. The separate 80065668 path uses the surviving v0
register after stub calls. That behavior is outside this match
and no C return value has been inferred.

## Verification

Use the clean USA input. Each workbench comparison below passed
twice with fresh directories. The two existing stubs add zero
coverage. This process and the [initializer](omega-fortress-init.md)
and [lifts](omega-fortress-lifts.md) together add 5,964 bytes.

```sh
make census
grep 802EFDA8 build/process_entries.tsv
grep -E '80064AA4|80064ABC' build/flow.tsv
python3 tools/workbench.py check overlay_fortress 802EEF50 802EF304 src/n64/overlays/fortress/fortress_init.c
python3 tools/workbench.py check overlay_fortress 802EF564 802EFD2C src/n64/overlays/fortress/fortress_lifts.c
python3 tools/workbench.py check overlay_fortress 802EFDA8 802F0978 src/n64/overlays/fortress/fortress_encounters.c
python3 tools/workbench.py check global 80064AA4 80064AAC src/n64/multi_scope/stubs.c
python3 tools/workbench.py check global 80064ABC 80064AC4 src/n64/multi_scope/stubs.c
```
