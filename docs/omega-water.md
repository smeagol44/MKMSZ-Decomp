# Omega • Water processes

This is static evidence for the USA Rev. 0 Water bank only. At baseline
`b2a03e3`, `make census` reports each reachable range below as contiguous,
unshared and closed. Ends are exclusive. Tail bytes are included in each
total and are counted once.

| Entry | End | Clone site | Reachable | Tail | Total | Profile |
|---|---|---|---:|---:|---:|---|
| 802F24E8 | 802F26EC | 802ED71C | 480 | 36 | 516 | GCC -O2 -g |
| 802F26EC | 802F2818 | 802ED528 | 264 | 36 | 300 | GCC -O2 |

## Root and tail checks

The stage 2 entry 8000F7D0 on its fresh-load path loads file A1 at
8000F8C4 into 802ECE30. When the selector differs from 6, the call at
8000FDF8 targets 802ED0F8, which supplies these entries in a1 to
8002830C. This independently anchors the caller even though its local
census class is `after_return`. See [stage_start.c](../src/stage_start.c),
[the bank map](../config/overlays.tsv) and `build/process_entries.tsv`.
No assumption about a stage change on the skip-load path is needed.

For both functions the last reachable jump returns to the loop
(802F2524, 802F2718 respectively). The detached intervals in
`build/ownership.tsv` contain only saved-register restores, stack adjustment,
return and delay slot. The next entries have their own incoming references.
The baseline `workpkg.occupied` scan found no overlapping range.
`workpkg.tail_references` flags the following possible references to the
tails or their preceding delay slots. These require manual review. The
automatic rejection rule has not changed.

* 800100FC builds 802F26D0 for a fill through 802F2720 at 8001010C.
  The same straight-line path loads **Prison** file 9F at 800100CC.
  The branch that skips the load also skips this fill. See 8000FF28 in
  stage_start.c and the filling loop at 80070710 in actors.c.
* The proposed 802F2800 addresses at 8002A89C and 80046DA8 combine
  unrelated definitions. The upper half at 8002A868 is overwritten by the
  load at 8002A86C. At 8002A894 the source becomes the actor x coordinate
  (+0x2C), to which the delay slot adds 0x2800. Likewise 80046D7C is
  overwritten at 80046D80 and 80046DA4 reloads x before 80046DA8.
  Neither addition addresses the Water return sequence.

## Reconstruction notes

* 802F24E8 alternates 0x227 and 0x226. Before each call the shared
  802C1870 buffer receives mask 0x100 and byte 1 at +11, as in
  800655EC. The source uses the established global byte-array view and
  signed volume conversion. Both loop branches test the **old** counter
  before the decrement in the delay slot. Each fade therefore scales
  126 through −1 inclusive after the initial 127. Retaining the initial
  post-decrement and using the per-unit debug profile reproduces both
  multiplication nops. Without `-g` the same source is eight bytes shorter.
* 802F26EC waits four ticks and retries on a missing type-2 controller.
  Otherwise it clears render bit 0x800, indexes 0x3C-byte triggers and
  sets +0xEC and bit 0x800 on the first qualifying overlap. The first five
  words supply 80034B6C's box view. The second test passes the full
  trigger and the bottom coordinate minus 0x10800 to 80034C00. Keeping
  the early wait and continue lets GCC merge the wait paths in stock order.

## Replay

With the standard toolchain and a local authenticated baserom.z64, run
`make census` and then the following commands. The workbench compares
the complete relocated intervals, including all detached bytes.

```sh
python3 tools/workbench.py check overlay_water 802F24E8 802F26EC src/water_music.c --debug
python3 tools/workbench.py check overlay_water 802F26EC 802F2818 src/water_contact.c
```
