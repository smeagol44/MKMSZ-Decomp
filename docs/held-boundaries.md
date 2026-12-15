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
zero words. It proposes the next nonzero word only if stronger roots have
left it unclaimed.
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
caller exists. The pinned [MythologyKombat project](https://github.com/PAumedes/MythologyKombat/blob/a7bda2c663ef870153a14c389b6d0b03aa59ae26/README.md)
targets PS1. The [Trilogy split finder](https://github.com/cultofblue/MKTrilogyN64Recomp/blob/f589dfc2227a118e0706c4bd9fbaca487d68b7b7/tools/find_hidden_funcs.py)
also proposes starts after returns, in another game. Neither supplies
bank-specific N64 extents here.

No new stock scan or relocated comparison was performed. None of the
reviewed rows establishes an incoming interior transfer. Such a transfer
would veto a candidate under [review](../tools/review.py).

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
  transfer kind. The [raw scan](../tools/review.py) does not establish
  reachability. Check sites in `build/flow.tsv` and `build/ownership.tsv`.
  A branch may target a block within a larger function.
* `pointer_rom` excludes known switch slots. `store_pc` lists the existing
  matched-caller callback pattern. A dash means no observation in that
  column. Other indirect references can escape the scan.
* `closed_predecessor` uses the [census anchor rules](../tools/extent.py).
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
