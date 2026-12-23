# Edit settings and allocation limits

> Status: 80083694 is exact C since [Omega XVII](../17/omega17-audio.md#the-edit-space). Both limits below are kept.

Three resident IDO functions add 68 matching bytes. The larger setup
at 80083694 remains in assembly. No production call site was found
for these entries.

## Entry and data evidence

[PR #22](https://github.com/smeagol44/MKMSZ-Decomp/pull/22)
predicted the four stores from cross-game layout. With the private
N64 Trilogy archive, the wessedit.c procedure boundaries in
GAMECODE/WESSLIB.O and its linked program now independently locate
two adjacent getters and that setter between free and create.

| Stock interval | Linked Trilogy start | Stock data | Access |
|---|---|---|---|
| 80083650–80083660 | 8008E000 | 800A7FC4 | Return the buffer word |
| 80083660–80083670 | 8008E010 | 800A7FC8 | Return the size word |
| 80083670–80083694 | 8008E020 | 800A7FB0 through 800A7FBC | Store four word arguments |

A 16-byte getter alone is ambiguous. The linked Trilogy buffer
and size words at 800F6F54 and 800F6F58 map independently to these
two addresses through the distinct, 1,240-byte setup routine at
8008E044 and 80083694. They occur in the same order after conditionally
freeing the buffer at 80083600. The setters have four matching
high/low pairs, the last store in the return delay slot. The N64
setup reads all four words. The first controls label capacity and
the other three control how many tracks to assign to each kind.

The pre-promotion census gives three single intervals, zero shared
bytes, no interior entries or incoming transfers and no open edges.
Adjacent frames and the data relationships support boundaries.
No debug symbol is assigned to the game's C implementation.

## Keep the creator in assembly

The boot prefix at 800012EC through 80001390 yields 26 slots, 40
tracks and 16 indices per slot. The sizes follow the distinct
[allocation loops](../../../../src/n64/resident/audio/8007e/audio_8007E31C.c). The setup at 80083694
has two problems even with a caller-supplied buffer.

* Its first search uses the low byte of the **track** count at
  800A801B. With all 26 slots occupied, the search reads the first
  word of the following track array as though it belonged to a slot.
* The stock settings request 8, 15 and 1 tracks. With a free slot
  and enough free tracks, the index store at 80083950 writes 24
  bytes. A 16-byte list cannot hold them. Changing the settings to
  2, 1 and 1 confines the same test to four assignments.

The bounded stock probe supplies synthetic state, guard space and
an external buffer. It stubs the initial heap setup, nested interrupt
helpers and 64-bit rate conversion. It checks both getters, the
four stores and their reads by setup, requested kinds and label
offsets. The full-slot test stops before using the selected record.
These results demonstrate possible accesses under the test premises.
Actual gameplay use, exhaustion and a safe caller contract are unknown.
A reconstruction also still differs in IDO register allocation around
the stride parameter. No guards or changes to the stock settings were
introduced.

```sh
python3 tools/trial.py "$ROM" audio_80083600 audio_edit_settings
python3 tools/run_trace.py edit_space "$ROM"
```
