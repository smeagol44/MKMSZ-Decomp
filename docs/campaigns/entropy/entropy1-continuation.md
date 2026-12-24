# Entropy I continuation

Working notes for whoever picks the campaign up. The branch is
`entropy/randomizer`, started at `85b811e` (Atlas III).

## Goal

The features of [MKMSZ-Randomizer](https://github.com/smeagol44/MKMSZ-Randomizer)
as native modules of Absolute Zero: seeded randomization with its options, and
fighters imported from the owner's MKT N64 Rev. 2 image. The functional
reference is commit `6c86468`.

## Decisions

- The game gets one interface for modules next to the stock game,
  [`game/extension.h`](../../../absolute-zero/game/extension.h): an image to load
  from, guarded word patches, hooks and state that belongs to the run. Without
  an extension nothing changes, and the recorded digests prove it.
- Randomizer features are C that runs on the host. They do not build a patched
  ROM.
- A fighter is built in memory from the owner's two images. The game's own
  loader reads him from the result. Functions that he changes run in the
  interpreter (`MachineHost.replaced`), everything else stays native.
- Nothing from either image is written to a package or to this repository.

## State

Kept current in the pull request until the report is written.
