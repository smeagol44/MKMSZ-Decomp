# Omega XIII — Ice Clone and the kind-12 defeat

A snapshot of position still carries an actor link. The link can
outlive its actor, and a later occupant can supply the facing bit for
a new particle. A different consumer in the defeat sequence follows
a released slot's X. These are observations about N64 pool storage.
There is no claim of normal gameplay reachability or visible damage.

## What is inherited

See [controller allocation](../11/omega11-lifetime.md), [the previous contact
tests](../12/omega12-contact.md) and [the two constructors](../../../../src/n64/include/effect_spawn.h).
A successful 8002830C links the new controller immediately after the
current one. It copies the actor at +6E0 and the argument words starting
at +6F4. It does **not** initialize +680, +684 or +688 for these calls.
The same offsets serve different purposes at different entries.

| Entry | Inputs on this route | Consumer behavior |
|---|---|---|
| 80040FEC | +680 signed Y offset | 80047160 takes XYZ from the inherited slot and calls 80046F74. The child adds the offset to its new actor's Y. |
| 80040A4C | +680 direction, +6E0 actor | Same constructor. The sign selects facing and multiplies the random X speed. |
| 8003FDD0 | +680 count, +684 controller, +688 Y offset | Reads the linked controller's actor once at 8003FDF8, takes XYZ at 8003FE04–0C, checks count after each wait of nine and forwards the position to successful children. |
| 8003FC04 | +6F4/+6F8/+6FC snapshot, +6E0 inherited slot | Calls 80046F74 directly. XYZ can be independent of the actor supplying facing. |
| 8003C070 | +6F4 initial count, +6F8 slot, +6FC/+700 X limits | Reads that actor slot's X before each wait of two. Clamps and writes both X bounds of the shared trigger window. |

The constructor reads +8C at 80046FB4 before replacing the current
actor, saves bit 0x10, then uses the new actor for XYZ, Z reduced by one,
and render 0x40 OR that bit at 8004711C. Its callers must distinguish
failure to allocate the controller from the later exit paths for a
missing actor or negative texture result. The constructor does not
return a failure flag. The wrapper 80047160 copies XYZ first. Both
take the same seven o32 arguments, with height, texture output and
palette offset in the stack arguments. The source keeps the class-specific
meaning of +680 local. Existing field names such as records are storage
views and do not imply that the payload is a pickup.

## Scheduler experiment

Run `python3 tools/run_trace.py ice_slots "$ROM"` with research dependencies.
The stock [Fire pair](../../../../tools/traces/stages/trace_fire_freeze.py) supplies player
and class-2 kind-12 opponent. The probe sets extra ticks to two per
dispatch. Indices below start at zero and count scheduler calls,
not rendered frames. It forces the indicated action with 80032CD4,
parks the other participant, and omits a full stage, actor motion,
human input, presentation and sound. It executes the scheduler,
allocator, animation, constructor and removal code. The host never
dereferences a guest address.

* **Ice Clone.** Install 80059750 on the player. For early contact
  place the opponent at X 8. At pass 11, 80059D6C launches 8003FDD0
  with the clone as owner, count eight and Y offset −0xA00.
  80059BEC launches another class 0x100 effect and waits six.
  The emitter captures position and the first particle starts in
  pass 11. Removal and controller exit occur in pass 13.
  The second particle starts in pass 14, using the released controller
  slot. It reads facing while the old actor is the free-list head,
  then obtains that same actor address. All eight children receive the
  snapshot even though the original owner has gone away.
* **Oscillation and expiry.** Start the rival at X 1000. After 42
  checks, 80059C80 begins on pass 52. Moving the rival to X 8 before
  pass 53 reproduces the same sequence with release at 55 and reuse
  at 56. Leaving it distant gives 42 + 36 checks, cleanup at 88 and
  release at 90 without an emitter. The cleanup path alone cannot
  establish a hit.
* **Kind-12 defeat.** Set the opponent's +654 to zero and install
  80054038. The stock route sets action 0x502 and passes through
  80056D50 to 80040D08. The window follower and pickup waiter start
  in pass zero. Three offset effects launch on passes 65–67. At 137
  the later-inserted snapshot runs before the alternating spawner.
  Fourteen snapshot particles start through pass 176. All twenty
  alternating children start by 156. On pass 185 the owner releases
  its actor and exits, **then** 8003C0FC samples X from that slot in
  the same dispatch. The actor was returned to the pool. No claim
  about how long the follower persists across a real stage transition
  follows from the two post-release samples.
* **Controlled replacement.** Repeat each contact and the defeat.
  Immediately after the release dispatch, allocate through 800245A4,
  require the same slot, set render to 0x10 and X to 0x445566.
  The second Ice Clone particle now receives 0x50 instead of 0x40,
  without changing its position input. The follower writes 0x20000
  to both X bounds on pass 186 instead of zero. No interruption,
  allocator override or game fix is needed for the original free-slot
  reads. The deliberately substituted occupant is synthetic.

## Child stores and acceptance

Run `python3 tools/run_trace.py defeat_children "$ROM"` and the repository's
`make target-access` check. The [site rule](../12/omega12-low-access.md)
applies separately to each row below. All are four-byte writes.
A failed allocation supplies a base of zero. The indicated operation
is still attempted. There is no later caller-side dereference of the
result as a controller. The N64 memory instructions and the pinned
compiler are part of this contract.

| Store PC | Child and offset | Source | Ordering |
|---|---|---|---|
| 80040EC4 | 80040FEC +680 | −0x5000 | delay slot of wait at 80040EC0 |
| 80040EE0 | 80040FEC +680 | −0x2800 | delay slot of wait at 80040EDC |
| 80040EF4 | 80040FEC +680 | −0x7800 | before the second animation loop |
| 80040F64 | 80040BC8 +6E0 | current actor | delay slot of next clone call at 80040F60 |
| 80040F78 | 8003FDD0 +680 | 14 | first store after the final allocation |
| 80040F80 | 8003FDD0 +688 | −0xA00 | second |
| 80040F88 | 8003FDD0 +684 | current controller | delay slot of 800556A4 call at 80040F84 |
| 80040C0C, 80040C38 | 80040A4C +680 | −1, +1 respectively | first store per request |
| 80040C1C, 80040C4C | 80040A4C +6E0 | current actor | delay slots of waits at 80040C18 and 80040C48 |

The store probe checks the sequence of calls and writes for every
initial free count from zero to seven or twenty respectively. It
uses real allocations, synthetic pool heads, a writable low page
and a protected rerun for every undersized case. External services
including waits are modeled and children do not execute here. The
first protected low store interrupts that path. Later stores through
the same zero base are observed only in the writable case. The
two earlier clones in 80040D08 need no result-dependent write.
The second takes the count 1000 and bounds ±0x20000 by inheritance.

For the new 740-byte body GCC 2.7.2 schedules the two kind-specific
sound setups correctly with the first increment and second counter
initialization **after** their respective calls. Moving either
counter across a call can change the order of actor loads. See the
[register inventory](../../../register-constraints.md) for the two clone-result
bindings. The 188-byte spawner was already exact. Its revised spelling
preserves even the redundant writes to an inherited slot and earns no
new matching credit.

## Bottom reload

The [XII trial and command](../12/omega12-contact.md) still give 644 bytes
with two different instructions. At 80059EB8 and 80059EBC the load
from SP+10 and the following comparison use v1 where the game uses a3.
Limiting a register-bound Y local to a block from this load to the
last test still moved both earlier MFHI results and their subtractions
from a3 to t0. Tying the local to itself or retaining it with an empty
input did not repair that trade. Using a volatile spilled bound or
keeping the right edge alive through the final test also failed to
improve on the baseline. Inspect allocation of the reload separately
from the two divisions. The scheduler results above establish neither
a matching implementation nor a capacity guarantee for this caller.
