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

Done and in the build: seeds and solver, pickups, powers, keys, item boxes,
stage clears, stage maps, the Randomizer's menus and run files, the display in
play, the other controls and outfits. The pull request lists their checks.
`desk.c`'s `donor_problem()` still refuses every donor image, so another
fighter can't be chosen yet, and nothing uses "Toasty!".

### Fighter importer: begun, not in the build

- `randomizer/donor.c` reads the donor: check, picture kinds 14 to 16, 19 and
  22 to 24, deflate, sound bank and events. It compiles. It has not been run or
  compared with the reference, and `CMakeLists.txt` doesn't list it.
- `randomizer/fighters/recipe.py` runs the reference's `full_build` and is to
  write one `.inc` for each fighter. Its first half (body frames, pictures of
  moves, palettes) ran for all four. The second half (copies, words, icons, C
  text) has never finished: `rest()` was stopped after more than five minutes
  on the first fighter. It searches 12 MiB for every changed byte that has no
  source, and unpacks every sound event. Index the images first.

What the reference's output showed, for all four fighters:

- His file 0x87 keeps the stock size. The frames follow each other from the end
  of the shared table (file +0x14AC), so their places need no search.
- What is left is pictures of moves (kind 4 or plain), palettes converted from
  the donor, script words, copied sound records, and the reference's own code.
- The code links at any address with the same length. 0x80640000 is free in the
  engine, so the game's arena keeps its room. Copy it there when resident code
  is loaded and again whenever file 0x87 is.
- Without the fixed loader the hooks need no gates, once the code is in place
  from the start.
- An imported fighter goes with the classic special moves only, as in the
  reference; `choice_open` already says so.

Next: finish `recipe.py`; then the encoder for his body (padding, merging of
near patterns for Rayden and Cyber Smoke, 13 classes for each group), kind 4,
icons with the package's packing, help texts, and Super Slide's tier for
Sektor. Compare each with the reference byte for byte. Then connect the donor
check, the fighter choice and his `Clothes`, and try all four in play.

### After that

- In the application, still to be tried: pickups and messages, leaving to the
  map, resuming, stage clear, game over, "Play the story", the spoiler list,
  the other controls and outfits.
- `lift_compare` with `BYWARD_LIFT_VERIFY=strict`, `lockstep`, the path tests,
  the whole CTest suite, clang and Windows builds.
- Packages, the report with the feature parity table, and the archive row in
  `docs/README.md`.
- The slide and Super Slide under modern specials test the conditions
  themselves, because the game's recognizers insist on their own buttons. The
  reference calls those. Say so in the parity table.
