# Omega XIII · Launch reactions and the shared fragment grid

## Launch and exclusion

The [previous reaction analysis](../01/omega-launch-reactions.md) establishes
two entries in the strike table, their arguments and their separate
airborne tails. The names in [launch_reactions.c](../../../../src/n64/resident/combat/launch_reactions.c)
are descriptive. Uppercut 800507D0 and reaction 12 at 80052898 can
launch the same three class-15 hex children. This investigation follows
the first request, 80061700. The [companion tests](omega13-companions.md)
run the same chain with live mirror and XY children. The [PS1 comparison](../10/omega10-effects.md)
independently identifies the paired owner and kind checks at 8007F168.
All layout, timing and failure observations below are N64.

Action 610 hex, a free gate, a non-player owner and a one in the
800A130C byte table indexed by actor kind are required. Tier six or
higher plus positive controller +6B8 admits the request. Kind 11 also
qualifies independently of those two tests. The parent writes its
own address to +714 for the grid, then replaces **its own copy** with
the package pointer for 80060A3C. Insertion immediately after the
requester puts the later sibling first. On the next pass the parent
launches 80061220. The requests bracket a decrement of the
actor-slot count in the order grid request, decrement,
mirror request, one-tick wait, XY request. Actor +F8 is a signed
halfword index into eight-byte 801AE720 slots. The non-11 path also
decrements the +4 count after the third request and waits 10,000 ticks.

[The gate](../../../../src/n64/include/model_grid.h) at 800A1620 is a target word with
distinct users. Zero permits launch. One inhibits it in Temple's
[final gate](../../../../src/n64/overlays/temple/temple_gates.c) and [Wind](../../../../src/n64/overlays/wind/wind_encounter.c).
A grid that passes its own busy check stores the **owner address**.
For other kinds than 11 it clears the owner's +654 halfword even before
this check. Three overlay loops compare the exact address returned
by 80028510. The sentinel one blocks launches but does not skip an
enemy. Ordinary stage/view initialization, continue and menu paths can
also clear the word. This gives no guarantee that the owner survives.

| Scope | Lookup JAL | Gate load | Effect of equality |
|---|---|---|---|
| Prison | 802EEFD8 | 802EEFF0 | Skip [crush and removal](../../../../src/n64/overlays/prison/prison_crusher.c) |
| Prison | 802F165C | 802F1674 | Skip [panel damage and reaction](../../../../src/n64/overlays/prison/prison_gates.c) |
| Temple | 802EFFBC | 802EFFD4 | Skip [removal or pushback](../../../../src/n64/overlays/temple/temple_crushing_column.c) |

## Stock replay

Run `python3 tools/run_trace.py model_grid "$ROM"` with the research
dependencies. The [probe](../../../../tools/traces/actors/trace_model_grid.py) executes twelve
lookup slices through the first branch destination, four parent vetoes
with forced busy child entries and two empty controller-list cases.
With a supplied empty list **all three requests can fail**. Both non-11
launchers still decrement the count twice and park for 10,000 ticks.
The grid never starts, +654 survives and the actor remains active.
This is a synthetic shortage, with no frequency or reachability claim.

Six runs execute the original scheduler, both launch branches across
three tick inputs, the clone, actor, list and release routines, the
grid including 60 context saves and the kind-11 wake when applicable.
The fixtures supply action and kind 10 or 11, a non-player controller,
stage 6, 10,000 XP for kind 10 and zero for 11. Sound, the uppercut
shake and random draws are stubbed. Sibling texture and palette calls
return failure. The kind-11 reset gets palette handle 128. That owner
also executes [80028958](../../../../src/n64/resident/actors/actor_transitions.c), the X shift in
the [canonical actor notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md).
It subtracts 19000 hex and applies at most one positive and one negative
32000 hex correction for kind 11. This takes X from 10000 to 29000
hex here. It is not a general modulus.

Pass zero launches the grid. Pass one starts the owner's long wait.
[Dispatch](../../../../src/n64/resident/mixed/controller.c) subtracts one plus the supplied extra
ticks, saturates an expired wait and only visits the controller once
per pass. The excess cannot shorten its next wait.

| Extra ticks | Grid exit pass | Kind-11 decision entry |
|---:|---:|---|
| 0 | 120 | Still asleep |
| 1 | 60 | Still asleep |
| 2 | 60 | 51 |

The last row is consequential. A single 150-tick wait expires before
60 waits of two. [Retrace](../../../../src/n64/resident/runtime/retrace_input.c) increments the
counter and [the frame loop](../../../../src/n64/resident/runtime/frame_loop.c) waits for at least
two in its display-enabled branch. This makes that counter input
plausible. It does not demonstrate a particular fight. At pass 51 the
fixture reaches 800328FC and restarts into 80003B54. The probe parks
that controller at stock 80061F44 instead of simulating subsequent AI.

## What survives an interruption

Six separate injections before pass 20 exercise the scheduler at extra
two. All except cancellation finish the same 60 waits. The grid retains
the controller address, independently of the clone's inherited actor.
After removing the model actor it loads the saved slot's **current**
+6E0 at 80061ECC and reads that actor's kind at 80061ED0.

| Injection | Stock result in the fixture |
|---|---|
| Four additional mode-3 passes | Neither wait counter advances. Normal dispatch then completes the grid. |
| 8002E078 installs 80061F44 on the owner | The continuation changes in place. Grid cleanup still removes the kind-10 pair. |
| Release both original slots | The free lists retain readable payloads. Cleanup requests removal again. Neither inactive slot is found. |
| Reallocate both slots, write kind 11 | The new pair survives even though the old kind was 10. |
| Reallocate the owner with a different actor of kind 10 | The replacement pair is removed despite original kind 11. The clone's inherited actor word still names the old slot. |
| Remove only the sleeping grid controller | No cleanup runs. The model actor and gate remain published through pass 60. |

The last three are forced counterexamples to generation ownership.
The N64 pool records are persistent storage. Cleanup requires the
sampled slot to contain a readable actor pointer, including when the
grid's own temporary allocation fails. There is no protection against
a non-actor successor, a reused controller stack or later writes to the
gate. The tests cannot establish general safety after arbitrary teardown.

## Exact builder and renderer

[80061700–80061F44](../../../../src/n64/resident/render/model_grid.c) matches all 2,116 bytes.
The [shared producer descriptor](../../../../src/n64/include/model_effects.h) is the same
48 hex bytes as the two earlier XY/XZ builders. The grid leaves its
layer zero. Its 64 raw faces, color blocks and velocity triples live
at 800B8D20, 800B9620 and 800B9A20. Their strides are 36, 16 and
six bytes. The grid stores actor +9C and +9E in corners zero and one.
The halfwords at +6E and +70 supply width and height. Render bit 10
hex reverses X and the top UV order. Each lower pair of positions and
UVs coincides. Preserve both writes. In the [renderer](../../../../src/n64/resident/render/model_quads.c)
the first three points alone determine winding.

Two more fixture runs pause after the first dispatcher pass and draw
the live controller model through 80019114 and 80019228. The check
supplies an identity view and mode zero, a 48 by 96 source and fixed
random word 8FF hex. The stock range reductions yield velocities
(256, −11520, −256), so each piece first moves (1, −45, −1). The two
top corners then move one eighth of their remaining XY distance toward
corner three, with arithmetic rounding. Both facings publish 64 nodes.
The test checks all 512 vertices, including packed UVs converted to
five-bit fractional units, RGB, mode alpha and coincident lower corners.
This exercises queue creation, without running the RSP.

### Individual N64 access review

The [low-store fixture](../../../../tools/traces/actors/trace_model_effects.py) runs for both
kinds, both actor-list states and all three page modes. At 80061BD0
the stock allocator's result plus 98 hex receives a word, entry SP
minus A8 hex. The 80061BD8 branch tests that same allocation result.
Its slot at 80061BDC stores 80 hex as a halfword at +8C. A protected
page stops the first failed-allocation write. Delaying protection to
the branch isolates the second. With a writable page, zero allocation
skips insertion, all waits and temporary removal, then reaches the
owner kind check on the separate saved slot. The failed result is never
an actor input there. No hardware translation or ordinary exhaustion
is inferred. Keep the [per-site conditions](../12/omega12-low-access.md)
and rerun `make target-access ROM="$ROM" PS1="$PS1_ZIP"` after changes.

### Compiler reproduction

The [Omega XII draft](../12/omega12-models.md) is still reproducible with
its private-input recipe. Inlining the V shift in each UV expression
avoided the a0/a1 exchange and associated store rescheduling. The
remaining two instruction edits moved just the initial V clear.
GCC's loop pass introduced a face pointer and byte offset **after**
that clear. Naming both induction variables moves the clear to the
right of both initializations. Advance the pointer before the scalar
index to fill the original branch slot. Swapping their increments
leaves two displaced instructions. The tied operands preserve distinct
forms of the same address. Every value has a local C definition.
Removing any one of the four register bindings changed the linked
result. Check with `python3 tools/trial.py "$ROM" model_grid model_effects launch_reactions`.
