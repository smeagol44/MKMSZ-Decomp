# Omega XIII · Contact effects and ownership

[The Omega XI hold](omega11-process.md#global-800604cc-remains-an-isolated-trial)
concerned a store after an unchecked clone. [The new body](../src/contact_burst.c)
retains it under the [site review rule](omega12-low-access.md). No global
capacity assumption is needed. The independently assigned name is
`spawn_contact_burst`, global 800604CC–8006085C exclusive (912 bytes).
The preceding splash ends there, the following child is a separate
clone entry and the burst returns through its own epilogue. Four volatile
locals retain the compiler's endpoint spills. The original trial remains
reproducible with its address alias.

## Which record is inherited?

The [launcher survey](../tools/trace_burst_contracts.py) still finds 20
scoped calls. This count comes from specific address constructions, so
it need not be exhaustive. For example:

- [8004F034](../src/hit_reactions.c) clips a quarter from either vertical
  end of the player bounds and asks for eight particles. [8004F280](../src/segment_wp_8004f280.c)
  uses full bounds of the current actor and requests fifteen on stage 8.
  Other stages pass a different argument layout to 8005ED88.
- [Bridge](../src/bridge_zones.c) writes the **controller address** into
  the first child's +6E0. Its second request supplies an actor. In the
  [Prison](../src/prison_b.c) and [Temple](../src/temple_b.c) scans a
  caller can remove the actor before dispatch. A slot can have stale or
  replacement contents. The burst samples only an aligned halfword at
  +78 of a nonzero incoming record, before requesting an actor of its own.
  Values 0xE, 0xF and 0x14–0x18 select 800B1994. Otherwise it uses 800B1950.
  There is no basis for interpreting the controller's stack bytes as a
  live actor tag. The sampler is target-specific.
- [Uppercut](../src/uppercut_particles.c) starts
  [800566AC](../src/segment_wp_800566ac.c). Its repeated endpoints put
  both groups at one origin with unequal X biases depending on facing.
  The second group sees 800A1614 set to 0x10 before the launcher resets
  the global. Both groups can outlive the launcher.

## The successor store and later ownership

In the pinned build the call at 80060788 can return zero. The subsequent
loads take the current controller and its **actual next link**. At
800607A0 a word store writes the current address to successor +6F4.
This is an ordinary instruction outside a delay slot. The volatile target
expression models that attempt, including unsigned addition from a zero
base. An old successor can be unrelated. If there is no successor, only
a writable synthetic page allows the low store in this probe. A protected
page faults at that PC, with the actor already inserted, both handles held
and no new count published. This establishes neither N64 translation nor
gameplay reachability. There is no further dereference of the failed
result. The owner publishes the attempt count to its own +680, sleeps
one tick, then alternates three-tick waits and advances of its own source
until the count clears. It never tests the allocator result to award credit.

[The new replay](../tools/trace_burst_lifetime.py) uses XI's seeded pools,
the 8004F0B4 player launch slice, a synthetic subject, file 87, the stock
scheduler, palette, texture, animation, actor and controller code. Other
processes sleep. Dispatch numbers start at zero and are not video frames.

- With 64 live controllers and two free actors, the one child finishes
  on pass 48. The owner removes the source on 49 and releases the two
  handles on 51. If only the source fits, the child exits without a
  decrement. At 65 live, a writable successor store also leaves one
  outstanding. Both failures still hold the source and handles on pass
  64. The test repeats with 32 parked controllers included in the count.
- Removing a sleeping child bypasses its actor cleanup and debit. Removing
  the owner and immediately reusing its slot for a sleeping process leaves
  the source linked. The child debits the replacement's seeded counter
  from seven to six on pass 48. The pointer records an address without a
  generation check. These are deliberate interventions, with no identified
  ordinary route to these schedules.
- An early texture failure drops the palette immediately. A failed source
  allocation still waits two ticks before releasing both handles.
- With the launcher entry substituted and both facing inputs tested,
  two groups of six actors expose render words 0x1040 and 0x1050 on pass
  four. The palette has two references. Both sources have disappeared by
  pass 51 but the second reference persists until pass 53. Actor removal
  and handle release are distinct events.

Recheck with the private image and [target access suite](omega12-low-access.md#recheck-every-admitted-unit).

```sh
python3 tools/trace_burst_contracts.py "$ROM"
python3 tools/trace_burst_lifetime.py "$ROM"
python3 tools/trial.py "$ROM" contact_burst segment_wp_8006085c segment_wp_800566ac uppercut_particles hit_reactions segment_wp_8004f280 bridge_frame_hazards bridge_zones contact_reactions earth_crush earth_floor_drop earth_platform prison_b temple_b wind_c
```
