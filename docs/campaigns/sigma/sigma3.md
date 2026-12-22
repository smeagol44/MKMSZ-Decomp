# Operation Sigma III · Fire, the reference overlay

Every function of the Fire overlay now has matching C, a reviewed contract
and a descriptive name. The data its code reads is named too. The campaign then ran
that C, unmodified, on a 32-bit host against the ROM's own machine code. This
report gives the findings, their limits and a procedure for the other seven
stage overlays.

Started from `57b89dc` (merge of #168). Generated tables:
[Fire catalog](sigma3-fire-catalog.md). Ledger:
[`config/semantics/sigma3-fire.tsv`](../../../config/semantics/sigma3-fire.tsv)
and [`config/contracts/sigma3-fire.tsv`](../../../config/contracts/sigma3-fire.tsv).

## Accounting

| Measure | Before | Sigma III | Change |
|---|---:|---:|---:|
| Exact functions | 2,254 | 2,255 | +1 |
| Matching C bytes | 722,116 (88.94%) | 723,444 (89.10%) | +1,328 |
| Fire functions, exact and total | 20 of 21 | 21 of 21 | +1 |
| Functions with register or empty assembly constraints | 116 (119,432 B) | 114 (118,500 B) | −2 (−932 B) |
| Established contracts | 1,659 (474,444 B) | 1,679 (485,396 B) | +20 (+10,952 B) |
| Partial | 255 (84,656 B) | 251 (81,644 B) | −4 |
| Unclassified | 340 (163,016 B) | 325 (156,404 B) | −15 |
| Descriptive names | 1,267 | 1,285 | +18 |

Fire's text runs from 802ECE30 to 802F10C8, its file ends at 802F18C0 and its
cleared state at 802F1930. All text is matching C. No earlier match changed
its bytes.

## How the findings are supported

| Label | Meaning |
|---|---|
| Decoded | Read from the stock ROM by [`tools/sigma3_fire.py`](../../../tools/sigma3_fire.py). It fails if an overlay list disagrees with the scene file it selects from. |
| Executed | Stock machine code run in Unicorn with modeled services, by the [Fire probe](../../../tools/traces/stages/trace_fire_geometry.py) or the [host comparison](../../../tools/overlay_host.py). |
| Read | Follows from the matching C and its callers. |

**None of this observes a running game.** Names are project assignments, not
original symbols.

## Fire 802EDCE0

This was the last open function. Omega X and XI had all 1,328 bytes, and held
it because a shortened controller pool can leave a platform target empty. The
original then loads from address 0x704.

Two things changed.

1. **The source no longer hides the case.** Each camera request reads its
   target through `TARGET_AT(u32, target, 0x704)`, the form already
   [accepted for allocation-dependent accesses](../omega/12/omega12-low-access.md).
2. **The failure path is executed, not stopped.** The probe runs the three
   loads at 802EDE28, 802EDF4C and 802EE0CC with a zero target and both a
   readable and a protected low page. With a protected page only the attempted
   load occurs, before any camera request. With a readable page the camera
   uses whatever list address that page supplies.

These cases force exhaustion. They describe what the original does then, not
whether a player can get there on stock hardware.

An ordinary pool never misses. All platform targets need 37 reachable
controllers, or 38 with the optional process. The only recorded route below
that is the conditional [staged quit](../omega/11/omega11-lifetime.md#fire-after-quit),
which leaves 34 to 36. Nothing here shows a player can then reach a lever.

**The handoff downstream is separate.** If the camera load returns, the parent
still passes the zero target to the motion process in +6F4. That process,
8003A990 or 8003ABF8, reads its floor list at 0x704 and then reads and
**writes** the offset at 0x6F8, through an ordinary pointer. No probe here
executes it with a zero target. The ledger records this limit.

**For review:** admission is a judgment that the C expresses the original
behavior in both page cases, with the handoff left as a stated limit.

## What the stage does

Every rule below is about the N64 USA version. Y grows downward.

### Lifecycle

```text
stage_start_fire (800108FC)
  ├─ first entry: load overlay 9D, clear 802F18C0–802F192F, load images 39 and 5D,
  │               textures 38, common models 87, remember the arena mark
  ├─ retry:       rewind to the mark. Overlay data and state are NOT reloaded
  ├─ scene files 36 (objects), 37 (textures), 3A (collision and triggers), 3B
  ├─ selector 5:  fire_boss_setup, resident, files 3D 3E 3F 40 41 and 21
  └─ otherwise:   fire_setup_stage_processes (802ECE30), overlay
        ├─ resets limits, bob offsets and requests. First visit resets pickups
        ├─ loads pickup images 3C, creates rope textures and three emitters
        └─ starts the emitters, the pickup manager and the processes below, loads files 25 and 20
```

* **State survives a retry.** Setup resets the requests and offsets it needs.
  The jet count, active jets, flame row and hot floor counter keep their values
  until their process writes them.
* **The boss arena runs without Fire's setup.** It is resident code that
  reuses the trigger scan at 802EE34C and the platform entry at 802EDCE0 while
  the Fire overlay stays loaded. Its platform table is at 800A43EC. The
  platform moves down once, to 264 and back to 252, because both bounds are
  256 and the step is 12. The parent then waits and exits.
* The buffers for files 25 and 20 are stored at 801AE578 and 800C2560. No
  maintained C reads either. Their use is open.

### Processes

| Class | Process | Role |
|---|---|---|
| 1A–1C | `fire_run_bobbing_platform` | Three platforms that rise and sink between −0x500 and −0x200 from their scene position, 4 units per pass. |
| 1D | `fire_run_switch_platforms` | Three lever platforms with camera holds. Children 28 and 2A–30. |
| 1E | `fire_launch_award_motion` | Opens the exit gate when all three icons are held. |
| 1F | `fire_scan_scene_triggers` | Tests 102 triggers every two ticks. |
| 21 | `fire_animate_jets_and_rods` | Shares two animations among 23 jet fixtures and 7 rods. |
| 22, 23 | `fire_scan_player_walls`, `fire_scan_opponent_walls` | Seven spiked rods against each side. |
| 23 | `fire_run_paired_effect_sequence` | Flame jets of the group the player is in. Class 23 is used twice. |
| 24, 25 | `fire_scan_player_jets`, `fire_scan_opponent_jets` | Jet and flame row contact. |
| 26 | `fire_cycle_trigger_effects` | The four-row flame cycle. |

### Mechanisms

* **Levers.** Pickup slots 3, 4 and 5 are levers, not items. Lever 0 lowers
  platform 0 by 640 and raises it again. Lever 1 moves platform 1 by 800.
  Lever 2 moves platform 1 by 800 more slowly and raises platform 2 by 400.
  Levers 1 and 2 refuse while either motion is pending.
* **Icons and gate.** Trigger 10 sets the item-use gate to 7. With all three
  award bits set it opens object 588 and block 22 by 640. The last step
  returns to −636, not to −640.
* **Flame jets.** Nine trigger groups name one to three jets. The number
  selects a step table. Two emitters serve the three jets. That is enough,
  since no stock step burns all three.
* **Hot floor.** Ten strips take one health every eighth pass. A comparison
  with bit 14 of the player's flags exempts the player in that state.
* **Backdrop.** Event 0 hides the layer sprites and skips the gradient
  routine. Event 6 hides only the sprites. The gradient routine draws nothing
  in stage 5 anyway.
* **Unused data.** A fourth emitter at 802F12C8 and six halfwords 0 to 5 at
  802F16D8 have no direct reference in the overlay. Three cleared words
  (802F18D4, 802F18EC, 802F18F8) are never read there.

### Structures and resident contracts

| Contract | Finding |
|---|---|
| `SceneFloor` | One 0xB8-byte record replaces three private views. A moving floor process writes its last vertical step at +B4 and sets 0x77 in the low byte of +94. The resident floor contact 80025ED4, still assembly, loads +B4 only when that byte is 0x77. This is probably how a platform carries an actor. |
| `GeometryLists` | Objects, floors and blocks of one moving group. Fire, its boss arena and Water use the same follow process, 8003A694. |
| Follow and height processes | The parent creates one follower per group. 8003A990 and 8003ABF8 change the follower's +6F8 word and clear a request word when done. |
| `sfx_pan_at_world_x`, `sfx_pan_at_fixed_x` | The same projection for whole units and for 8.8 fixed point. |
| `enemy_spawn_in_free_slot` | 800A5F50 limits how many opponent slots it tries. Fire sets one. |

## Running Fire's C on a host

`tools/overlay_host.py` compiles 20 production units with `clang -m32` and
links each of 88 N64 data symbols at its own address. The only source change
is at four reviewed captures of inherited machine state: s0 or s1 in the two
jet scans, s0 in the follow process and 20 stack bytes in the rod scan. A host
has no such state, so the build turns each into an explicit input. The byte order is handled without type information: the ROM run
records the width of every guest access, and those widths alone decide how the
image is swapped.

| Check | Result |
|---|---|
| 27 scenarios, up to 3,600 passes each, `-O1` and `-O2`, inherited state all zero | Same calls, arguments and guest writes |
| The same 27 with nonzero s0 to s7 and every free stack byte 0x5A | Same |
| Nonzero state for the ROM, zero for the host | The six scenarios that use a capture differ, no other |
| Eight deliberate source errors | All eight noticed |
| Guest cells accessed with two different widths | None |
| `gcc -m32` instead of clang | Differs where one call draws two random numbers |

Services such as sound, rendering, damage and allocation are one deterministic
model on both sides. The result covers stage logic in these scenarios and
these two starting states. It is not a proof for arbitrary initial state, and
it is not a native port. Of the 20 inherited sound bytes it compares the six
that the model prints.

### Portability assessment

In the modeled scenarios Fire's logic behaves the same on an ILP32
little-endian target with a left-to-right compiler, once the inherited state is
an explicit input. That is evidence for a port, not readiness. It is **not**
ready for x86-64 or for a real native game.

| Blocker | Scope | What removes it |
|---|---|---|
| 64-bit pointers | All 20 units compile at `-m32`, two of them only after their register captures become inputs. None compiles at `-m64`. The first failure is the `Controller` and `Actor` size checks. | A decision for the whole engine: handles or 32-bit guest pointers. Not a Fire task. |
| Pointers in integer words | `arg0`, `records` and `args` carry pointers, integers and entries. | A typed launch record per process class. The catalog and ledger list what each takes. |
| Big-endian data | Overlay `.data` and scene files are raw words and halfwords. | A decoder per table. The widths recorded here can check it. |
| Random draws in argument lists | Nine sites in five units: one in Fire's trigger events, two in the burst helper it calls, six elsewhere. | Evaluate into locals. Then no compiler choice matters. |
| Inherited registers and stack | Burst phase in both jet scans, first floor step, sound message bytes. | An explicit input per process, as in the host comparison. Choosing zero instead changes behavior and needs an owner decision. |
| Unchecked allocation results | `TARGET_AT` and delay-slot stores after a failed clone. | Define a policy for a full pool. |
| Cooperative waits | Every process assumes it is not interrupted between waits. | Any scheduler with the same dispatch order. |
| State across a retry | See the lifecycle. | Keep it, or list the values a reset must define. |

`python3 tools/argument_order.py` lists the random draw sites for the whole
project. Another 30 operand pairs call two game functions and need only a
short reading.

## Reusable compiler findings

1. **`do { } while (0)` is not neutral.** GCC 2.7.2 records it as a loop, and
   register priority depends on loop depth. Plain braces in the macros removed
   four bindings in the platform height process and one in the player jet scan.
2. **A match does not show that a capture is unnecessary.** The jet scans, the
   follow process and the rod scan also match with a plain uninitialized local.
   That C is indeterminate, so only this compiler preserves the input. The
   captures stay, and a test with zero state alone cannot tell the difference.
3. **Reuse a function-scope variable** where the original reuses a register
   for a second purpose. In 802EDCE0 the floor list variable also serves the
   camera requests.

`python3 tools/constraint_sweep.py ROM` tests removals mechanically. On this
tree the bytes do not need 98 of 345 constraints. Most of the units involved
hold incoming state, and the tool marks them. Only four can lose everything
without that question: `audio_8009151C`, `audio_8009207C`, `audio_80092D20` and
`scene_clipped`. They were left alone.

**Unicorn 2.1:** a memory hook that fires in a branch delay slot makes the
first instruction at the target run twice. Decode load and store sites and use
code hooks instead.

## Applying this to the other overlays

Do one overlay per campaign, in this order.

1. **Finish the text.** Take open functions first. For a held one, ask which
   original access the C cannot express. If it is an access after a failed
   allocation, use the reviewed accessor and execute the failure path.
2. **Sweep constraints** in the overlay and in the resident code it launches.
   Remove only those whose inputs are initialized. Keep every capture of
   incoming state.
3. **Decode before naming.** Copy `sigma3_fire.py`. The scene file layout and
   the trigger routes are shared. Only the subtype table and the overlay's own
   lists differ. Require each list to agree with the scene.
4. **Give the overlay one header** with its data, state and a one-line meaning
   for each. Replace private record views with shared ones.
5. **Follow each resident callee until it has a contract.** Much of the
   remaining work is shared. It gets cheaper with every stage.
6. **Extend the host comparison.** Add the units, entry points and scenarios.
   Include mutants and nonzero incoming state. A comparison that notices no
   error proves nothing.
7. **Record what stays open** as limits in the ledger.

| Overlay | Bytes still open | Established, of all functions | Suggested order and reason |
|---|---:|---:|---|
| Bridge | 0 | 10 of 35 | 1. The text is complete, so it is pure semantic work and tests this procedure best. |
| Temple | 436 | 18 of 27 | 2. Closest to done. One held function with an allocation question. |
| Prison | 1,536 | 13 of 30 | 3. One held function. Its lifts already use the shared floor record. |
| Fortress | 1,908 | 9 of 21 | 4. Lifts use the shared floor record. |
| Water | 3,340 | 9 of 23 | 5. Shares Fire's follow process. Its level process keeps inherited stack state. |
| Earth | 3,900 | 24 of 46 | 6. Three held functions with allocation questions. |
| Wind | 1,460 | 6 of 48 | 7. Largest overlay and least reviewed. |

Open bytes are mapped overlay text without matching C.

For native work, do **not** port Fire next. Settle the pointer representation
first, on `Controller` and `Actor`, because every overlay fails there. After
that Fire is the test: its 27 scenarios give an expected trace for any new
representation.

## Open questions

* What reads the buffers of files 25 and 20.
* Whether a lever can be reached with a shortened pool in play.
* 80025ED4 was not matched then, so the floor carry rule rested on its assembly. [Sigma IV](sigma4.md#floor-contact-80025ed4) matched it.
* No scenario covers interaction between processes, or timing.

## Reproduce

```sh
python3 tools/sigma3_fire.py "$ROM"
python3 tools/sigma3_fire.py "$ROM" --markdown | cmp - docs/campaigns/sigma/sigma3-fire-catalog.md
python3 tools/overlay_host.py "$ROM"
python3 tools/overlay_host.py "$ROM" --mutants
python3 tools/run_trace.py fire_geometry "$ROM"
python3 tools/argument_order.py
python3 tools/constraint_sweep.py "$ROM"
```

The host comparison needs clang with 32-bit support (`gcc-multilib` supplies
the headers on Debian and Ubuntu).
