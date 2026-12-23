# Omega XVIII · Epilogue

**The whole Nintendo library in the game now rebuilds from external sources.**
One ordinary linker run over 141 objects gives 61,856 bytes of code and 6,416
bytes of data, and every byte equals the ROM. That includes all 24,272
identified SDK bytes that have no C here, against 18,672 (77%) before.

[Handoff](../../../omega-handoff.md) · [Omega XVII](../17/omega17.md) ·
[Earlier library work](../17/omega17-library.md)

## Result

| Measure | Main at 71fdaef | Omega XVIII |
| --- | ---: | ---: |
| Identified SDK bytes reproduced from external sources | 18,672 of 24,272 | 24,272 of 24,272 |
| SDK functions still open | 19 | 0 |
| Library code compared as one linked block | 0 | 61,856 |
| Library data compared | 0 | 6,416 |
| Generated assembly in the external ROM build | 6,816 | 1,216, all zeros |
| Matching C of 811,908 mapped bytes | 784,972 | 784,972 |

The matching figure is unchanged on purpose. External source never counts as
C recovered here.

## Two separate measurements

`python3 tools/external_sdk.py` prints both without a ROM, and the
[tracker](../../../../tracker/README.md) shows them side by side.

| Part | Bytes | Status |
| --- | ---: | --- |
| Game code | 750,052 | 748,216 matching C (99.76%), 1,448 maintained assembly, 388 zeros |
| SDK library, 80088D00 to 80097EA0 | 61,856 | 61,028 in 236 routines, 828 of padding, all reproduced |

132 of the 236 routines (36,756 bytes) are also C in this repository, from
earlier campaigns. They stay in the matching total. Each now has an independent
second source, and the [overlap table](../../../../config/sdk_overlap.tsv) gives its SDK name.
No symbol was renamed here.

The three builds keep their roles. Assembly and mixed never need the SDK
sources: library code without local C stays ROM-derived assembly there, as before.
The external build takes the library's code and data from the link, including
the 132 routines, so it joins recovered game code to a library built elsewhere.

## Why 19 functions were open

They already agreed with the sources. The old check compiled one file at a
time and could not prove the addresses inside, because the data they use had
no known owner. Linking everything at once removes the question. The
[linker script](../../../../tools/sdk_library.py) gets four section starts and 24
addresses of uninitialized globals. Everything else follows from the order of
the objects, and no address is patched afterwards.

## What the library is

A GCC build of libultra, **slightly older than the published 2.0I**.
[ultralib](https://github.com/decompals/ultralib/tree/e24c836796df4bf520ff8b11a5c9d2cea3a66cbd)
starts at 2.0I, so 121 of the 141 objects compile unchanged and 20 need small
[edits](../../../../tools/sdk_revision.py), applied in memory to a local checkout.

| Objects | What the game's version does |
| --- | --- |
| `env`, `reverb`, `save`, `epirawread` | Assertions report another line, by one or two |
| `contreaddata`, `controller`, `contramread`, `contramwrite`, `pfsisplug` | Clears or fills the whole controller buffer, status word included |
| `controller` | Waits half a second of the measured clock, not of the nominal one |
| `cartrominit`, `leodiskinit` | Leaves the speed field alone. The cartridge record is `CartRomHandle`, without underscores |
| `epirawread`, `epirawwrite` | Does not switch the bus timing between devices |
| `pfsinitpak` | Checks the ID block without reading it first |
| `pfsdeletefile`, `pfsreadwritefile` | Lacks a bank test and an empty directory entry test |
| `pfsgetstatus` | Queries all four ports and picks one |
| `motor` | No initialized flags, one detection write, fixed reply checksums |
| `aisetnextbuf` | Tests the buffer end as 0x2000 modulo 0x4000 |
| `mtxutil` | Divides by 65536 instead of multiplying by the inverse |
| `exceptasm` | Leaves RSP signal 3 set |

The build settings are narrower than earlier probes assumed. Assertions are active
(no `NDEBUG`), `char` is signed, optimization is `-O3 -mips3`, the
multiplication workaround for early VR4300 chips is on, and file names carry no path.

**Every edit is needed.** `make sdk-library` removes them one at a time. Each
removal changes linked words or stops the build. A pattern that no longer finds
its text is an error, so a newer ultralib cannot be patched by accident.

### Revision or change by Midway?

Mortal Kombat Trilogy for N64 helps to tell. It links another build of the
library, made with the other compiler. [Its code](../../../../tools/sdk_trilogy.py) has the same
audio buffer test, and its exception handler leaves signal 3 set too. Those
two differences are therefore not special to this game, and an older SDK is
the simplest reading. The other 18 objects were not found there in a comparable form.
Nothing seen needs a change made for this game, but that is not proof
that none exists.

## Two original orders recovered

**Objects.** A linker takes archive members when something still needs them.
Simulating that search from the names the game itself uses gives
[all 141 objects in the right order](../../../../tools/sdk_archive.py), with one
assumption: the directories lie in the archive as `audio`, `gu`, `io`, `libc`,
`os`, `debug`. The published 2.0I listing has another directory order, which
again points to a different package.

**Uninitialized globals.** The original GNU linker placed them in the order of
its symbol hash table. All 24 library globals fit their slots, and
`__CartRomHandle` does not while `CartRomHandle` does. The same rule covers the
game's own globals between 800BF280 and 802ECE30, so a guessed original
name there can be tested. It can reject a name. It cannot prove one.

## Zeros

100 zero bytes at 8008EAEC were unexplained. Four are alignment and 96 are
padding inside the object `os/parameters`, which otherwise only names boot addresses. **12 unexplained zero bytes remain**,
one word each at 80026CF8, 80031204 and 8007CA60, all in game code.

## What stays open

* **The exact revision.** No dated release was identified. The edits
  reproduce the bytes. They are not Nintendo's original text.
* **12 of the 24 globals** are used by a single object. Their addresses come from
  the ROM and are checked for size, alignment, overlap and order only.
* **64-bit division** at 80097EA0 to 80098270 and the sequencer's interrupt switch are not
  in ultralib. They stay [maintained assembly](../../../../asm/) and count as game code.
* **Midway's own sources.** None with an established origin is known. The private
  Trilogy archive [studied before](../../../research/midway-archive.md) has a linker
  map that may show which library objects that game used. It was not available
  here, and its authenticity is unverified.

## Reproduce

```sh
make sdk-source ULTRA=../ultralib                  # pinned commit, outside the repository
make sdk-library ROM="$ROM" ULTRA=../ultralib      # link, compare, and test every edit
make verify-sdk ROM="$ROM" ULTRA=../ultralib       # third ROM
python3 tools/sdk_trilogy.py "$ROM" "$TRILOGY"     # optional, USA Rev 2
```

No SDK source, object or header is in this repository. The
[edits](../../../../tools/sdk_revision.py) quote only the short expressions they replace.

| File | Holds |
| --- | --- |
| [sdk_objects.tsv](../../../../config/sdk_objects.tsv) | The 141 objects in link order |
| [sdk_symbols.tsv](../../../../config/sdk_symbols.tsv) | The 24 globals |
| [sdk_external.tsv](../../../../config/sdk_external.tsv) | 104 routines without local C |
| [sdk_overlap.tsv](../../../../config/sdk_overlap.tsv) | 132 routines that are also local C |
| [sdk_library.json](../../../../config/sdk_library.json) | Recorded totals, checked on each link |

`tools/sdk_asm.py` is gone. The link covers what it checked.

## Verification

Run on e6d87f8. The one later code change separates the explained zeros in the
gap audit, which was run again.

| Check | Result |
| --- | --- |
| Assembly, mixed and external ROMs | All three have SHA-256 `9c18254a…ffc6`, the original |
| Matching C | 2,374 of 2,374. The mixed and external reports are identical, and the report from main loses or gains nothing |
| Library link | 0 differing words in 61,856 bytes of `.text`, 4,800 of `.data` and 1,616 of `.rodata` |
| Edits removed one at a time | 35 of 35 are needed |
| Object order | 141 of 141 from the archive search |
| Unit tests | 605 run in two shards. Here 599 pass and 6 are skipped, on GitHub (ab3a552) 598 and 7 |
| Mapped-byte audit | 0 candidates |
| Older per-file SDK check | Same results as on main |
| Trilogy comparison | Both shared differences found |
| Tracker | Validation and the Chrome smoke test pass at four widths |

**Not run.** No emulator or console, because no byte of the game changed. The native
build was not run here. Its inputs, the C sources and the hold list, are untouched.
