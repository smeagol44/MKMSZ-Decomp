# Omega X · Prison intro

The [intro](../../../../src/n64/overlays/prison/prison_intro.c) covers Prison 802ED990–802EDBAC,
540 bytes in the stock USA Rev. 0 overlay. The name is descriptive.
The [Prison catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Prison.md)
identifies stage 4, file 49 and the ten pickups. This analysis concerns
the stock tables only.

## Why +6E0 is populated at 802EDA04

[800281A0](../../../../src/n64/resident/mixed/actors.c) always writes the current actor field.
An empty pool writes null, and the caller does not check the result.
The following first-dispatch bound is specific to this intro.

* [Stage dispatch](../../../../src/n64/resident/world/stage_dispatch.c) installs 8000FF28 in class
  0x15. [The loader](../../../../src/n64/resident/world/stage_start.c) clears 800EEB7C, then sets it
  only on the zero-to-one selector transition. The intervening loading
  panel does not change the selector. Both a fresh file load and an arena
  rewind go through the reset at 80010354. The call at 800104A8 reaches
  [Prison setup](../../../../src/n64/overlays/prison/prison_setup.c), which checks that flag before the
  intro request at 802EDCA8. Other selectors take the 80071500 branch.
  The [separate selector-10 route](../../../../src/n64/resident/world/stage_exits.c) calls 802ED57C,
  not the Prison setup entry. No other stock entry reference was found.
* [Reset](../../../../src/n64/resident/ai/control_actions.c) calls [80024520](../../../../src/n64/resident/actors/segment_wp_80024520.c).
  The 79 links starting at 8010BD20 end with a zero at 80111388, giving
  80 actors of stride 0x118. Up to loader exit the only allocations after
  reset are 80010384 and 8001039C, the [player](../../../../src/n64/resident/actors/segment_wp_8002ecf4.c)
  via 8002EF3C and the auxiliary model at 8006F8F4. There is no cooperative
  wait between reset and exit, including during the file 94 load.
* [Clone](../../../../src/n64/resident/mixed/controller.c) inserts after the current process with wait
  one. Exit resumes the predecessor's scan. Class 0x15 requires normal
  dispatch, where a new child runs on this pass. This assumes ordinary
  stock timing, with at most 32768 [retraces](../../../../src/n64/resident/runtime/retrace_input.c)
  since the dispatch counter reset. The signed wait after subtraction is
  then nonpositive. No guarantee is made under a nine-minute stall, memory
  corruption or a modified scheduler. A missing intro clone never enters
  the function. Missing intervening children can only lower the count.
* The last requests run first. 80017024, 80061678, 80072800, 8004DBF0,
  8005BFB0, 80063C3C and 8006363C allocate no actors before their first
  wait or exit. The late-scene request is absent at selector one.
  [Pickup manager](../../../../src/n64/resident/inventory/manager.c) has ten records, at most one actor
  each. No record is kind four. The player action was cleared in the
  0xA0-byte fill at creation and the fighter child is later in the list.
  Five class 0x56 requests run 802EE320. Their three-entry loops have
  eleven present selectors in total. Repeated texture users can yield
  earlier at 802EE5A8. Counting all eleven is conservative.
* Initial stream words in file 87 for the player and file 49 for every
  pickup and class 0x56 selector exceed 16. The test at 80030568 goes to
  descriptor binding at 80030E34, avoiding interpreter commands, callbacks
  and auxiliary allocations. 802EED58 and 802EE048 update region data
  without actor requests. None of the 24 active-or-inactive file 4E
  triggers qualifies for [dispatch](../../../../src/n64/multi_scope/stage_triggers.c) at the
  initial player position (-653, 192). The class 0x56 edits target the
  distinct 802E729C table. [Passage](../../../../src/n64/overlays/prison/prison_passage.c) waits first.
  Earlier texture groups, fighter and layer processes follow the intro.

At most 4 + 10 + 11 = 25 actors have been taken when the intro requests
one. Palette failure does not skip the request. Both subsequent child
requests ignore their results. The 30 pairs of animation tick and wait
repeat after installing the [player action](../../../../src/n64/overlays/prison/prison_segment.c) at
802ED658, which clears flag 0x20 and starts airborne motion. The call at 802EDB1C
retains [the separate 80044CB4 hold](../../tasks/task13.md). Its internal unchecked
controller store at 80044D44 comes after yields. This bound cannot
justify that store. On return from the stage-four path, which restores
the process after switching to a partner and skips the other-stage
sequence at 80044DB4, the intro releases the palette after unlinking the actor. Removal changes its first
link word, and no allocation intervenes before the +9E read. The intro
requests 80071500 and sets selector two after the final wait.

Run `python3 tools/run_trace.py prison_intro "$ROM"` to check the data above
and two [bounded slices](../../../../tools/traces/stages/trace_prison_intro.py). These execute
the original placement, pool reset, 25 synthetic allocations and intro
with real animation and removal. They model palette success and failure
and stub scheduling, floor lookup, the post-animation call and release.
They do not simulate a full stage. The capacity conclusion uses the
first-dispatch order, not the sample runs. In particular it cannot justify
the class 0x56 stores **after** a duplicate-texture wait on arbitrary
selectors, or later effect requests during gameplay.

## Why the two later processes stay in assembly

* [802F02C0](../../../../src/n64/overlays/prison/prison_wp_802f02c0.c) tests the player's facing,
  position and action 0x200. The resulting 802EFD54 waits ten ticks,
  checks [the Strength Urn flag](../../../../src/n64/resident/inventory/status_callbacks.c) at 801AE47C
  and on the nonzero path requests 802EFA80 at index 0x1F. Each of its
  four loops clears +6E0 before calling 8005EF5C in mode three. A palette,
  texture or actor failure at 8005EFC8, 8005F090 or 8005F114 leaves +6E0
  null for the unconditional +8A store. Even a successful actor allocation
  needs a child controller for the helper's own +708 store at 8005F2EC.
* [Gate panels](../../../../src/n64/overlays/prison/prison_gates.c) can request 802F0D84 after
  controllers of classes two and three have disappeared. That test and
  the subsequent polling of player position and action cannot bound
  other occupants. 802F0ED4 requests 802F0754, which uses the file 8F
  selector result unchecked at 802F0818. The later loop writes +6E0
  through a new class 0x15 clone at 802F0C28 and can yield between rounds.

The same probe checks three failures on the first effect iteration, an
empty actor list entering the capture and an independent empty controller
list at its clone request. All five synthetic cases reach the corresponding
store with base zero. The probe stops before each store. Whether stock play
can exhaust those resources remains open. Revisit with bounds on concurrent
allocations and releases over the entire sequence, including across waits.
