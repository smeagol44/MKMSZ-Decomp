# Omega · Fire platforms

## 802EDA64–802EDCE0 · 636 bytes

The b2a03e3 census marks the entry as an address. In USA file 9D,
Fire 802ECE30 loads 802EDA64 into s0 and passes that same address
in a1 to three calls of controller_clone_alloc. Each passes its own
offset pointer, list, step, record and slot via the inherited words
at +6F4 through +708. The lists contain seven signed halfword IDs and
a -1 terminator. The parent initializes the offset words on every run.

| Clone call | Floor | Offset word | Region list | Step | Record | Slot |
| --- | ---: | --- | --- | ---: | ---: | ---: |
| 802ED274 | 15 | 802F18F4 | 802F1780 | -4 | 36 | 0 |
| 802ED2C0 | 31 | 802F18E8 | 802F1790 | +4 | 37 | 1 |
| 802ED304 | 16 | 802F18D0 | 802F17A0 | -4 | 38 | 2 |

The floor, region and separate record strides are 0xB8, 0x48 and
0x3C. Preserve the tracked phase alongside the shared offset. A step
beyond the interval from -0x500 to -0x200 reverses and applies the
new step immediately. A signed short slot and assigning the index in
each loop condition reproduced both register allocation and the
absence of duplicated table reads.

The sound message occupies sp+10 through sp+23 hex. The saved floor Y
at sp+2C is outside it. 80064EC8 initializes kind 11, byte 4, byte 5
and the halfword at +8 before both sends. The first send changes byte
4 to zero. Each loop iteration updates both bytes and keeps the mask
and halfword. The Task 12 consumer analysis applies to this same
20-byte message. No runtime sound or collision test was performed.

The single unshared census range ends at 802EDCAC after a jump back
to 802EDB8C. The 52-byte epilogue before 802EDCE0 and the delay word
have no visible references under the helpers in `tools/workpkg.py`.
Compared the entire function including the detached return.

```sh
python3 tools/workbench.py check overlay_fire 802EDA64 802EDCE0 src/n64/overlays/fire/fire_omega_802eda64.c --dir build/check-802EDA64
```
