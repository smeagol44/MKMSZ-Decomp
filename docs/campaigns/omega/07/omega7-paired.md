# Omega VII · Two resident entries with independent builds

[Task 8C](../../tasks/task8c-handoff.md#evidence-standard-used) permits independent
cross-build boundary corroboration. The [panel](../../../../ps1/panel.tsv)
identified both pairs. The [panel audit](../../../../ps1/task3/panel-audit.tsv)
records them as unbounded. This review adds the surrounding functions,
input and output contracts, and bounded execution evidence.

| N64 interval | US PS1 resident interval | N64 code bytes |
|---|---|---:|
| 8005ACA0–8005AE80 | 800777E4–80077A3C | 480 |
| 8005F54C–8005F6D0 | 8007CD5C–8007CF1C | 388 |

Ends are exclusive. Each entry has a fresh 0x28-byte frame after a complete
return, its own saved argument pair and return address, one return
restoring the frame, and a different next function. Both N64 ranges
are contiguous with no shared instructions or open edges. Plain GCC -O2
reproduces both without register bindings.

**No live caller is claimed.** Both N64 starts were `after_return` at
8f14f4a. The [PS1 query](../../../../ps1/ghidra/README.md) at 800777E4 and 8007CD5C
reports undefined code and no references. No external transfer to either
entry was identified. The evidence for a standalone function is the
independently compiled sequence on each platform, including both adjacent
boundaries. The supplied caller tests exercise the minimum observable
ABI. Original prototypes, in-game reachability and live argument ranges
are unknown.

## Coordinate capture

* Matched N64 8005AC2C and PS1 80077770 pass 0x2B333, -0x5A3D7, 0x7851,
  4 and -1 before their final call. Matched N64 8005AE80 and PS1 80077A3C
  both start with two controller pointers and pass 12. The enclosed
  routines use different saved registers for the loop constant.
* The two arguments are an origin with words at +0x2C/+0x30 and a word
  cursor incremented by two. Both set a timer to 48, wait one tick, poll
  masks 8000, 2000, 1000, 4000 in order, and exit on bit 8. Input and
  actor slots are +638/+6E0 on N64, +338/+3E0 on PS1. Both record the
  facing-adjusted X difference and reversed Y difference in two halfwords,
  then wait 30. No deliberate return value follows the wait. A valid
  controller/input/actor chain and two writable positions are required.
  Preserve wrapping word differences and signed right shift on N64.

## Three draws, one destination

* The predecessor pair 8005F368/8007CB4C already appears in the panel.
  The following 8005F6D0/8007CF1C pair starts with a 0x30-byte frame,
  a 256-entry palette request and the low half of the controller argument
  at +6F6/+3F6 respectively. The N64 successor has a clone site in
  [ice_projectile.c](../../../../src/n64/resident/combat/ice_projectile.c).
* Both pass their original two pointers to a final void update at
  8003A5F0/800564D4. The [matched N64 callee](../../../../src/n64/resident/mixed/combat.c) and
  [existing views](../../../../src/n64/include/triples.h) explain the fields. PS1 saves
  the two inputs in the opposite order. Both read limits at 18, 1A, 1C,
  mask off bit zero before taking the magnitude and use that bit to
  choose the range helper. All three halfword stores target +10. Keep
  that behavior even though successive draws overwrite earlier results.
  Valid output and spec records are required. No result is consumed from
  the final update by this body.

## Replay

```sh
python3 tools/trial.py "$ROM" capture_offsets triple_limits
python3 tools/paired_entries.py "$ROM" "$PS1"
```

The [probe](../../../../tools/paired_entries.py) uses each stock image separately.
It supplies entry, argument storage and return address, checks saved
registers and stack restoration, and replaces waits with scripted input
and the low-level random source with 23. It executes the range helpers
and final triple update. Each platform passed 32 combinations of direction
bits and facing plus five limit triples, including signed extremes and
zero. The checks cover timer writes, wait order, cursor and offsets,
draw bounds, ordered stores and the final update. They do not simulate
the scheduler, actual randomness, R3000 load timing or hardware.
