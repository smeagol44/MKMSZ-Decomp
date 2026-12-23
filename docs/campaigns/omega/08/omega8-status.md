# Five WESS status queries

The contiguous [status unit](../../../../src/n64/resident/audio/wess/wess_activity_strings.c) adds five exact
functions and 1,728 global bytes. These are **layout-supported matches**.
Trilogy does not supply these bodies. Its WESSLIB objects (including
WESSLIBD) place the queued command writer only 56 bytes after `data_close`,
leaving room for that close and the copy helper alone. A search for nearby
ASCII 0/1 constants in the authenticated PS1 executable found no comparable
cluster. That screen cannot exclude different code generation.

## Independent boundary evidence

Extend the three address shifts investigated in [review #22](https://github.com/smeagol44/MKMSZ-Decomp/pull/22)
using the **address annotations** of DOOM64-RE at
`205d765a8e1fa129899cc8be9558358f3a8c6c76`. This third-party reconstruction
is weaker evidence than a historical object or symbols. No Doom ROM was
compared. The C, types and behavioral checks here derive from MKMSZ.

* Code +0x4E8E0 maps [the preceding close and five starts](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.c#L242-L465)
  from 800355F8 through 80035B24. The [next two entries](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/funqueue.c#L58-L70)
  at 80035CC0 and 80035CF0 map to the already matched copy at 800845A0
  and queue writer at 800845D0. All five intervening lengths agree.
* Initialized data +0x4A6B0 maps [8005D964, 8005D968 and 8005D95C](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.c#L22-L35)
  to the three count loads below. This predicts addresses, not defaults.
* BSS +0x6380 maps the four annotated buffers to the four returned
  pointers below. The fourth ends at 800BA7A0. The [queue annotations](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/funqueue.c#L33-L56)
  independently predict both `audio_commands` (8005D9A0 → 800A8050) and
  `audio_payload` (800B4420 → 800BA7A0). The new linker names claim no
  BSS bytes as matching code.

| Annotated start | MKMSZ range, end excluded | Count | Annotated buffer → MKMSZ | Stock read |
|---|---|---|---|---|
| 80035600 | 80083EE0–80084080 | 800A8014 | 800B4220 → 800BA5A0 | Slot stride 24, bit 7 |
| 800357A0 | 80084080–8008421C | 800A8018 | 800B42A0 → 800BA620 | Track stride 80, bit 7 |
| 8003593C | 8008421C–80084268 | — | — | Track stride 80, byte +13 |
| 80035988 | 80084268–80084404 | 800A800C | 800B4320 → 800BA6A0 | Voice stride 20, bit 7 |
| 80035B24 | 80084404–800845A0 | 800A800C | 800B43A0 → 800BA720 | Voice stride 20, bit 6 |

The pre-promotion census at `00d9549` classified each as `after_return`.
Each has a separate frame, a call to 8007DD54 and its own return. In
`build/entries.tsv` each range has zero shared bytes and zero open edges.
In `build/flow.tsv` no external direct edge targets any entry or interior.
The combined evidence supports the splits without establishing live calls.
In particular the final query tests the existing `releasing` bit. No
additional meaning is inferred from the other game's label.

## Reproduce

```sh
python tools/census.py "$ROM"
python tools/trial.py "$ROM" audio_status_tables audio_state segment_wp_800012ec
python tools/run_trace.py audio_status "$ROM"
```

IDO reproduces the remainder loop and four-way unroll from simple indexed
scans. Comparing the count as unsigned with 128 before choosing 127 matters
for branch direction. The probe executes the stock state getter and checks
88 table cases including all four remainders, 127, 128, 129 and 0xFFFFFFFF.
Each buffer holds at most 127 digits and a NUL. A null state leaves previous
contents intact. Comparing all four buffers and adjacent guards avoids a
Unicorn 2.1.4 exception observed with memory hooks on delay-slot stores.
Eight level checks cover the unsigned byte result and the absent-state
result of -1. Non-null cases supply adequate backing arrays and valid
indices. The stock level query does no bounds check.
