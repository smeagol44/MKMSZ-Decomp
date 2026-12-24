# Aurora VI · Continuation

Branch `aurora/definitive-experience` on `85b811e7`. One review for Mark.
Leave unmerged. [Reproduction](../../../absolute-zero/README.md).

Done
- Looping sounds end. The live game now follows the original driver's
  request queue and status answers. `live_sounds` compares all 70
  placements, `trace_native_audio.py --scripts N` random requests with the
  stock driver.
- Settings on four pages, before and during a game, with keys and buttons
  of the player's choice. `--set KEY=VALUE` takes any of them.

Next
- World pass in `byward/render`: exact colors, perspective, texture
  filters, antialiased pixel scaling, multisampling, internal resolution.
  The video page already lists these, but they have no effect yet.
- Widescreen from a copy of the machine that only draws, so the simulation
  keeps every byte.
- Vibration, then packages, the report and the tracker.

Rules that are easy to break
- The four reference digests and the WESS counts must not change:
  `7dc16d36`, `b1087c80`, `6d82f43a`, `f33831c0`.
- Anything in `Hosted` is compared by `lift_compare`, so it may hold no
  pointers and no unset padding.
- Randomizer work belongs to Entropy.
