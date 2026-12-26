# Prometheus IV · Beyond the memory map

## Continuation

Work from this branch, based on Sentinel II (#215, `bbf2fe5`). The matching
tree and console media stay separate. No merge or release is authorized.

Initial audit found that the existing machine already backs 8 MiB. A byte
per instruction word for hooks, a two-byte comparison slot per byte on
demand and two test snapshot implementations all follow that same size.
The player also puts executable dispatch stubs, notes and character data
together at one fixed base. The rival has a separate fixed window.
See [SOUL instances](../../soul-instances.md) and
[the replay boundary](../sentinel/sentinel2.md#reconstruction-and-the-prometheus-boundary).

Keep the execution window bounded. Next implement deterministic, checked
data regions outside it, carry them through strict comparison and rewind,
and separate the shared entry points from per-instance resources. Check
allocator consumers and host stack ownership before changing capacities.
Compare both stock tapes and older replay files, measure real packages and
exercise pressure, reload and teardown. Record evidence and outstanding
limits here before review.

Checkpoint 1 adds Byward regions, comparison and shared test snapshots,
and replaces the fixed 128-entry context array. Engine machine, region and
lift tests passed locally, including 160 suspended stacks. The next consumer
is the SOUL builder. Keep executable stubs in the core, map owned templates
once per stage and use journaled reset on reload. Private verification and
packages are pending.

Checkpoint 2 moves both builds to independently sized templates and
per-machine copies. Only the common dispatch code stays at its original
PCs. SOUL notes and texture leases are native stage state. Explicitly
back 256-color transfers including the frozen palette. Without that tail,
both the interpreter and lift faulted in Temple. Older stock and Jax clips,
117 move starts and 28 rival pairings now pass. The media-free test packs
32 bodies and replaces one. Next address native allocation pressure without
changing stock semantics, finish measurements and collect CI packages.

Checkpoint 3 adds bounded overflow storage for imported-player requests
and versions that policy in clips. Private capacity runs on both execution
paths reached 160 actors and 130 suspended test jobs. Older clips load
under the original rules. Rebuild the execution receipts, verify installed
and randomized routes, finish the report and collect all three CI packages.

Checkpoint 4 covers fragmented replacement and a reproducible oversized
fixture. The new test first failed in the small middle hole and now passes.
Both enlarged fighters and the normal pair matched every pre-input check
in 4,000 ticks against main. All four game modes, strict tapes, installed
restart, older clips, diagnostics and roster sweeps passed. Complete the
tracker receipts, report, documentation and review using this source.
