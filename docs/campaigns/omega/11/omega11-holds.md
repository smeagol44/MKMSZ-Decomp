# Omega XI · Wind and resident holds

> Status: Wind 802EFB68 is exact C since [Omega XVI](../16/omega16.md) and global 8006BE3C since
> [Omega XVII](../17/omega17-game.md#boss-dust-line).

Run `python3 tools/run_trace.py late_allocation_holds "$ROM"` with the research
dependencies. This [stock probe](../../../../tools/traces/actors/trace_late_allocation_holds.py)
uses synthetic actors, links, arguments and memory. Neither test establishes
a gameplay route to an exception. Both intervals remain outside production C.

## Wind 802EFB68

[Setup](../../../../src/n64/overlays/wind/wind_c.c) requests this process at 802ED320 for selectors
below nine. The [sound process](../../../../src/n64/overlays/wind/wind_wp_802ee2f0.c) activates
trigger 29 and, after a countdown, trigger 30. With both active, the
process looks for types 1, 2 and 3 from the halfwords at 802F6624.
Two separate obligations remain.

* **Arithmetic.** File 7F row 29 has X 29511 and width 1347. The
  [rectangle test](../../../../src/n64/resident/unclassified/8003/segment_wp_80034b6c.c) includes the right edge.
  The denominator at 802EFC6C is the right edge minus actor X in whole
  units. At Y −2524 the probe reaches that instruction with denominator
  one at X 30183 and zero at X 30184. Stock has a zero check and
  `break 7` at 802EFC78. The probe stops before division.
* **Allocation.** At row 30's center (30032, −2546), execution reaches
  the 802EFDE8 request for 800604CC. With one free node, 802EFDF4
  stores the source actor in the new controller's +6E0. With no free
  node the same store targets 0x6E0 in mapped test memory. The
  [Wind startup argument](../10/omega10-effects.md) for the layer flash
  cannot guarantee space at later contacts.

## Global 8006BE3C

The census reports only an after-return boundary. The +714 choices 66
and 69 set s1 to 0x12C00 or 0x3200, s4 to ten and s6 to 0x1F400. A
synthetic zero preserves three independently seeded incoming words.
Even the two initialized cases clear +6E0 before calling
[8005EF5C](../../tasks/task11.md) in mode three at 8006BEF4. Forcing a negative
palette return leaves +6E0 null and the unconditional 8006BF10 store
targets 0x18. The adjacent [8006BCD0](../../../../src/n64/resident/unclassified/8006/segment_wp_8006bcd0.c)
checks its actor before use. A stronger boundary alone would still
leave the allocation precondition unresolved.
