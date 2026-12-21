# Omega · Vector, matrix and projection helpers

Eight new resident matches add **1,764 bytes** on N64 USA Rev. 0. The two
intervening functions 80070B30 and 80070ECC already matched. The full
80070828–80071088 interval now compiles from C. Each new interval below is
contiguous, with no shared bytes, open edges or external transfers into its
interior in the baseline `b2a03e3` census. Addresses and bounds are hexadecimal.
The evidence is static and compiler-based.

| Entry | Exclusive end | Bytes | Direct call example | Direct sites |
|---|---|---:|---|---:|
| 80070828 | 80070934 | 268 | 80034F68 | 3 |
| 80070934 | 80070A28 | 244 | 800137BC | 9 |
| 80070A28 | 80070B30 | 264 | 80070B40 | 11 |
| 80070BA8 | 80070BC8 | 32 | 800114CC | 5 |
| 80070BC8 | 80070C44 | 124 | 80018880 | 1 |
| 80070C44 | 80070D88 | 324 | 80013718 | 13 |
| 80070D88 | 80070ECC | 324 | 800114DC | 14 |
| 80070FD0 | 80071088 | 184 | 800184C8 | 6 |

## Evidence and compiler details

* **Normalize.** Both routines convert three signed words to float, calculate
  a length with the same sqrtf fallback as 80071498 and normalize to 4096.
  They return zero even for a zero vector and leave the output untouched in
  that case. This matters to 80034F80, which uses a stack output without an
  initial write. No zero fill or guard was added to the caller. 80070828
  stores halfwords and 80070934 stores words. The Task 14 PS1 VectorNormal
  lead agrees with the observed N64 operation. The existing per-unit GCC
  `-g` profile reproduces the gaps before multiplies when the component
  loads, length calculation and output assignments have separate lines.
* **Multiply.** 80070A28 converts the right matrix to a local float array and
  snapshots each left row before computing any result in that row. Without
  those three row locals GCC reloads the left inputs in the inner loop.
  The single-precision dot products truncate to integers **before** the
  arithmetic shift by 12. Only the nine coefficients are read or written.
  Translation at +0x14 through +0x1C is handled separately by 80070BA8.
  The setup calls at 800114CC and 800114DC show that the latter translation
  must survive the rotation. Existing 800710F0 converts the coefficients
  back into floats scaled by 1/4096.
* **Compose.** 80070BC8 builds a Z rotation and uses the existing in-place
  multiplication wrapper. 80070C44 composes X then Y then Z. 80070D88
  composes Y then X then Z. The pair uses short sine and cosine locals.
  Word temporaries removed a move in both functions and changed which
  register held the negated sine. Each temporary transform has nine
  initialized coefficients. No multiplication or copy here consumes the
  three unused translation fields.
* **Projection.** All six direct calls to 80070FD0 set the fourth argument,
  including Water 802EF58C, where the flag is read back immediately. 80070FD0
  ignores its third input and passes its fourth input to 80070ECC in a2
  at 80070FEC. 80070ECC itself ignores a2. A linear backward check of the
  51 direct sites showed an a2 setup near each call, including 8002BF6C
  for 8002C044 and 8002C384 for 8002C45C. The unused word's pointer type
  follows the stack addresses in 80018140 and 800308D4. 80070FD0 clamps
  nonpositive Z to 1, then packs X in the low halfword and Y in the high
  halfword, with respective offsets of 160 and 120. Separate integer locals
  before packing restored both float and integer register assignments.
  These are target arithmetic reconstructions. Numerical behavior outside
  the range of the target float-to-integer conversions is untested.

## Reproduce

Use the normal project toolchain and a local clean ROM. The first two rows
use the debug profile, the remaining six use the default profile.

```sh
make census
for pair in 80070828-80070934 80070934-80070A28
do
    a=${pair%-*}
    python3 tools/workbench.py check global "$a" "${pair#*-}" "src/segment_wp_$a.c" --debug --dir "build/omega/$a"
done
for pair in 80070A28-80070B30 80070BA8-80070BC8 80070BC8-80070C44 80070C44-80070D88 80070D88-80070ECC 80070FD0-80071088
do
    a=${pair%-*}
    python3 tools/workbench.py check global "$a" "${pair#*-}" src/n64/resident/math/matrix_ops.c --dir "build/omega/$a"
done
```

Clean workbench and manifest-driven relocation both matched all eight. The
seven existing functions in the units touched for shared prototypes
(80011070, 80011780, 80014308, 80034E70, 80034F80, 80070B30 and 80070ECC)
also rebuilt with their original SHA-256 digests.
