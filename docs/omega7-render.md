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

## 8002732C–80027878

This is the 1,356-byte gap between the matched [path attachment and
advancement routines](../src/stage_path.c). Attachment calls it at
800272AC with the existing Path, Actor, controller and index convention
in [stage_path.h](../src/stage_path.h). Only a0 and a1 are read. The
callee saves the actor at sp+84, writes its E0/E4 words and returns
one in v0. The return delay slot ends immediately before 80027878.
There are no shared words or unresolved edges.

Follow the [existing spline analysis](omega2-combat.md). The low 16
bits of each endpoint supply the fraction, reduced to 13 bits. Stock
computes all three coordinates but compares only X and Z. Keep both
calls to 80071498, which converts an unsigned word to float before
taking a square root and truncating. Comparing the squared distances
directly could break ties differently. The branch at 8002780C chooses
which endpoint to replace, including advancing low on a tie. The
post-decrement from 16 gives 17 rounds and the result is always high.

The PS1 80037148 lead in the [large-function backlog](../ps1/task3/large-backlog.tsv)
also shows the count at +4, the same initial interval, the four
powers, shift and four-point sampling pattern. This is structural
corroboration only. The signature, storage and extent here come from
N64. As in 80026D40, assume a valid loaded path with sufficient control
points and representable world coordinates. The implementation depends
on the target's arithmetic right shifts and signed conversion of words.
Unsigned intermediates keep the distance arithmetic modulo 2^32.

Run `python3 tools/trial.py "$ROM" stage_search`. GCC 2.7.2 -O2 -g
needs separate fraction extraction and shift statements. Using the
same segment index as 80027878 and passing index minus one to POSITION
keeps the subtraction and shift ahead of both matrix calls. Folding
the offset into the index yielded 20 instruction edits at the same
length. No new fixed-register constraints.
