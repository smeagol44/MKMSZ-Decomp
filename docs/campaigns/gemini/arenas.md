# Gemini II · Arena fidelity

Branch `gemini/arena-fidelity` starts at `53b87ce` (#220).
See the [original Versus handoff](gemini2.md) and
[verification policy](../../engineering/verification.md).

## Source map

| Mechanism | Evidence from the matching sources |
|---|---|
| [Temple column](../../../src/n64/overlays/temple/temple_crushing_column.c) | Objects 311–314 correspond to wall boxes 22–25. Activation uses grounded proximity to the actor box. A wait of 10 precedes the accelerating descent. Center contact is lethal. Glancing contact uses a separate, latched knockback. Sounds 0x16 and 0x15 mark impact and retraction. |
| [Prison crusher](../../../src/n64/overlays/prison/prison_crusher.c) | [Scheduler](../../../src/n64/overlays/prison/prison_mechanisms.c) sets the seven origins. Source 0x34, contact on returned frame 16, ±76 center interval, wall changes at 27, 29 and 33. Sounds 0x114 and 0x1A. |
| [Wind](../omega/01/omega-wind-platform.md) | The drop controller resolves floor indices to groups of scene records. Inspect the original meshes, flags, heights and depths together before relocating a platform. |
| [Falling](../../../src/n64/resident/world/player_fall.c) | Player transition at 0x800361E4 starts sound 0xAA with tag 2. Pose streams 0:0x1E then 1:8 precede the floor impact, tag stop, effect and death. Campaign lock and continue behavior operate on the global player. |

## Continuation

First checkpoint. Confirm the source objects at runtime, recover their
faces and timing in private installed stages and adapt collision, sound
and reactions for two owners. Preserve previous replay simulations 1–9.
Exercise both controllers, match policies and installed builds before
submitting for review. Keep reference media and captures private.
