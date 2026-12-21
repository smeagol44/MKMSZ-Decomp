# Water and Bridge • routing the writes near 802F1E40

The [Task 8C note](../../tasks/task8c-handoff.md) flagged resident writes in a
shared address window. They coincide with Water code at 802F1E40
(splash process) and 802F2204 (orbit process). The producer is
selected by actor ID before it checks the animation frame.

* The only static reference found to 8006D204 is the clone at 8006F10C.
  Its immediate test uses frame 9 from 800672B0. The enclosing routine
  8006EEEC has one direct caller at 8006F4FC. Both paths there require
  `field_802C1900->field78 == 0x21`. The long-distance path loads
  the halfword at 8006F460 and branches on equality at 8006F470. The
  other load is at 8006F4D4 and the branch at 8006F4F4 skips the call
  on inequality.
* [Bridge event](../../../../src/n64/overlays/bridge/bridge_event.c) cases 3 and 10 store 0x21 in
  the current +0x6F4 before cloning 800701D8 at 802EDD18. Case 5 uses
  0x20. The three address pairs are in Bridge file 9B, loaded at
  800118C8. The child loads the copied word at 800701F0 and writes it to
  the actor +0x78 at 8007020C. It restarts at 8006F588 via 80070470,
  which leads to 8006F1CC via 8006F6E4. The Prison path via 8006F9EC
  writes **0x1F** to that field at 8006FB74. The test against 0x21
  rejects that ID. Water has no corresponding 800701D8 reference.
* The guarded routine writes 802F2204 at 8006F080 and passes 802F0D08
  to the clone allocator at 8006F0E4. The [Bridge process at that
  entry](../../../../src/n64/overlays/bridge/bridge_wp_802f0d08.c) reads 802F2204. These are Bridge
  data and code respectively. The subsequent 8006D204 child uses the
  same bank's data window starting at 802F1E40.

This establishes the bank for the traced stock dispatch, independently
of the numeric overlap. It does not establish a global invariant for
arbitrary actor mutations, other game builds or stage transitions. It
does not promote the previously held Prison candidate.

To repeat the static reference checks against the standard local input,
run `make census`, inspect `build/flow.tsv` and `build/restart_sites.tsv`,
then run the following from the repository root.

```sh
PYTHONPATH=tools python3 - <<'PY'
from layout import read_rom
from workpkg import tail_references
rom = read_rom('baserom.z64')
for entry in (0x8006D204, 0x8006EEEC, 0x8006F1CC, 0x800701D8):
    print(hex(entry), tail_references(rom, 'global', entry, entry + 4))
PY
```
