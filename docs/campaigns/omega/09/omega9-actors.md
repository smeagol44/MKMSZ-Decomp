# Omega IX · Actor motion, process scheduling and controller input

All addresses below are resident USA Rev. 0 entries or fields. Names in
the [review ledger](../../../../config/semantics/actors.tsv) describe the N64
behavior. They make no claim to original Midway identifiers. Prior
evidence includes the canonical [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md),
[script records](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and [player setup](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md).
Use the per-row evidence column for the specific maintained source or report.

## Replay and limits

From a checkout with the research dependencies and stock ROM, run

```sh
python3 tools/run_trace.py actor_contracts "$ROM"
python3 tools/trial.py "$ROM" controller_io queue_setup segment_wp_800019f0 segment_wp_8000209c segment_wp_8003c2a0
python3 tools/trial.py "$ROM" animation animation_leaves actors controller segment_8003_b segment_wp_800317c8 segment_wp_8003196c segment_wp_80031b00
python3 tools/trial.py "$ROM" decisions segment_wp_80030178 segment_wp_80030208 actor_update actor_sprite actor_separation stage_collision reaction_motion
```

The [probe](../../../../tools/traces/actors/trace_actor_contracts.py) runs original instructions
in bounded synthetic RAM. It verifies the reference sets for eight entries
using the existing work-package scanner. This covers visible mapped
regions, direct transfers, absolute words and nearby high/low pairs.
Dynamically synthesized targets can escape that scan. Modeled calls
explicitly bypass OS services and context switching. No boot, real
peripheral, scheduler timing or gameplay reachability result is implied.

## Input and two missing return values

The [engineering audit](../../../engineering.md) found incompatible C views of
80001BA0. The sole observed source is 8003C2B0, which passes 801AE688
in a0. The callee replaces a0 with the SI queue address before use. Keep
the caller's pointer argument in the shared [prototype](../../../../src/n64/include/pad_query.h).
The caller consumes v0 in two switch cases. The assigned pointer type
models this interface only.

The SDK probes at 8008B180, 8008F1A0 and 8008B200 identify query, receive
and result retrieval. The first record follows the four-byte layout in
[ultralib os_cont.h](https://github.com/decompals/ultralib/blob/e24c836796df4bf520ff8b11a5c9d2cea3a66cbd/include/PR/os_cont.h).
8000196C reads byte 3 for error. 80001BA0 reads byte 2 and inverts the
card-present bit even when the error byte is nonzero. The probe supplies
16 status/error pairs and checks all 64 read footprints and results,
including two different unused pointer values and the switch wrapper.
A clear bit alone does not establish a working Pak. 800019F0 consumes
the separate pad data returned by the verified SDK routine 8008B2D0.

The two C wrappers below used to return void. No disagreement with a C
caller was visible to the audit because 8003C5CC is still assembly.

| Wrapper | Direct caller | Return evidence |
|---|---|---|
| 80001C90 | 8003C60C | 8003C614 saves v0 and 8003C624 compares the result with 10. |
| 80001CBC | 8003C644 | 8003C654 tests v0 for zero before enabling pulse requests at 800A0318. |

Both pass the shared queue, caller state and channel zero. The probe
substitutes three service results at 8008CB60 and 8008D2F0 for each
wrapper and checks all six forwarded words. It never enters the caller's
temporary-stack path. That caller's arena-capacity question remains open.

The [pulse producer](../../../../src/n64/resident/mixed/controller_io.c) accepts a priority,
duration, two wait lengths, two increments and two intervals. The
[worker](../../../../src/n64/resident/platform/segment_wp_8000209c.c) reads the waits unsigned at
800020E0 and 80002158, but compares signed intervals at 8000211C and
8000218C. A replacement request removes the previous process before
the nullable clone. On failure the old settings remain. The [camera
shake process](../01/omega-shake.md) provides one concrete caller. The two
SI operations at 8008CFD0 and 8008D160 check responses against zero
and EB respectively, consistent with the SDK's motor stop/start
operations. The pinned profile I probe in tools/sdk.py found no full
masked match for io/motor. Keep the hardware identification provisional.

The shared [queue](../../../../src/n64/include/message_queue.h) uses the local 8008ECA0
initialization stores and the [verified SDK alias](../../tasks/task6.md). That
implementation retains its address name and single matching credit.
For command events, the [input-history investigation](../07/omega7-resident.md)
and the registry identify the player's High Punch press at 800A049C+10
as 8003C870. Its gate precedes the parser call with table 800B1028.

## Scheduling and ownership

The [Midway comparison](../../../research/midway.md) supports a linked process model.
The [stock allocator probes](../../tasks/task13.md) establish which words the
clone actually inherits. Preserve the distinct +628 clone and +620
restart stack addresses. 80028564 recycles the current process and
hands the scheduler its predecessor before restoring the scheduler
context. 8004CDF8 first removes the projectile's linked process and
actor. 80028408 skips the current process, which exits separately.

The dispatch probe uses a one-node queue and intercepts 8007CAF8.
Seven cases distinguish the ordinary decrement from the restricted
mode and check the switch arguments, cleared cursor, retrace adjustment
and saved-entry handling. Modes below three subtract one plus the extra
ticks and dispatch on a signed nonpositive result. Modes three and above
decrement only class 04xx and dispatch on exact zero. A restricted wait
that starts at zero therefore reaches FFFF without a switch. The
extra-tick address is **802ECD44** in the stock loads and the retrace
handler at 80015950. This resolves a conflicting 802FCD44 spelling in the
registry's dispatcher row. Neither a per-frame cadence nor a capacity
guarantee follows from these tests.

The class-one constructor at 8002ECF4 supplies 80028EAC, also used by
the second controller at 8002EE60. The restart target is 80028F3C,
the existing dispatcher [hold](../06/omega6.md), even though its local alias
mentions pickups. At 80030D2C the companion frame path reads controller
+6E8 and stores the texture ID at companion actor +9C. The constructor's
0x20 by 0x40 allocation and those instructions justify the shared field.
Neither the unchecked clone result nor any resource limit is changed.

## Two frame formats and a movement selector

8002FE54 resolves a word through either table at actor base or base+104.
The offsets in both tables are relative to the same base. 80031070
rounds odd delays above one down and tests phase end before waiting.
The [cross-platform pickup cases](../05/omega5.md) independently exercise
the selector and the distinction between a pose and a terminator.
The [period probe](../../../../tools/behavior.py) covers all halfwords. The
0xFFF case receives the full initial delay. The timer still counts down.
Callback 80028BF4 loads both values from one stream word. Neighbor
80028C18 consumes a sound descriptor with facing-dependent pan.

At 8003174C flag 2 selects the main script interpreter. The other path,
800317C8, takes an actor pointer and returns a status. Caller 80031AA8
consumes its low halfword while 800317B0 ignores it. Both 8003181C and
80031A70 pass a mode, bounds pointer and render halfword to 80031B00.
The latter makes two calls to 8003196C with frame pointers and render
flags. These contracts replace incompatible integer and void views.

[Alternate frames](../../../../src/n64/include/animation_frames.h) store signed anchors at
+8/+A. The [descriptor path](../../../../src/n64/resident/render/descriptor.c) instead uses +C/+E
and a flip field at +8. The alternate branch mirrors an anchor with
`extent - anchor - 1` and compensates the actor position by the old
minus the new offsets in the high half. The probe tests all 16 old/new
flip pairs, including a negative anchor, both restored argument words,
dimensions and pixel pointer. Five stream cases exercise prefix 13,
zero, branch 1 and frame lookahead. Four countdown cases include
unsigned wrap and an empty stream at expiry.

Both movement setup functions return a selector. Calls at 80008538 and
80008598 discard it. The player path at 800293C8 and 800293F0 instead
rejoins at 800293F8 and stores v0 at controller +6E4, then passes the
low half of +6F4 to the timer. The probe checks two tables and both
facings using one synthetic fighter kind. These setups write a speed to
+6F8, a slot used for a record pointer elsewhere. The [run setup](../../../../src/n64/resident/mixed/actor_lifecycle.c)
at 8002EB38 separately selects primary slot 2B, period two and the
kind-dependent speed. 8002B05C chooses the input map slot by comparison
with the player actor. 8002E078 installs a reaction entry, then marks
the victim's +6BE halfword with bit four.

The velocity setter at 8002B1EC updates +14 and +58 together. The
[reaction loop](../02/omega2-reactions.md) clamps both, while the [separation
pass](../01/omega-separation.md) can override only +14. Stage block side
corrections at 80025498 set controller +6AE, suppressing that actor's
share of the close push. The [draw integrator](../02/omega2-resident.md)
preserves the original position snapshot, stack-slot reuse, cached
flags and compiler constraints. The two secondary quads share a signed
Y input at actor +C. Its producer and physical interpretation remain open.
