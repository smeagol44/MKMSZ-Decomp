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
census class is `after_return`. See [stage_start.c](../../../../src/n64/resident/world/stage_start.c),
[the bank map](../../../../config/overlays.tsv) and `build/process_entries.tsv`.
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
python3 tools/workbench.py check overlay_water 802F24E8 802F26EC src/n64/overlays/water/water_music.c --debug
python3 tools/workbench.py check overlay_water 802F26EC 802F2818 src/n64/overlays/water/water_contact.c
```

## Splash process and its resident child

Two more verified intervals use the same fresh-load root and GCC -O2.

| Scope and interval | Reachable | Tail | Total |
|---|---:|---:|---:|
| Water 802F1A30–802F1ED8 | 1,140 | 52 | 1,192 |
| Global 8005FEBC–80060100 | 580 | 0 | 580 |

* Water 802ED4F0–F4 builds 802F1A30 in s0, copied to a1 at 802ED4F8
  and 802ED514 for the clone calls at 802ED500 and 802ED518. The
  first supplies the player actor and controller at +0x6F4 and +0x6F8.
  The second zeros +0x6F4 and the child instead looks for type 2.
  If missing, the child waits and retries. The argument words are
  later reused for the outgoing position. The outer loop keeps rereading
  the live +0x6F4, even after those writes.
* The splash path ignores the clone result. At 802F1E0C–10 a1 is
  8005FEBC when 802F1E48 clones it. The renderer and motion tests also
  use the value built at 802F1BD0–D4 in s6, for example at 802F1C68
  before 802F1C8C. The four-clone loop still draws both random values
  after the fourth iteration. Splitting the x load from its displacement
  and computing the surface before the two actor writes restored GCC's
  stock temporary-register choices.
* The resident child reads the inherited position, countdown, channel
  value and selector index at 8005FEEC–8005FF1C. Its three volatile
  locals reproduce the position words stored at sp+0x10..+0x18 and
  reloaded after allocation. The qualifier is a reconstruction choice.
  It reuses the selector address variable for the offset loaded there.
  It advances once before testing the signed old counter, then waits
  three ticks before each subsequent advance. Actor creation failure
  calls 80028564 without releasing the palette or texture first, exactly
  as at 8005FF84–90. The matched [process exit](../../../../src/n64/resident/mixed/controller.c)
  resumes the scheduler or remains in the terminal loop.
* Both baseline ranges are closed, unshared and contiguous, with no
  conflicting `workpkg.occupied` interval. The Water jump at 802F1E9C
  returns to 802F1A88. Its delay slot and the following 13-word restore
  and return sequence have no `workpkg.tail_references` hits. The next
  process is independently cloned at 802F1814 and 802F1928.

```sh
python3 tools/workbench.py check global 8005FEBC 80060100 src/n64/resident/actors/splash_effect.c
python3 tools/workbench.py check overlay_water 802F1A30 802F1ED8 src/n64/overlays/water/water_splash.c
```
