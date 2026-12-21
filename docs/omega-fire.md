# Omega · Fire region animation

## 802EF930–802EFB68 · 568 bytes

Static evidence for USA file 9D, loaded at 802ECE30. The fresh path of
case 5 in the resident dispatcher goes through 800108FC and loads 9D
at 800109F0. The call at 80010F10 enters Fire 802ECE30, which starts
802EF930 at 802ED37C as a type 0x21 process. See `stage_start.c`,
`stage_dispatch.c` and `build/process_entries.tsv` after `make census`.

The signed halfword lists at Fire 802F10E0 and 802F1110 begin with
0x5A and 0x88. Their -1 sentinels are at indices 23 and 7. Each entry
selects a 0x48-byte record through 80111FF8. The initializer copies
+2C/+30/+34 to +0C/+10/+14 and sets +44 to 1. Each pass advances the
first record with 8003823C and passes its index as the second argument
of 800382DC for the remaining records. Preserve the four 0xDEAF stores
and the two-tick wait. Indexing each list directly reproduced GCC's
scaled loads and register allocation.

At b2a03e3, the census covers a closed, unshared 528-byte range up
to 802EFB40. GCC emits another 40 bytes of register restores and
return immediately before the next Fire entry 802EFB68. Checked with
the rules in `tools/workpkg.py`. The jump at 802EFB38 returns to
802EFAAC. The delay word and epilogue have no visible references.
The entire range, including the detached return, matches.

```sh
python3 tools/workbench.py check overlay_fire 802EF930 802EFB68 src/n64/overlays/fire/fire_omega_802ef930.c --dir build/check-802EF930
```
