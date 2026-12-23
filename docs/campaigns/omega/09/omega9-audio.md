# Omega IX · Audio event, track and voice contracts

These are local descriptions for USA Rev. 0. The canonical Randomizer Wiki
[Sounds and Music](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Sounds-and-Music.md)
identifies the SN64 and SSEQ regions and the ordinary pickup control.
The [function registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
connects game-side triggers to native frame production. This pass follows
the original N64 data through those paths. No patched audio reserve or
imported samples enter the analysis.

## From a definition to a running track

[Cold boot](../../../../src/n64/resident/audio/audio_driver_start.c) starts by reading fourteen live
settings into words 1–14. Word zero is the mask, bit n selecting word n+1.
The [initializer](../../../../src/n64/resident/audio/audio_initialize.c) consumes the voice and update
limits. The [allocator](../../../../src/n64/resident/audio/audio_allocate_buffers.c) uses the two DMA counts,
block size and PCM reserve, including the original 320-frame reserve. The
[cache scan](../../../../src/n64/resident/audio/audio_recycle_dma.c) tests retention using a strict
deadline. The [workspace loop](../../../../src/n64/resident/audio/wess/wess_load_bank.c) uses the remaining
settings for slots, tracks, gate bytes, counter bytes, marker records,
per-slot indices and return-stack words. A marker is eight bytes and its
registration counter is separate from activation. The
[callback hold](../08/omega8-api.md) remains.

The [definition loader](../../../../src/n64/resident/audio/wess/wess_load_event_table.c) installs a pointer at
table +0x20. The [entry reader](../../../../src/n64/resident/audio/wess/wess_read_event.c) uses the row
count to allocate 12-byte descriptors. It publishes the pointer at row
+0x0C **before** transfer. The [validator](../../../../src/n64/resident/audio/wess/wess_has_event.c) and
[clear operation](../../../../src/n64/resident/audio/wess/wess_forget_event.c) agree on that same word.
A non-null pointer is the engine's residency test. It does not prove
successful transfer after an error. 80087FFC tests only the index.
80088028 and 80088098 count nested opens, so 80088B8C returning early
for an empty range leaves an outstanding reference. 80088500 and
800885C4 read the same 32-byte header. 80088784 clears readiness.
The event reporter uses 800BCE10/14. The separate bank reporter uses
800A7FA0/A4. Each setter and conditional caller agree on callback
and context order, with no inference about installed game targets.

Four identifiers must stay separate.

| Identity | Evidence |
|---|---|
| Event ID | A 16-byte SSEQ row selected at 80080A88 and assigned to slot +2 by 8007EC4C. The pickup event 524 starts on SN64 patch 681. |
| Caller tag | Second argument of 80080A88, stored at slot +8. 800815B4 counts multiple simultaneous slots with the same word. Water stops tag 1 at 80081148. |
| Reservation handle | 80081860 requests a stopped slot. 8007EC4C returns slot index plus one after assigning at least one track, including partial success. 80081760 requires the reservation bit. |
| Track | 800817C0 uses a zero-based subindex into the slot's byte array. A non-FF value selects a global track whose own reservation bit is checked. |

At 8007EC4C the four registers carry row, ID, tag and reservation mode.
The first stacked word holds the parameter address passed on to 8007E90C.
Ordinary triggers discard the returned slot. 80064970 and 800649A0 set
mask 0x03 for level and pan. The latter also sets bit 0x100 for
the start control byte. These are the *consumer* fields established by
the trigger and driver, without assigning meanings to other gameplay
descriptor bytes. See [the two assembly selector holds](../02/omega2-parameters.md).

## Queue delivery

Read fifteen consecutive big-endian words at ROM 0xA8C50, the global
table at 800A8050. [Drainage](../../../../src/n64/resident/audio/wess/wess_drain_queue.c) dispatches bytes
through these entries and resets the shared write cursor afterward.
The [opcode append](../../../../src/n64/resident/audio/wess/wess_append_opcode.c) uses a 512-byte limit,
separate from the 8192-byte payload limit. The following payload order
is independently visible at the producer and the receiver's calls to
800846D4. An unqualified value occupies one O32 word.

| Opcode | Producer | Receiver | Payload in order |
|---:|---|---|---|
| 0 | 8007F458 | 8007F590 | Empty |
| 1 | 8007F08C | 8007F1E4 | Event |
| 2 | 8007FA70 | 8007FAAC | Effects level byte |
| 3 | 8007FCBC | 8007FCF8 | Music level byte |
| 4 | 800834BC | 80083528 | Reservation, index, value, action callback |
| 5 | 80082F7C | 80082FE8 | Reservation, index, key byte, velocity byte |
| 6 | 8007FFD0 | 80080098 | Event, mute mode |
| 7 | 800802A4 | 8008035C | Event |
| 8 | 800804F4 | 800805AC | Mute mode, capture mask |
| 9 | 800807D4 | 8008087C | Restart voices |
| 10 | 80081038 | 80081190 | Caller tag |
| 11 | 80080D40 | 80080D8C | Caller tag, complete 20-byte parameter record |
| 12 | 8007F458 | 8007F5B4 | Release milliseconds |
| 13 | 8007F08C | 8007F218 | Release milliseconds, event |
| 14 | 80081038 | 800811C4 | Release milliseconds, caller tag |

Pause, resume and stop mark slot bits 5, 4 and 3 respectively. A stop
request clears the other two before enqueueing. The receiver scans only
eligible slots and clears the flag it consumes. The two pause paths
differ in [callback order](../02/omega2-tracks.md). Only global pause brackets
the mute with capture setup and removal. 80086188 accepts music under
mask 1 and effects under mask 2 and saves at most 32 entries. 800860B0
matches both event and track before replay and clears the patch pointer.

## A stock stream check

[Water](../../../../src/n64/overlays/water/water_music.c) alternates events 0x227 and 0x226 with tag
1 and ramps the second master byte via opcode 3. The six and five tracks
respectively all have kind 1. The pickup control has kind 0. The two
[menu values](../../../../src/n64/resident/ui/pad_menus.c) feed distinct setters. 8007FADC and
8007FD28 replay command 12 only on the corresponding kind. Voice start
and level changes multiply by 800A81EC for zero and 800A81F0 for nonzero.
8007FA00 and 8007FA38 read those bytes respectively when the bank is
ready and otherwise return zero. The names effects and music describe
this routing. They do not classify the content of an individual sample.

The stock table contains **590 events and 882 tracks**. A linear scan
through each first end command finds 54,560 commands, including 317
track jumps, 315 label offsets pointing at command bytes, and no marker
commands. Two jumps request label zero with an empty table, both on
zero-based track 7 of events 0x240 and 0x241. The signed range check
at 80085AA4 rejects them before indexing. The normal interpreter then
advances. This static scan does not follow loops, execute the game,
or exclude generated commands outside these streams. Up to three bytes
after the first end are left uninterpreted.

Run from the repository root with the private clean ROM. Widths come
from the same table used by the [interpreter](../../../../src/n64/resident/audio/wess/wess_advance_tracks.c).

```sh
PYTHONPATH=tools python3 - "$ROM" <<'PY'
from collections import Counter
from struct import unpack_from
import sys
from layout import read_rom

rom = read_rom(sys.argv[1])
width = rom[0xA8CA0:0xA8CA0+36]
events, tracks, ops = Counter(), Counter(), Counter()
jumps, rejected, labels = 0, [], 0
assert unpack_from(">H", rom, 0x976D4E)[0] == 590
for event in range(590):
    n, codec, size, offset = unpack_from(">hBxII", rom, 0x976D60 + event*16)
    assert n > 0 and codec == 0
    start = pos = 0x979240 + offset
    kinds = set()
    for index in range(n):
        kind, patch, count, length = unpack_from(">Bx h 10x h I", rom, pos)
        if event == 524:
            assert kind == 0 and patch == 681
        if event in (0x226, 0x227):
            assert kind == 1 and n == event - 0x226 + 5
        kinds.add(kind)
        tracks[kind] += 1
        offsets = unpack_from(f">{count}I", rom, pos + 20)
        labels += count
        base = pos = pos + 20 + count*4
        end = pos + length
        commands = set()
        while True:
            while pos < end and rom[pos] & 128:
                pos += 1
            pos += 1
            assert pos < end
            commands.add(pos - base)
            op = rom[pos]
            assert 7 <= op < 36 and pos + width[op] <= end and width[op]
            ops[op] += 1
            if op == 32:
                jumps += 1
                label, = unpack_from("<h", rom, pos+1)
                if not 0 <= label < count:
                    rejected.append((event, index, count, label))
            pos += width[op]
            if op == 34:
                break
        assert 0 <= end - pos <= 3 and set(offsets) <= commands
        pos = end
    assert pos <= start + size and len(kinds) == 1
    events[kinds.pop()] += 1
assert events == {0: 555, 1: 35} and tracks == {0: 555, 1: 327}
assert (sum(ops.values()), jumps, labels, ops[19]) == (54560, 317, 315, 0)
assert rejected == [(0x240, 7, 0, 0), (0x241, 7, 0, 0)]
print(events, tracks, ops, rejected)
PY
```

## Driver and synth boundaries

[Driver slots](../02/omega2-events.md) at 800A80F0 and 800A81A0 are indexed
separately from queue opcodes. Both shutdown calls through slot 1 receive
the state pointer from 8007DFD4. The first track pointer reaches slot 2
even when there are no active tracks. Command 35 is empty. The stock
scan includes command 35 at 315 positions. The other empty table entries
are classified only to the extent justified by a calling site.

[Track setup](../../../../src/n64/resident/audio/wess/wess_initialize_track.c) and [tempo commands](../02/omega2-events.md)
combine pulses per beat and beats per minute. 80083CC4 divides by 60
and then the 120 Hz tick rate with 16 fractional bits. The tick service
adds 0x85555 fractional milliseconds and returns via the 8333 microsecond
player callback. Timing, queue and playback gates remain separate.
80083C3C saves interrupt state on depth zero and 80083C7C restores it
after the last leave. The timer flag at 800A8034 is separate from the
playback gate. Empty platform hooks do not establish hardware activity.

80087614 receives voice, track, subpatch and waveform pointers. The low
bytes at caller SP+0x13 and +0x17 carry key and velocity. It sets the
attack flag, increments the track and global voice counts and records
the clock. The [voice start](../08/omega8-audio.md#voice-start) scales by
subpatch +0x12 and passes +0x0C times 1000 as microseconds. The synth
stores aligned attack samples at update +0x14 and the waveform at +0x18.
After the strict attack deadline, 80087964 switches to level +0x13 over
duration +0x0E when enabled. Ordinary release uses +0x10. Mute supplies
a duration from 800A81F8. Both paths overwrite the timestamp with the
release deadline. Final retirement skips cleanup of a stopped track
while bit 6 is set. 8007FF80 sets this flag during pause and 8007FF30
clears it when resuming.

The distinct [28-byte updates](../02/omega2-synth-updates.md) travel through
parameter mode 3. Both pan and command 15 issue update type 12. Startup
passes separate bytes at stack offsets +0x17 and +0x1B. The command 15
byte keeps a neutral name because its downstream effect is unresolved.

The [Trilogy comparison](../08/omega8-data.md) independently anchors 27
consecutive procedures from MKMSZ 80083B70 to 80083EE0. This includes
80083E90 at the position corresponding to the Trilogy stream-position
query at 8008E840. MKMSZ's preceding stream open, read and seek all
update the word at +4 read by that query. The optional decoder,
edit-space allocation and notification holds remain as documented.
No archive identifier is asserted to be an original MKMSZ symbol.

## Focused verification

Compile the changed units and the cold boot consumer, then exercise
the queue, dispatch, stream and voice paths using the existing probes.
The probes check selected execution paths. Their fixtures do not
establish which optional callbacks are installed during gameplay.

```bash
python3 tools/trial.py "$ROM" $(awk '$3 ~ /^audio_/ || $3=="memory" {print $3}' config/functions.tsv | sort -u) segment_wp_800012ec
for test in tools/trace_{active_queries,audio_commands,audio_status,track_position,track_queue,wess_api,wess_decode,wess_engine,wess_lists,wess_pitch,wess_start}.py
do
    python3 "$test" "$ROM" || exit 1
done
```
