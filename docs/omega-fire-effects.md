# Omega · Fire effects

## 802F08CC–802F0EBC · 1,520 bytes

Static evidence for USA file 9D. Fire 802ECE30 clones the process at
802ED3CC as type 0x26. The three 0x80-byte records supplied to
80039564 at setup are also used here. The addresses are 802F1148,
802F11C8 and 802F1248. The shared view keeps the setup's palette at
+0C separate from the later fields. GCC uses +3C as the base of each
record and +4C for position in the update loop.

A signed halfword index selects one of four rows of three trigger
indices at Fire 802F16E4. The values span 72 through 83. The index
starts at zero. A step of one wraps to zero. A step of two reaching
four selects row one, while five selects row zero and a step of one.
Keep the original bitwise tests and the four-tick wait. The ongoing
effect updates X and Y only, leaving Z at its starting value.

On entry the active flag is zero. The first enabled pass selects the
step and calls 80064EC8 before using the sound message. The following
enabled passes enter the update arm only while active, preserving
both the selected step and the initialization of the message. Neither
arm waits between the enabled tests. The exit clears active. The
20-byte message at sp+18 hex is above the outgoing arguments through
sp+14 hex. Only byte 5 is overwritten before each 80080D40 call.
The mask, byte 4 and halfword +8 are initialized by 80064EC8 as in
the Task 12 analysis.

The b2a03e3 census shows a closed single range ending at 802F0E88.
The jump at 802F0E80 returns to 802F092C. Checked the 52-byte GCC
epilogue and absence of references to the delay word or tail under
the `tools/workpkg.py` rules. Compared the full range up to the next
established entry. Rechecked setup with the shared view as well.

```sh
python3 tools/workbench.py check overlay_fire 802F08CC 802F0EBC src/n64/overlays/fire/fire_omega_802f08cc.c --dir build/check-802F08CC
python3 tools/workbench.py check overlay_fire 802ECE30 802ED448 src/n64/overlays/fire/fire_omega_802ece30.c --name overlay_fire_func_802ECE30 --dir build/check-802ECE30
```
