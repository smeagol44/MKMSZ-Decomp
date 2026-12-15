# Three global boundaries on hold

At `238d6bb6d3c8eac31b831e065db728dc9f1d7324`, the [Task 8A review](../experiments/task8a_review.tsv)
records three exact typed rewrites with weak evidence, no recorded pointer or
callback store, and no admission. The [Task 5 frontier](../config/frontier_task5.tsv)
gives the adjacent proposals below. All addresses are global and ends are exclusive.

| Proposed interval | Entry evidence | End evidence |
|---|---|---|
| 80026B70–80026BC8 (88 B) | The 3,228-byte proposal at 80025ED4 reaches 80026B70 by arithmetic. Its closure needs checking. | 80026BC8 is another `after_return` proposal. Neither side has a maintained neighbour. |
| 8003A2E4–8003A2F0 (12 B) | The 3,456-byte proposal at 80039564 reaches 8003A2E4. [Task 8B ownership](https://github.com/smeagol44/MKMSZ-Decomp/blob/41c1f1b3030dd82f8c455bc40cbb64f653ab9d00/docs/task8b/ownership.tsv) flags open edges there. Check closure before using the predecessor. | 8003A2F0 is a [maintained start](../config/functions.tsv) with separate `pointer-return` evidence (20 offsets in Task 8A). This supports the right boundary only. |
| 8005D9EC–8005DA5C (112 B) | The 6,664-byte proposal at 8005BFB0 ends at 8005D9B8. The 52-byte gap rules out using that proposal as an adjacent predecessor. The gap's contents are unknown here. | 8005DA5C is itself `after_return`. It supplies no independent start. |

[Discovery](../tools/census.py) skips a return's delay slot and any following
zero words, then offers the next unclaimed nonzero word as a weak root.
The [frontier](../tools/frontier.py) permits unresolved indirect calls in a
`bounded` row. That tier alone cannot establish the contiguous, unshared,
closed predecessor needed by [the leaf check](../tools/extent.py).
Repeated addresses in successive screening ledgers trace back to the same
discovery. A following post-return row can derive from the candidate's own
return. Neither observation independently validates the interval.

The [source ledger](sources.md) records a small N64/PS1 reference panel.
[Its N64 column](../config/wiki_pairs.tsv) contains none of these six endpoints.
The pinned Randomizer, wiki and Ghidra revisions were unavailable for public
verification in this pass. Missing coverage says nothing about whether a
caller exists. Cross-port addresses and other Midway titles cannot supply
bank-specific N64 extents. No new stock scan or relocated comparison was
performed. None of the reviewed rows establishes an incoming interior
transfer. Such a transfer would veto a candidate under [review](../tools/review.py).
