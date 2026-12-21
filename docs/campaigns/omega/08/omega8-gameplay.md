# Fifteen resident entries recovered across builds

These five GCC 2.7.2 -O2 units add 2,096 bytes. The six player and
animation helpers have identifiable Trilogy counterparts. The two
additional coefficient writers, five trigger helpers and two pursuit
loops use independent US PS1 evidence. All reconstruction and matching
measurements use the US Rev. 0 N64 executable.

| N64 start | Exclusive end | Bytes | US PS1 start | Exclusive end | Observable contract |
|---|---|---:|---|---|---|
| 80030298 | 800302AC | 20 | 80042288 | 8004229C | Set period 3 |
| 800302AC | 800302C0 | 20 | 8004229C | 800422B0 | Set period 6 |
| 800302C0 | 800302D4 | 20 | 800422B0 | 800422C8 | Copy first actor slot |
| 800302D4 | 800302E8 | 20 | 800422C8 | 800422E0 | Copy second actor slot |
| 8002B0D4 | 8002B0F8 | 36 | 8003CC58 | 8003CC88 | Compare actor kind with a0 |
| 8002B234 | 8002B2B0 | 124 | 8003CDF0 | 8003CE78 | Poll input up to three times |
| 80026B70 | 80026BC8 | 88 | 80036934 | 8003698C | Write 16 coefficients scaled by 256 |
| 80026BC8 | 80026C28 | 96 | 8003698C | 800369EC | Write 16 coefficients scaled by 8,192 |
| 80034BD0 | 80034C00 | 48 | 800476D8 | 8004770C | Test actor Y |
| 80034C60 | 80034C8C | 44 | 80047770 | 800477A0 | Test scalar Y |
| 80034D80 | 80034E40 | 192 | 800478AC | 80047978 | Scan enabled boxes with a horizontal margin |
| 80034E40 | 80034E58 | 24 | 80047978 | 80047994 | Add and clamp above |
| 80034E58 | 80034E70 | 24 | 80047994 | 800479B0 | Subtract and clamp below |
| 8002F5CC | 8002F8C4 | 760 | 80041484 | 800417A8 | Approach and choose among four moves |
| 8002F8C4 | 8002FB08 | 580 | 800417A8 | 80041A18 | Approach and use the fixed sequence |

All fifteen were post-return leads at 00d9549. For each interval,
`workpkg.tail_references` over the entire body, skipping only that
body's own ROM offsets, found no external reference in the mapped
regions. No live caller, original prototype or gameplay reachability
is claimed. The [boundary criterion](../../tasks/task8c-handoff.md#evidence-standard-used)
used here is the independently compiled sequence of complete functions
with distinctive behavior and neighbors. Each entry follows a complete
return. The probe checks both flanking returns in each build.

## What the Midway comparison resolves

* The Trilogy ELF pair at 80010018 and 80010044 loads different
  periods and also invokes a palette helper. The Windows defaults are
  3 and 6. Keep the MKMSZ stores from the [N64 leaves](../../../../src/n64/resident/actors/animation_leaves.c).
  These write only controller +6A6, leaving the +6A8 timer intact.
  The next Trilogy pair, 80010070 and 80010088, helps identify the
  copies. N64 reads +63C and +648 into +714. PS1 uses +33C and +348
  into +414 and has an extra load delay per copy. Both builds end
  the preceding function with action 307 and selector 2. Both next
  functions pass the copied slot, -26 and -37. No palette or timer
  operation was inferred from the donor. See the canonical
  [rate and movement entries](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md).
* Trilogy ELF 8003D7FC and the [N64 comparison](../../../../src/n64/resident/combat/player_tests.c)
  share a full-word comparison to an unsigned halfword and return
  8000 on equality or 4000 otherwise. They occur between a tick
  comparison against 65 and an indexed lookup. PS1 uses the same
  actor +78 but a different controller offset. The polling sequence
  corresponds to Trilogy 8003DA50 and the existing [PS1 pair](../../../../ps1/panel.tsv).
  It follows the one-shot test and precedes the action 301 setup with
  arguments 2 and 4. Inputs come from controller +638 on N64 and +338
  on PS1. The mask 3000 wins over 9000. The third miss still waits
  one tick. Valid controller and input storage must persist across waits.

## Additional independent PS1 boundaries

* The [two writers](../../../../src/n64/resident/world/path_bases.c) close the adjacent 80026B70
  and 80026BC8 [boundary holds](../../../research/held-boundaries.md). The preceding
  0xD8-byte frame in both builds restores s4 through s0 at identical
  offsets. The same three 16-word coefficient writers follow in order,
  including the independently called N64 80026C28. All axis, scale
  and stride distinctions come from actual stores. Require a writable
  16-word destination and infer no return contract from a scratch v0.
* The [trigger helpers](../../../../src/n64/resident/world/trigger_limits.c) occur between the
  2D box check and the two-vector calculation with a 0x48-byte frame.
  The identical scalar Y tests at 80034C00 and 80034C60 also occur
  twice on PS1 with the X test between them. This ordering resolves
  an ambiguous shape match. Both scans use a 0x3C stride and check
  nonzero flag bytes, signed on N64 and unsigned on PS1. Box edges
  are inclusive. Require backing records and flags for the scan count.
  The clamps use signed comparisons after wrapping word arithmetic.
* The two [approach loops](../../../../src/n64/resident/unclassified/8002/approach_loops.c) begin after a
  0x30-byte frame that installs a restart target and precede a frame
  selecting animation 14. They have distinct 0x28 and 0x20 frames in
  both builds. Their final unconditional jumps at 8002F89C and 8002FAE4
  return to 8002F60C and 8002F900. N64 reachable extents are 728 and
  552 bytes. The detached 32- and 28-byte epilogues restore exactly
  the registers saved in each prologue. Both pass the closing jump,
  epilogue, reference and other-owner checks in [workpkg](../../../../tools/workpkg.py).
  No alignment bytes are counted.
* The first distance gate is asymmetric. With controller +6CE zero
  (+3CE on PS1), even a large negative separation keeps waiting.
  The subsequent test selects a run outside ±128 and stops at ±96.
  The first loop checks facing and branches at 64, 120 and 180. The
  second has a fixed call to 8002FB08. The initial draw bounded by
  32 is discarded. The later draw bounded by 256 gives 1–256, so
  the decrement loop is defined. Both need a valid current process,
  cached actor and live player actor at use across waits. A nonzero
  player controller alone does not prove the latter. Neither body
  consumes an allocation result. The separate 80003700 and 8005EF5C
  holds are unchanged.

## Verification

```sh
python3 tools/run_trace.py resident_pairs "$ROM" "$PS1"
python3 tools/trial.py "$ROM" animation_leaves player_tests path_bases trigger_limits approach_loops \
    segment_wp_80030208 segment_8003 segment_wp_8002b08c segment_wp_8002b0f8 segment_wp_80026c28 \
    segment_wp_80034c00 segment_wp_80034c2c segment_wp_80034c8c segment_wp_80034e70 actor_spawn \
    actor_lifecycle actions animation descriptor segment_wp_800343e8 segment_wp_8002ff50 segment_wp_80015f80
```

All 101 outputs matched in these 22 units. The [probe](../../../../tools/traces/actors/trace_resident_pairs.py)
uses isolated stock code from each image with synthetic caller frames.
It checks guarded memory writes, actor kinds including high argument
bits, 343 input schedules, trigger edges and wrapping clamps. The 32
movement traces per machine intercept all called helpers and compare
ordered calls through the next draw of 32. They script the gate, both
turn outcomes, motion and random values. They verify dispatch within
these two loops, without simulating the scheduler, motion helpers,
animation, real input timing or R3000 load delay behavior.
