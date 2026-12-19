# Omega VII · Resident random threshold and geometry

## 80016008–80016080

The census marks one contiguous 120-byte range with no shared words
or open edges, between 80015FD8 and 80016080. It has 69 references
from matched callers. For example 8000789C passes a word and returns the low half of
the returned word. The [actor transitions](../src/actor_transitions.c)
compare it with 0x4000 and 0x8000. The callee uses only the low
halfword of the input. Interpret the word from [80015F28](../src/engine_math.c)
as unsigned before shifting it right seven bits. The multiply-high
sequence implements unsigned remainder by 1000. The true branch
returns 0x8000 for a strict comparison.

The single-function GCC 2.7.2 -O2 -g unit retains the source boundary
before the remainder, giving the assembler's original hazard nop
before multu. The same expression in one statement is a word short.
Run `python3 tools/trial.py "$ROM" random_threshold`.
