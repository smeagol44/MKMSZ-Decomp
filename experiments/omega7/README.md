# Omega VII · Trials outside production

No manifest rows, digests or coverage for these drafts. Use the research
dependencies and the private USA Rev. 0 ROM. Run from the repository root
with ROM exported. Compiler output lengths describe the linked body size.
They do not measure the number of matching bytes.

## Byte-identical trials with unresolved contracts

| Scope and entry | Bytes withheld | Reason |
|---|---:|---|
| Global [8000C6D8](../../docs/omega7-early.md) | 640 | INT_MIN divided by -1 has no defined signed C result. The observed nonzero horizontal test does not exclude that case. |
| Fortress [802EFD2C](../../docs/omega7-earth.md) | 108 | The ten streams identify one bank path. Actor kinds can also be supplied outside the streams. |
| Water [802ECE30](../omega7-water/README.md) | 712 | No unconditional free-list bound across stage entry. Retrace accumulation can defer removal in the synthetic scheduler slice. |

```sh
python3 tools/workbench.py --rom "$ROM" check global 8000C6D8 8000C958 experiments/omega7/aim.c
python3 tools/workbench.py --rom "$ROM" check overlay_fortress 802EFD2C 802EFD98 experiments/omega7/fortress_trigger.c
```

Use the linked Water command for its extra labels and wait probe. Do
not extrapolate the completion-word proof for Water 802F0A84 to this
different caller.

## Nonmatching GCC and IDO work

The [scene projection and alternate emitter](scene-trials.md) have 79
and 69 instruction edits respectively. The separate
[face submission](scene_80019228.c) has 600. See the file header for its
command. [Earth](../omega7-earth/README.md) has 92. Each check has an
expected nonzero exit. Inspect the reported difference to distinguish it
from a build error.

Run the six isolated audio trials with
`PYTHONPATH=tools python3 experiments/omega7/audio/check.py "$ROM"`.
The diagnostic links into a temporary directory and compares instructions
using the same disassembler as trial.py. It does not register functions
with the builder. All candidate layouts and ABI interpretations remain
provisional. In particular, the 80084C44 callback still needs a producer.

| Entry | IDO -O2 bytes emitted / stock | Edits | Outstanding difference |
|---|---:|---:|---|
| 80084C44 | 292 / 292 | 1 | Equality branch source order |
| 80084D68 | 236 / 224 | 27 | Static pointer reload and temporary assignment |
| 80084E48 | 236 / 236 | 4 | Pointer and label address operands |
| 800850CC | 64 / 64 | 1 | Base and index addition order |
| 80086B34 | 440 / 420 | 53 | Active voice scan, branching and call arguments |
| 80087E94 | 264 / 264 | 10 | Key and track tests, loop increment schedule |

The two newer reset handlers in production preserve a byte-local index
before the sentinel test. The same spelling did not resolve the remaining
address-addition differences. Recheck loop counts, storage ownership and
the IDO static field map before using any improved result.
