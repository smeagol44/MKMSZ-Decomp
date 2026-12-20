# Omega X · Resident audio

Independent C reconstructed from USA Rev 0 resident text. Names describe
behavior. These are library candidates under the same convention as
[the existing synth units](omega2-synth.md). No vendor code, supplied
object or historical C is linked. The canonical Wiki *Function Registry*
identifies the sample-clock owner at 8008910C. *Sounds and Music*
documents the stock sample path and separate donor-sample tests. The
observations here are static evidence from the original game only.

## Source and rate stages

Follow the [existing graph](omega2-synth-filters.md) into the individual
voice. 80090224 installs 80091E90 at +4 and 8009207C at +8. The graph
builder binds the sample input at 8008902C and the voice to the rate
stage at 8008904C. The voice pull helper calls the rate input at
8009167C. The rate pull invokes the sample input at 80091EE0 or 80091FD4.
Both paths pass a local offset initialized to 0x140. The source may
change it. A zero frame count appends nothing.

* Mode 8 selects copy instead of resampling. Mode 7 passes one word of
  float bits in the argument slot (800911D8). Reset 4 clears the
  fractional carry and bypass and restores initial flags. Modes 4 and
  9 pass **zero** to the next stage. Unknown modes retain the argument.
  The meaning of the separate +30 flag remains open. The nine cases at
  800B4078 are linked and verified by the ordinary GCC switch path.
* Preserve the double comparison at 800B4070 against 1.99996, single
  precision replacement, quantization in 1/32768 steps and fractional
  carry before the input call. The command uses the rate reloaded
  afterwards. The empty tied cursor follows the same constraint as the
  output stage at 80092D20. It emits no instructions.
* The sample parameter callback selects 800903B0 for kind zero and
  calls 80092E50 at 80090C84 to copy 32 bytes from loop +0xC into the
  second 32-byte allocation in 80090174. The byte loop copies forward
  in increasing order and returns no consumed value. 800904B8,
  800905D8 and 800906F0 call 80090D3C with three extra stack arguments.
  The middle call adds flag 2 and references that loop state. The first
  allocation supplies the decoder state. Only a positive byte count calls
  the DMA callback installed via 8007D82C. Round the address down by
  the low three bits and extend the transfer to the **next** multiple
  of eight, including a whole eight extra bytes for an aligned end.
  The decode itself is a command for the audio task.

The contracts assume the stock graph, valid wave data, ordinary finite
rates, frame-sized requests and sufficient work and command memory.
No buffer checks or policies for malformed banks are implied.

## Voice ramps

800900E4 installs the voice pull. Its continuation calls 800915F0 at
800911FC, 800913F4, 80091454 and 800914C8. This is evidence for the
callee even though the caller spans two census entries. 8008904C binds
the input before registration at 8008905C. The diagnostic on a null
input at 80091660 does not recover from an invalid graph.

* Mode 9 enables the mixer at +48. Mode 4 disables and arms a reset.
  An active nonempty request advances the source by two bytes per
  sample. The four destination offsets use the same displacement from
  0x440, 0x580, 0x6C0 and 0x800. A reset emits five additional packets
  and selects 0x0309 in place of 0x0308.
* 80091108 clears elapsed time and copies the attack length from the
  [start update](omega2-synth-updates.md) into +34. 80091128 copies
  pan to +18. Complementary indices select gains from the 128
  halfwords at 800A91A0 (32767 through 0). As with the original graph,
  indices are assumed in range. The table declaration must allow aliasing
  for the old compiler to schedule the stores correctly.
* Once elapsed reaches the length, 80091218–80091280 installs target
  levels directly. Otherwise 80091298 and 800912C4 pass each current
  level, elapsed samples, signed whole and unsigned fractional part of
  the corresponding ramp to 80091C74. Its two callers and the paired
  0x09 command words agree on the split. The bounded exponentiation
  uses single precision, drops subgroups of fewer than eight samples
  and preserves the signed shift. A/B records the order of the two
  paths without assigning a speaker or a meaning to control byte 15.

## Wave selection and pulls

The graph passes mode 1 directly to 80090B90 at 8008900C. This mode
does nothing. 800901A8 installs the same parameter handler and the
default ADPCM pull. A start at 800910E8 passes the update's wave via
mode 5 through the voice and rate handlers. The sample parameter
callback conforms to the existing integer-returning type but has no
defined result. The direct setup discards it and the only forwarding
call at 80092124 overwrites v0 with zero. Keep those calls in effect-only
contexts. Mode 4 rewinds the current wave and restores its repeat count.

The [bank initializer](omega2-voice.md) resolves wave +0xC and +0x10.
On kind zero the callback installs 800903B0, truncates the shared
length to a multiple of nine bytes and reads the two predictor header
words. The pull emits a book load from eight bytes past this header.
Each nine-byte block provides sixteen samples. Keep the distinction
between a zero block offset on initial entry, which skips 32 bytes,
and the wrapped path, which restores loop history and starts from
the block following the loop point. Missing data yields an explicit
clear. Even an entirely silent tail advances the encoded address.

Kind one installs 800907F4 at 80090CA0. It uses two bytes per sample,
no book and no decoder. On wrapping, both the DMA source and the
destination can need alignment. The additional copy runs if either
displacement is nonzero. Keep the address update in each arm of the
tail branch. It is independent of the sample position update.

Both pulls enter loop handling only on a strict overrun with repeats
remaining. The inner loop tests the residual span, with no added
termination at a finite counter reaching zero. Positive loop length
is a caller requirement. The stock bank has 598 kind-zero waves and
60 loop references, all infinite and with spans from 1,512 to 44,156
samples. Kind one is statically selectable but absent from this bank.
The following extends the checks in the bank report, with `rom` read
by `layout.read_rom`.

```python
spans = []
for i in range(598):
    p = 0x94C138 + 24 * i
    assert rom[p + 8] == 0
    assert struct.unpack_from(">ii", rom, 0x950490 + 264 * i) == (2, 8)
    length, = struct.unpack_from(">I", rom, p + 4)
    loop, = struct.unpack_from(">i", rom, p + 16)
    if loop != -1:
        assert 0 <= loop < 60
        start, end, count = struct.unpack_from(">III", rom, 0x94F950 + 48 * loop)
        assert start < end <= length // 9 * 16 and count == 0xFFFFFFFF
        spans.append(end - start)
assert (len(spans), min(spans), max(spans)) == (60, 1512, 44156)
```
