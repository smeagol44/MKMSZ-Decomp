# Omega II · Audio setup, DMA and frame delivery

Static USA Rev. 0 analysis builds on
[Sounds and Music](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Sounds-and-Music.md).
Every row uses IDO -O2 and covers a single closed, unshared global census
range through the return delay slot. Ends exclude any following alignment.
Use `python3 tools/trial.py "$ROM" audio_8007D4A8` with the relevant start
in the unit name, then the full native build for the joint IDO hook unit.

| Entry | End | Incoming VA | Bytes | Behavior |
|---|---|---|---:|---|
| 8007CC04 | 8007CCA0 | 80083E24 | 156 | Invalidate, request DMA and block for its completion |
| 8007CCEC | 8007CEE0 | 800013F4 | 500 | Initialize the queue and synth, convert parameters for mode 6 only |
| 8007D3FC | 8007D4A8 | 80000EF4 | 172 | Rotate three frames and toggle between two command buffers |
| 8007D4A8 | 8007D658 | 8007D434 | 432 | Submit previous PCM, size this frame and populate the RSP task |
| 8007D658 | 8007D82C | 8009086C via 8007D82C | 468 | Find or fill a cached sample block |
| 8007D82C | 8007D860 | 800901EC via 8007CCEC | 52 | Initialize the block lists once and return the DMA callback |
| 8007D860 | 8007D9B0 | 8007D4B4 | 336 | Poll DMA messages and recycle old blocks |
| 8007D9E0 | 8007DA34 | 8007CEAC | 84 | Register the existing WESS player callback |
| 8007DA60 | 8007DC28 | 80001388 | 456 | Apply selected words from the fifteen-word configuration |

## The two indirect entries

The cold boot path through 8007CCEC writes 8007D82C at sp+6C, offset
0x10 of the config passed to 8007CEE0. This argument reaches 80088D00
as a1 and then 80088E40 on first initialization. The load at 80088EA0
and store at 80088EAC copy it to +0x24 of the synthesizer. 80088FF0
passes it to 80090174 which calls it at 800901EC. The supplied context
address is unused by the factory. 8007D854 constructs the return VA
8007D658, classified as after-return in the initial census. The store
at 800901F4 puts it at +0x30. Loads from this slot feed calls at
8009086C, 80090958 and 80090A98. The callback spills its third argument
without consuming it. Its hit test compares the start unsigned and the
end signed. On a miss, odd addresses request an even DMA start and add
the low bit back to the physical address. Exhaustion reports an error
and converts the active list head itself, with no block dereference.

## Preserved details

The frame producer keeps the ignored AI submission result and the
original reserve, mask, rounding and minimum tests. The boot end and
audio microcode start have distinct linker labels at 80098340. The
ucode size word at task +0x14 is untouched. Padding locals reproduce
IDO stack offsets without reads. The three diagnostic sites at
8007D58C, 8007D6F4 and 8007D8C8 pass string addresses 800B3D04,
800B3D10 and 800B3D1C and two zero words. The indirect call at 80083B90
preserves a0 through a2. The registered 800012CC forwards a0 to the
empty 80017F68. These local ABI views and the shared boot configuration
still reproduce the existing units. No runtime diagnostics or fixes
are inferred.

## Bank sizing and track startup

These eight global ranges also have zero open edges and zero shared
bytes. Each has at least one direct call. The same IDO checks cover
them and the pre-existing units using [sequence.h](../../../../src/n64/include/sequence.h).

| Entry | End | Example incoming VA | Bytes | Behavior |
|---|---|---|---:|---|
| 8007E050 | 8007E31C | 80001404 | 716 | Read two bank headers and compute workspace requirements |
| 8007E90C | 8007EBD8 | 8007EDA8 | 716 | Initialize track fields and apply selected parameter overrides |
| 8007EBD8 | 8007EC4C | 8007EDB4 | 116 | Save stream metadata and decode the first delta |
| 8007EC4C | 8007EF30 | 8007EF88 | 740 | Allocate a sequence slot and attach available tracks |
| 80083DEC | 80083E00 | 8007E064 | 20 | Set base and cursor in a shared stream |
| 80083E00 | 80083E54 | 8007E0F0 | 84 | DMA from the cursor and advance by the requested length |
| 80083E54 | 80083E90 | 8008854C | 60 | Seek from base or cursor, ignoring other origin codes |
| 80084860 | 800848B4 | 8007EC1C | 84 | Decode a variable-length delta and return the next byte pointer |

The boot caller supplies ROM address 947C80. The first read spans
0x20 bytes. The magic comparison uses the aligned word at 800B3D30
and the version test requires 2. A second read of 0x18 bytes precedes
the control payload at 947CB8. At this sizing step the addresses in
the temporary state are integer offsets, including the eight-byte
initial allowance. They are stored and never followed as real
addresses. Retain the separate alignment operations after each
per-slot area. The read helper reports the requested size even if
8007CC04 returned zero. Only a multi-byte delta updates 800BC9B4.

The 16-byte entry passed by 8007EF50 and related wrappers has a signed
count and a pointer at +0xC to 12-byte records. Each refers to a
0x14-byte header and stream. The field offsets agree with the
track-format evidence in Sounds and Music. The two flag bits at
track +0 are set together for the paused path and cleared together
otherwise. The active count changes even if only part of the sequence
fits. Return zero on failure or a one-based slot index. The source
retains the target shift for the 0x10 option and assumes valid shift
counts. The signed header count and stock workspace limits remain
unchecked. No semantics are assigned to unknown header fields.

## Control bank load at 8007E31C

The direct call at 80001430 supplies the address 947C80 and the buffer
and length derived above. The full IDO match spans 8007E31C–8007E90C
(1,520 bytes), including the skipped load identified in
[Task 3](../../tasks/task3.md). The 8007E3C0 branch copies the same stack load into
its delay slot and jumps over 8007E3E0 to 8007E3E4. The other path
returns through 8007E900. The comparison of the complete linked C
function reproduces both copies. The initial census has 1,516 reachable
bytes with no sharing. The extra word has no static incoming reference
under `workpkg.tail_references`, and `workpkg.occupied` finds no other
owner of any part of the range. The two open calls at 8007E8B4 and
8007E8D4 read the first word of driver tables 800A80F0 and 800A81A0
through 800A7FD0 and 800A7FD4, yielding 800849A4 and 80086688.

The loader shuts down an existing bank, handles the alternative local
allocation path, clears the buffer and checks the stream and headers.
The supplied-buffer and locally allocated paths preserve different
ownership flags. The aligned destination and the per-array cursor
advances agree with the size function. On the stock ROM the encoding
byte at 947C90 is zero, so the 0x2F088-byte body goes through the direct
read path. The alternative call through 80083BB4 retains its own error
exit. Slot indices initialize to FF. Both drivers receive the same
state object before the bank is marked loaded. Returns before the
header reads can report the prior flag. The boot caller ignores this
value. Recheck audio_8007E31C, audio_release and segment_wp_800012ec.

## Synthesizer buffers at 8007CEE0

8007CEA4 calls the full 1,308-byte unit ending at 8007D3FC. Its census
range is closed and unshared. It rounds the output rate divided by the
refresh rate up to a multiple of 16 and records the minimum and maximum.
The two command arrays and three following frame pointers share a base
at 800BA3E0. In particular, 8007D3FC indexes the latter at 800BA3E8.
Recheck audio_8007CEE0, audio_8007CCEC, audio_8007D3FC and audio_8007D4A8.

The unchecked allocations here have a bounded cold-boot path. The
[boot caller](../../../../src/n64/resident/unclassified/8000/segment_wp_800012ec.c) initializes the aligned arena
at 80112020 with 0x9C400 bytes. 8007CCEC is its sole incoming route to
this unit and allocates nothing first. The settings applied by 8007DA60
give 48 blocks of 2048 bytes, 80 queue entries, 32 voices, a 320-sample
reserve and 4096 commands. 8008A3D0 divides the VI clock by the nearest
integer divisor for 22050 Hz. For the NTSC, PAL and MPAL clocks in
libultra PR/rcp.h the resulting rates are 22047, 22049 and 22053 Hz.
Both boot refresh choices (50 or 60 Hz) therefore give a rounded target
of at most 448. The complete list of requests before 80088D00 is

```python
requests = [32 * 28, 32, 48 * 20] + [2048] * 48 + [4096 * 8] * 2
requests += [0x48, (448 + 320 + 16) * 4] * 3 + [80 * 24, 80 * 4]
assert sum((n + 15) & ~15 for n in requests) == 0x2B5D0
```

80088DF0 checks the cursor after the same align16 rounding against
the arena end. This bound leaves room for every dereference here.
No assumption about general heap success or nonstock settings is used.

## Sequence module and event pool

All nine entries below have direct calls, no sharing and no open edges.
Rebuild these IDO units as above and also check the callers queue_setup
and segment_wp_800012ec. 80088B8C resolves the second skipped stack
load from Task 3. 80088BC8 branches to 80088BDC using the load in its
delay slot. 80088BD0 exits. The duplicate at 80088BD8 has no static
references under `workpkg.tail_references` and no competing owner.
The complete 176-byte match includes it.

| Entry | End | Incoming VA | Bytes | Behavior |
|---|---|---|---:|---|
| 80088028 | 80088098 | 80088524 | 112 | Open on first use, increment reference count |
| 80088098 | 800880EC | 800885A0 | 84 | Close at one, decrement if positive |
| 800880EC | 80088500 | 800888D0 | 1,044 | Place track records, fetch event and walk track headers |
| 80088500 | 800885C4 | 8000144C | 196 | Return module table size |
| 800885C4 | 80088784 | 80001488 | 448 | Install entries and compute payload offset |
| 800887A8 | 80088864 | 80088B54 | 188 | Size one unloaded event |
| 80088864 | 800888F0 | 80088BF8 | 140 | Check index and load a missing event |
| 80088B10 | 80088B8C | 800014CC | 124 | Sum sizes for a range |
| 80088B8C | 80088C3C | 80001500 | 176 | Load a range into the supplied buffer |

Keep the original error exits, including the early return after opening
an empty range, and the publication of a track pointer before attempting
the payload read. The installed table uses the low-level stream from
80083DEC. The caller supplies ROM address 976D40 and a zero keep-open
flag. The count in the header is 590 and the table has 0x24E0 bytes.
The payload begins at 979240. The module functions use the unsigned
halfword view of the count that the sequence launcher reads signed.

This independent check complements `layout.audit_audio` by traversing
all 882 stock tracks. Run from the checkout with tools on PYTHONPATH.
Each event fits the pool sizing rule and each initial delta terminates
in the track stream. The result agrees with the per-event heap formula
in Sounds and Music. It makes no claim about arbitrary input files.

```python
import struct
from layout import read_rom

rom = read_rom("baserom.z64")
tracks = pool = 0
for i in range(590):
    n, mode, _, length, offset, ptr = struct.unpack_from(">HBBIII", rom, 0x976D60 + 16*i)
    assert 0 < n <= 16 and mode == ptr == 0 and length % 8 == 0
    tracks += n
    pool += ((12*n + 7) & ~7) + length
    p = 0x979240 + offset
    end = p + length
    for j in range(n):
        assert p % 4 == 0 and p + 20 <= end
        words, size = struct.unpack_from(">hI", rom, p + 14)
        assert words >= 0
        q = p + 20 + 4*words
        p = q + size
        assert p <= end
        while q < p and rom[q] & 128:
            q += 1
        assert q < p
assert (tracks, pool) == (882, 0x3A658)
```

Hold 800888F0. Its exact source trial has calls from 80088A94 and
80088C3C but both are after-return roots with no static incoming
references. The range loader does not establish those callers.

The census still emits both skipped loads in `slot_copies.tsv`. For these two reviewed
loaders it additionally requires the original stack load, branch,
skip destination and exclusive ownership on both sides of the copy.
Only then does each word move from `slot_copy_candidate` to
`detached_duplicate`. It remains outside reachable flow and inside
the mapped-byte denominator. The range digest covers the entire body.
