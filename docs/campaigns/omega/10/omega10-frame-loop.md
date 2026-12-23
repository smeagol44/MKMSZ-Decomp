# Frame dispatch and camera recovery

Global 80012E04–80014308 is [game_frame_loop](../../../../src/n64/resident/runtime/frame_loop.c),
a project description. The only outside reference found by the
[work-package scanner](../../../../tools/workpkg.py) is the call at 80002570.
After the PI worker starts, [80002540](../../../../src/n64/resident/libultra/os/osCreateMesgQueue.c) installs
the shared byte-buffer pointer at 80112014, initializes the arena and display, calls
[800615D8](../../../../src/n64/resident/render/stage_fades.c) to fill 0x241 halfwords
with 128, and calls this loop. The nominal zero return cannot be
reached through the stock loop.

The pre-match census followed 5,328 bytes to 800142D4. The unconditional
jump at 800142CC returns to 80012F70. The compiled 13-word dead epilogue
immediately after the delay slot reproduces the remaining 52 bytes,
including the sole return in the penultimate word. The delay slot and
epilogue had no outside references. The pre-integration occupancy check
found no conflicting range and the next independent function starts at
80014308. The maintained digest covers all 5,380 bytes.

## Execution order

1. Initialize arena and view state, build the controller pool, start
   type 0x15 at 8001459C, dispatch once and upload a palette. Three
   no-op targets have unambiguous call sites. 80012E44 passes 14 and
   zero to 800707C4. The two calls at 80012EF4 and 80012EFC pass sp+50
   and sp+78 to 800707DC. The later path branch at 80013D54 passes
   minus one to 80070784. These are observed call shapes. None of the
   three stubs reads the arguments.
2. Apply the optional pan before beginning the draw. With action 0x30E,
   render bit 0x10 selects the sign of a 2048-unit step, capped at
   ±48000. Otherwise the offset returns toward zero. The test for
   settling uses the magnitude **after** an arithmetic shift by eight.
3. Restore the controller sentinel. [Retrace handling](../../../../src/n64/resident/runtime/retrace_input.c)
   supplies masks at ID bases 0 and 32 to [80015D90](../../../../src/n64/resident/platform/pad_button_edges.c).
   It stacks at most 16 halfwords in 800C1310–800C1330. The loop pops
   them in reverse, indexing 64 eight-byte records at 8009A9D4. The
   first halfword supplies the controller type and the word at +4 its
   entry. A null entry or scheduler mode at least three consumes the
   ID without launching it. An empty pool instead leaves the ID pending.
4. Dispatch controllers and call 800019C8. Unless the halfword at
   802ECE18 is 22, modes below three and modes five and six run stage
   contacts for the player and controller types two and three when present.
5. Install the view even without a player. When 8009A9D0 is set, call
   8001B57C, update and draw the actor list, wait for swap idle and
   wait until the volatile retrace halfword reaches two. Drain uploads.
   A nonzero 8009A9C8 suppresses submission and decrements the count.
   Poll mapped buttons at the end of every frame.

## Camera views and path state

The base at 80111DF0 overlaps the [stage window](../09/omega9-stages.md)
at +18. The 0x80-byte view covers the fields needed here, without
assuming an array or the full extent of the engine's camera storage.
The current X, Y and Z words are at +54, +58 and +5C. Mode-two
targets occupy +74, +78 and +7C.

* **8009A914 equals zero.** Use 800BF298 and 800BF29C shifted by eight,
  with a 160-unit Y correction. Preserve the transient actor X store
  and immediate restoration. This direct load agrees with the
  [canonical stage comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md).
  It does not explain lighting differences for entries using mode two.
* **Mode two.** When the actor's signed +AC is at least 4080 or +B0 is
  zero, use the dead zone. Center offsets are +8 and +C, spans at +0
  and +4. Flag 0x80 holds Y. Add the phase step at +1C to +18 and cap
  above 1024. Linear X and Y interpolation shifts the sum, while Z
  shifts each product separately. The other branch resets width and
  horizontal bias, rotates a scale vector from the actor axis and uses
  a sine-derived weight. Both branches shift the coordinates and targets
  in place, then restore the current position to fixed point.
* **Other modes.** Estimate angular error, apply a dead zone around
  1024 and request a path step unless locked at +40. Pitch is computed
  and immediately cleared. Crossing a horizontal limit sets the lock.
  The lower comparison really tests X against the **lower Y** bound
  and then copies the lower X bound.

The frame call at 80013E70 and [actor call](../../../../src/n64/resident/render/actor_update.c)
at 80018250 now share the [nine-argument spline declaration](../../../../src/n64/include/stage_path.h).
Only the frame loop supplies a tangent destination, at 80111E74. See
[the prior spline analysis](../02/omega2-combat.md) and [actor floor
behavior](../02/omega2-resident.md). The frame loop preserves an analogous
stack dependency at sp+CC. A locked frame skips the solver. Inactive or
below-minimum paths can return zero without writing Y. Endpoint exits
can return zero after writing it. An empty memory output at entry
captures the incoming slot once. Subsequent frames retain its last
contents. The comparison uses the wrapped magnitude of Y minus player Y
minus 0xB400, shifted by eight. When positive it replaces the slot
with player Y **minus** 0xB400. The follow step limits movement to
32 whole units before the upper clamp.

On zero, search the 0x270-byte records for flag 0x4000 at +24C and
the next order at +250. A miss keeps the old pointer but advances
the order and stores the exhausted index. No safe next evaluation
is implied. The reverse search requires negative status and order
above one. The matched solver returns only zero, one and two.

## Reproduction and limits

Run `python3 tools/run_trace.py frame_loop "$ROM"` with the existing research
dependencies. The [probe](../../../../tools/traces/platform/trace_frame_loop.py) checks the
boundary and stub references and exercises 15 bounded frame slices
across four synthetic setups. It runs the stock pool, clones, input
stack, camera arithmetic, matrix helpers and solver. The negative
status case alone supplies a synthetic solver result. Startup services,
context save, dispatch, stage contacts, drawing and device calls are
intercepted explicitly. Retrace state is supplied. This checks local
effects and ordering, without validating asynchronous progress, lighting
or path availability in every level.

GCC 2.7 with the maintained debug profile reproduces the loop. Independent
address labels describe overlapping views. Keep the install calls inside
each view branch. Moving them to one shared tail changes scheduling.
In the direction products around 80013CCC, splitting each load from
its multiply onto separate lines introduced four extra delay words
under the debug profile. The [constraint inventory](../../../register-constraints.md)
records the remaining register and memory dependencies.
