# Atlas III continuation

Working notes for whoever picks the campaign up. The branch is
`claude/project-thread-68ypdv`, started at `5c42a8c`.

## Decisions

- `byward/` is the engine and builds alone. `absolute-zero/` is the game's
  application and uses it. Neither the matching sources nor their tools
  build against either. Nothing in `byward/` may name an address, a
  file or a function of MKMSZ.
- The engine meets a game through data and a few callbacks: `MachineHost`
  (memory map, stops, services), `LiftModule` (generated), `WessLayout`,
  `Bindings` and a `Picture`. There is no plug-in or registry layer.
- A game embeds `Machine` as the first member of its own state.
- The lifter is the engine's. The rules that describe MKMSZ functions, and the
  programs that derive them, are the game's (`absolute-zero/lift/`).
- Names: options `BYWARD_LIFT`, `BYWARD_LIFT_SOURCE`, `BYWARD_SYSTEM_SDL`,
  `AZ_APP`; variables `BYWARD_LIFT*`, `BYWARD_THREADS`. The old `AURORA_*`
  ones are refused with their new name rather than ignored, since a check
  that silently ran without them would prove nothing.

## Baseline

At `5c42a8c`: 19 of 19 CTests, 17 private receipts, `make verify` with three
identical ROMs. The receipts are the text output of `--campaign`, `--temple`,
`--duel`, `--solo` with `--verify`, `campaign_trace` (three ways, one of them
with the interpreter alone), `stage_trace`, `stage_paths`, `campaign_paths`,
`temple_live`, `encounter_test`, `lift_compare` (three ways) and `lockstep`
(two routes). Each must stay the same byte for byte.

## State

Finished, in review. [The report](atlas3.md) has the results and
[the architecture](../../architecture.md#the-three-parts) the boundaries. After
a change on this branch run `python3 tools/boundaries.py`, the CTests of both
projects and the 17 receipts above.
