# Omega • Water orbit

On `b2a03e3`, Water 802F205C–802F2348 adds 748 bytes (GCC 2.7.2
-O2). The fresh-load Water route in 8000F7D0 loads A1 at 8000F8C4,
calls 802ED0F8 at 8000FDF8 when the selector differs from 6 and passes
802F205C to `controller_clone_alloc` at 802ED70C. The baseline census
reports 708 contiguous reachable bytes, zero shared bytes and zero open
edges. The jump at 802F2318 goes back to 802F2088. Its delay slot and
the 40-byte detached restore/return at 802F2320 have no independent
references under `workpkg.tail_references`. No competing extent was
found by `workpkg.occupied`. The next action starts exactly at 802F2348.

Water event case 5 stores the trigger x, top and bottom in 802F2E94,
802F2E8C and 802F2EA4, then sets player render bit 0x800. The new
process checks the bit and height twice, then tests the controller
halfword at +0x654 on each poll. After seven completed waits it installs
the existing 802F2348 action and begins updating the actor position.
The angle wraps as a word. Both vertical and radial adjustments retain
the two ordered, independent comparisons in the original. The timer
branch at 802F22CC tests the value before the delay-slot decrement,
so the first call to 80035D34 is on the second orbit iteration.

```sh
make census
python3 tools/workbench.py check overlay_water 802F205C 802F2348 src/n64/overlays/water/water_orbit.c
```

The static comparison covers the full relocated function and detached
return. It does not exercise the event in gameplay.
