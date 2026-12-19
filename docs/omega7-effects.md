# Resident stage callbacks

## Trigger height · 8003AEE8 to 8003B004, 284 bytes

The [Task 8C lead](task8c-handoff.md) is confirmed on USA Rev. 0.
Three independent ROM table reads yield this same resident address
in zero-based slot 4. Each [scan](../src/stage_triggers.c) loads a
word indexed by four times the slot, calls through v0, copies the
trigger index from s0 into a0 in the delay slot and ignores the result.

| Bank | Table | Pointer | jalr |
|---|---|---|---|
| Earth | 802F5DA8 | 802F5DB8 | 802F01DC |
| Prison | 802F26A8 | 802F26B8 | 802F2010 |
| Fortress | 802F174C | 802F175C | 802F0B64 |

The census gives one closed unshared interval between matched
8003AEAC and 8003B004. The return at 8003AFFC and its delay slot end
the leaf. [Trigger and floor views](../src/trigger_switch.h) retain
strides 0x3C and 0xB8. A nonzero +20 with zero +24 gates the latch
on player controller +6B2. Otherwise the height pair updates directly.
Both paths shift the unsigned height word and subtract the view offset
modulo 2³². The word at 80111E24 aliases window +1C.

[The GCC 2.7.2 -O2 source](../src/trigger_height.c) retains the existing
plain declarations. A v0 binding keeps the table load ahead of the
o32 index calculation. Empty memory inputs keep the two flag stores
in order without introducing volatile declarations or executable code.

```sh
python3 tools/trial.py "$ROM" trigger_height stage_triggers segment_wp_8003aeac segment_8003_b
python3 tools/register_constraints.py
```
