# Omega · Wind overlay

All addresses here refer to the N64 Wind bank. Starting on b2a03e3,
the stock census lists each entry below as contiguous, with zero
shared bytes and no open edges. The stated exclusive ends meet the
next entry. These are static results from GCC 2.7.2 at -O2.

| Entry | End | Bytes | Entry evidence in Wind |
|---|---|---:|---|
| 802F38E8 | 802F3B20 | 568 | Calls at 802F4008 and 802F51B0 |
| 802F5290 | 802F5534 | 676 | Call at 802F3B74 |

## Attack sequences

* At 802F38E8 both branches execute the inner loop at least once
  before checking its result. The per-character table lookup loads
  a word at +0x3C. Widening the unsigned halfword return of 8002BA04
  immediately avoids a second mask after the distance test. Keep the
  repeated velocity clear and 0x4F call after the 30-tick wait. The
  first argument is a pointer, as passed by 802F4E2C and used by
  802F3698. The caller 802F3EEC forwards the same o32 word as an int.
* At 802F5290 the two incoming words follow 802F3B20. The first is
  passed to 802F3698 as a velocity pointer. The second is the vertical
  target. The signed local passed to 802F4BB4 is set on both sides of
  the position test. Explicit branches for that store and a bounded
  loop with an early exit reproduce the stack store and allocation
  of the two comparison constants. Slots 0x76 and 0x77 use existing
  resident 80064C18 and 80064D78. Neither routine in this unit creates
  a local sound message or dereferences a new allocation.

Recheck with the stock ROM and the normal project toolchain.

```sh
make census
python3 tools/workbench.py check overlay_wind 802F38E8 802F3B20 src/n64/overlays/wind/wind_attacks.c
python3 tools/workbench.py check overlay_wind 802F5290 802F5534 src/n64/overlays/wind/wind_attacks.c
```
