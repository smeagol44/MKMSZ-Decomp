# Entropy I continuation

Working notes for whoever picks the campaign up. The [report](entropy1.md) has
the design, the parity table and the results. Branch `entropy/randomizer`, pull
request 200.

## State

Everything in the parity table's "Yes" rows is in the build, on main with Aurora VI
(`72b26e35`). Open: Cryo
Overdrive, moves in C, a whole run played by hand, real devices.

## Rebuild the recipes

Only after a change in the reference. It needs NumPy, both images and a checkout
of MKMSZ-Randomizer. Keep `FOLDER` private and outside the repository.

```sh
python3 absolute-zero/randomizer/fighters/recipe.py --images FOLDER REFERENCE MKMSZ.z64 MKT.z64
build/absolute-zero/linux-gcc/fighter_compare MKMSZ.z64 MKT.z64 FOLDER
```

The second line builds each fighter and voice with the C importer and has to
print `0 bytes differ` for all 15.

## Tools for private runs

- `probe MKMSZ.z64 --stage 0 --seed abc --run 200:0,100:2004 --state 300 --shot 300 --out FOLDER`
  plays a stage from a tape (`steps:buttons`, hexadecimal), prints the state and
  writes pictures. `--fighter N --donor MKT.z64`, `--options`, `--extras`,
  `--outfit`, `--go STEP:PLACE`, `--set` and `--dump` add to it.
- `randomizer_sweep` takes every pickup of every stage.
- Point `XDG_DATA_HOME` at a scratch folder before starting the application, so
  the owner's saves stay as they are.

## Learned on the way

- The game drops the first entry of its input history, and a motion has to fit
  into about ten steps. Tests press one button first and tap for two steps.
- The reference's fighters run from uncached memory and correct their strike
  records for it. Ours don't, so `recipe.py` sets `KSEG1_TO_KSEG0` to 0. Without
  that every strike passes through.
- The code at `0x80640000` is copied when resident code is loaded, and again
  whenever file `0x87` is.
- The run's files change together or not at all: `begin_run` in `desk.c` writes the
  copy of the last run first and touches the hub only after both are written.
  `tests/shell.c` blocks each file in turn.
- Host state may not hold pointers that a call can change.
