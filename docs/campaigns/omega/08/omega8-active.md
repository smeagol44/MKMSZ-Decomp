# Four queries over active sequence slots

The [four matching IDO functions](../../../../src/n64/resident/audio/wess/wess_active_queries.c) cover
840 global bytes. Their strongest local evidence is a pair of 184-byte
scans and a pair of 236-byte scans. Comparing each pair as stock N64
words yields exactly two differences.

| Count entry | Distinct list entry | Slot key | Differing instructions within each pair |
|---|---|---|---|
| 80081410 | 800814C8 | Signed halfword at +2 | Count gate at +8 and load at +74 hex |
| 800815B4 | 8008166C | Full word at +8 | List loads at +74 and +A4 hex |

The first count calls 8007DDAC to validate the requested ID and the
entry at +12 of its table record. The other three query 8007DD88.
After that gate, all four enter and leave interrupt exclusion, walk
24-byte slots with bit 7 set and stop at either the slot limit or the
active count. Lists retain the first occurrence of each key. No capacity
argument is checked. The backing state must be valid and the output must
have space for every distinct key. The frame reservations place the
result at sp+18 in a 0x28 frame or sp+24 in a 0x38 frame (hex).

## Corroboration and gaps

The Trilogy WESS object and linked image support **the neighbors only**.
The 512-byte procedure at 8008BEE8 corresponds to 80081204, and the
96-byte procedure at 8008C0F0 corresponds to 80081760. Just eight bytes
separate those bodies in Trilogy. No corresponding quartet was found in
the other archived WESSLIB objects.

Use the address annotations of the third-party DOOM64-RE reconstruction,
commit `205d765a8e1fa129899cc8be9558358f3a8c6c76`, as weaker evidence
independent of stock code generation. No Doom ROM or implementation
was used for matching. The [status query shifts](omega8-status.md) give
the following predictions.

* +0x4E8E0 from [80032924 and the next four annotations](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessapit.c#L351-L585)
  predicts 80081204, **80081404**, 800814C8, 800815B4 and 8008166C.
  The [following annotation](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wesshand.c#L37)
  at 80032E80 predicts 80081760.
* +0x6380 from [800B41CC](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessapit.c#L13)
  and +0x4A6B0 from [8005D964](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.c#L29)
  predict the state pointer at 800BA54C and the slot limit at 800A8014.
  Each scan reads both.

There is a **12-byte discrepancy** in the first predicted entry.
The preceding matched body ends after the return delay slot at 80081400.
Three zero words at 80081404–8008140F lead to the next 16-byte boundary.
Only 80081410 begins the same stack frame as the 184-byte sibling and
puts both differing words at their expected offsets. The last query
returns through 80081754, followed by two zero words before 80081760.
Both gaps are consistent with alignment. Their origin is uncertain and
none of the 20 bytes is claimed.

The pre-promotion [frontier](../../../../config/frontier_task5.tsv#L1795-L1800)
marks the four entries as `after_return`. The census at `00d9549` shows
independent frames and returns, zero shared bytes, zero open edges and
no outside direct transfers into the bodies or gaps. The exact starts
also have no literal big-endian word occurrences in the ROM. These are
layout-supported matches with unknown live use.

## Reproduce

```sh
python tools/census.py "$ROM"
python tools/trial.py "$ROM" audio_active_queries audio_80081204 audio_80081760
python tools/run_trace.py active_queries "$ROM"
```

The stock probe checks the pair differences, both gaps and 31 cases
including signed halfwords, full-width keys, duplicates, disabled or
missing entries and exhaustion of each count separately. Setting a
synthetic prior nesting depth of one lets the real exclusion functions
run without hardware changes. The probe verifies restoration of depth
and both output guards.
