# Resident stage callbacks

## Trigger height · 8003AEE8 to 8003B004, 284 bytes

The [Task 8C lead](../../tasks/task8c-handoff.md) is confirmed on USA Rev. 0.
Three independent ROM table reads yield this same resident address
in zero-based slot 4. Each [scan](../../../../src/n64/multi_scope/stage_triggers.c) loads a
word indexed by four times the slot, calls through v0, copies the
trigger index from s0 into a0 in the delay slot and ignores the result.

| Bank | Table | Pointer | jalr |
|---|---|---|---|
| Earth | 802F5DA8 | 802F5DB8 | 802F01DC |
| Prison | 802F26A8 | 802F26B8 | 802F2010 |
| Fortress | 802F174C | 802F175C | 802F0B64 |

The census gives one closed unshared interval between matched
8003AEAC and 8003B004. The return at 8003AFFC and its delay slot end
the leaf. [Trigger and floor views](../../../../src/n64/include/trigger_switch.h) retain
strides 0x3C and 0xB8. A nonzero +20 with zero +24 gates the latch
on player controller +6B2. Otherwise the height pair updates directly.
Both paths shift the unsigned height word and subtract the view offset
modulo 2³². The word at 80111E24 aliases window +1C.

[The GCC 2.7.2 -O2 source](../../../../src/n64/resident/world/trigger_window.c) retains the existing
plain declarations. A v0 binding keeps the table load ahead of the
o32 index calculation. Empty memory inputs keep the two flag stores
in order without introducing volatile declarations or executable code.

```sh
python3 tools/trial.py "$ROM" trigger_height stage_triggers segment_wp_8003aeac segment_8003_b
python3 tools/register_constraints.py
```

## Two-pass motion · 8003A990 to 8003ABF8, 616 bytes

The [resident process](../../../../src/n64/resident/render/geometry_height.c) follows the restored
frame of [8003A694](../02/omega2-motion-inputs.md). Its entire closed range
ends with jr ra at 8003ABF0 and a delay word, immediately before the
matched reverse-order variant. Seven calls to 8002830C pass this
entry in a1. The process consumes no argument registers or return
value. Controller +6F4 identifies the target, +6F8/+6FC supply signed
bounds, +700 is the step, +704 points to the completion flag and
+708 supplies a signed low half. The target's +6F8 is a Y word.
Updates wrap and wait two ticks. Four GCC 2.7.2 -O2 register bindings
keep loaded values live across calls. No incoming register is inferred.

* [Water](omega7-water.md) registers it at 802F0CC0, 802F0E3C and
  802F1138 on slots 0, 3 and 5. The earlier completion wait excludes
  failed initial geometry clones. Stage 2 skips both the floor read
  and sound, including the final send.
* Fire 802EDCE0 clones 8003A694 at 802EDD54. With the three triples
  at 802F1738, calls 802EDEF8 and 802EE01C pass slots 0 and 1 after
  the parent already reads their +704 lists. Call 802EE0B8 passes
  slot 1. Before the next yield the parent reads slot 2 at 802EE0CC.
  Slot 2 cannot have succeeded after slot 1 failed in the uninterrupted
  clone loop. Thus normal execution through that read into scheduling
  requires both. This proves no safety property of the parent itself.
* The [alternate](../../../../src/n64/resident/unclassified/8006/segment_wp_80065428.c) and
  [debug](../../../../src/n64/resident/unclassified/8006/debug_opponent.c) routes use the single triple
  at 800A43EC. Call 802EDDC4 immediately follows geometry setup.
  Failed allocation leaves the head empty through this motion launch.
  The target remains in its indefinite motion loop. Stage setup calls
  8002EC78 → 8002ECF4 → 8002EF3C to publish player_actor before launch.

### Fire address and message evidence

The stage-5 path reads the first signed halfword in the target's
floor list. The normal first two lists start with 11 and 24.
The alternate list starts with **−1**. Both [stage](../../../../src/n64/resident/world/stage_start.c)
and [debug](../../../../src/n64/resident/world/stage_start_w1.c) setup pass file 41 as geometry.
The [parser](../../../../src/n64/resident/render/scene_parser.c) publishes the floor base at byte
192, after three 60-byte walls and three words. Subtracting 184
therefore reads byte offset 8 inside the same file. Keep the o32 byte
address calculation and avoid a negative C array index.

The Fire-only link symbol covers 802F1908–802F191C (exclusive) inside
the 802F18C0–802F1930 fresh-load clear. [Task 13](../../tasks/task13.md)
established the 20-byte transport. Normal setup at 802EDEAC, 802EDFD0
or 802EE06C targets this same shared storage. 802EE15C can also reuse
it before the previous child runs. The alternate launch bypasses
setup and leaves +708 equal to the wall-list pointer 800A43E8.
Preserve the actual resulting argument 43FB. No assumption of a
particular previous mask or valid playback slot is required here.
Only bytes 5 and 4 are written during motion and only 4 on exit.

The [bounded check](../../../../tools/traces/audio/trace_geometry_sound.py) runs the
alternate parent through its first wait at capacities 0–2, then
checks the first pan and send arguments on success. Six synthetic
cases test both step directions and completion in Fire and Water.
Pan and send returns are stubbed for continued execution. This
does not execute the scheduler, audio driver or player setup.
No allocator hold or downstream sound hold changes.

```sh
python3 tools/run_trace.py geometry_sound "$ROM"
python3 tools/trial.py "$ROM" geometry_height water_motion geometry_motion segment_wp_8003abf8
```
