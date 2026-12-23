# Omega XI · Process stack and encounter contracts

## Accessory probe on the borrowed stack

Global 8003C5CC–8003C6D8 is one 268-byte function. The name
[pad_probe_accessory](../../../../src/n64/resident/platform/pad_accessory.c) is descriptive. Intake
at 3c0686b found 21 external direct calls, including the [pause
resume](../../../../src/n64/resident/runtime/pause_menu.c) call at 800163B4, plus recursion at
8003C6A0. No interior entry or shared tail was found. The 11-entry
[switch](../../../../config/switches.tsv) at 800AD660 explains the transfer at
8003C684. GCC 2.7.2 reproduces both the full text and the 44-byte vector.
Only the text counts toward matching.

[Omega IX](../09/omega9-actors.md) established the return values of the two
[wrappers](../../../../src/n64/resident/mixed/controller_io.c). The caller clears both flags each
time through. Results from 80001C90 select these paths.

| Pak result | Additional test | Return | Enabled word |
|---|---|---|---|
| 0 | — | 0 | 800A0314 |
| 2 | Probe recursively on the restored process stack | Recursive result | From retry |
| 3 or 4 | — | 6 | Neither |
| 10 | 80001CBC returns zero | 1 | 800A0318 |
| 10 | 80001CBC returns nonzero | 2 | Neither |
| Other | — | 1 | Neither |

Thus a return of one alone cannot establish pulse support.
[Save write](../../../../src/n64/resident/save/save_write.c) proceeds on zero. The pause path
ignores the result and keeps the flag side effects.

The [arena peek](../../../../src/n64/resident/world/arena.c) returns cursor + 8. The stock routine
saves its post-prologue SP to cursor + 0x2008, then runs the wrapper
with SP equal to cursor + 0x2000. The second call borrows this same
space again, always after restoring the first SP. Each wrapper subtracts
0x18 and saves ra at frame + 0x10. The two service prologues (8008CB60
and 8008D2F0) subtract another 0x70 and 0x88 respectively. The parked
word overlaps the wrapper's incoming argument home area at entry SP + 8.
Neither wrapper uses that slot. A changed calling convention or compiler
can invalidate this contract. The recursive path consumes another 0x20
on the original stack per attempt, with no retry limit.

The fixed-register C is specific to this compiler and ABI. Empty
constraints capture SP and delimit the two stack changes. The volatile
top lives in the controller frame and is read before each borrow.
Pinning the intermediate in t0 keeps the decrement separate from the
SP assignment. Removing the tie shortens the text by eight bytes.
There are no SP-relative local accesses between each handoff and
restore, apart from the explicit load of the parked word and the
callees' own frames. A port must represent this operation explicitly.

No arena space is reserved. The [canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
reports a spill into region data in a modified Wind configuration. The
[bounded test](../../../../tools/traces/platform/trace_pad_accessory.py) separately places a
synthetic cursor exactly 0x2000 below the arena end and observes the
parked SP **eight bytes above** that end. The test demonstrates the
absence of a guard. Neither observation establishes an overrun during
ordinary stock gameplay.

The test executes original instructions with synthetic controller and
arena memory. It models SDK returns, checking the actual arguments,
stack boundaries, flags and restored context across 15 paths plus the
overrun case. It does not model hardware, the nested service bodies,
scheduler timing or exhaustion by unbounded retries.

```sh
python3 tools/run_trace.py pad_accessory "$ROM"
python3 tools/run_trace.py actor_contracts "$ROM"
python3 tools/trial.py "$ROM" pad_accessory controller_io save_read save_write save_panels stage_save stage_panel pause_menu password_screen pad_menus
python3 tools/register_constraints.py
python3 tools/semantics.py
```

## Particle contracts and the last held global boundary

The [three historical holds](../../../research/held-boundaries.md) now have independent
evidence. For the final one, 8003A2E4–8003A2F0, the N64 census alone
was insufficient. Intake at 3c0686b shows a 12-byte leaf with one
terminal return, no shared flow, no interior transfer and no open edge.
The adjacent 80039564 has three indirect calls. Its contiguity alone
does not establish the left boundary.

The SLUS-00476 executable gives this parallel neighborhood. Addresses
are local to each platform.

| N64 start | PS1 start | Evidence |
|---|---|---|
| 80039564 | 8005548C | Loads the emitter from controller +6F4 or +3F4 respectively. Calls +7C, +74, +78 in that order. Both routines post-decrement +30, release an actor and exit. |
| 8003A2E4 | 800561C8 | Immediately after a complete restoration of ra, fp and s0–s7 and release of a D8 or C8 hex frame. Reads a signed halfword at +0A and compares it with −1840 in the return delay slot. |
| 8003A2F0 | 800561D4 | Signed particle age at +20 compared to emitter lifetime at +34. |
| 8003A300 | 800561E4 | Updates three halfword velocities, increments age, then applies the new velocities. |
| 8003A370 | 80056254 | A fresh 0x20-byte frame follows the three leaves. |

The three leaves together are 35 identical instruction words after
accounting for endianness. That sequence occurs once in each executable
search, with different preceding code generation. Both cutoff entries
return the expected value for all 65,536 signed inputs. The second leaf,
unlike the first, is independently referenced in both games. The
[comparison](../../../../tools/traces/actors/trace_particle_contracts.py) checks corresponding
records in each bank, including the two Earth records. All 20 pairs
agree on the six words from +34 through +48. No inspected block
references the first leaf by absolute address. Keep its numeric label
and a minimum input view. A possible alternative particle lifetime test
is a hypothesis. No active caller or Y-coordinate contract is claimed.

### What the 20 N64 records establish

The [earlier callback evidence](../../tasks/task8c-handoff.md) locates the process
and argument transfer. [Earth](../../../../src/n64/overlays/earth/earth_flying_monk.c) and
[the resident uppercut](../../../../src/n64/resident/combat/uppercut_particles.c) now use the same
[emitter layout](../../../../src/n64/include/triples.h) as the callback implementations.
The process reads its argument after a four-tick wait. At 800395CC it
requests 96 bytes per slot, with separate contiguous runs of 44-byte
nodes, 36-byte geometry records and 16-byte color records. The free
list uses node +28. On an emission pass +3C bounds attempts and +44
is the unsigned ceiling for a 1–10 draw. Zero disables emission.
The +38 delay is post-decremented, including the zero pass. The +30
process countdown is independent of each node's +20 tick count.

| Callback | N64 callers or recorded scope | Effect |
|---|---|---|
| +7C, initialize | 80039A50 | Runs after unlinking the free head, pushing it on the live list, clearing age and frame, and seeding coordinates and velocity. |
| +74, expired | 80039A78 | All 20 use 8003A2F0. Signed age strictly above lifetime recycles the node to the free list. Equality still runs a step. |
| +78, step | 80039AD4 | Runs for a retained node, including the initial pass. Always receives both node and emitter. |
| 8003A300 | Water, Bridge and Fire, also 80056640 and Earth 802ECF78 | Ignores the second argument. Its old one-argument definition conflicted with both direct callers. |
| 8003A370 | Two Wind records | Uses pre-increment age and lifetime 46 to add a circular displacement about the updated base position. |
| 8003A4B8 | Temple and Wind | Advances the image frame on odd previous ages. 80039B0C wraps the frame index. |
| 8003A540 | Fortress and Prison | Reflects vertical motion past half the spread, using the configured Y acceleration to set velocity. |
| 8005662C and Earth 802ECF64 | Separate resident and Earth records | Apply ordinary motion, then clamp Y relative to +1E minus emitter Y and reverse half its velocity on crossing. Identical output bytes have distinct ownership. |

The initializer at 8003A5F0 chooses fixed or randomized acceleration
per axis. Earth 802ECE30 randomizes velocity first. Fortress 802ECE30
instead scatters X and Z and assigns upward velocity. Earth 802ECE9C
and Temple 802F174C use a signed X bias of 50 and independently sample
X acceleration. Resident 800565B4 adds an upward bias of 34. The
[uppercut caller](../02/omega2-earth.md#resident-80056780) writes the bounce
height at +1E and the emitter origin at +4C through +54.

The probe executes N64 setup through free-list construction. It skips
graphics setup and resumes at the emission test, forcing one attempt,
one available node, threshold ten, and a fixed random word. It tests
all 13 scoped callback entries with original descriptors, then compares
equality and expiry. Allocation and waits are modeled. This checks the
record contract without claiming all records are launched in play.
It does not prove safety under concurrent reuse of a shared record.

**Keep 80039564 in assembly.** The actor allocation at 8003985C feeds
a store to actor +7C at 80039880, before the null branch at 800398B0.
The probe separately stops before that store with an empty and a
nonempty actor list. The empty case has base zero. Actual actor supply
after the initial wait remains open. None of the descriptor evidence
settles that obligation.

```sh
python3 tools/run_trace.py particle_contracts "$ROM" "$PS1_ZIP"
python3 tools/stage_peers.py "$ROM" "$PS1_ZIP"
python3 tools/paired_entries.py "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" combat earth_pillar earth_omega_802f029c earth_segment_b earth_wp_802ece9c earth_wp_802ecf64 fortress_segment_b motion segment_8003_b segment_wp_8003a370 segment_wp_800565b4 segment_wp_8005662c temple_wp_802f174c triple_limits uppercut_particles
```

## Global 800604CC remains an isolated trial

[This 912-byte trial](../../../../experiments/omega11/burst.c) now matches in
isolation. It is excluded from the production manifest and all progress
totals. Four volatile local snapshots preserve the endpoint spills
and reloads. Removing the qualifier yields 876 bytes. The qualifier
models code generation and does not imply concurrent updates.

The [launcher probe](../../../../tools/traces/actors/trace_burst_contracts.py) follows 19
adjacent address constructions in CPU regions, checks the target
argument at the clone entry after its delay slot and reports 20 distinct
scoped requests. Thirteen appear directly in the intake process census.
The extra seven include 8004F3F0 via shared flow, 8005674C reusing
s0 across a modeled clone and wait, Bridge 802EE3F0, 802EE5C0,
802EEA78 and Fire 802EF43C, 802EF8C8. These local instruction slices
use scratch destinations and establish neither complete caller
coverage nor reachability from gameplay.

Like the [Water burst](../10/omega10-effects.md), this process writes the
parent address to successor +6F4 after **every** clone attempt. Here
the process takes the stream from bank +F8C. It selects a different
palette when the source actor's +78 halfword is 0xE, 0xF or 0x14
through 0x18. For small positive requests, once the live count plus
request reaches 58, the attempt count becomes 57 minus live count
with a floor of **one**. The count includes parked controllers. At
64 the last free controller suffices, but at 65 the process still
tries once. The Water sender's persistent successor argument does
not extend to these launchers.

The probe executes [8004F0B4 through the clone at 8004F164](../../../../src/n64/resident/combat/hit_reactions.c)
using synthetic player bounds, then dispatches the requested burst
directly. It skips the caller's intervening work. It uses original
pool and actor code, file 87 and a successful palette and texture
stub. The 24 cases cross six live counts (49, 50, 56, 57, 64, 65)
with zero or 32 parked controllers and with or without an existing
successor. Every fixture starts with all 65 records accounted for.

* The request for eight becomes 8, 7, 1, 1, 1 and 1 respectively.
* At 65 with a successor, its prior +6F4 is overwritten and the
  parent publishes one outstanding child although none was created.
  At 65 with no successor, the probe stops at 800607A0 with base zero.
* At 64 the child can itself lack a copy actor. Its exit returns
  the controller to the free list without decrementing parent +680.

These are synthetic constraints, independent of nested pause input.
A parked chain is still reachable. No stock-play route to exhaustion,
permanent stall or invalid access has been established here. Promotion
requires proving that the store base exists across the actual dispatch
routes, including intervening waits and list changes.

```sh
python3 tools/workbench.py check global 800604CC 8006085C experiments/omega11/burst.c --diff
python3 tools/run_trace.py burst_contracts "$ROM"
```
