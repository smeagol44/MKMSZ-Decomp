# Resident graphics, saves and inventory

## Save listing at 800786C0

[Task 11](../../tasks/task11.md) left the label register unresolved. Both callers
pass four vectors at sp+20, +40, +60 and +80. The load screen sets s3
to 1 at 8007830C before the call at 800785D8. The erase screen forms
800B22DC in s3 at 8007A0AC–B0 before 8007A2A0. These are ordinary
callee-saved registers through intervening calls. Neither value is
evidence of an intentional default string.

The [writer](../../../../src/n64/resident/world/stage_save.c) selects labels for 1, 3, 4, 2, 5, 8
and 9. The [list](../../../../src/n64/resident/ui/save_list.c) replaces s3 on exactly those
stages. An unknown stage forwards the preceding label, or the incoming
bits on the first row. The empty output captures s3 once. Keeping the
slot vector in s6 as an input orders the prologue together with the
memory clobber. Without that input the move from a3 slips past the saves.
The switch at 800787A8 also reproduces the nine separately checked
vector words at 800AECF8. The 856 bytes exclude them.

A first malformed record can thus pass address 1 to the formatter.
We preserve the argument. We have no evidence that the formatter
can safely use it or that the normal writer produces this case.
The [probe](../../../../tools/traces/platform/trace_save_stride.py) starts with the actual
argument setup and call on each screen, seeding s3 with those values.
It intercepts formatting before dereferencing the label and supplies
distinct widths at the text call. It checks all four arrays including
their unused tails, both columns, the counter remainder, the retained
label, stack, s3 and return count. It covers empty and full lists,
duplicate sequences, excluded endpoints and unknown stages.

Despite the old field name, a nonzero flag at 800B9BE4 makes a slot
**available**. The [first-free search](../../../../src/n64/resident/ui/segment_wp_80079f04.c)
returns the first such index or -1. Creation clears the flag, the
[erase screen](../../../../src/n64/resident/ui/pad_menus.c) writes one, and the list considers
only zero flags. Record order uses the saved global sequence. Equal
sequences collapse to the first physical slot. The displayed suffix
comes from a separate per-stage counter.

## Stride at 8002EBE0

This closes the second [projection lead](../08/omega8-projection.md). A
post-return start alone was insufficient. On both machines the previous
body returns immediately before the prologue, the saved registers and
frame balance at the final return, and an independent call sequence
lies between them. The N64 span ends at the called 8002EC78. PS1 spans
80040A5C–80040AE8, exclusive. It branches on kind where the N64
compiler builds a mask. Reusing v0 first for the actor and then for
the mask, with a tied positive-speed operand, recovers the extra saved
temporary and all 152 bytes. No known N64 caller or original name.

The paired synthetic probe intercepts stream selection (N64 8002FE54,
PS1 80041D78) and period setup (80031724, 80043958). It changes the
actor pointer on the second call. Five kinds and four flag patterns
then check the real setters (8002B1EC, 8003CDA0) at +14 and +58. Kind
comes from the first actor, sign and destination from the second.
This tests a reload, without assuming that setup normally changes actors.
No PS1 load timing or full game runtime is modeled.

```sh
python3 tools/run_trace.py save_stride "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" actor_stride save_list stage_save pad_menus save_panels \
    segment_wp_80001934 save_write segment_wp_80001d08 save_read segment_wp_80001ed8 segment_wp_80079f04
```

## Two external inline definitions

The merged [draw unit](../../../../src/n64/resident/render/draw_nodes.c) at ccd6925 already described
both helpers. Removing only `static` from their inline definitions emits
two additional whole functions, in order. There were no edits to the
calculations, types or call sites. This independently predicts 1,104
bytes followed by 572. The sequence begins at the aligned 80017180
after the previous return and padding, with its only internal boundary
at 800175D0, and ends at the separate floating-point frame at 8001780C.
Each leaf returns through its own delay slot. The other three functions
in the same compiler output retain all 5,260 matching bytes.

The [probe](../../../../tools/traces/render/trace_draw_helpers.py) checks both complete spans for
outside references and finds none. It then compares the command prefix
and eight cache words from the sequence with 8001ED00, the independent
textured quad path, after checking and removing the quad suffix. It
varies format, mode, combine, filter and sixteen cache-hit patterns, for
768 synthetic states. The two command buffers start with different fill
bytes to expose skipped writes. Use `python3 tools/run_trace.py draw_helpers "$ROM"`
and `python3 tools/trial.py "$ROM" draw_nodes`. The inline callers establish
the contracts. No direct invocation of the separate bodies is claimed.
A search at the inlined caller's link address misses both copies because
internal jump destinations move with the body.

## Three contiguous draw copies

[Omega VI](../06/omega6.md) had only neighbor evidence for 80017F54.
The [display probe](../../../../tools/traces/platform/trace_display_contracts.py) now predicts
**all 248 bytes** at 80017E70–80017F68 from three independently called
functions. It consumes the full length of each reference body in order.
Exactly one internal J needs its target relocated.

| Predicted entry | Called sibling | Sample JAL | Bytes | Contract |
|---|---|---|---:|---|
| 80017E70 | 8002018C | global 80018EC8 | 16 | Return the current node without advancing |
| 80017E80 | 8001EAE4 | global 800190A0 | 212 | Insert by texture, already matched |
| 80017F54 | 80024508 | Water 802ED034 | 20 | Sign-extend the selector, scale by eight and apply the tile bias |

The middle body was covered on intake. The short leaves uniquely
complete both sides of that matched insertion, ending at the called
80017F68. The independent check is stronger than finding a second
occurrence of a short word pattern. The tile calculation also emits
inline in the verified quad draw with no change to that consumer.
Only the two outer extents gain credit. No external caller of either
copy has been shown. Run `python3 tools/run_trace.py display_contracts "$ROM"`
for cursor checks and 24 address calculations per entry, including
negative low halves, high bits and wrap. No synthetic address is dereferenced.

## Hold the inventory menu at 80073588

> Status: exact C since [Omega XVII](../17/omega17-game.md#inventory-menu).

The [use probe](../../../../tools/traces/inventory/trace_inventory_use.py) now starts a second
slice at 800738C4 after two selections and stops on entry to the sound
routine. With two occupied slots separated by a hole, each order of
physical placement gives the same four accepted pairs across 47 × 47
synthetic IDs. The result occupies the earlier row.

| First | Second | Result |
|---:|---:|---:|
| 1 | 4 | 12 |
| 4 | 1 | 12 |
| 4 | 33 | 12 |
| 1 | 36 | 1 |

The combination mask at 800A6034 is indexed by the first ID. SRAV at
800738E4 uses the low five bits of the second. The subsequent swap
compares the **full** second ID to four. Masking the entire ID changes
the last row. The [Fortress reward path](../../../../src/n64/resident/inventory/rewards.c) can insert
IDs starting at 32. This experiment does not establish that every pair,
especially ID 36, can occur in ordinary play.

Run `python3 tools/run_trace.py inventory_use "$ROM"`. As with the
[WESS holds](../02/omega2-parameters.md), a plain C shift is unsafe here.
Masking just the count is defined but GCC 2.7.2 -O2 emits another ANDI.
Additional differences remain in register allocation and control flow.
All 1,892 bytes stay in assembly.

## Three view helpers fill the interval before the queue copies

The triangle transform at 8001780C, point transform at 80017C84 and
winding test at 80017DBC occupy the entire interval between the draw
state helper and 80017E70. Each has a complete entry and return,
including the delay slot. There are no outside code or address
references into those spans. The stack arguments on the first entry,
fresh argument reads on the other two and separate results agree with
three operations independently visible in the called 80019228. The
callee at 80070ECC also confirms the matrix order, though it writes
words without the depth clamp. The [installer](../../../../src/n64/resident/math/segment_wp_800710f0.c)
explains the two shortcut bits. With signed halfword coordinates and
Q12 coefficients the absolute dot product is at most 786432 before
translation. Word conversion requires a bounded translation, for
example all components within ±2^30. Halfword conversion can still wrap.

Run `python3 tools/run_trace.py raw_model "$ROM"`. This goes beyond matching
a previously withheld leaf in isolation. The stock builder starting at
80060E68 runs through 800610B0 with a real free actor and a stubbed
palette acquisition. It publishes a stack object with two faces,
texture 600 and palette 2. The test keeps that stack alive and invokes
80019114 on the resulting actor. This is the raw model branch of
[actor update](../../../../src/n64/resident/render/actor_update.c). An indexed stage object with
a different +8E tag would not test it.

The probe then executes all three standalone helpers, compares winding
against actual submission, and checks each submitted XYZ triple,
packed UV, color, mode and alpha. Across 128 synthetic cases it covers
the inclusive Y gate, zero area, negative depth, three matrices, the
last writable slot and four texture modes. Only the alternate tile
cases call the emitter directly with an edited selector. With identity
rotation and translation Z = 32767, the far edge at +80 becomes
−32689. Preserve the word conversion before narrowing. These checks
support function boundaries and the inlined behavior. They do not
establish direct invocation of the separate copies, allocation safety
for the builder or in-game reachability of extreme coordinates.

All three use the existing isolated GCC debug profile. Moving the
second product accumulation to a new source line while keeping the
third beside it restored one missing scheduling stall in each of
six blocks. Pinning just the first projected X is enough for winding.

## Tagged fighter wait at 80003700

Both [80071B20](../../../../src/n64/resident/actors/character_spawn.c) and
[8002F264](../../../../src/n64/resident/actors/actor_spawn.c) install this restart on bit 15 of
+69C. The latter exits its process first. The former captures the
inherited stream at +6E4 before clearing working storage. All five
identified producers of 80071B20 write **zero** there, including
the Wind clone delay slot. There is no claim of live use. This
is a conditional restart with two independent code references,
a full frame and a return ending at the next called routine.

With a tagged input, use the low 15 bits to select a valid Table C
[rope record](omega10-combat.md). The routine sets bit 14 of +14,
then keeps setting it and ORs in the index after each two-tick wait.
The normal successor at 80003B54 clears that bit and the controller
index. The purpose of the stored low bits is uncertain. The early
restart at 80007C48 precedes all rope writes.

The distance comparison requires the active player and fighter for
the entire wait. The branch on the player pointer at 80003900 comes
**after** the actor and position loads. The fallback value 100000
cannot protect them. The [player setup](../../../../src/n64/resident/actors/segment_wp_8002ecf4.c)
publishes both pointers and [teardown](../../../../src/n64/resident/world/segment_wp_80035fc0.c)
removes other processes before clearing them. As with the opponent
camera, this does not make an injected process safe during a reset.

Run `python3 tools/run_trace.py rope_wait "$ROM"`. The setup observes
the ordinary zero and injects a tag before entering the stock constructor.
The 42 synthetic cases cover both restart targets, the floor cutoff,
exactly 128 units, one step outside and both zero and negative wrapped
sums. They stub actor creation, rendering, preparation, the early test,
animation and waits. Controller restarts are stop points. The [probe](../../../../tools/traces/stages/trace_rope_wait.py)
does not assume this is a playable state.

## Pulse reaction at 80045EFC

The two installs in [80046318](../../../../src/n64/resident/combat/combat_pulses.c) first publish
the attacker at player controller +680. The [reaction](../../../../src/n64/resident/combat/pulse_reaction.c)
picks the side from player render bit 4, chases only when the facing
order allows, then snaps to the attacker's X plus or minus 0x3C00.
The alternating 0x400 displacement carries through the snap and over
up to twenty one-tick waits. Action 0x610 or bit 2 at +6BE interrupts
either loop. The attacker's slot must still contain a live actor when
used. The magnitude calculation retains low-word differences even
when signed negation would overflow.

The last call at 800460EC is unusual. The final wait saves registers
through 8007CAF8. [Normal dispatch](../../../../src/n64/resident/mixed/controller.c) restores
from current controller +8. The restore at 8007CB50 sets a0 to that
address, which survives all the way to 800328FC. The preexisting
live-a0 alias is also used at 80058F9C but the incoming bits differ
there. Reloading the player would change the writes. The handoff's
motion clear writes zero at controller offsets +20, +1C, +18, +60
and +1C again, all hexadecimal. The purpose of these context writes
is unclear. A native port must account for the storage overlap.

Run `python3 tools/run_trace.py pulse_reaction "$ROM"`. The 24 synthetic
cases use the stock save and restore halves back to back, redirecting
the scheduler to the same process after each save. All five stores
are watched. The test supplies preparation, animation, velocity and
facing services, interrupt gates, one position change during approach
and the airborne call at 80032920. It stops before 80032D28. This
checks register flow and the anomalous destination, without modeling
concurrent process lifetimes or claiming an intended game effect.
