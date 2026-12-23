# Delta XIV · Visual fidelity experiments

Tools behind the [Delta XIV report](../../docs/campaigns/delta/delta14.md).
Nothing here is linked into `native/`, the matching build or CI artifacts.
The probes read the owner's clean image at run time and write coordinates,
keys and identifiers only. Keep their output under `build/`.

| File | What it does |
|---|---|
| `queue_probe.c` | Runs Temple twice in lockstep. One instance keeps Aurora IV's hooks and feeds `visual.c`; the other re-enables the game's sprite, shadow, scene and layer producers so the recovered code fills its 1,024 draw buckets. Checks that both instances keep the same gameplay state on every step and writes JSON lines: globals, the actor list, the queue in emission order and Aurora's view |
| `analyze.py` | Paints the console order and Aurora's order on a 320×240 grid and counts the sprite pixels owned by scene geometry; also placement errors, shadow and layer frames, and the layer histogram. Needs numpy |
| `compare_order.py` | Compares the patched build's presentation order with the console queue token by token, and the placement of each sprite and shadow |
| `aurora-v.patch` | The reference change for Aurora V, against `native/` at `5d3e198`. Not applied |
| `prepare.py` | Writes a patched copy of `native/` beside links to `src/`, `config/`, `docs/` and `tools/`, for the second build. It writes only a new directory or one it marked before with `.delta14-scratch`, refuses a symbolic link as the output and, inside the repository, anything outside `build/`. It runs only while the files the patch touches are still the `5d3e198` base |
| `CMakeLists.txt` | Builds the media-free Aurora core from `NATIVE_DIR` and links `queue_probe`. `-DAURORA_V=ON` adds the patched fields to the output |
| `results.json` | The numbers reported, from the full route and the five retry points |

## Run

```sh
ROM=/path/to/baserom.z64
cmake -S experiments/delta14 -B build/delta14 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/delta14 --target queue_probe
build/delta14/queue_probe "$ROM" --every 10 > build/delta14/q10.jsonl
python3 experiments/delta14/analyze.py build/delta14/q10.jsonl

python3 experiments/delta14/prepare.py build/delta14-v/tree
cmake -S experiments/delta14 -B build/delta14-v -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNATIVE_DIR=$PWD/build/delta14-v/tree/native -DAURORA_V=ON
cmake --build build/delta14-v --target queue_probe
build/delta14-v/queue_probe "$ROM" --every 10 --classic > build/delta14/v10.jsonl
python3 experiments/delta14/compare_order.py build/delta14/v10.jsonl
python3 experiments/delta14/analyze.py build/delta14/v10.jsonl
```

`--every N` samples every Nth step, `--steps a,b,c` picks steps, `--retry R`
starts at retry point R and `--check` runs the route without output.
`--more-producers` also restores five text entries and the stage lighting;
it is a separate run, and the reported queue analysis uses the default eight
producers. The
probe exits with status 3 if the two instances ever disagree on gameplay
state. `--classic` orders only the faces that the 320×240 game submits, for a
node-by-node comparison; leave it out to measure Aurora's wider view.

Regenerate `aurora-v.patch` from an edited copy of `native/` with
`git diff -- native`, including the new `painter.c` and `painter.h` with
`git add -N` first.

`analyze.py` and `compare_order.py` measure pairs and filtered tokens, not
every node: see the notes at the top of each script and the denominators in
`results.json`.
