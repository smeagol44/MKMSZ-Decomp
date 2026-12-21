# Omega · Vector length iteration

Global 80037944–80037A24 adds 224 bytes, one closed and unshared range
in b2a03e3. The only direct call at 80037890 in maintained 80037848
passes the nonzero sum of two squared vector components in a0 and
uses the returned word as its length. No external branch enters the
interior.

The stock routine starts with estimate 1. It first subtracts the input
from one as a 32-bit word, then sign-extends that error. Subsequent
errors use a 64-bit product and subtraction. Each of the sixteen steps
subtracts the signed quotient of error and twice the estimate. The
routine has no early convergence test. The explicit 800980A0 call
retains the two o32 long-long argument pairs and the v0/v1 return.
At 800980A4–FC the helper tests both signs and takes the magnitudes.
It dispatches by the high divisor word and negates the result for
opposite signs at 8009812C–44. The helper remains in assembly.

Keeping the error live across the back edge reproduces the first
narrow subtraction and the later wide ones. The ordinary GCC 2.7.2
build was one word short. With the established debug-unit setting,
the statement boundary retains the original hazard nop before multu.

```sh
make census
python3 tools/workbench.py check global 80037944 80037A24 src/n64/resident/math/vector_root.c --debug --dir build/check-37944
python3 tools/trial.py "$ROM" vector_root
```
