# Fortress initialization

**Static and implementation evidence.** The Fortress bank (file 9E at
ROM 000C0330, VA 802ECE30) owns [802EEF50](../../../../src/n64/overlays/fortress/fortress_init.c)
through 802EF304 exclusive. This adds 948 bytes at ROM 000C2450.
The baseline census has one contiguous reachable interval with no
shared bytes or open edges and no detached tail. Its local
`after_return` classification has an independent incoming edge.
On the fresh load path the selector comparison against 8 at 80012254
precedes the load of 9E at 8001227C. The matching comparison at
80012B30 leads to the call at 80012B3C, with 802EEDD0 called instead
at 80012B7C for the higher selectors.

The signed halfwords at 802F14E4 form 12 lift rows of ten bytes.
The floor and trigger IDs run from 0 through 11 and 4 through 15
respectively. The third field selects the 0x48-byte region, with
base and frame coordinates as in [80038488](../../../../src/n64/resident/render/scene_frames.c).
The last two fields are filled here. The upper stop is twenty
units above the original floor, while the lower stop includes
the displacement. The two groups therefore travel 1,345 and
1,370 units. The six IDs at 802F15AC match the three pairs of
destination IDs at 802F15BC, stride 0x18. The second pair reuses
the first pair's sources.

The cloned 8003B340 reads the two argument words +714 and +718
at 8003B37C and 8003B38C. Both point to halfword lists headed
by 18. All writes here use the current controller. No allocation
result is dereferenced. The class 15 hex callbacks in
`build/process_entries.tsv` include 802EFDA8 and 802EF304 at
802EF29C and 802EF2AC, consistent with [Task 5](../../tasks/task5.md).
The last call passes count 9 and the Fortress record base via
the same current-controller layout used by pickup_manager.

Reproduce with the clean USA input and the stock build environment.

```sh
make census
grep 802EEF50 build/flow.tsv
grep '^overlay_fortress' build/process_entries.tsv
python3 tools/workbench.py check overlay_fortress 802EEF50 802EF304 src/n64/overlays/fortress/fortress_init.c
```

The default GCC check produced 948/948 identical bytes in two
separate work directories. No runtime claim.
