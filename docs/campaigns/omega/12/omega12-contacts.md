# Two paired actions and two Bridge hazard loops

The [target access rule](omega12-low-access.md) applies separately to
each row. The C here builds on the repository's [Task 12](../../tasks/task12.md)
trials and [Bridge pilot at b410740](https://github.com/smeagol44/MKMSZ-Decomp/pull/89).
Reproduce with the pinned compiler and research dependencies.

```sh
python3 tools/clone_stores.py "$ROM" --compare
python3 tools/run_trace.py low_access "$ROM"
```

The first command runs all eight [stock slices](../02/omega2-clone-stores.md)
and separately compiles and loads the two new Bridge bodies. The five stock sites
below use the actual allocator. Each has one free node, no free nodes
with a writable first page, and no free nodes with a protected first
page. The probe checks each issuing PC, width, value and order up to
the wait or first protected write, plus insertion and live count.
Every last store is in the delay slot of the wait. Volatile trial
forms grew each function by one instruction. Only the last store in
each row uses the delay-slot form. None of these callers subsequently
dereferences the allocation result. The child does not execute in
these tests.

| Scope and entry | Clone call | Ordered stores by PC | Payload at returned base + hex offset |
|---|---|---|---|
| Global 80044CB4 | 80044D2C | 80044D44 | 680 current controller |
| Global 80047E10 | 80047F4C | 80047F64, 80047F68, 80047F70 | 684 X, 688 Y, 680 current controller |
| Bridge 802EE0DC | 802EE3F0 | 802EE408 | 6E0 player controller |
| Bridge 802EE0DC | 802EE5C0 | 802EE5D4 | 6E0 other actor |
| Bridge 802EE638 | 802EEA78 | 802EEA90 | 6E0 player actor |

The first Bridge site really does reload **802C1AC0** after the request.
It writes the controller word, despite the actor view normally used
at this offset. The second uses +6E0 of the found controller.
No general reinterpretation of this field or claim about the child's
later behavior follows. The different word values in the fixture
make accidental substitution visible.

## Why the two resident actions stay in assembly

Both trials compile exactly. The original store checks stop at the
wait. The link needed **after** that wait comes from the new child.

| Caller | Child writes owner +648 and actor +04 | Parent reads both |
|---|---|---|
| 80044CB4 | 80044C60, 80044C68 | 80044D50, 80044D54 |
| 80047E10 | 80047B7C, 80047B94 | 80047F7C, 80047F80 |

The parents install the reloaded controller and call 8002FE54. If the
low store succeeds in a writable fixture after an empty pop, no child
was scheduled to publish those links. Even a valid link at entry
cannot cover the second action. It clears +648 at 80048038, 800480AC
or 800480CC before looping for the next phase. No independent live
partner guarantee was found. Both functions are excluded from the
manifest, digest list, constrained register count and semantic totals.

The [partner replay](../../../../tools/traces/combat/trace_partner_reload.py) runs 26 synthetic
launches through the original scheduler, setup and waits. For palette
files 94 and 93 the request is on pass 6 and resumption on pass 8.
For file 96 the phased action requests on pass 9 and resumes on pass 11.
The healthy controls publish the new actor and controller. Even with a
free controller the child exits before publication if actor or texture
acquisition fails (80047030 or 800470A8). When the link is zero, the
writable fixture reads address 4, installs zero as the current controller
and reads address 6E0 at 8002FE5C. Blocking reads at resumption stops
at the first of these. No actor interpretation follows.

In the second-request case we force misses and keep the first actor
in flight. The first link clears at 800480CC on pass 20. With the
controller supply exhausted on pass 24 the parent reads through zero
on pass 26. The supplied stage, resources, shortage and stubbed calls
establish a dependency, not a route to trigger it during ordinary play
or a hardware low-page mapping.

```sh
python3 tools/run_trace.py partner_reload "$ROM"
python3 tools/workbench.py --rom "$ROM" check global 80044CB4 80044F8C experiments/omega12/global_80044CB4.c
python3 tools/workbench.py --rom "$ROM" check global 80047E10 8004817C experiments/omega12/global_80047E10.c
```

## Entry and behavior

* 8000CED4 and Prison 802EDB1C call the first action. It temporarily
  switches current controller through the partner link, then keeps
  their poses together for eight ticks. Outside stage 4 it chooses
  a side from the available horizontal space and changes palettes
  while advancing both actors. Partner publication is a separate requirement. The v0 binding retains the image base
  before adding four. The lower table view on a zero palette handle
  follows [the Water investigation](../02/omega2-wave.md).
* 80048F6C calls the second action. The randomized comparison drops
  one end of three phases, keeping the middle. For each executed
  phase the controller request precedes the paired motion. The
  routine tests two adjacent contact descriptors in order only when
  the first test did not select the reaction. As in the existing
  [contact helpers](../../../../src/n64/resident/combat/airborne_strikes.c) the attack table
  depends on actor kind. The meaning of the move and the upstream
  partner selection remain open.
* [Bridge setup](../../../../src/n64/overlays/bridge/bridge_setup.c) installs both class 0x15
  loops. The first checks ten zones against the player and classes
  2 and 3. It widens each trigger by 24 on each side. On a hit
  against the other actor the input-map call still targets the
  player. Both checks keep the overlap flag in s0, then test a
  tied v0 copy. The tie prevents GCC folding a later zero store
  into s0. No expression supplies uninitialized register state.
* The second loop resets the proximity mask and tests three
  triggers against a single player rectangle. The frame test is
  35 through 37 inclusive at +44 of the shared 0x48-byte
  [playback record](../../../../src/n64/include/scene_playback.h). In both loops the
  damage halfword (12 or 48 respectively) lives across iterations.
  [The damage call](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c) can change it.
  Neither action recalculates it on the next hit.

The global functions have complete call-supported extents. The
back edges in the two Bridge loops leave their own restores at
802EE614 and 802EEAC4 outside the reachable CFG. They unwind the
respective 0x50 and 0x48 frames with the saved registers in reverse,
ending exactly at 802EE638 and 802EEAE0. Neither suffix has a
separate Bridge entry. Both are part of their emitted bodies.

The palette sequence uses the signed selector view in
[palette_slots.h](../../../../src/n64/include/palette_slots.h). A zero acquisition result
selects −128 relative to 80290A00, the address of handles[0] at
80290600. This depends on the overlapping N64 linker symbols. A
portable implementation should index the backing array explicitly.
That spelling changed the emitted body to 724 bytes here.
