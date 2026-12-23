# Four resident sequence commands

All four are single-function IDO -O2 units. The only external references
found by `workpkg.tail_references` over each full body, skipping its own
ROM interval, were these dispatch words. Ends are exclusive.

| Driver / slot | Dispatch word | Entry | End | Text bytes | Private BSS addresses |
|---|---|---|---|---:|---|
| 0 / 20 | 800A8140 | 80084D68 | 80084E48 | 224 | 800BC9D0, D4, D8 |
| 0 / 21 | 800A8144 | 80084E48 | 80084F34 | 236 | 800BC9DC, E0, E4 |
| 0 / 24 | 800A8150 | 800850CC | 8008510C | 64 | 800BC9F8 |
| 1 / 18 | 800A81E8 | 80087E94 | 80087F9C | 264 | 800BCDD0, D4 |

[Dispatch](../02/omega2-events.md) at 80085EB4 uses the first table from
command 19 onward. The earlier indirect call at 80085E30 uses the
track's driver for command 18. Both pass the track in a0 and ignore
the result. Each body ends after its return delay slot with no shared
or open paths. The first three abut the next handler. The fourth follows
the matched 80087D14. Its zero alignment word before 80087FA0 is excluded.

The first two BSS groups use a halfword and two words apiece, the others
only words. No load or store with a displacement inside any of these
blocks appeared elsewhere in mapped CPU or assembly code. No static
address reference was found by the same reference scan. These are
[checked private statics](../../../engineering/ido-bss.md), with no BSS bytes credited.

## Slot behavior and preconditions

Command lengths at 800A80A0 plus the opcode are 5, 5 and 3 respectively.
A three-byte prefix with unsigned byte fields, together with explicit
slot pointer addition, recovered the operand order and static pointer
reuse in all three. Using a byte subscript for the command index or
array indexing for the slot changes IDO code generation.

* Command 20 selects the slot's +10 buffer and 21 its +14 buffer.
  A zero byte suppresses both update and branch. FF takes the command
  value. Other nonzero bytes decrement only on command 21.
* The branch depends on the **old** byte. Even when the update produces
  zero, a valid label takes the branch. Invalid labels leave the update
  intact. Bytes 3 and 4 encode the label low byte first, with IDO's
  conversion to signed short. [Track setup](../../../../src/n64/resident/audio/wess/wess_initialize_track.c)
  supplies the bound. [Stream setup](../../../../src/n64/resident/audio/wess/wess_bind_stream.c) supplies
  the offset table and base. The sum uses the target's 32-bit addresses.
* Command 24 unconditionally writes the selected +14 byte. FF as an
  index here selects byte 255, unlike the [reset handlers](omega7-sequence.md).

As with the resets, these handlers require valid streams, slots, labels'
backing tables and sufficiently sized buffers. [Allocation](../../../../src/n64/resident/audio/wess/wess_load_bank.c)
uses lengths at 800A801C and 800A8020. Both start at zero. The observed
[boot settings](../../../../src/n64/resident/audio/audio_driver_start.c) mask 16B does not
[select](../../../../src/n64/resident/audio/audio_apply_settings.c) either length. No stock playback of
these commands is claimed. Synthetic cases provision the required space.

## Key behavior and limits

Driver 1 command 18 uses two bytes. It compares the command key to byte
5 of active, non-releasing voices, then the track index to byte 3.
An explicit byte dereference of the named key field preserves IDO's
comparison order and loop schedule. Bit zero of the track selects
[release](../../../../src/n64/resident/audio/wess/wess_release_voice.c), otherwise the handler marks byte 7.
The [driver](../../../../src/n64/resident/audio/wess/wess_initialize_voice_driver.c) takes the voice array and count
from the state and 800A800C respectively. The initial count of 24 plus
8 in the boot setup yields 32, fitting the byte count used for allocation.
The full word scan assumes a valid count and matching voice storage.

Run the whole-unit comparison and synthetic stock probes with private media.

```sh
python3 tools/trial.py "$ROM" audio_80084D68 audio_80084E48 audio_800850CC audio_80087E94
python3 tools/run_trace.py audio_commands "$ROM"
```

The additional 585 slot cases check byte guards, branch effects and label
table reads. The 18 key cases retain 8008789C and stub the two lower
synthesizer calls. They cover repeated keys, scan limits, mark and
release paths. No sound output is tested.

Two other trials remain outside coverage. For 80084C44, using
`*(unsigned char *)&record->key` in the equality test of the separate
research draft produces an isolated 292-byte match. 8007F7D0 stores a
callback word from a1 at 8007F870 but leaves the inactive record's first
byte unset. No compatible callback target was established. 80086B34
still differs around the voice pointer across the call to 80086188.
