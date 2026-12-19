# Scene trials outside coverage

These drafts follow the calls in [80019C24](../../src/scene_tree.c).
Run separately with stock ROM and GCC 2.7.2 -O2. Both checks should
report differences and exit with status 1.

```sh
python3 tools/workbench.py check global 8001A3B0 8001A60C experiments/omega7/scene_vertices.c --diff
python3 tools/workbench.py check global 8001B1CC 8001B53C experiments/omega7/scene_faces.c --diff
```

* **8001A3B0** compiled to 600 of 604 bytes in length, 79 edits.
  The first three coefficients survive the arena call in integer
  registers on stock. Loop conversions and float scheduling still
  differ. Check input bounds and truncation before relying on the
  C float-to-integer conversions.
* **8001B1CC** compiled to 872 of 880 bytes in length, 69 edits.
  A local node, one alpha load and interleaving the edge calculations
  with header stores recover much of the register allocation. Remaining
  differences include vertex address calculation and scheduling.
  Audit every writer of 8009F718 before using the variable shift.
  This trial uses a partial object view and requires reconciliation
  with the caller's declaration before any future integration.

8001ACF4 remains a separate investigation. Its additional clipping
and per-face data path cannot be inferred from the alternate emitter.
