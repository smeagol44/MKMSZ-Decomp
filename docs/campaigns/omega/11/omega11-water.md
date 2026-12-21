# Omega XI · Water spiral

## The startup contract at 802EF784

[water_draw_spiral](../../../../src/n64/overlays/water/water_spiral.c) is an assigned name. Its 1,524
matching bytes end at the next Water controller, 802EFD78. The first store
through the actor is at 802EF95C. The zero test at 802EF9B4 comes **after**
insertion, a two-tick wait and another store. Moving that test earlier
would change the program. The justification for a live actor here is
specific to the launch interval.

* **Reset.** [The Water loader](../../../../src/n64/resident/world/stage_start.c) at 8000F7D0 waits
  64 ticks and sets the display countdown to 30. The earlier
  [loading panel](../../../../src/n64/resident/world/stage_loading_panel.c) sets it to zero only
  before its own first wait. The loader calls 8000D080 and through it
  [80024520](../../../../src/n64/resident/actors/segment_wp_80024520.c), rebuilding all 80 actor
  records from 8010BD20 at stride 0x118. This happens on reload too.
  It is independent of how many controller links survived an earlier
  stage. The first two actors are scene records. The
  [player](../../../../src/n64/resident/actors/segment_wp_8002ecf4.c) takes the third.
* **Order.** Only non-six [setup](../../../../src/n64/overlays/water/water_setup.c) requests the
  spiral, at 802ED44C. Success requires that the eight moving-record
  requests and the scanner request at 802ED43C already succeeded.
  No release or yield separates them. Each [clone](../../../../src/n64/resident/mixed/controller.c)
  inserts after the current process. The spiral therefore starts before
  the scanner, which follows in the **same dispatch**. The scanner
  publishes row 16 even if none of its own children can be created.
  The spiral's first wait for 30 ticks suffices. Fewer free controller
  links can prevent the spiral launch entirely.
* **Time.** Apply the [ordinary scheduler and intact-state assumptions
  from Omega X](../10/omega10-water.md#why-the-first-clone-has-a-slot), including
  at most 0x8000 increments from dispatch reset through each wait test.
  With display enabled, the [frame loop](../../../../src/n64/resident/runtime/frame_loop.c) waits
  for at least two extra ticks before decrementing the countdown once.
  Next dispatch subtracts at least three from the controller's wait.
  A 30-tick wait therefore expires within ten further dispatches,
  well before the display countdown can expire. The
  [input unlock](../../../../src/n64/resident/world/segment_wp_80017024.c) and
  [enemy manager](../../../../src/n64/resident/actors/enemy_commands.c) both wait on that countdown.
  A missing unlock leaves mode six and the initial player gate closed.
  In modes six and seven the 43 input entry points recycle without
  waiting or cloning.

### Actor budget before the spiral request

| Source | Maximum | Evidence |
| --- | ---: | --- |
| Scene pair and player | 3 | Loader above and [fighter setup](../../../../src/n64/resident/actors/actor_spawn.c) |
| Moving records | 8 | Third file 74 table. One call at 800369A0 per process before the loop |
| [Pickup manager](../../../../src/n64/resident/inventory/manager.c) | 9 | One selector call per uncollected record, before its scan loop |
| [Patrol](../../../../src/n64/overlays/water/water_patrol.c) | 8 | One selector call per 0x4B child, before its loop |
| 80039564 emitter | 1 | Wait four, then one actor at 8003985C. The 24 particle slots in the descriptor at 802F2B3C are arena records |
| **Total** | **29** | **51 actor slots remain** |

This count applies to ordinary Water startup. The
[stage sweep](../../../../src/n64/resident/world/stage_dispatch.c) removes the preceding linked
gameplay processes. The HUD, status and separation processes, Water's
[texture cycles](../../../../src/n64/resident/render/texture_groups.c), music, region and camera
updates do not allocate actors in this interval. The
[motion sequence](../../../../src/n64/overlays/water/water_motion.c) first needs an offset change
of 256 in [steps of six](../../../../src/n64/resident/unclassified/8003/segment_wp_8003abf8.c) with a wait per
step. Missing the motion clone instead leaves the completion flag set.
The player starts at the [resident selector position](../../../../src/n64/resident/unclassified/8003/segment_wp_8003bf4c.c)
with the [motion gate](../../../../src/n64/resident/actors/actor_transitions.c) closed. The stock
positions for selectors zero through five miss the switch at row 13,
the splash areas even at maximum height and all eight patrols even
allowing ten steps in either direction. There is no class-two opponent
yet. The three pickups close to spawn points use
[water_icon_award](../../../../src/n64/multi_scope/awards.c). Even a presentation request there
[draws a glyph](../../../../src/n64/resident/inventory/rewards.c) without allocating another actor.

The count is consistent with the [cold Water trace](omega11-lifetime.md#water-startup).
It observes 28, 29 and 30 active actors with the spiral returning to
802EF804, 802EF804 and 802EF9A8 respectively. One trace alone cannot
establish the budget across reloads. Nothing here assumes a full free
controller chain or establishes a general guarantee for actor allocation
later in gameplay.

## Model lifetime and arithmetic

The six arena allocations reserve 41 elements each, including one unused
element per array. Their combined footprint with alignment and links is
0xBC8. A negative texture result exits the process before actor allocation.
There is no analogous palette test or local arena rewind. After animation
one from file 75 and a wait of two, the controller switches the actor
from render 0x40 to 0x80. The [actor pass](../../../../src/n64/resident/render/actor_update.c) can
now submit the [model](../../../../src/n64/resident/render/scene_model.c) at sp+18. Its 72 bytes
remain in the controller frame throughout the perpetual loop. The
halfword 4 at +38 supplies the low byte at +39 used as the
[quad layer](../../../../src/n64/resident/render/model_quads.c). This establishes a local extent,
not the size of every model.

The [scanner](../../../../src/n64/overlays/water/water_trigger_scan.c) and
[event subtype three](../../../../src/n64/overlays/water/water_event.c) select 802F2E78. File 74
rows 2, 17 and 18 redirect to rows 16, 20 and 19. Initial heights are
300, 400 and 373. The [level updates](../10/omega10-water.md) keep each in
32–1152, including the smaller mode-two maximum of 1136. A failed
level clone leaves its initial height. Thus the signed division has
a positive divisor. Even allowing a full signed halfword for Y,
the scaled numerator fits and the next product is bounded by
262144 × 683 from the maximum width 1366.

Every fourth update takes the first point still at Y=3000, if any.
The angle and radius are initialized only on activation. The same pass
projects the point in X/Z, advances its angle by 112 and either sets
its radius to the height-dependent value or subtracts eight with a
zero floor. Vertical motion uses the old velocity before the update on
tick 15 modulo 16. Crossing the upper boundary resets Y and velocity
and resamples X/Z. At height 32, the boundary is +8, so a newly
activated point at zero can reset immediately. No visual identity for
the effect is assumed.

## Remaining Water controller

802EFD78 is still withheld. On selectors below four it waits for
802F2E90, advanced by event subtype four with award bit 1 set.
The launch budget no longer applies. Its first unchecked store at
802F0108 is in the delay slot of the list insertion call. The palette
return reaches sp+D4 at 802F0068, but the actor halfword at +9E
instead receives **incoming s1 minus 128** at 802F0128. Preserve
that live-in in a future reconstruction. The later burst and possible
successor overwrite are examined [separately](../10/omega10-effects.md).

## Reproduction

Run `python3 tools/run_trace.py water_spiral "$ROM"` with the research
dependencies. The [probe](../../../../tools/traces/stages/trace_water_spiral.py) exercises
stock instructions in synthetic memory. It tests modes six and seven,
the wait arithmetic, scanner with no free controller, spawn geometry,
and setup with 9, 10 and 65 available links. Texture groups are skipped.
It models file loading and image services with fixed returns and runs
the allocation prefixes using the actual setup arguments. The emitter
is charged early. Other processes and interrupts are not scheduled.
A separate replay covers texture failure, the successful model switch,
all 40 face records, 16 updates and an area change. Two s1 seeds test
the later controller's palette source. Forced empty actor heads at
both allocation sites demonstrate attempted stores to address 0x7C
in mapped test memory. They establish neither gameplay reachability
nor a hardware outcome.
