# Omega · Fire trigger dispatch

## 802EE34C–802EE6C4 · 888 bytes

Static evidence for USA file 9D. Fire 802ECE30 clones 802EE34C at
802ED35C as type 0x1F. Its first loop counts to the initial trigger
count and does no work inside. Keep the snapshot separate from the
live count used in subsequent scans. The two-tick loop resets the
window and uses the larger dimension for depth if the low 12 bits
equal 0x50, otherwise the smaller. Reusing the depth limit for X as
in Wind 802EE4D4 gives the same GCC allocation. The high bits select
the maintained Fire stub, no call, 802EE6CC or 802EE970. The two
final checks on the first trigger-window word use different limits
and a differing order of conditions.

In the b2a03e3 census the single 840-byte range ends at 802EE694.
The unconditional jump at 802EE68C returns to 802EE3A8. The 48 bytes
up to the following maintained stub are a GCC epilogue with no other
reference to the delay word or tail, checked with the helpers from
`tools/workpkg.py`. The entire 888-byte unit was compared.

```sh
python3 tools/workbench.py check overlay_fire 802EE34C 802EE6C4 src/n64/overlays/fire/fire_omega_802ee34c.c --dir build/check-802EE34C
```
