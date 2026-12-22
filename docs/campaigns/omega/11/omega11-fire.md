# Omega XI · Fire geometry and controller pressure

The two parents in the [Omega X hold](../10/omega10-stages.md#fire-geometry-processes-withheld)
have different requirements. For Fire 802EE210 the important resource is
the **one node released by the loader**, regardless of the total number
of reachable controllers. The three targets at 802EDCE0 need a separate
argument.

## First allocation after loader exit

[Fire setup](../../../../src/n64/overlays/fire/fire_setup.c) requests 802EE210 at 802ED34C.
It passes 802F1768 in controller +6F4. This is a single 12-byte triple,
followed by three zero words. [GeometryLists](../../../../src/n64/include/fire.h)
names its words in order of the copies to +700, +704 and +708. The
[consumer](../../../../src/n64/resident/render/geometry_motion.c) saves and updates the indicated
regions, floors and walls. See [the checked list lengths](../02/omega2-motion-inputs.md).
All names here are descriptive.

On the ordinary route, the [loader](../../../../src/n64/resident/world/stage_start.c) runs from
wake through setup to exit without another yield. A missing node during
the launch sequence suppresses that request and the remaining suffix.
If class 0x1E was installed at all, all earlier requests, including
player creation, succeeded. The [scheduler](../../../../src/n64/resident/mixed/controller.c) pushes
the exiting loader onto the free list and runs the newest children first.
A shortened list changes which of the later requests ran. It cannot
insert another process between the loader and those children.

The [prefix analysis](../10/omega10-stages.md#what-49-reachable-controllers-suffice-for)
leaves two ways to consume the node before class 0x1E runs. Both require
a first-pass contact. Check these against stock file 3A, even when event
state survives a retry.

* [Reset](../../../../src/n64/resident/world/stage_view_init.c) selects fighter 4. [Player creation](../../../../src/n64/resident/actors/segment_wp_8002ecf4.c)
  finishes [spawn placement](../../../../src/n64/resident/unclassified/8003/segment_wp_8003bf4c.c) before the Fire
  overlay can increment the selector. The [Fire catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Fire.md)
  distinguishes the three icon checkpoints from selector 5, which skips
  this parent. Initial whole X coordinates for selectors 0 through 4
  are −642, −642, 9474, 20421 and 42474. No wall indexed by 802F10D0
  lies within 24 + 42 units of any spawn. The player process and the
  moving geometry have yet to run.
* Fresh setup clears 802F18C0 through 802F192F. On reuse the [scanner](../../../../src/n64/overlays/fire/fire_scan.c)
  waits before clearing the jet count. Only [event subtype 3](../../../../src/n64/overlays/fire/fire_event.c)
  supplies those indices. Records 13, 14, 23, 27, 30, 32, 35, 39 and
  42 supply all stock groups. Even testing all three mask bits, the
  only [jet](../../../../src/n64/overlays/fire/fire_contact.c) within 24 + 40 X units is index 36
  from event 39, at checkpoint 4. Its Y interval ends at −612.
  The [descriptor](../../../../src/n64/resident/render/descriptor.c) gives dy −6, and [the player
  offset](../../../../src/n64/resident/unclassified/8002/segment_wp_8002ef3c.c) is 108. The top is
  −120 − 2 × (−6 + 108) = −324. There is no overlap. A center hit
  would wait before any burst.

Thus the first class 0x32 request has a live target. This argument
assumes a valid scheduler list, normal dispatch of one-tick children
on that pass and the stock stage route, as in Omega X. It needs no
minimum post-quit population. The persistent geometry child has no
natural exit and the ordinary Fire route does not remove class 0x32
individually. A low-type or full clear removes the waiting parent as
well. Isolation suspends both.

## Motion and failure behavior

[Event subtype 1](../../../../src/n64/overlays/fire/fire_event.c) requests motion only when the
award bits equal seven. The parent polls every two ticks. It sets the
word to 2 before attempting the later motion clone, then exits even
on failure. That can leave the busy value in place. On success
[8003ABF8](../../../../src/n64/resident/unclassified/8003/segment_wp_8003abf8.c) subtracts six from Y starting
at zero until reaching −642. It then adds six once, leaving **−636**
and clearing the word. Both comparisons use −640. Do not clamp the
last step.

The 280-byte closed body jumps back to 802EE2BC before the nine-word
restore at 802EE328. The restore releases the matching 0x48 frame,
has one final return and no incoming references including the jump
delay slot under the work-package scan. GCC 2.7 reproduces all 316
bytes through 802EE34C exclusive. Removing the tied cursor adds two
words. The setup caller still matches all 1,560 bytes.

## Capacity tests and limits

The [probe](../../../../tools/traces/stages/trace_fire_geometry.py) uses real descriptor binding,
bounds, event writes, allocation, exits and dispatch. It models loading,
display, sound and time as in Omega X. It checks the first geometry
request against the exiting loader's actual address, all 45 selector
and jet-group combinations, and 41 shortened lists. Missing nodes stay
charged to the global counter. The panel is deliberately retained.

| Optional 80016768 | Minimum reachable for 802EDCE0 to run | For 802EE210 to run | For all four targets |
|---|---:|---:|---:|
| Absent | 18 | 19 | 37 |
| Present | 19 | 20 | 38 |

At 18 reachable nodes (47 absent), the optional-off case runs the
platform parent and fills only its first target. The optional-on case
installs neither parent. Both omit the delayed gameplay-enable process.
One short of the rightmost column, the third platform target is missing.
The probe does not establish a playable transition to those capacities,
or that the player can then trip a switch. The old 49-node result
still reproduces under **artificial** simultaneous contacts.

```sh
python3 tools/run_trace.py fire_geometry "$ROM"
python3 tools/run_trace.py geometry_sound "$ROM"
python3 tools/trial.py "$ROM" fire_geometry fire_setup
python3 tools/register_constraints.py
```

## Withheld platform trial

[Sigma III](../../sigma/sigma3.md#fire-802edce0) later admitted this
function. The [probe](../../../../tools/traces/stages/trace_fire_geometry.py) now
executes the three loads against readable and protected low pages. The
text below records the state of this campaign.

The [excluded C trial](../../../../experiments/omega11/overlay_fire_802EDCE0.c)
reproduces all 1,328 bytes, including the detached restore described
in [Omega X](../10/omega10-stages.md#fire-geometry-processes-withheld).
This changes no production bytes. The three camera requests use the
first floor from their corresponding controller. The third switch
also tries to restart the second platform before reading the third
floor list. The separate alternate route bypasses the camera logic.

To inspect class 0x1D during the loop, start from the controller address.
The initial stack at +628 minus the 0x48 frame puts the target words at
**+5F0, +5F4 and +5F8**. Match each nonzero word against the active
class 0x28 list. The award parent uses +5F0 for its class 0x32 child.
With each switch artificially requested against a missing target, the
probe observes a zero base register just before the respective +704 load
at 802EDE28, 802EDF4C or 802EE0CC. It stops before executing that load.
A synthetic request says nothing about the reachability of that switch
with the reduced pool. With 34–36 reachable nodes, the
panel and no optional process, the loader can install the delayed
gameplay-enable process yet lose one or more platform targets. The
[conditional Fire replay](omega11-lifetime.md#fire-after-quit)
independently observes missing pointers in gameplay mode after a
staged quit. Neither observation establishes natural input timing or
a later switch activation.

```sh
python3 tools/workbench.py --rom "$ROM" check overlay_fire 802EDCE0 802EE210 \
    experiments/omega11/overlay_fire_802EDCE0.c
```
