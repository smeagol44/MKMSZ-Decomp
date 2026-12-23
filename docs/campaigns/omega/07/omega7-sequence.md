# Two sequence parameter wrappers

| N64 resident | US PS1 resident | Mask | N64 bytes |
|---|---|---:|---:|
| 80064970–800649A0 | 800838C8–800838F8 | 3 | 48 |
| 800649A0–800649D8 | 800838F8–80083930 | 103 | 56 |

Exclusive ends, hexadecimal masks. These previously had post-return
evidence only. [Task 8C](../../tasks/task8c-handoff.md#evidence-standard-used)
permits corroboration from an independent build. Neither the asset
word at file 40 nor a live caller is used as evidence.

* N64 80064950 and PS1 800838A8 each wrap a call with a 0x18-byte
  frame. The next two 0x30-byte frames in each build separately save
  and restore ra at sp+28, construct the same two records in the same
  order and call the same target within that build. All other words of
  both wrappers agree after accounting for byte order. The next wrappers
  at 800649D8 and 80083930 restore the 0x18-byte pattern. No shared
  instruction or open edge was found. PS1 Ghidra reports undefined
  code at both starts. No active dispatch or original name is asserted.
* N64 forwards a0 as a sequence ID and truncates a1 and a2 to bytes.
  The matching [IDO launcher](../../../../src/n64/resident/audio/wess/wess_play_event.c) is void and takes
  the [record](../../../../src/n64/include/track_params.h) address in an integer argument
  word. This is specific to the 32-bit target. A valid sequence table
  and ID are required.
* [Slot setup](../../../../src/n64/resident/audio/wess/wess_claim_slot.c) uses that address synchronously.
  [Track setup](../../../../src/n64/resident/audio/wess/wess_initialize_track.c) reads the mask at 8007E9C0
  and selected bytes at 8007E9E4, 8007EA0C and, only for 0x103, 8007EBA4.
  All other fields are unselected, including the shift selector.
  Neither held shift routine is involved.

Run `python3 tools/trial.py "$ROM" audio_sequence_params`. Plain GCC -O2 matches
both. A local bounded Unicorn check on each executable intercepted the
launcher with ID 0x2D, prefilled the 20-byte stack region with AA and
passed (0, 0), (128, 63), (758, -1) and (-123, 256). Each call preserved
the ID, changed exactly the selected fields and mask, and restored sp
and returned after the interception. This does not test sound output.

## Slot commands 22 and 23

The [first driver](../02/omega2-events.md) at 800A80F0 supplies
80084F34–80085000 and 80085000–800850CC in consecutive slots 22 and 23.
The indirect call at 80085EB4 passes a track in a0 and uses no result.
Both 204-byte ranges are closed, with two returns apiece. Each second
delay slot ends exactly at the next command. Each index byte selects one
byte in the current slot, except FF which resets a run to FF.

[Slot initialization](../../../../src/n64/resident/audio/wess/wess_load_bank.c) assigns independent
buffers at slot +10 and +14 with lengths from 800A801C and 800A8020.
Preserve the actual big-endian low-byte loads at 800A801F and 800A8023,
including truncation for large configured lengths. The direct-index
path requires a valid command and sufficient buffer. It does no bounds
check. A byte local for the index yields the stock addition operand order.
The two IDO blocks use counter and cursor pairs 800BC9E8/EC and
800BC9F0/F4. The only mapped load/store displacements matching those
four positions were in these two handlers.

See [driver 1 command 14](../../../engineering/ido-bss.md) for the separate voice release
path and the unowned three-byte prefix in the inspection ELF. All three
use IDO -O2. Run the [stock probe](../../../../tools/traces/audio/trace_audio_commands.py)
against private media. It verifies the dispatch slots and checks 1,558
slot cases including canaries, the FF sentinel and byte truncation.
Nine more exercise track flags, track selection, inactive and releasing
voices, mark clearing and the remaining-count limit. The low-level
release call is stubbed. This does not test audio output.

```sh
python3 tools/run_trace.py audio_commands "$ROM"
python3 tools/trial.py "$ROM" audio_80084F34 audio_80085000 audio_80087380 audio_sequence_params
```
