# Damage as caller-owned state

The resident interface in [damage.h](../../../../src/n64/include/damage.h) replaces incompatible
declarations across the callers. 8002E1FC is an integer-returning routine
with a **mutable** halfword argument. It does not own the storage. Cancelling
damage writes zero even when the caller will ignore the return value.
Actor flag 0x800 and controller Formula each divide the current unsigned
amount by two, discarding the remainder. Shield, action 0x504 and actor
kind 29 suppress it. Only the word at 8009F740 also tests controller
identity against the player pointer. The meaning of that word outside
this branch is open.

Health at +654 wraps to 16 bits before the signed test. Nonpositive
results clamp to zero and return 0x8000. The other return, 0x4000, includes
hits doing zero damage when health is positive. For instance, synthetic
HP 1 minus 65535 leaves 2. This boundary check says nothing about normal
damage magnitudes. The actor is read even on cancellation.

Run `python3 tools/run_trace.py damage "$ROM"` for 768 stock-code combinations,
a four-call sequence reusing one amount (31 → 15 → 7 → 0 → 0) and 24
Earth dispatches. The important distinction is **when the caller reloads**.

* Water patrol and Bridge frame hazards retain storage across attempts.
  Removing Shield cannot restore an amount already cleared. Earth wall
  spikes instead clear their local after contact regardless of the result.
  Keep this signed local and pass its unsigned counterpart view at the
  boundary. Making it unsigned changed GCC's shift, truncation and loads.
* At difficulty 2, 80068DC4 with +6B2 clear requests 8 normally or 4 for
  actions 0x700 and 0x701. Formula changes these to 4 and 2 respectively.
  Exactly 4 installs 80053988. Other amounts, including zero, install
  80068D14. Thus Formula swaps both choices. The probe starts at child
  entry, supplies randoms, wait, successful construction and bounds,
  then checks real health, saved entry and both replacement arguments
  at 8002E078 for HP 1 and 100. It stops before switching stacks.
* For 80069730 the animation branch uses the **base** amount before the
  call. 8006B2BC clears player argument 6 on the first successful test
  at frames 20–22. [The grab](../../../../src/n64/resident/unclassified/8006/earth_grab.c) sets it at frame 44.
  These select 25 and 50 respectively. After damage the handler checks
  health directly following a second arc. Its class 0x15 shake request
  temporarily borrows the actor slot for the value 1. This is an argument
  transfer, so a generic child cannot assume that every inherited slot
  contains a usable actor.

The last comparison is static evidence from matched bodies. See also
[Earth setup](../01/omega-earth-encounter.md), [Fire contacts](omega13-stages.md)
and the [action 0x504 schedule](omega13-animation.md). A held action can
suppress damage without suppressing a caller's subsequent contact response.
These probes use synthetic state and do not establish gameplay frequency.
