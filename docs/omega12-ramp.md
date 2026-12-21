# Synthesizer ramp at 800919F4

The two direct calls at 8009175C and 800917C8 in
[the voice mixer](../src/audio_800915F0.c) pass current and target
levels as doubles in f12 and f14, then the sample count and a pointer
to the low halfword on the stack. Both sites consume the returned
high halfword. [The command producer](omega10-audio.md#voice-ramps)
packs these into 16.16 coefficients. The complete 0x48 frame and
return with delay slot precede the existing 80091C74 level evaluator.
This is independently reconstructed game-resident library code.

[The C](../src/audio_800919F4.c) deliberately forms a reciprocal
before testing the duration. The DIV.D at 80091A18 is in the branch
delay slot. In the non-trapping target floating-point environment the
zero-duration cases ignore its result and return either 7FFFFFFF
or zero, depending on whether the ramp rises or stays level, or falls.
Moving the division inside the nonzero path loses that operation.
Keep this dependency when considering other compilers or targets.

The two producers at 80089830 and 800899C0 obtain aligned sample counts
from 800893DC. The contract is for ordinary nonnegative voice durations
and signed halfword levels. Clamp the target to at least one, use one
for a nonpositive start, then normalize their positive ratio as
[in the adjacent leaf](omega10-audio.md#normalization-leaf).
The mantissa times 16 truncates to 8 through 15. The local copy of
the eight doubles at 800B3FE0 approximates the base-two log at each
bin midpoint. Power the linearized step by floor(2³⁰ / duration),
then square three more times for the eight-sample update. Keep the
float conversion of the whole part and the 65535 multiplier. The short
stores narrow integer results. Negative durations, arbitrary floating
inputs or a trapping divide environment are outside this contract.

Use the same paired assembler profile as the mixer. Passing the ratio
directly to the inlined normalization avoids a register copy. Sharing
the routine through a helper taking three more parameters changes
allocation in at least one body. The standalone leaf is unchanged.

```sh
python3 tools/trial.py "$ROM" audio_800915F0 audio_800918F0 audio_800919F4
python3 tools/trace_synth_pull.py "$ROM"
```

The stock probe exercises both zero-duration directions and equality,
all eight bins and both clamped extremes at three durations. It checks
the halfword output boundary and compares the positive-duration result
with independent exponentiation using the ROM coefficients, allowing
less than two fractional units of rounding error. It does not measure
the audible result.
