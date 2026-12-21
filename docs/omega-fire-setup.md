# Omega · Fire setup and resource arguments

## 802ECE30–802ED448 · 1,560 bytes

Static evidence for USA file 9D. The b2a03e3 census treats this
unshared, closed range as the start of text. The resident Fire loader
800108FC selects bank 9D at 800109F0, clears the trailing state at
802F18C0–802F1930 and loads file 87 hex into 80291C10 on the fresh
path. Selector 5 takes the alternate setup at 80065428. Otherwise the
call at 80010F10 enters this unit. See `stage_start.c` and the Fire row
in the Randomizer Wiki ROM Overlay and Resource Map.

Keep both 256-byte resets, the conditional rope resource setup and
the per-record processes of type 0x180 + index. The 0xB8 stride and
fields match 800366B4. Each particle record passed to 80039564 has its
palette at +0C. The pickup manager receives all 19 slots in the table
at 802F1348, the same count as `fire_reset_pickups`. The three platform
launches share an entry point and use different argument words. Keep
both type 0x23 launches, at 802ED14C and 802ED39C. This function discards
all clone results. It establishes no free-controller guarantee in the
children, including 802EEF98.

## Texture width and palette count

Fire sends a signed halfword rounded up to a multiple of four to
8001BF70 at 802ED018. Its caller does no narrowing after rounding.
At 802ED040, 8001C6D0 receives a full word loaded into s0. The stock
file 87 hex at ROM 748920 has a relative offset 104C hex at +F88 hex.
The descriptor gives width 4 and height 16 at +4/+6 and relative
palette offset 45828 hex at +C. That offset contains the word 14.

The two resident definitions and all maintained declarations now
agree on an int argument for each of these words. Width is masked to
a byte for the draw width and stored as a halfword for the slot.
8001C6D0 still converts the count to signed short before its limit
test. The other callers in `wind_c.c` and `segment_wp_800366b4.c`
narrow the rounded width explicitly. Wind also explicitly narrows
the palette count. Its original full-word read and sign-extension
sequence remain intact. Other maintained callers supply constants
or short values. Recompiled and linked all 35 functions in the ten
affected pre-existing units at their stock addresses, 30,560 bytes
exact including the stage dispatcher's checked table. Those bytes
are already in the baseline.

```sh
python3 tools/workbench.py check overlay_fire 802ECE30 802ED448 src/n64/overlays/fire/fire_omega_802ece30.c --name overlay_fire_func_802ECE30 --dir build/check-802ECE30
python3 tools/workbench.py check global 8001BF70 8001C058 src/n64/resident/render/segment_wp_8001bf70.c --dir build/check-8001BF70
python3 tools/workbench.py check global 8001C6D0 8001C81C src/n64/resident/render/resources.c --name palette_upload --dir build/check-8001C6D0
```
