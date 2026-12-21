# Second audio driver

These are static findings for N64 USA Rev 0. Use the canonical
Sounds and Music page's SN64/SSEQ and pickup sections as context.
The words at 800A7FD0 select driver tables. Entry 1 at 800A7FD4
points to 800A81A0. The second initialization call in 8007E31C
uses this table. Read its 19 big-endian entries at ROM A8DA0.
The listed slots are zero based. The command stream in track +34
supplies the arguments for the channel operations. Names describe
the observed fields. In particular bit5 and field7 are tested as
stored flags, without assuming an original name.

| Start | End exclusive | Incoming slot or call site | Bytes | Behavior |
|---|---|---|---:|---|
| 80086954 | 80086A8C | slot 2 | 312 | Check the release deadline or initial stage deadline |
| 80086A9C | 80086B34 | slot 5 | 152 | Pause voices, defer track cleanup if needed |
| 80086CD8 | 80086CFC | slot 7 | 36 | Read little-endian patch number |
| 80086FB8 | 800871DC | slot 12 | 548 | Update level on matching voices |
| 800871DC | 80087380 | slot 13 | 420 | Sum track and subpatch pan, clamp to 0 through 127 |
| 800874B8 | 8008760C | slot 15 | 340 | Forward changed byte through 80089A80 |
| 80087614 | 800876C4 | 80087BAC, 80087CF4 | 176 | Bind a voice, increment both counts and call 80086344 |
| 800876C4 | 800877D8 | 800869E8, 80087CCC | 276 | Stop, free, decrement counts, check deferred cleanup |
| 800877D8 | 8008789C | 80086C68 | 196 | Release using the supplied duration |
| 8008789C | 80087964 | 80087440, 80087F40 | 200 | Release using subpatch +10 |
| 80087964 | 80087AD8 | 80086A30 | 372 | Compute the next volume target and clear bit5 |
| 80087AD8 | 80087D14 | 80087E40 | 572 | Use a free voice or choose a replacement |
| 80087D14 | 80087E94 | slot 17 | 384 | Visit the patch's subpatches, check key ranges and start notes |

The 13 complete extents add 3,984 text bytes. Each ends at the
following entry after its return delay slot. The function-local
statics use [checked IDO BSS placement](../../../engineering/ido-bss.md). Their offsets
come from the loads and stores in the respective stock extents.
The resident state pointers are separate. The initializer at 80086688
copies +18, +1C and +20 to 800BCA74, 800BCA78 and 800BCA7C.
These index 24-byte slots, 80-byte tracks and 20-byte sequence
voices. The separate synthesizer array at 800BA460 has a 28-byte
stride in both the allocator and the voice calls.

The scan in 80087AD8 compares priority as an unsigned byte. The
initial candidate threshold 256 exceeds every such value, so the
first eligible active voice sets the pointer before a release flag
can be read through it. A free voice terminates the scan and clears
the replacement flag. Retain the release and timestamp comparisons
even when the next eligible priority exceeds the current threshold.
The time comparisons in 80086954 are unsigned and strict. Keep the
order of multiplications and shifts on volume and the original signed
short conversion before the synthesizer call.

## Driver initialization

80086688–8008694C adds 708 bytes. The indirect call at 8007E8D4
uses slot zero of the same second table. The return delay slot is
followed immediately by the existing empty shutdown entry. The
private word at 800BCD1C is the waveform loop index.

Preserve every intermediate pointer store before the eight-byte
alignment steps. Each wave's +0C is copied to +14 before installing
the loop pointer at +0C. For kind 1 use a 16-byte record. For
the other path use a 48-byte record and select the 264-byte
predictor by waveform index. The two -1 cases use distinct
resident defaults. Only the second path occurs in this bank.

The stock header's 683 four-byte patches end at ROM 948764,
with four alignment bytes before the subpatch table. This explains
the 684-slot physical span in Sounds and Music. Reproduce the
bounds checks using the clean ROM and tools on PYTHONPATH.

```python
import struct
from layout import read_rom

rom = read_rom("baserom.z64")
assert struct.unpack_from(">7h", rom, 0x947CA4) == (683, 4, 740, 20, 598, 24, 0)
assert struct.unpack_from(">4h", rom, 0x94F948) == (598, 0, 60, 598)
for i in range(683):
    count, _, first = struct.unpack_from(">BBh", rom, 0x947CB8 + 4*i)
    assert not count or 0 <= first <= 740 - count
for i in range(740):
    wave, = struct.unpack_from(">h", rom, 0x948768 + 20*i + 10)
    assert 0 <= wave < 598
for i in range(598):
    p = 0x94C138 + 24*i
    loop, = struct.unpack_from(">i", rom, p + 16)
    assert rom[p + 8] == 0 and -1 <= loop < 60
assert 0x950490 + 598*264 == 0x976D40
```
