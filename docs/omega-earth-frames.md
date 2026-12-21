# Omega · Earth texture process

## 802F4AA4–802F517C · 1,752 bytes

Static evidence for USA file 9C. See the reproducible group walk in
[Earth transition actions](omega-earth-transitions.md). The stage 3
row at 802F59AC matches slot 180 in decoded package 33 hex. Each of
its six packed images has a 12-byte header and 4,096-byte payload.
At this size the two advance rules in 80037CD0 and 80038048 agree.
The producer puts six in the actor word and the first image pointer
in +714. Both are inherited by the cloned process as documented in
Task 13. In 80038048 the initial store and five loop iterations fill
the six entries at sp+10 through sp+27 hex, immediately before saved
s0 at +28. The forward and reverse loops both stay within this range.

The process calls the maintained 802F49D4 to choose the record, and
uses the signed offsets at +10 and +18 of each 0xB8-byte record.
The list at 802F597C contains 14 positive IDs, maximum 51, followed
by zero. Both flag passes index the 256-byte array at 801AE580. Keep
the first action check outside the timed loop and the separate tests
of the previous and current Y. The window extends through 80111E48
here. Setting its Y limit writes both bounds and that last word.
The actions at 802F4EC4, 802F4F18, 802F4F68 and 802F4FB8 respectively
target 802F3C74, 802F4010, 802F42A0 and 802F4478. All clone results
are ignored.

The b2a03e3 census ends at 802F5148. The last unconditional jump
returns to 802F4B00. Checked the 52 bytes of register restores and
return with `tools/workpkg.py` and found no static references into the
delay word or the epilogue. The next entry is the maintained 802F517C.

```sh
python3 tools/workbench.py check overlay_earth 802F4AA4 802F517C src/n64/overlays/earth/earth_omega_802f4aa4.c --dir build/check-802F4AA4
```
