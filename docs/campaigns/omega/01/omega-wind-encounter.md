# Omega · Wind encounter setup

Wind 802ED7A0–802EDA98 contributes 760 bytes. The clone site at
802ED4F0 belongs to the same overlay's maintained entry. The census
at b2a03e3 shows one contiguous range, no open edges and no shared
bytes. The next routine starts at 802EDA98.

* The class 0x71 clone enters 80071B20. That process reads the incoming
  actor slot as a texture selector before replacing it with an actor.
  The parent places 0x21 in that slot. It stores the returned controller
  at 801AE548 and never dereferences that return here. Subsequent clone
  results are ignored. This makes no assumption about pool capacity.
* The setup call to 80080A88 uses the same resident storage as Wind's
  entry routine. It writes the 0x100 mask and byte +11 to match the
  [setup decoder](../../tasks/task13.md). The selector here is 0x218.
* Seven particle blocks, each 0x80 bytes, are passed in turn via the
  inherited controller word at +0x6F4. Keep the duplicate palette write
  to the second block at 802F63A4+0xC. Moving the independent 802F69DC
  assignment after the two position arguments in C restored the order
  of constant creation, with no change to the order of compiled stores.
* The new Wind symbol at 802EDC70 is the process address passed at
  802EDA5C. Its code remains in assembly.

```sh
make census
python3 tools/workbench.py check overlay_wind 802ED7A0 802EDA98 src/n64/overlays/wind/wind_encounter.c
```
