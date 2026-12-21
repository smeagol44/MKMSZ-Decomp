# Projectile and projection checks in the resident image

Nine more post-return candidates now have matching GCC 2.7.2 C
covering 1,632 bytes. Each row shows independent boundaries in the
two US builds. Ends are exclusive.

| N64 start | End | Bytes | PS1 start | End | Observed operation |
|---|---|---:|---|---|---|
| 80049E10 | 80049E60 | 80 | 8007284C | 800728A0 | Search other controllers by actor tag |
| 8004CF80 | 8004D05C | 220 | 80075CB4 | 80075DA4 | Test directional screen edge |
| 8004D18C | 8004D1B4 | 40 | 80075ED8 | 80075F0C | Test linked controller bit 2 |
| 80024878 | 80024B00 | 648 | 8003452C | 8003478C | Transform three words with translation |
| 80027E60 | 80027E90 | 48 | 80037CA0 | 80037CC4 | Project signed X displacement |
| 80027EC0 | 80027F3C | 124 | 80037CE8 | 80037D78 | Check projected Y range |
| 80027F3C | 80027FB8 | 124 | 80037D78 | 80037E08 | Check projected X range |
| 80028084 | 80028128 | 164 | 80037F84 | 80038028 | Set four pairs of corner bytes |
| 8003ACB0 | 8003AD68 | 184 | 80056BF8 | 80056CB8 | Decrease then increase a target word |

The [paired boundary standard](../../tasks/task8c-handoff.md#evidence-standard-used)
applies. These are discrete functions in distinctive sequences across
independent builds. A full-body scan with `workpkg.tail_references`
skipping each body's own ROM range found no external references.
No live invocation, original C prototype or MKMSZ symbol name follows
from this evidence.

## Midway projectile sequence

The Trilogy N64 ELF in `MKTRILOGY_source_N64.tar.gz` provides a
specific control-flow and neighborhood comparison for the last two
[projectile predicates](../../../../src/n64/resident/combat/projectile_tests.c). To inspect it
locally, set TRILOGY_ELF to the private `MKTRIL~1/MAKE/MKTRIL~1`.

```sh
mips-linux-gnu-objdump -d --start-address=0x8007eaac --stop-address=0x8007edb0 "$TRILOGY_ELF"
```

* Trilogy `proj_onscreen_test` (8007EB28) sits between a strike check
  and projectile setup. Both MKMSZ versions have the same ordering.
  The previous function calls the strike routine with a1 zero and
  masks its result. The next saves the actor in the current controller
  and stores a3 at actor +4. Observe the shared four-way dispatch on
  bit 1 and a signed direction word. Trilogy uses +24 and +0C, MKMSZ
  uses +64 and +14. When flagged, both select right or left extent
  according to direction. Trilogy uses a signed halfword viewport
  and a right limit of origin +319. MKMSZ uses a negated **word**
  offset and tests right edge strictly above origin −360 or left
  edge at most origin +360. Those helpers require live bounds. The
  plain path retains signed halfwords and inclusive tests against
  origin or origin +319. The X high half is +2C on N64 and +2E on
  PS1. The second signed quantity is +84 in both.
* Trilogy `q_his_react_flag_set` (8007ED80) follows the two lineup
  functions and an intervening game-specific character test. It
  dereferences +3C0 and tests mask 4 in halfword +3FA. In MKMSZ,
  the lineup ending with the XY adjustment leads straight into the
  flag check. Require a live linked controller. The offsets are
  +640 and +6BE on N64, +340 and +3BE on PS1. Both builds then
  have a separate empty return, excluded here. The Trilogy name
  suggests the flag's purpose but cannot prove its MKMSZ meaning.
* The earlier controller search uses independent MKMSZ evidence.
  It follows a 0x20-byte frame ending with controller termination
  and precedes a 0x30-byte frame saving a2 and masking a0. Actor
  +72 equal to 2 selects type 0x800, otherwise 0x700. The actual
  search excludes the current controller and matches all 16 bits.
  All three predicates yield 0x8000 on success and 0x4000 on failure.

## Projection and controller contracts

* The [integer transform](../../../../src/n64/resident/math/split_vector.c) occupies a distinct
  frame between another three-word transform and actor list removal.
  Its N64 predecessor uses floating point. PS1 uses integer arithmetic
  there. The new pair is distinctive in both versions. It computes
  **two separate** signed dot products for each matrix row, one with
  the signed low halves and one with the signed quotients truncated
  toward zero after division by 65,536. Wrap each sum to 32 bits
  before shifting right 12. Shift the high result left 16 and add
  the low result plus the corresponding word from +14, +18 or +1C.
  This differs from one full-precision matrix multiply, particularly
  for negative values. All input components are sampled before writing
  any output, so an in-place transform works. N64 saves s0–s6 in a
  0x20-byte frame. PS1 uses a 0x30-byte frame with spills. The N64
  match uses the same debug profile as adjacent 80024754. Keeping
  full-word quotients disrupted register allocation. A short quotient
  and an inline dot helper left three missing nops. The macro preserves
  the desired scheduling with the same arithmetic.
* A record walk with stride 0xB8 precedes the [X projection](../../../../src/n64/resident/math/axis_value.c)
  and its [transposed sibling](../../../../src/n64/resident/math/segment_wp_80027e90.c). Both
  use the existing debug scheduler profile. The [range checks](../../../../src/n64/resident/math/axis_tests.c)
  follow, then the three sorting calls. Preserve wrapped products
  and signed shifts. Only the range checks use absolute displacement.
  If the magnitude of the product has low 12 bits at least 0x800,
  apply an extra step away from zero **after** the arithmetic shift.
  A negative result can therefore fall below the mathematical floor.
  Both bounds are inclusive, with the upper one passed at sp+0x10.
  N64 evaluates both comparisons. PS1 branches on the first failure.
* The [corner writer](../../../../src/n64/resident/math/quad_offsets.c) is adjacent to a layer-2
  allocation sequence in each build. The eight byte stores at +0C,
  +0D and three further pairs at stride 12 distinguish this from
  the preceding list sort on N64 and extra PS1 clipping code. Reversed
  signed coordinates decrement the respective starting byte value.
  When clamped to zero, the span also drops by one. An endpoint at
  or beyond 256 causes **one** further decrement, even if the resulting
  byte wraps. The local view describes only the touched fields.
* The [stepping body](../../../../src/n64/resident/unclassified/8003/step_controller.c) is the middle of
  three 0x28-byte frames starting at 8003ABF8, 8003ACB0 and 8003AD68
  on N64 and 80056B38, 80056BF8 and 80056CB8 on PS1. The first
  adjusts +6F8. The others adjust +6FC in opposite orders. PS1 uses
  +3F8 and +3FC. This function subtracts before adding, waits two
  ticks after each store and reloads the target after suspension.
  It clears the completion word before termination. Require live
  target and completion storage. No general termination guarantee
  is inferred for arbitrary step sizes or concurrent writes.

## Verification

```sh
python3 tools/run_trace.py projection "$ROM" "$PS1"
python3 tools/trial.py "$ROM" split_vector view_vector axis_value axis_tests quad_offsets projectile_tests step_controller \
    segment_wp_80027e90 segment_wp_80027d50 segment_8002 segment_wp_80028000 controller \
    segment_wp_80049d14 segment_wp_8004cf3c segment_wp_8004d05c process_launch \
    segment_wp_8004d1bc segment_wp_8003abf8 segment_wp_8003ad68
```

All 50 linked functions in these 19 units match. The [paired probe](../../../../tools/traces/render/trace_projection.py)
checks flanking returns and saved registers, executes real controller
search and extent helpers, and tests exact screen and range boundaries,
in-place vector transforms, negative shifts, word wrap, guarded corner
writes and step overshoot.
Only wait and termination calls are intercepted. The latter returns
synthetically to exercise the epilogue. The probe establishes local
behavior under synthetic inputs, without modeling scheduler internals,
gameplay reachability or PS1 load delays.

## Remaining short leads outside coverage

| N64 | Probable PS1 | Evidence | Remaining difference |
|---|---|---|---|
| 8003433C | 80046D58 | Scan controller types 2–5, exclude action 502, test nearest below 0x20000 against player facing | Four differing words in 172 bytes around the facing comparison |
| 8002EBE0 | 80040A5C | Kind 10 selects speed 0xB0000 instead of 0x90000, lookup (0, 16), set period 2 and sign from render bit | PS1 uses one saved temporary. The N64 target uses two and a distinct mask sequence |

Both are static candidates. Neither is in the manifest or the paired probe.
