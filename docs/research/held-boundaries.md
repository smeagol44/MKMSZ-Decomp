# Three historical global boundary holds

[Omega VIII](../campaigns/omega/08/omega8-gameplay.md) adds independent PS1 evidence for
80026B70 and its successor. [Omega X](../campaigns/omega/10/omega10-effects.md#global-8005d9ec8005da5c)
corroborates 8005D9EC. [Omega XI](../campaigns/omega/11/omega11-process.md#particle-contracts-and-the-last-held-global-boundary)
adds the paired neighborhoods and descriptor evidence for 8003A2E4.
The following diagnostic records the original review.

## Mark’s stock-ROM diagnostic

Mark verified the clean USA Rev 0 z64 against the [required SHA-256](../../tools/layout.py)
and regenerated the census on main `31fb7aaa19c182d05dc62e76c32a6042cd7fca97`.
He ran the exact PR #18 tool and test patch from
`9933735628c1d4ef67a56f2a77e3e9cdd68e93ca` against that census.
The diagnostic exited successfully and returned exactly three rows, all held.

All intervals are global with exclusive ends. One of the three had a closed
predecessor, one had a successor anchor, and none had both.

| Global interval | Closed predecessor | Successor anchor | `hold_reason` |
|---|---|---|---|
| 80026B70–80026BC8 (88 B) | Yes | No | `no-successor-anchor` |
| 8003A2E4–8003A2F0 (12 B) | No | Yes | `no-entry-lead` |
| 8005D9EC–8005DA5C (112 B) | No | No | `no-entry-lead,no-successor-anchor` |

The tool found no external transfer into the interior of any of the three
intervals. Such a transfer would veto a candidate under [review](../../tools/review.py).
Its absence proves neither boundary. The run changed no code, digests or
configuration and promoted no functions. It did not compare relocated
candidate bytes or verify full-ROM builds. Recheck these results if the
code or census inputs change.

## Context for the holds

The [Task 8A review](../../experiments/task8a_review.tsv) records three exact
typed rewrites with weak evidence, no recorded pointer or callback store,
and no admission. The [Task 5 frontier](../../config/frontier_task5.tsv)
provides the adjacent proposals.

* **80026B70** has a closed predecessor in Mark’s census. The following
  80026BC8 proposal uses the same `after_return` heuristic.
* **8003A2E4** has a [maintained successor](../../config/functions.tsv) at
  8003A2F0 with separate `pointer-return` evidence (20 offsets in Task 8A).
  This supports only the right boundary. The 3,456-byte proposal at 80039564
  reaches 8003A2E4 arithmetically, but the diagnostic found no closed
  predecessor.
* **8005D9EC** lies 52 bytes beyond the end of the 6,664-byte proposal at
  8005BFB0. That proposal cannot supply an adjacent predecessor. The following
  8005DA5C proposal is itself `after_return`.

[Discovery](../../tools/census.py) skips a return's delay slot and any following
zero words. It proposes the next nonzero word only if stronger roots have
left it unclaimed.
The [frontier](../../tools/frontier.py) permits unresolved indirect calls in a
`bounded` row. That tier alone cannot establish the contiguous, unshared,
closed predecessor needed by [the leaf check](../../tools/extent.py).
Repeated addresses in successive screening ledgers trace back to the same
discovery. A following post-return row can derive from the candidate's own
return. Neither observation independently validates the interval.

The [source ledger](sources.md) records a small N64/PS1 reference panel.
[Its N64 column](../../config/wiki_pairs.tsv) contains none of these six endpoints.
The pinned Randomizer, wiki and Ghidra revisions were unavailable for public
verification in this pass. Missing coverage says nothing about whether a
caller exists. The pinned [MythologyKombat project](https://github.com/PAumedes/MythologyKombat/blob/a7bda2c663ef870153a14c389b6d0b03aa59ae26/README.md)
targets PS1. The [Trilogy split finder](https://github.com/cultofblue/MKTrilogyN64Recomp/blob/f589dfc2227a118e0706c4bd9fbaca487d68b7b7/tools/find_hidden_funcs.py)
also proposes starts after returns, in another game. Neither supplies
bank-specific N64 extents here.

## Local checks

Use Python 3.12 from the repository root. The synthetic tests need no ROM.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-research.txt
PYTHONPATH=tools python -m unittest discover -s tests -p test_held_boundaries.py -v
```

On an authorized host, set `ROM` to the local clean USA Rev 0 z64 path.
Regenerate the census from this same checkout immediately before reading it.
The script verifies the ROM with `layout.read_rom` and writes TSV to stdout.
Keep all generated files local.

```sh
set -eu
: "${ROM:?Set ROM to the authorized local Rev 0 z64 path}"
make census ROM="$ROM" PYTHON=python
python tools/held_boundaries.py "$ROM" > build/held_boundaries.tsv
cat build/held_boundaries.tsv
```

* `incoming` and `successor_incoming` list external source bank, PC and
  transfer kind. The [raw scan](../../tools/review.py) does not establish
  reachability. Check sites in `build/flow.tsv` and `build/ownership.tsv`.
  A branch may target a block within a larger function.
* `pointer_rom` excludes known switch slots. `store_pc` lists the existing
  matched-caller callback pattern. A dash means no observation in that
  column. Other indirect references can escape the scan.
* `closed_predecessor` uses the [census anchor rules](../../tools/extent.py).
  `previous_return` checks exactly eight bytes before entry.
  `terminal_return` requires one return followed by the final delay slot.
  `successor_anchor` checks the same bank at the exclusive end. For a
  call-only anchor the diagnostic also requires a call from outside the
  interval. Inspect the root tags and their provenance before relying on them.
* `interior_transfers` gives external sites and exact destinations, including
  the final slot. `interior_roots` lists competing census starts, which can
  themselves be weak. Check mismatched ranges, shared words and open edges
  against `build/entries.tsv`. These are separate review flags.
* `hold_reason` describes outstanding checks. Even `manual-review` leaves the
  row held. Independently establish both boundaries and compare the relocated
  candidate against the authorized original before considering admission.
