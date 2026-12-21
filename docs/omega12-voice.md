# Omega XII · Audio output and voice ownership

## The carry advances even if the FIFO is full

[The canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Function-Registry.md)
identifies 8008A500 and the ignored return. The descriptive name
`ai_pcm_enqueue` follows the [Ghidra metadata](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv).
[The task builder](../src/audio_8007D4A8.c) passes the previous frame's
sample pointer and its byte length at 8007D4E8. 8008A500–8008A598 is a
single 152-byte extent with zero shared bytes. It ends with a return
and stack restore, followed by eight padding bytes.

[The enqueue routine](../src/io_8008A500.c) reads the old byte at
800A8220. If set, it subtracts 8192 from the address to translate.
Independently, an **unadjusted** end address congruent to 8192 modulo
16384 sets the next byte. Every other end clears it. At 8008A550 the
new byte is already visible. If 80092E90 sees AI status bit 31 set, the
result is −1 and the change survives. Otherwise 8008FAC0 translates
the adjusted address and stores go to AI address then length. The
result is zero. No retry or queue correction was added.

The [resident I/O probe](../tools/trace_resident_io.py) exercises eight
synthetic transfers. They include consecutive boundary ends, both sides
of the boundary and both FIFO states. It checks the new byte at the
busy helper and the order of status read, address translation and device
writes. This runs stock code against RAM registers. It does not test
audio playback, device timing or the cause of an audible artifact.

This independently reconstructed library candidate uses the existing
GCC assembler swap profile. Neither SDK helper contributes any bytes.
The probe rejects overlap with every SDK catalog.

```sh
python3 tools/trial.py "$ROM" audio_8007D4A8 io_8008A500
python3 tools/trace_resident_io.py "$ROM"
```
