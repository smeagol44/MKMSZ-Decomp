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
