# Omega II · Wind particle sources

Wind's class 0x4C clone at 802ED280 in wind_stage_events.c launches 802F1D70
for selectors below 9. The same address in Bridge is a different
entry. The bank-qualified definition keeps its register accounting
separate and the existing Wind caller alias is unchanged.

The 98372be census shows the single unshared closed interval
802F1D70–802F2058. A jump at 802F2050 returns to 802F1E1C. Checking
with the tail helpers in tools/workpkg.py finds the detached 52-byte
restore of the 0x38-byte frame through 802F208C with one final return,
no references or overlap. This is a 796-byte match in USA Rev. 0.

The signed result from palette_new goes to 802F69C4 before the
negative test. Sixteen words ending at 802F6A20 are cleared in reverse
order. This process scans the scene triggers for bit 0x400 and a
horizontal distance strictly below 2,000. The initial qualifying
flag occurs in rows 12–16, 18 and 19 of file 0x7F. Reproduce by
testing row[6] & 0x400 in the [geometry parser](../01/omega-wind-event.md).
The four-slot list gets a -1 only when there is room. Two scalar
linker aliases reproduce the absolute reads of its first two words.
The count starts at zero, so neither read is used before a scan.

The timer and gate in wind_gusts.c control the six particle records also
used by [the event dispatcher](../../../../src/n64/overlays/wind/wind_event.c). When open,
each of the first two qualifying indices refreshes three records.
Missing indices leave the corresponding records alone. A closed
gate clears all six +0x44 words.

This is register-constrained C. As for [Fire](omega2-flame.md),
the initial s7 value at context +0x2C (controller +0x34) is unknown.
The clone leaves it untouched. The palette call preserves s7.
An empty GCC output captures that word. Its low bits are first
tested at 802F1E28. A nonzero 802F6870 waits 60 ticks and retries
without advancing. Otherwise the unsigned counter advances at
802F204C in the delay slot of the four-tick wait. A second empty
constraint keeps a0 ready for this call. No initial phase is assumed.

```sh
make census
python3 tools/trial.py baserom.z64 wind_sources
python3 tools/trial.py baserom.z64 wind_stage_events
```
