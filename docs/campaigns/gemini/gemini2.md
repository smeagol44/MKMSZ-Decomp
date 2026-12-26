# Gemini II · Local multiplayer and Versus

Development branch `gemini/local-versus`, based on `fae0e02` (#219).
See [verification policy](../../engineering/verification.md) and the
[previous combat handoff](stabilization.md).

## Continuation

Two-player Training checkpoint. Byward owns two timestamp queues and
explicit local assignments. The application owns menus and interruption
policy. Human control in the second slot uses the second action map, a
separate transition dispatcher and the recovered player process. Older
clips retain their original room. Simulation 5 saves both logical masks.
See [the controls](../../../absolute-zero/RUN.md#two-player-practice).

Linux checks passed for Byward clock and virtual controllers, frontend,
shell, installed Training, cold playback of simulations 1–4 and the new
installed_test local case. The latter joined on shared keys, fired two
Jax missiles on the same input tick and checked equal energy and damage,
P2 reset, jumping, both markers and replay rejection after changing P2
input. The new clip matched 450 checks on cold application playback.
Physical controllers and platform packages still need testing.

The owner received the three Training packages from PR head 3f072bc.
Both AppImages on Linux and the packaged Windows binary under Wine in
an offline virtual machine matched the same 450 checks. Native Windows
hardware, Deck and physical controller behavior still need owner testing.

Versus checkpoint. Play now offers a rules lobby and independent fighter
selection. The room holds a per-match Duel. Simulation 6 records its rules
and one initial fighter transaction. Three layouts use replacement contact
rows in the transient stage, the original contact solver and a deterministic
hazard and item clock. The installed_test versus pilot exercised all three
and played their clips back. The media-free arena test covers scoring,
double knockouts, tied pickups and damage.

Arena presentation checkpoint. Wind and Fortress contribute scenery and
platform materials from the installed media at runtime. The draw queue
projects the new decks with the original view. World-space warnings, drops,
countdown, controls and match score use the same sampled state. Checked
the three arenas visually via offscreen Vulkan and the corresponding
installed cold clips. An exploratory mirror jump reached the elevated
deck with every available body. That exposed a player-only midair steering
branch in actor_run_airborne_motion.

## Final gameplay checkpoint

The steering and per-body walk rates are now routed independently. Cold
Training uses simulation 7. The intermediate simulation 5 remains readable.
Versus uses simulation 6. The new code handles simultaneous ordinary
strikes, interrupted light effects, P2 powers and contested Training items.
The camera follows the higher fighter. See the [owner guide](../../../absolute-zero/RUN.md#local-versus).

Both slots reached the high deck for all 46 available bodies. The extra
local sweep completed 230 pairs and 278,288 ticks. To resume, finish the
private cold playback checks against the three packages from this head,
record their CI provenance and complete the architecture and review notes.
No private media, profiles, clips or diagnostics belong in Git. Do not merge.
