# Omega · Wind attack selection

Wind 802F572C–802F5A98 adds 876 bytes. The previously maintained
802F5A98 writes 802F572C as the next and saved process entry and
restarts at 802F5C10. This is a Wind-to-Wind transfer. See the
pre-promotion restart_sites.tsv and wind_segment.c. The stock
census at b2a03e3 has one closed interval with no shared bytes.

The selector makes two distinct distance tests. A zero-based unsigned
selector for the first group gives the range branches. The second
group uses six ordered table slots starting at 802F6840. The original
fall-through after the count-based call in case 6 is retained. A short
loop flag reproduces the copy in the final branch delay sequences
while keeping the flag initialized at entry.

Both calls to 802F5534 in the flow census pass a velocity pointer
and a vertical target. At 802F3E5C these occupy the incoming pair
forwarded by 802F3CBC. At 802F58A4 they are the address of the local
velocity and the actor's initial y. The callee ignores both. Its
declaration now accepts the pair. Its existing 504 bytes and digest
are unchanged.

```sh
make census
python3 tools/workbench.py check overlay_wind 802F5534 802F572C src/n64/overlays/wind/wind_wp_802f5534.c
python3 tools/workbench.py check overlay_wind 802F572C 802F5A98 src/n64/overlays/wind/wind_selection.c
```
