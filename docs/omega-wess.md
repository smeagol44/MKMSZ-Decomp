# Omega · Resident sequence controls

Eleven IDO -O2 matches add 1,612 bytes. Each stock census row has
one closed range, zero shared bytes and a direct incoming call.
All addresses in this note are resident N64 VAs.

| Entry | Bytes | Example direct call | Reconstructed operation |
| --- | ---: | --- | --- |
| 8007DD18 | 40 | 8007E3B0 | Clear a counted byte range |
| 8007DDAC | 116 | 80081868 | Check sequence ID and the entry's +0xC word |
| 8007EFA0 | 236 | 800400F4 | Query by signed sequence ID |
| 8007F08C | 272 | 8007F1A8 | Flag matching sequences and send opcode 1 or 13 |
| 8007F19C | 36 | 8004AD6C | Forward ID without an extra value |
| 80080F4C | 236 | 8004AD58 | Query by 32-bit handle |
| 80081038 | 272 | 80081154 | Flag matching handles and send opcode 10 or 14 |
| 80081148 | 36 | 80033510 | Forward handle without an extra value |
| 8007F458 | 240 | 8007F554 | Flag all active slots and send opcode 0 or 12 |
| 80083C3C | 64 | 80080D4C | Enter nested interrupt exclusion |
| 80083C7C | 64 | 80080D74 | Leave nested interrupt exclusion |

The incoming a0 survives across two previously untyped forwards.
80064DA4 passes the descriptor's sequence halfword to 800649D8,
which calls 8007F19C at 800649E0 without changing a0. The check at
80081868 similarly passes its incoming ID to 8007DDAC. The callee
rejects negative or out-of-range IDs before checking the 16-byte
table entry. Making both argument paths explicit leaves the two
older matches and their hashes unchanged.

The active count at +4 and slot pointer at +0x18 extend the shared
sequence state view without moving the table pointer at +0xC. IDO
big-endian unsigned bitfields reproduce both the whole-word high-bit
test and the three individual byte updates. Only the named accesses
establish field meanings. The 0x18 stride and independent unsigned
byte counters matter. Active slots consume the active count even
when their ID does not match. The slot limit at 800A8017 still
bounds the walk. Queries keep scanning after a match. Their early
returns differ, zero for an invalid sequence and one for disabled
handle lookup. The unused eight bytes at the top of both 0x30 frames
are explicit. No original purpose for that space is inferred.

The extended queue paths append the extra word first. The no-extra
wrappers explicitly pass two zero words. The nested interrupt helpers
preserve the post-increment and pre-decrement tests. The original
helpers at 80088CC0 and 80088CE0 remain external. They save and clear
the interrupt enable bit and restore it respectively. No queue capacity
or runtime behavior is inferred from these static matches.

## Verification

The following command checks new and affected units with the project's
normal compilers, linker and authenticated ROM.

```sh
make census
PYTHONPATH=tools python3 - <<'PY'
from native import compile_all, records
from workbench import ROM_ENV, read_rom, goal

rom = read_rom(ROM_ENV)
units = {'sequence_actions', 'audio_80081860', 'audio_trigger',
         'audio_state', 'audio_sequence', 'audio_shutdown'}
units.update('audio_' + addr for addr in (
    '8007DD18 8007DDAC 8007EFA0 8007F08C 8007F19C 80080F4C '
    '80081038 80081148 8007F458 80083C3C 80083C7C').split())
names = {r['name'] for r in records() if r['unit'] in units}
for r, code in compile_all(only=names):
    assert code == goal(rom, 'global', int(r['start'], 16), int(r['end'], 16))
    print(r['name'], len(code))
PY
```
