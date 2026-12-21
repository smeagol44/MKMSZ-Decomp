# Omega XII · Effect group construction

Global 8005EF5C–8005F368 adds 1,036 exact bytes and places the
15-entry switch at 800AD740. The 5f16fbc census has one unshared
range, no open edges and eight distinct switch destinations. The
[implementation](../src/effect_actor.c) uses the descriptive name
`effect_create_actor`. The old linker spelling remains for existing
callers. The [local result screen](../tools/trace_effect_constructor.py)
finds 31 direct sites overwriting v0 before use, nine reaching another
call and one Fire branch overwriting v0 on both successors. Callers
consume the current controller's actor slot.

[Omega XI](omega11-actors.md) documents group lifetime, failures
and the owner/follower schedule. The new result closes the remaining
unchecked owner-store issue under the [target address contract](../src/target_access.h).
It gives no extra lifetime guarantee for a supplied template. A nonzero
+6E0 must still identify a readable actor. The duplicate inherits
+04 through +117, including the original bounds pointer. Its controller
follows the global owner via +714.

The owner path acquires a palette from the supplied pointer plus four
and temporarily selects texture mode by resource index. Indices zero
and 14 retain the incoming mode. Index two selects mode two. All
remaining arms select zero. The saved mode is restored even on a negative
texture return. The [Fortress test](../tools/trace_fortress_mirror.py)
sets stage 9 and confirms that selector 8 with resource index two
uses file 93 slot 79, while selector 9 uses file 6A slot two.

## The final owner store

At 8005F2A0 a clone receives the actor. The constructor publishes
the result to 800B8D1C and to actor +04, even when zero. On failure
it removes the actor, clears current +6E0 and leaves palette and texture
busy. At 8005F2E8 it jumps to the epilogue with a word store of 1 to
owner +708 in the delay slot at 8005F2EC. Making this access volatile
moves it ahead of the jump and adds a nop in GCC 2.7.2. The separate
delay-slot form preserves the attempted store and its exact position.

The [probe](../tools/trace_effect_constructor.py) uses real actor and
controller allocators. With a free controller the latch succeeds under
both page policies. Without one, the flat writable test mapping sees
a word store of 1 at 708 hex. With writes prohibited the protection
hook records the same address, size and value. Unicorn 2.1.4 reports
the jump destination as PC after this exception. The test checks
the branch, slot, source registers and attempted write directly.
No hardware EPC, low page mapping or occurrence in normal play is
inferred. The tests also cover all switch indices, the default and
the separate failures of both group paths.

```sh
python3 tools/trace_effect_constructor.py "$ROM"
python3 tools/trace_effect_ownership.py "$ROM"
python3 tools/trace_fortress_mirror.py "$ROM"
python3 tools/trial.py "$ROM" effect_actor fortress_mirror
```
