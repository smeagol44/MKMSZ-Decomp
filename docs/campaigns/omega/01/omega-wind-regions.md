# Omega · Wind region process

Wind 802EDF30–802EE2F0 adds 960 bytes. Wind entry 802ECE30 passes
it as a class 0x15 process to the clone allocator at 802ED300.
The pre-promotion census on b2a03e3 shows 912 contiguous reachable
bytes with no shared bytes or open edges. The remaining 48 bytes
are a detached return. The unconditional jump at 802EE2B8 goes
back to 802EE014. The 12 tail words pass the work package epilogue
test, including a single return and its delay slot. The reference
scan found no entry to the jump delay slot or tail. No other
census, frontier or maintained extent overlapped. The next entry
is 802EE2F0.

The table starting at 802F6098 contains one pair (667, 656) and a
-1 terminator. The 0x48 stride and signed halfword at offset
0xB8BA follow the same region block as wind_stage_events.c. Its initial flag
clear at 802F688A uses a signed byte declaration. This process
reads the same byte unsigned. The 0x3C record at index 15 accounts
for offsets 0x384 and 0x388. The forward and reverse loops deliberately
test different indices. In the wait loop use a separate counter and
test the value before decrement, including the wait with count zero.
Three logical tests on the reverse transition produce the original
combined comparison.

Recheck from the project root using the stock ROM.

```sh
make census
python3 tools/workbench.py check overlay_wind 802EDF30 802EE2F0 src/n64/overlays/wind/wind_region_step.c
```
