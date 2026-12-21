# Paused voice records

The new 580 bytes complete the write and replay path of the
[earlier track scan](omega2-tracks.md). The three contiguous resident
census bodies have distinct direct callers and no shared bytes.

| Entry | End exclusive | Direct call | Operation |
|---|---|---|---|
| 80086074 | 800860A4 | 80080644 | Install the list, clear the count, select the mask |
| 800860B0 | 80086188 | 800809B8 | Match sequence and index, dispatch a saved voice, clear its patch |
| 80086188 | 800862C4 | 80086C54 | Append a selected voice if there is space |

800805EC brackets mode 1 with the installer and 800860A4, which clears
the pointer at 800A81FC. The list itself lives at 800BCAF0. It has two
word fields followed by 32 records of 16 bytes. 80086188 admits kind 1
with bit 0 and kind 0 with bit 1. The independent 32-record check
precedes writes. The two short IDs precede two bytes, two unused bytes
and two 32-bit pointers. Reads in 800860B0 agree with all six fields.
The count starts at zero and advances once per accepted record. The
last record ends just before 800BCCF8. The replay path loads by fixed
address even after the installer pointer has been cleared. It skips
already consumed entries and retains the original record order.
The callback 80087AD8 is reconstructed in [the voice batch](omega2-voice.md).
The static check does not establish how many voices are active in play.

The subsystem breakdown also distinguishes independently written
synthesizer routines in the 80088D00 and 8008FC24 areas as library
candidates. Their signatures and caller layouts suggest shared audio
library code. No particular source release is established. None is
provided by the external SDK, no membership in the SDK manifests
changed and the producer totals are unaffected by that classification.
