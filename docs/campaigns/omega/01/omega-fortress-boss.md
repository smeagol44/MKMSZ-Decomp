# Fortress boss process after the amulet pickup

[802ED6FC](../../../../src/n64/overlays/fortress/fortress_boss.c) adds **4,716 bytes** in Fortress
file 9E at ROM 000C0BFC through 000C1E68 exclusive. This resolves
the previously parked [Task 8B candidate](../../tasks/task8b/W6.md). The
[hit wrapper](../../../../src/n64/overlays/fortress/fortress_wp_802ed478.c) keeps its previously
matched 216 bytes and now returns the result used by the process.

## Entry and extent

The [amulet pickup](../../../../src/n64/multi_scope/special.c) installs 8004903C as the
continuation. The [continuation](../../../../src/n64/resident/inventory/segment_wp_8004903c.c)
calls 802ED6FC at 800490AC. A resident call into the common overlay
window alone would be ambiguous. In Fortress, the new body clones
the matching 802ED39C at 802ED9AC, calls the matching 802ED478
four times and uses two consecutive 0x80-byte records at 802F1600
and 802F1680. These rows have matching callback words at +74,
+78 and +7C hex, including the local 802ECE30 entry. The reset
stores touch their +44 words. The class 58 hex clone at 802ED7D8
also materializes 802ED550, the immediately preceding process.
The load path for this bank is covered in the
[initialization note](omega-fortress-init.md).

The baseline census classifies 802ED6FC locally as `after_return`.
Its 4,664 reachable bytes have no shared or open edges. The final
backedge targets 802EE924. The remaining 52 bytes from 802EE934
restore the same ten registers at +30 through +54, undo the
0x58-byte frame and end in a single return and delay slot.
The reference sweep found no other owner or incoming edge there.
The next matched function at 802EE968 has its own address pair
at 802EEB6C and 802EEB70.

## Contracts and code generation

- Calls at 802EDD38, 802EE02C, 802EE0C4 and 802EE368 compare the
  result from 802ED478 with 0x8000. The wrapper's final call at
  802ED538 goes to 80066F94. Its epilogue leaves v0 unchanged.
  The resident routine selects 0x4000 and 0x8000 near 80067278.
  The integer result agrees with the existing [Bridge caller](../../../../src/n64/overlays/bridge/bridge_wp_802f1664.c).
- Actor +AE is tested as signed. The hit frame and damage halfwords
  retain the observed widths. Keeping the little-endian frame count
  in a local inside an inline comparison restored both saved-register
  choice and the order of the final comparison. The helper emits
  no independent function. Using the signed halfword at 800A5F8E
  through an indexed view also recovered the stock assignment order
  and the reload register across the approach loop. Only element zero
  is used. No fixed registers or special flags were needed.
- The initial camera stores set the two X bounds before the flag
  stores in the C source. That and the two record views retained
  the original instruction schedule. The sound events use the
  shared [stage sound view](../../../../src/n64/include/stage_sound.h), retaining both
  writes before 80064EC8 overwrites the kind. The two class 15 hex
  launches of 80037C80 keep the original sentinel in the actor slot
  and restore the actor on opposite sides of the 80001F8C call.
- No clone result is dereferenced. Palette and texture IDs undergo
  the stock narrowing and release calls without new success tests.
  These operations do not establish a general resource-availability
  guarantee. The process preserves the final repeated animation
  calls. No gameplay or runtime-validation claim.

## Reproduction

Run with the clean USA input. Both workbench comparisons were exact
in two independent clean work directories.

```sh
make census
grep -E '800490AC|802ED478|802ED6FC' build/flow.tsv
PYTHONPATH=tools python3 - <<'PY'
from layout import read_rom
from workpkg import tail_references
rom = read_rom('baserom.z64')
print(tail_references(rom, 'overlay_fortress', 0x802ED6FC, 0x802ED700))
print(tail_references(rom, 'overlay_fortress', 0x802EE930, 0x802EE968,
                      skip=set(range(0xC1E34, 0xC1E68, 4))))
PY
python3 tools/workbench.py check overlay_fortress 802ED478 802ED550 src/n64/overlays/fortress/fortress_wp_802ed478.c
python3 tools/workbench.py check overlay_fortress 802ED6FC 802EE968 src/n64/overlays/fortress/fortress_boss.c
```
