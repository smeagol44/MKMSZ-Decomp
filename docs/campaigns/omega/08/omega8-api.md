# Resident sequence controls and marker records

> Status: 80084C44 is exact C since [Omega XVII](../17/omega17-audio.md#the-marker-callback). Its producer and target are still unknown.

These 17 resident IDO -O2 matches add 2,396 bytes. They resolve
[prior weak entries](../02/omega2-parameters.md) including the shutdown
chain from 8007D9B0. No active MKMSZ caller is inferred for an orphan.

## Boundary and operation checks

The N64 Trilogy archive (SHA-256
`112fa1859bf540c43f0bb1048ca861aae4d4f2dd4ab01cf202207d3ebda1b393`)
has an independently linked ELF and GAMECODE/WESSLIB.O. Its ECOFF
procedure start/end records distinguish functions, padding and internal
labels. The addresses in the second column are in that ELF, **not**
the Rev 2 retail ROM. Compare complete procedure words with only
the relocation fields masked, then resolve aliases by data, caller
and neighbor evidence. MKMSZ source derives from stock instructions,
existing project declarations and compiler feedback. See the
[sequence state](../../../../src/n64/include/sequence.h) and [parameter](../../../../src/n64/include/track_params.h)
views. All starts below are hexadecimal.

| MKMSZ | Trilogy | Bytes | Additional evidence in MKMSZ |
|---|---|---:|---|
| 8007D9B0 | 800886C0 | 44 | Calls 8007DEE8 with 1 then 80088D2C with the same 800BA3F4 storage installed by 8007CEE0. Exclude alignment at 8007D9DC. |
| 8007DEE8 | 80088BF8 | 124 | Direct call at 8007D9B8. Checks both state and flag, unloads through 8007DFD4, retains bitwise OR after shutdown. |
| 8007DF64, 8007DF74 | 80088C74, 80088C84 | 16 each | Between shutdown and release in both builds. Read the start pointer and final cursor written by 8007E31C at 800A7F94 and 800A7F98. Each isolated shape has eleven hits. |
| 8007F1C0, 8008116C | 80089ED0, 8008BE50 | 36 each | Forward the second word with flag one. Matched neighbors 8007F19C and 80081148 call the same distinct destinations with flag zero. 8007F08C compares a signed ID and 80081038 compares the full handle. |
| 8007F7D0, 8007F8D0 | 8008A4E0, 8008A5E0 | 256, 304 | Unique after 23 and 31 relocated instructions. Both call 8007DD88 and the same pair of critical-section functions. |
| 8007FF04 | 8008ABFC | 16 | Zero-extended byte, followed by the existing writer of 800A81F4. The writer's signed argument is unchanged. The shared byte now agrees with the reader at 800871DC. |
| 800818B8 | 8008C248 | 112 | One-based slot lookup through 80081760. Return 0 for unavailable or unknown states, 1 and 2 for status 0 and 1. |
| 80081928 | 8008C2B8 | 312 | Clear track bit 5 before each dispatch and clear slot bit 6 after iteration. |
| 80081B78, 80081C24 | 8008C508, 8008C5B4 | 32 each | Pass null in a1 to 80081A60 and a2 to 80081B98 respectively. Each follows its own callee. |
| 80081C44, 80081D34 | 8008C5D4, 8008C6C4 | 240 each | Identical masked loops. 80081CE4 calls getter 80082DE8 and 80081DD4 calls setter 80082B7C. The latter remains in assembly. |
| 80081E24 | 8008C7B4 | 276 | Dispatch through the same driver +14 as 80081928 without clearing the flags. |
| 80081F38 | 8008C8C8 | 304 | Store the signed halfword on every live track. Reuse the first nonzero rate conversion, even across differing factors. |

The stock table at 800A7FD0 and [driver analysis](../02/omega2-tracks.md)
resolve both returning indirect calls. The handle loops use the full
index bound, skip FF and stop on the decremented live count. They assume
valid indices, drivers and backing storage as in 80081A60. No change to
the [two shift holds](../02/omega2-parameters.md#selector-shifts-retained-in-assembly).

At 800818D8 IDO emits a second load of a0 from sp+20. It duplicates
the delay slot at 800818CC. The branch at 800818C8 takes the nonzero
case to 800818DC. The zero case jumps to 80081918. The [census](../../../../tools/census.py)
requires that exact load, both branches and exclusive neighbors as for
the [earlier loaders](../02/omega2-audio-boot.md). This is four bytes of
compiled text outside reachable flow, with no change in denominator.

## Registration does not activate a record

The eight-byte stride and table base agree with allocation at 8007E31C.
The low byte of 800A8024 limits scanning. Byte 9 of the state supplies
the count. The count increments even though the selected record's first
byte stays zero. Two registrations can overwrite the same record.
Deletion requires an already active record with a matching key and
stops at the first match or the active-count limit. The IDO private
fields occupy 800BA550/51/54 and 800BA558/59/5C. The similar displacement
at 80001288 uses a different high half (800A). No BSS earns credit.

The Windows final CODE/WESSAPI.C source independently exhibits the
missing activation write. Trilogy's WESSAPI.H describes a byte and
a short at notification. This supports the interpretation of the fields
in [the #122 trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122).
Neither proves an active producer or callable target on MKMSZ. Keep
80084C44 in assembly. The target is opaque to both recovered functions.
Boot mask 16B at 800012EC does not select the callback count setting
at mask 800. The stock count starts at zero.

## Replay

```sh
python3 tools/run_trace.py wess_api "$ROM"
python3 tools/trial.py "$ROM" audio_value audio_800871DC audio_8007E31C \
  audio_8007D9B0 audio_8007DEE8 audio_8007DF64 audio_8007DF74 audio_8007F1C0 \
  audio_8007F7D0 audio_8007F8D0 audio_8007FF04 audio_8008116C audio_800818B8 \
  audio_80081928 audio_80081B78 audio_80081C24 audio_80081C44 audio_80081D34 \
  audio_80081E24 audio_80081F38
```

The 257 synthetic marker cases include a repeat-registration sequence,
guards, high keys and capacity truncation. The 54 handle cases cover
invalid and valid slots, holes, zero steps and signed rates. They run
stock code, including the conversion helpers, with only interrupt
save/restore stubbed. No concurrent playback or sound output is tested.
