# Gemini II · Local multiplayer and Versus

Development branch `gemini/local-versus`, based on `fae0e02` (#219).
See [verification policy](../../engineering/verification.md) and the
[previous combat handoff](stabilization.md).

## Continuation

The first checkpoint adds explicit local assignments and independent event
queues in Byward. Run `ctest -R 'byward_(local|clock)$'` in a desktop build.
Both tests passed on Linux with virtual controllers. The application still
needs the human policy, menu wiring, installed tests and two-pad recording.

Start with the second input map at 80291C08, the two history rings and the
actor input pointer in player_process. Do not enable the debug callbacks on
the original second pad. Preserve the scripted probe for comparisons. Deliver
Training builds before continuing with the Versus lobby, match rules, three
arenas, items, replay exchange and final packaging. Keep clips, profiles,
captured frames, media and all extracted content outside the tree.
