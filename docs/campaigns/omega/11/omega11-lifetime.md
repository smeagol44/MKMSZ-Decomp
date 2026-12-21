# Which controllers can be stranded?

The original game can isolate **47** running Water jobs behind one
inventory controller. It can also isolate jobs which have never run.
Both observations come from ordinary controller inputs. The bad quit
and the consequences below require a **conditional** step in these
experiments. Neither stock overlap trial reproduced a nested pause.
See [Omega X](../10/omega10-isolation.md) for the reason callback order matters.

## Three different tests

Run from the repository root on little-endian Linux with the research
Python dependencies, g++, a local Mupen64Plus-Next libretro core and a
directory containing libretro.h. The [driver](../../../../tools/traces/stages/trace_stage_lifetime.py)
compiles a [headless adapter](../../../../tools/traces/stages/trace_stage_lifetime.cpp) in temporary
storage. Each case boots a fresh process with an empty save directory.
Only the stock ROM accepted by tools/layout.py is used. No savestates,
patches, screenshots or memory dumps are required. RDRAM samples go over
a private pipe. The frame counts below are calls to retro_run from boot,
not scheduler passes.

```sh
python3 tools/run_trace.py stage_lifetime "$ROM" "$CORE" "$INCLUDE"
python3 tools/run_trace.py stage_lifetime "$ROM" "$CORE" "$INCLUDE" \
  --case water47 --case fire47 --case fire28 --case fire29 --case fire30 --case fire31
```

Tested Mupen64Plus-Next 3.0-Vulkan 8623e49, Angrylion (two threads),
parallel RSP, default CPU and timing, one pad. The shared object SHA-256
was `f8cd37ebb40a614bb0a787dd9ab6e402ebe6966b44b45c936b71bbabbbdc7f41`.
Header SHA-256 was `e7649852ef1f8cbc61df6e04c8919cb5d16a5273a4df9f19bb5b1d045299793f`.
Timing and frame-specific assertions may differ on other cores.

1. **Stock full system.** The first command runs Temple, Water and Earth
   with inventory and ordinary rejoin. Water and Earth then quit normally,
   return to the title and load another stage by password. It also tries
   two overlapping Start/Z schedules without editing the emulator.
2. **Conditional CPU replay.** For each overlap the driver copies the
   stock sample with Z queued into Unicorn, runs the stock pad publication,
   drain, retrace callback and dispatch, then drives the pause quit. The
   disputed callback runs after the drain by construction. The same
   [device and presentation stubs](../../../../tools/traces/inventory/trace_inventory_isolation.py)
   and synthetic later tick cadence apply as in Omega X. This tests real
   game populations in place of fabricated sleepers. The emulator itself
   continues normally. No instruction timing inference follows.
3. **Conditional full system.** The second command starts from ordinary
   inventory with Z held. Once per case, immediately after sampling it,
   set scheduler halfword 802ECE2C to 1, queue halfword 800C1310 to 11
   and cursor 800C11D4 to 800C1312 in disposable emulator RAM. This models
   the pending release seen in step 2. It does not transplant CPU state
   or reproduce the prior pause, sound state or exact timing. The core
   executes the release, nested pause, quit, title, password and next
   stage. No addresses in controller or actor pools, list heads, code,
   ROM or input modes are edited. This is a consequence test, **not a
   way to reproduce the race with a gamepad**.

## Reading the roster

[Boot](../../../../src/n64/resident/runtime/frame_loop.c) calls 80028280 at 80012F04 before the
permanent loop. This is the only direct jump or call to the initializer
in the CPU regions. The ROM has no literal 80028280 word. The probe
also repeats the [direct root store census](../../../../tools/traces/stages/trace_water_startup.py).
An indirect target or write computed at runtime is outside these scans.
The [Randomizer allocation map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Memory-and-Allocation-Map.md)
identifies the pool roots. The stock [initializer](../../../../src/n64/resident/mixed/controller.c)
writes 64 **links** and a terminating record. The traces partition **65**
distinct controller addresses at stride 720 hex including that last
record. The sentinel is separate.

For a sleeping node, +8 is usually 800287B8, the shared resume point
inside controller_wait. Its prologue saved the caller's RA at
`*(u32 *)(node + 0xC) + 0x10`. For detached jobs the driver checks stack
bounds and the direct call to 80028794 at RA minus eight before reporting
the RA. Do not apply this blindly to the running process. A resumed stack
can already have been reused. For a newly queued job +8 is still the
entry. A wait inside a helper identifies its immediate caller context,
not necessarily the original clone. Keep the overlay identity.

| Unmodified case | Idle frame and active | Inventory frame | Saved | Free during isolation | Rejoined active |
| --- | ---: | ---: | ---: | ---: | ---: |
| Temple, New Game | 2195 / 22 | 2211 | 22 | 42 | 22 |
| Water, ZVRKDM | 2068 / 47 | 2084 | 47 | 17 | 47 |
| Earth, CNSZDG | 2260 / 24 | 2336 | 31 | 33 | 24 |

All counts are decimal. Classes and addresses below are hex. Each
inventory had one live class 100. These are snapshots, not maxima.

* **Water.** Class 1 is the player, 12 the HUD, 17 separation, 6F the
  enemy culling loop, 70 the command interpreter. Classes 180–187 are
  eight moving record jobs. One 49 waits at 8003A284 from the process
  launched with table 802F2B3C. Eight 4B wait at 802F1998 for the patrol
  hazards. The 25 class 15 jobs break down into item status, fall watch,
  alternating music, orbit, type-two contact, two splash watchers,
  two texture cycles, six geometry movers, three water-level/platform
  loops, pickups, trigger scanning and five further waits at 802EFCB0,
  802EEB00, 802EFDDC, 802F11DC and 802F12EC. Compare the
  [Water launch sequence](../../../../src/n64/overlays/water/water_setup.c) and [geometry
  loop](../../../../src/n64/resident/render/geometry_motion.c). Shared class numbers alone cannot
  identify the work or ownership of an actor pointer.
* **Temple.** Player, HUD, separation, enemy commands, one 180 and
  17 class 15 jobs. These include culling (here class 15), nearest-enemy
  selection, pickups, item status, map and gate scripts, the scanner,
  region motion, four waits at 802EFE00 and scene animation. The trace
  retains the other caller addresses without guessing their purpose.
* **Earth.** The baseline includes a type-two enemy as well as the player,
  HUD, separation, enemy interpreter, two moving records and 17 class 15
  jobs. Seven more type 300 jobs can sit *ahead* of these. During pause
  hold A, B, R, C-left, C-down. Resume with Start, release Start, then
  release the held buttons while pressing Z with Up and Right. The two
  direction presses and five releases follow Z in the input queue.
  Drain reverses the queue and insertion reverses it again. They are
  saved **unexecuted**, with +8 equal to 80015114, 80015164, 80015594,
  80015504, 80014978, 80014860 and 80014898 respectively. On normal
  rejoin the seven handlers run and retire. Inventory while standing
  still need not save only persistent gameplay processes.

## Water startup

The Water run also checks actor ownership during loading. Frames
1544, 1548 and 1564 have 49 controllers, selector one, mode 7 and
player coordinates −6085, 7114 after shifting eight. The countdown at
8009A9C8 reads 30, 28, 20. Actor counts change from 28 to 29 to 30,
partitioning 80 records with their free list at each sample. The Water
wait caller is 802EF804 with 30, then 24 ticks, then 802EF9A8 with 2.
The startup population therefore cannot be substituted for the later
inventory roster.

## Overlap and quit

The overlap cases hold Start through unpause, add Z briefly and release
Start. At frame 2096 Water has pad 0900 and queue [40]. At 2305 Earth
has pad 3900 and queue [40, 44, 45, 0, 1, 2, 4, 7]. Both have input
mode 2 and scheduler 1. In the unmodified runs both return to mode 2,
scheduler 0 without leaving an isolation. In the Unicorn copies only,
publish Start up, drain, run the callback, then dispatch. Both copies
enter inventory with just release 11 pending. Both take the nested
quit and leave respectively 47 and 31 jobs detached.

### Where the release changes the result

Run the same adapter with `--case water-window --case earth-window --cuts`.
[The timing probe](../../../../tools/traces/actors/trace_release_window.py) copies each ordinary
overlap sample and supplies the next mapped input via 800019F0. It counts
dynamic Unicorn instruction hooks from the final queued ID pop through
one instruction after the gate reads Start. It then starts over for each
hook and runs 80015950 immediately **before** that instruction in a second
CPU context. The callback has a separate scratch stack. Only its shared
memory writes return to the interrupted copy. Each run checks its path
up to the cut, the requested gate and release entries, mode, scheduler,
remaining queue and size of the isolated list at 800131AC.

Both samples yielded the following **351 conditional placements each**.
“Original” means the 47 Water jobs or 24 Earth jobs plus seven handlers
pending behind the gate. Modes are hex. The two shorter rows explain
why a missing queue entry alone would be inconclusive.

| Before instruction | Hooks | End of dispatch |
|---|---:|---|
| 80013140 | 1 | Release is popped first, runs after Z and gets parked. Inventory 16/1 saves the original list plus one. |
| 80013144 through 8001314C | 3 | The cursor store uses the old value, losing the appended release. Inventory 16/1 saves the original list with no pending release. |
| 80013150 | 1 | The cursor was decremented but the ID has yet to be read. Both requests select release. Play 02/0 continues. |
| 80013154 through the load at 80013198 | 79 | Z is already read. Release is inserted ahead of it and runs first. Inventory 16/0, empty queue. |
| 8001319C through dispatch and the load at 80014FE8 | 266 | The last cursor read has already observed empty. The gate sees Start up. Inventory 16/1, original list parked, release 11 pending. |
| 80014FEC | 1 | The gate already sampled Start down. Play 02/1 continues with release pending and no isolation. |

The decisive interval starts **before the final branch** in the drain,
after its cursor load. It includes the dispatcher's sixteen iterations
clearing scratch words and the context switch. The extra Earth edges
lengthen the preceding drain without widening this particular interval.
The 266 hooks are neither processor cycles nor independently deliverable
interrupts. For example a branch and its delay slot have related restart
semantics. No CPU arbitration, VI arrival, SI latency or thread-switch
timing was simulated. Only the representative after-drain case above
is subsequently driven through the nested quit. A real input trace needs
to establish publication of the new mapped word, callback timing relative
to the two loads and persistence after re-entry.

### Optional stock timing sweep

Run `python3 tools/run_trace.py stage_lifetime "$ROM" "$CORE" "$INCLUDE" --case water-sweep --case earth-sweep`.
Each stage runs continuously from a new boot. Pause, hold A, B, R,
C-left and C-down, then hold Start for six to ten frames. Release the
chord, add Z while still holding Start for one or two frames, then hold
Z alone for fourteen more. For the directional variant include Up and
Right throughout both Z intervals. Poll queue and mode each frame during
the last interval. Close inventory with a fresh Z if necessary and check
that all 65 slots are accounted for before continuing.

| Inputs | Attempts | 40 and 11 together | 40, then 11 later | Inventory opened |
| --- | ---: | ---: | ---: | ---: |
| Water | 24 | 5 | 19 | 5 |
| Water with directions | 24 | 5 | 19 | 5 |
| Earth with directions | 48 | 21 | 27 | 3 |

Every open inventory in these runs had the release handler behind its
saved link. No sampled inventory switched back to normal scheduling
with the old list still detached. The queue columns describe samples,
not instruction-level ordering. For 18 of the 21 simultaneous Earth
samples, the current player failed the +654 or action/override test
at the first observed 40. This is an earlier snapshot than the gate's
own reads. These deliberately dense chords exercise queue pressure.
The totals describe fixed routes and cannot give a probability of
encountering the condition on a console.

### Conditional return to title

For the conditional full-system cases hold Z through the delayed release,
add Start, release both, then enter Z, Down, A, Up, A. The ordinary
controls instead close inventory with a fresh Z press before pausing.
Each ordinary quit leaves two title controllers and 63 free. With 47
stranded the same menu has two active and 16 free. The count includes
the missing 47. The old links remain behind 802C0F98.

The second isolate/rejoin pair belongs to the
[page sequence](../../../../src/n64/resident/ui/page_sequence.c). Like inventory, it calls
[isolate](../../../../src/n64/resident/mixed/controller.c) before rejoining and writes both roots.
It cannot recover an older saved list by replaying its own normal pair.

The [pause sweep](../../../../src/n64/resident/runtime/pause_menu.c) removes only reachable jobs.
8000D080 resets actors via 80024520, separately from controller storage.
[800144E8](../../../../src/n64/resident/world/process_panels.c) waits twice, resets image slots,
calls [80014308](../../../../src/n64/resident/world/segment_wp_80014308.c) and requests 80078C40.
The latter setup clears selector, reload state and both player pointers.
Neither stage startup nor title initialization repopulated the controller
pool in these tests.

On the conditional Water restart the new player has a **different
controller** pointing at the **same actor address** as the abandoned
player. The old actor word is stale. Only 17 controllers run and one
is free. Player, HUD, two texture loops, eight moving jobs, four early
overlay jobs and one platform loop survived. The end of the [stage
loader](../../../../src/n64/resident/world/stage_start.c) requests additional work without checking
the clone returns, including [class 75](../../../../src/n64/resident/world/segment_wp_80017024.c).
That process normally sets mode 7 and eventually 2. This replay remained
in mode 6. Right for 120 frames left the player's X at FFE83BC2 and
Start failed to pause. The ordinary control reached FFEA382A and paused.
No claim of an irreversible hang follows from this bounded test.

## Fire after quit

For Fire (JYPPHD) the 28–31 cases vary the four to seven extra Earth
handlers. Each starts with 24 ordinary jobs. The first holds A and
C-left, successive cases add B, R and C-down. All use the same Up/Right
and Z edge. The 47 case starts in Water. Every numbered case below
uses the **synthetic pending release** described above.

| Case | Capacity | Active / free at restart | Mode | Fire 1D children / 3 | Fire 1E child |
| --- | ---: | ---: | ---: | ---: | --- |
| Ordinary Earth control | 65 | 34 / 31 | 2 | 3 | Present |
| fire28 | 37 | 34 / 3 | 2 | 3 | Present |
| fire29 | 36 | 33 / 3 | 2 | 2 | Present |
| fire30 | 35 | 32 / 3 | 2 | 1 | Present |
| fire31 | 34 | 31 / 3 | 2 | 0 | Present |
| fire47 | 18 | 17 / 1 | 6 | 1 | Parent absent |

Class 1D at Fire 802EDCE0 retains its class 28 child pointers at
controller +5F0, +5F4, +5F8. The first zero and all following entries
were zero in the shortened arrays. The class 1E parent at 802EE210,
when present, retained a live class 32 at +5F0. Allocation order matters.
The 18-slot result has **more** 1D children than the 34-slot result
because other launchers are missing. A later free slot cannot retroactively
satisfy a failed request. See the [earlier hold](../10/omega10-stages.md#fire-geometry-processes-withheld).

All four mode-2 conditional cases moved and paused. They also opened
and closed inventory a second time in Fire. This overwrote the saved
links and rejoined only the new roster. The original missing addresses
remained absent from active and free chains. Class 1D having zero child
pointers does not establish that a particular switch was reached or
that the game accessed those pointers. The mode-6 case again failed
both the movement and pause tests. A fresh boot started with the full
partition in every control. No in-game recovery was observed.

## Resident contracts

The eleven descriptive names are project assignments. The [Ghidra
metadata](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv)
supplies pause_stage_event_dispatch and enemy_command_interpret. The
[enemy research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
also distinguishes ordinary enemy commands from scripted encounters.

* Input table 8009A9D4 gives 80014FC0, 80015088 and 80015428 for
  indices 40, 43 and 11. The [inventory gate](../../../../src/n64/resident/runtime/segment_wp_80014fc0.c)
  reads the current Start bit even when the event is older. The [Start
  jobs](../../../../src/n64/resident/runtime/segment_8001.c) can request class 400 at 80016300 from
  mode 2 or class 15 at 80016080 from mode 18 hex. Release checks
  scheduler mode 1 alone before restoring input. These and the title
  and stage launchers described above run as zero-argument process
  entries. Controller exit returns to dispatch. The 80014308 setup
  instead returns to its caller after mutating global state.
* 800385A0 tests the signed phase at player actor +18 every two ticks.
  Above 180000 hex it requests the [fall transition](../../../../src/n64/resident/world/player_fall.c)
  unless the Wind-specific gate is set. It never uses the player's Y
  coordinate to make this test.
* 80071500 [interprets the stage command stream](../../../../src/n64/resident/actors/enemy_commands.c)
  published at 800C11E4. It waits out the initial counter, computes
  nested view bounds and updates spawn quotas and delays on a successful
  800719F0 call. Command 6 consumes an index even when masked out.
  Skipping command 9 does not. Neither necessarily spawns a fighter.
* 8006363C [selects](../../../../src/n64/resident/actors/segment_wp_8006363c.c) among the first
  controllers of classes 2, 3 and 4 in that order, ignoring class 5.
  It sets +6AC before exclusion tests, then clears it for the first
  eligible minimum absolute X distance. A nonzero value selects the
  fallback decision table at 800061E0 and suppresses the shortened delay
  at 80005D74 in [decisions.c](../../../../src/n64/resident/ai/decisions.c). A constructor also
  sets it for kind 12 hex. The selector alone does not establish a
  global one-attacker rule. The companion visitor 80063C3C applies
  [culling](../02/omega2-actor-culling.md) to the three classes independently
  of that flag.

Run `python3 tools/run_trace.py stage_lifetime_contracts "$ROM"` for the
[isolated tests](../../../../tools/traces/stages/trace_stage_lifetime_contracts.py). Synthetic
sleepers exercise the class 101 and positive countdown barriers to
80017024 separately, its successful exit, and a failed final clone
with 65 occupied slots. The opponent tests keep dispatch and lookups
live and intercept only 80063748. They cover a tie, all three exclusion
tests, a missing slot, absent player and untouched class 5.
