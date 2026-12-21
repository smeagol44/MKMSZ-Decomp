# Omega XI — Prison credential lifts

[802EE320](../../../../src/n64/overlays/prison/prison_lifts.c) covers 2,616 bytes through 802EED58.
The [Prison Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Prison.md)
describes credential ownership. The function uses the awards word at
802C0D54. Its initial local value is the signed low half at 802C0D56.
On mismatch, bit 0 of the new mask is always on and bits 1..3 come
from awards 0..2. At the current stop use the base palette. For a
different stop with its bit set use the alternate palette. Unset bits
do not force a reset. Input combinations 0x22 and 0x82 require the
corresponding alternate palette. The latter check can replace the
former request. A player within one Y unit of a lower-index stop can
also recall the platform. Movement clamps a final short step and
translates two mesh entries, a floor, a wall and every present sign.

## Why a negative sign texture can be read

[Stage 4 start](../../../../src/n64/resident/world/stage_start.c) calls [setup](../../../../src/n64/overlays/prison/prison_setup.c)
on every entry. Four 27 by 26 requests precede five consecutive class
0x56 launches. The halfword table at 802F26D0 is indexed by selectors
4..7 from base 802F26C8. Positive means unclaimed. A first user
advances one frame, negates the ID and publishes its actor in the
corresponding word at 802F26D8..E4. A negative ID causes a two-tick
wait followed by a 64-byte copy from owner +60..9F. Texture exhaustion
also produces a negative ID. This makes the history of these four
pointers essential.

1. On a cold overlay load the loader clears 802F26D0..271F, resets
   image slots and reads files 4D and 5D. They leave resource_floor at
   803BA528. Even charging every handle 80..23F another 512 bytes
   leaves 56,024 bytes below 80400000. [Palette storage](../../../../src/n64/resident/render/resources.c)
   persists at most once per handle until the image arena itself is
   reset. A [5F frontend reset](../../../../src/n64/resident/ui/frontend_start.c) starts lower
   still, at 8034DE20 after that package. Dynamic textures descend
   from the opposite end. The largest initial charge here is 32×64
   for the player plus four 32×26 requests, just 5,376 bytes.
2. At a reused-bank start, [transient release](../../../../src/n64/resident/render/segment_wp_8001c8d0.c)
   skips fixed entries, even busy ones, but releases **every** stack
   slot. Removing the last live stack entry restores 80400000. A
   previously released stack with no live entries also has that top.
   The three fixed reservations 200..202 may all stay busy. The
   stack can supply all five requests regardless. No intervening
   yield lets the pickup manager take slots before the four requests.
3. A truncated prefix of 0..4 successful lift requests cannot charge
   [HUD textures](../../../../src/n64/resident/ui/gameplay_hud.c). The HUD request at stage
   start follows the five lifts, pickups and further controller
   requests without a yield or release. Once the controller free
   list runs out it stays empty through those requests. A later
   rejoin can change the next entry's capacity without affecting this
   ordering. The upward image writes outside palette storage in this
   stage are the initial packages and HUD. Other resident direct
   callers of 8001BF70 are package wrappers, 800366B4 for moving
   records and 80065668 for the debug opponent. Neither of those
   processes runs for Prison. No Prison direct caller was found.
4. A full five-lift launch executes in reverse request order. At
   802F25C0 the first two selectors are 6,7. Next 802F2568 uses 5
   before waiting on 6. Next 802F24B8 uses 4 before waiting on 5.
   Thus **all four owners are published on the first pass** of a
   successful full startup, before gameplay. The HUD itself runs
   earlier on that pass, after the loader has already reserved the
   four textures. A quit that abandons that startup goes through a
   cold load on subsequent stage entry. Even one extra six-frame
   HUD charge of 1,144 bytes fits the preceding margin.
5. The actor pool has static backing. A [pool reset](../../../../src/n64/resident/actors/segment_wp_80024520.c)
   rewrites links and subsequent allocations clear or reuse records.
   Neither operation erases the four owner words in the retained
   overlay. Even if repeated HUD charges eventually cause texture
   failure, a retained owner can point at an unrelated actor, a free
   record or the destination itself. The aligned 64-byte copy remains
   inside an actor and copies also the embedded pointer bits. There
   is no claim those old fields still describe a valid sign. No
   fallback or correction was added.

This argument assumes intact engine tables. It needs neither a bound on
the number of lives nor the same controller capacity between visits.
The stock GTTBHR password sets the lives option to 1000. Eventual
exhaustion in a complete playthrough has **not** been demonstrated.

## Actor count through the final request

The three-sign row can encounter two duplicate waits before requesting
its last actor. Count through dispatch tick four, taking the first
lift entry as tick zero. Another wait can delay its last **copy** to
tick six. A missing child or an earlier duplicate changes the order
and cannot increase this bound. All eleven requests and all ten
pickups fit even before crediting any release.

* As in the [Prison intro](../10/omega10-prison.md), charge two background
  records, the player, the auxiliary model, ten pickups, eleven signs
  and one intro actor. Add the [layer actor](../../../../src/n64/resident/mixed/process_launch.c)
  at 80063FC4. This makes **27 of 80**. Startup resets actors on every
  selector, including a retained overlay. File 49 sign streams start
  with descriptors, so a first owner's advance does not recursively
  allocate. None of the ten pickups is a script record.
* [80017024](../../../../src/n64/resident/world/segment_wp_80017024.c) waits eight ticks and for
  101 before releasing control. Omitting it leaves the loader mode.
  The enemy loop follows the lifts. Outside the intro it polls
  8009A9C8, set to three at stage start, every two ticks, then waits
  one more tick before scanning. The [frame loop](../../../../src/n64/resident/runtime/frame_loop.c)
  decrements that word after dispatch, at most once per frame. During
  the intro the enemy loop starts later still.
* The nine [player placements](../../../../src/n64/resident/unclassified/8003/segment_wp_8003bf4c.c) miss
  the active trigger boxes except 21 (zoom). They are all more than
  1,500 units from the panel wake center 14,068. The passage tests
  at selectors 1, 2, 3 and 5 start left of their wall X minus 203.
  802EED58 waits six ticks. 802EE048 moves region data. Layer
  animation, gate images and the zoom children require no additional
  actor. The [late encounter](../../../../src/n64/resident/unclassified/8006/prison_encounter.c) uses the
  existing auxiliary model. It waits four ticks before loading at
  earlier selectors. At selector nine it enters 8006F588 as action
  303, where [8006DC18](../../../../src/n64/resident/unclassified/8006/segment_wp_8006dc18.c) waits four
  ticks before deciding a response. This bound applies only to the
  startup sign requests, not subsequent gameplay effects.

## Movement and tests

[Stage start](../../../../src/n64/resident/world/stage_start.c) reloads files 4A and 4E after
the cold-load and retained-bank paths converge. It links fresh scene
tables on both routes. Even a mid-travel exit therefore leaves the
next lift at its index-zero height. The files give the following data. The two mesh entries for a
lift agree. Their X can differ by one from the floor. Walls start
25 units below the floor. Every vertical delta is applied to all
four entries, keeping those offsets.

| Row | Floor X | Stops by index | Mesh Y minus floor Y |
|---|---:|---|---:|
| 802F2460 | 25088 | 877, 410, −58 | 12 |
| 802F2510 | 29696 | −58, −512 | 14 |
| 802F24B8 | 29440 | 877, 410 | 12 |
| 802F2568 | 34682 | 410, −45 | 13 |
| 802F25C0 | 38144 | −45, −505 | 1 |

Every row starts at index zero and every present sign has shift
count 0..3. The missing sign is always last. Manual commands test
array bounds and nonnull slots before palette comparison. Automatic
recall selects only an earlier index, so neither route can select
the absent last stop or the current stop. Each row has its own
floor with a strictly decreasing sequence of reachable Y values.
From its current stop the selected step of ±5 therefore enters the
movement loop and the clamped last update reaches the next stop.
Even before the first update [80064EC8](../../../../src/n64/resident/audio/segment_wp_80064ec8.c)
sets bytes 4 and 5. At arrival 80064DD0 uses the latest pan and level.

Run `python3 tools/run_trace.py prison_lifts "$ROM"`. The probe loads
4D and 5D with stock resource accounting, stubbing upload drain. It
executes each possible prefix followed by a full set of launches
after transient release, actor reset and an extra synthetic charge for
all palette handles. It then forces room for four through zero sign
textures, reusing the overlay with different actor occupancy. **Release
restores texture_top, not resource_floor**. The probe checks source
alignment and offsets on every copy. Eleven synthetic journeys
exercise all five rows, manual upward travel and off-platform recall
to stop zero. They set player input, X and Y directly, use real
parameter initialization and intercept pan, random draw and audio
outputs. This isolates the lifts. The surrounding actor census and
allocation order are separate static arguments.

## Scope of the final 52 bytes

The back edge at 802EED1C jumps to 802EE63C. GCC emits thirteen
epilogue words after its delay slot. The conservative work-package
scan flags one real address construction, resident 80038724 forming
802EED24. This is case zero of [fire_script_dispatch](../../../../src/n64/resident/inventory/rewards.c),
the target [fire_script_0](../../../../src/n64/overlays/fire/fire.c) in the **Fire** bank.
The [pickup audit](../../tasks/task2.md) places all three references to that
dispatcher in file 9D at records 3..5. The lift probe checks these
references, the absence of Prison-visible references to the dispatcher
and all ten Prison callback words. No transfer into the Prison delay
slot or epilogue was identified. The generic tail screen remains
conservative. This scoped review relies on the stock pickup tables.
