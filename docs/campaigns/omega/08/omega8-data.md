# WESS data hooks and optional decoder

Five global IDO -O2 matches add 132 bytes. The independent procedure
records resolve four of the [#22 boundary questions](https://github.com/smeagol44/MKMSZ-Decomp/pull/22).
The [edit setter](omega8-edit-space.md) covers the fifth.
The comparison PR is unchanged.

| MKMSZ start | End | Trilogy ELF | Bytes | Stock check |
|---|---|---|---:|---|
| 80083BB4 | 80083BFC | 8008E564 | 72 | Forward five arguments, return -1 without a decoder |
| 80083EA4 | 80083EB0 | 8008E854 | 12 | Spill one word and return 1 |
| 80083EB0 | 80083EC0 | 8008E860 | 16 | Spill one word and return 800BA588 |
| 80083EC0 | 80083ED8 | 8008E870 | 24 | Spill four words and return 0 |
| 80083ED8 | 80083EE0 | 8008E888 | 8 | Spill one word, no defined result |

Trilogy WESSLIB.O's wessarc.c records place **27 consecutive functions**
in 880 bytes at 8008E520. The MKMSZ run starts at 80083B70 and ends at
80083EE0. The full run agrees after normalization of the relocation
fields, including the 12-, 16-, 24- and 8-byte tail. The outer
neighbors differ. Do not extend the offset to the following code.
The single return-one stub has two matches and the last stub has
24. Neither is independently identifiable from its own code.
The intervening address return and four-spill stub have one each.
The returned address is exactly the one predicted in #22, after
the live module cursor and before the two callbacks. Leave its size
open. No static edge into the four stubs or interior entry was found.
Argument registers are recorded as words without guessing unused types.

MKMSZ calls the decoder at 8007E628, 800882A8 and 8008871C. The existing
[bank](../../../../src/n64/resident/audio/8007e/audio_8007E31C.c) and [event](../../../../src/n64/resident/audio/80088/audio_800880EC.c)
loaders agree on the first byte, file, offset, destination and byte
count. 80083BA8 installs a word in 800BA594. The indirect call at
80083BD8 has a matching five-argument ABI, copying the stack argument
from incoming sp+10 to outgoing sp+10 in the delay slot. The contiguous
Trilogy pair and WESSAPI.H independently support this interpretation.
The returning call, the negative default and both conditional exits
are part of the wrapper. No stock target or actual compressed stream
is inferred. The [checked inputs](../02/omega2-audio-boot.md) use encoding zero.

```sh
python3 tools/run_trace.py wess_decode "$ROM"
python3 tools/trial.py "$ROM" audio_80083BB4 audio_80083BA8 audio_8007E31C \
    audio_800880EC audio_800885C4 audio_data_hooks
```

The eight stub cases watch stack spills. Twelve decoder cases use
the real setter, including removal, and intercept a synthetic callback
to check all five arguments and response propagation. They test the
wrapper only. The nine emitted functions match, including all three
pre-existing callers and the setter.
