# Omega · Earth motion

## 802F1368–802F1BF4 · 2,188 bytes

Static evidence for USA file 9C loaded at 802ECE30. Earth 802EFBE4
starts 802F0B7C at 802EFE10. The two paths in 802F0B7C start 802F1368
at 802F0C8C and 802F1340 as type 0x15. The b2a03e3 census shows a
single closed, unshared range. See `build/process_entries.tsv` and
`build/entries.tsv` after `make census`.

Selector 5 also runs the 0x40A initialization. Selectors 6 and up
take the fast path, which advances the same four records 15 times
and subtracts 5000 directly. On the long path the first award wait
precedes two type 0x53 launches, a temporary trigger window and 1000
steps of -5 for 0xD2/0xDC and record 35. Keep the player adjustment
in the loop. The second award wait precedes 74 steps of +5 on
0x394/0x395. The final gate tests action 0x303 and integer X and Y.
No clone return is consumed.

Both sound sequences use the resident 20-byte message at 80111EB8,
ending at 80111ECC. Both set kind to zero and call 80064EC8 before
the first update, change byte 5 before every 80080D40 call and end
via 80081148. See `stage_sound.h` and `docs/campaigns/tasks/task12.md` for the 0x0B
mask and consumer analysis. The trigger and floor offsets use the
existing views from `trigger_switch.h`. Setting the first X window
before its companion Y flag and clearing pickup state before storing
selector 6 reproduced the remaining scheduling differences.

```sh
python3 tools/workbench.py check overlay_earth 802F1368 802F1BF4 src/n64/overlays/earth/earth_omega_802f1368.c --dir build/check-802F1368
```
