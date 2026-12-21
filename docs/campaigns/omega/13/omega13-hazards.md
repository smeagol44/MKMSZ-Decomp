# Omega XIII — Earth and Fortress model contact

The [resident controller](../../../../src/n64/resident/render/model_contact_hazards.c) bridges stage
model playback, sound, damage, actor placement and a controller restart.
Names are descriptive. The contact shape and timing establish a hazard
without identifying an asset by appearance.

## Identity and extent

Earth calls 8002830C at 802EFE00 with class 0x15, entry 8003B340 and
inherited argument words +714/+718 holding 802F5C70 and zero. Fortress
does the same at 802EF27C with 802F155C and 802F1584. See the
[Earth setup](../../../../src/n64/overlays/earth/earth_omega_802efbe4.c) and [Fortress analysis](../01/omega-fortress-init.md).
Load file 9C or 9E respectively when interpreting those addresses.
Each supplied list starts with the signed halfword 18 followed by
18 distinct signed halfword IDs.

The prior census covers 8003B340–8003BA30, 1,776 bytes. The jump at
8003BA28 returns to 8003B4F0. The 13 additional words at 8003BA30
restore ra, fp and s7 through s0, release the 0x48 frame, return and
execute a nop. The following match starts at 8003BA64. The original
census and workpkg occupied-range scan on the pre-integration tree
had no intervening owner. The probe repeats the closing jump, epilogue
word and reference checks including the delay slot at 8003BA2C.
The normal GCC profile matches all **1,828 bytes** to 8003BA64
exclusive without register bindings or empty assembly.

## Playback and contact

* Each primary gets an initial frame using 80015F80 with the first
  primary's frame count minus one. A corresponding peer, when supplied,
  starts on the same frame. Live translation words at +2C/+30/+34 are
  copied to origins +0C/+10/+14. The controller retains both list
  addresses across waits, requiring the appropriate bank to remain loaded.
* Any primary within inclusive X distance 685 and Y distance 900
  wakes the entire set for a pass. Otherwise it waits two and rescans.
  [800382DC](../../../../src/n64/resident/render/scene_frames.c) uses the first ID of
  **each** list as that group's source. Contact and sound use primary
  results. The two lists do not share a source frame pointer.
* A second Y check uses the advanced position. Frames 9 and 29
  can send slots 0x30 and 0xAB. The second uses level source 0x1D.
  Keep the two local terms for scaled range and falloff separate to
  reproduce GCC's subtraction order. The level helper returns int.
  The caller sign-extends its low byte.
* Frames 9, 10, 29 and 30 also test horizontal distance below 250,
  exclude player action 0x502 and require the hazard X within the
  inclusive player bounds. The vertical test is strict. The player's
  fixed bottom minus 0xD800 must exceed the fixed model Y plus 0x124F8.
  X and Y comparisons use the horizontal and vertical coordinates
  only. The burst receives Z separately.
* Below distance 20, or when player HP is already zero, the controller
  changes layer, captures the four player bounds, Z and count 18,
  then requests a class 0x15 burst at 800604CC and installs 8003B150.
  The [player action](../../../../src/n64/resident/combat/segment_wp_8003b150.c) sets action 0x502,
  zeroes HP and launches further effects. This path does not subtract
  the hazard damage first.
* At larger distances the controller passes the address of its damage
  halfword to [8002E1FC](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c). It installs
  8004EB70 with the current fixed X word at player +714. The return
  from the damage helper does not choose the branch on this pass.
  The initial value is twice difficulty plus four. A reduction or
  cancellation mutates the **same** value for subsequent contacts,
  even at a different model in this controller. This is consistent
  with the [flame caller](../02/omega2-flame.md).

## Verification

Run `python3 tools/run_trace.py paired_hazards "$ROM"` and the normal
target-access check. The probe reads the actual lists and supplies
controlled frame sources, player bounds and a single nearby primary.
Frame advancement, damage, controller allocation and action installation
execute stock code. It models the RNG result and audio services. It
checks both sides of the wake thresholds and inspects origins and
frame indices across every listed model. For difficulty 3 and actor
flag 0x800, two successive contacts on frames 9 and 10 reduce HP by
five then two. The probe resumes at the back edge after a modeled
wait. It does not run either installed player action, the new burst or
a whole stage.

At **8003B9C4**, in the delay slot of the call to install the player
action, the machine issues a four-byte store of the player actor at
the clone result plus 0x6E0. Layer and the six inherited words are
published before the allocation. The probe checks a successful request,
a writable zero-base case that still installs the action and a protected
one that stops before installation. The caller does not consume the
result again. This single nonvolatile guest store is subject to the
[delay-slot rule](../12/omega12-low-access.md). The fixtures do not establish
ordinary exhaustion, a hardware mapping, or a visible gameplay outcome.
