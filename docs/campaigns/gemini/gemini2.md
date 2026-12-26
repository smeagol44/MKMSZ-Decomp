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

Next deliver the three CI Training packages to the owner. Continue with
the Versus flow, arena geometry, hazards, independent items, match
replays and extended combat verification. Check imported movement rates,
paired actions, slot order and legacy sweeps. Keep private media, clips,
profiles and diagnostics outside history. Do not merge.
