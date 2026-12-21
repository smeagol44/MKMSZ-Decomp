# Fortress lift process

**Static and implementation evidence.** The [initializer](omega-fortress-init.md)
clones [802EF564](../../../../src/n64/overlays/fortress/fortress_lifts.c) at 802EF24C with type 0x15.
Only Fortress file 9E is in scope. The function adds 1,992 bytes at ROM
000C2A64. Its 1,944 reachable bytes end at 802EFCFC exclusive with no
shared or open edges. The last jump returns to 802EF71C. The remaining
48 bytes through 802EFD2C exclusive restore the same registers and frame
as the prologue, ending in the single return and delay slot. The census
and reference check find no other owner or incoming tail reference.

The initial dispatch table at 802F1730 has five rows of five bytes.
For selectors 2 through 6 the leading counts are 1, 2, 3, 4, 4. All
selected IDs are below 12. GCC folds the two-row subtraction into
a base at 802F1726 in the indexed load. The source keeps the table
based at its first count. Each selected lift starts at the upper
stop, compensating the region and trigger by the full travel.

The player must be strictly between the floor edges. Either class
2 or 3 can block movement even on an edge. Both lookups are checked
before use and retain the existing live-controller actor convention.
No new allocation is involved. The two input conditions remain
independent. If both apply, the later +5 wins. An early exit from
the horizontal span under the +6B2 test chooses the closest endpoint,
favoring the lower one on a tie. Sound 1EF hex follows a two-tick
wait at 50 units from the selected end. The original window reset
also remains conditional.

One local view relates the two words at 80111DF4 and 80111DFC to
the established trigger window at 80111E08. The layout and store
order let GCC retain both window addresses in saved registers. The
fixed-point shifts use unsigned arithmetic, including on negative
coordinates.

Reproduce after `make census` with the clean USA input.

```sh
grep 802EF564 build/process_entries.tsv
PYTHONPATH=tools python3 - <<'PY'
from layout import read_rom
from workpkg import tail_references
print(tail_references(read_rom('baserom.z64'), 'overlay_fortress',
                      0x802EFCF8, 0x802EFD2C, skip=set(range(0xC31FC,0xC322C,4))))
PY
python3 tools/workbench.py check overlay_fortress 802EF564 802EFD2C src/n64/overlays/fortress/fortress_lifts.c
python3 tools/workbench.py check overlay_fortress 802EEF50 802EF304 src/n64/overlays/fortress/fortress_init.c
```

Both checks are exact after linking through the manifest. The child
was also exact in a separate work directory. No runtime claim.
