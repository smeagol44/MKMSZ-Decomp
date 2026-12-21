# Omega VII · Resident random threshold and geometry

## 80016008–80016080

The census marks one contiguous 120-byte range with no shared words
or open edges, between 80015FD8 and 80016080. It has 69 references
from matched callers. For example 8000789C passes a word and returns the low half of
the returned word. The [actor transitions](../../../../src/n64/resident/actors/actor_transitions.c)
compare it with 0x4000 and 0x8000. The callee uses only the low
halfword of the input. Interpret the word from [80015F28](../../../../src/n64/resident/math/engine_math.c)
as unsigned before shifting it right seven bits. The multiply-high
sequence implements unsigned remainder by 1000. The true branch
returns 0x8000 for a strict comparison.

The single-function GCC 2.7.2 -O2 -g unit retains the source boundary
before the remainder, giving the assembler's original hazard nop
before multu. The same expression in one statement is a word short.
Run `python3 tools/trial.py "$ROM" random_threshold`.

## 8002732C–80027878

This is the 1,356-byte gap between the matched [path attachment and
advancement routines](../../../../src/n64/resident/world/stage_path.c). Attachment calls it at
800272AC with the existing Path, Actor, controller and index convention
in [stage_path.h](../../../../src/n64/include/stage_path.h). Only a0 and a1 are read. The
callee saves the actor at sp+84, writes its E0/E4 words and returns
one in v0. The return delay slot ends immediately before 80027878.
There are no shared words or unresolved edges.

Follow the [existing spline analysis](../02/omega2-combat.md). The low 16
bits of each endpoint supply the fraction, reduced to 13 bits. Stock
computes all three coordinates but compares only X and Z. Keep both
calls to 80071498, which converts an unsigned word to float before
taking a square root and truncating. Comparing the squared distances
directly could break ties differently. The branch at 8002780C chooses
which endpoint to replace, including advancing low on a tie. The
post-decrement from 16 gives 17 rounds and the result is always high.

The PS1 80037148 lead in the [large-function backlog](../../../../ps1/task3/large-backlog.tsv)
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

## Book dispatcher 80023A98 and single-image panel 800228B8

The [mode selector](../../../../src/n64/resident/unclassified/8000/segment_wp_8000e000.c) passes a signed
halfword at 8000E038 and ignores the return. At 80023A98 the scaled
index selects a pointer at 8009E94C. The null exit shares the restore
sequence ending at 800240F0 exclusive. The switch at 80023D10 has
11 ordered targets in 800AD420. The -11 arm at 80023E10 passes the
book, entry array and page index in a0–a2 and ignores the result.
800228B8 follows 800223C0 and returns at 80022C50 with one delay slot
before 80022C58. Neither region shares words or has open edges.

The 12-byte cache entry has a signed file halfword at +4 and a palette
word at +8. The cleanup reads its low half at +10 on big-endian N64.
Keep the repeated arena rewinds even when files are shared. A signed
short for the local reuse flag reproduces the move at 80023C14. The
header shares the existing panel layouts, line traversal and typed
image lookup. 80020384 still takes full caller words as in the old
panels. The callee narrows x/y into the sprite and loads the low half
of the fifth argument and low byte of the sixth. In particular the
caller passes -1, not the zero-extended 255 a narrow prototype would
produce. This is a target ABI view, incompatible with a portable
single-program C interpretation of those separate declarations.

GCC 2.7.2 -O2, no debug profile. The panel's draw mode uses v1 as
recorded in the [constraint ledger](../../../register-constraints.md). The
dispatcher's 1,624 bytes plus the panel's 928 add 2,552. No bytes
from the switch vector or the two held panels are included. Recheck
both complete units with
`python3 tools/trial.py "$ROM" panel_book scroll_panels`.

### Why texture acquisition succeeds here

- All 13 direct calls to 8000E000 use modes within 0 through 0x1A.
  Mode 2 is routed elsewhere. Of these 27 table positions, only 6–13
  and 18 decimal are populated. The sole -11 is book 11, page index 1.
- Before entering the loop the dispatcher resets textures and palette
  handles via 8001C98C and removes all other controllers via 80028488
  with both arguments zero. The subsequent graphics setup and audio
  calls do not spawn competing texture users. Stock package 5E leaves
  256 empty dynamic texture slots, all 256 dynamic palette handles
  inactive and 346,768 bytes between 803AB570 and 80400000.
- [Palette uploads](../../../../src/n64/resident/render/resources.c) reserve up to 512 bytes per
  handle only on its first buffer assignment. Even charging all 256
  leaves 215,696 bytes. Only 18 distinct dynamic palette sources at
  most were requested in one book. Repeated text draws use the same
  line pointers. Current pages use at most three simultaneous textures
  and 72,192 bytes including width rounding. The two new callers need
  192 × 120 or 256 × 120 respectively, each alone.
- Allocations happen before the draw loops, releases after either
  exit. Each page restores the full texture stack before the common
  increment at 80024008, including when going back. Thus neither
  waiting longer nor repeatedly revisiting a page stacks allocations.
  This argument assumes the stock scripts, normal file loads and
  exclusive presentation phase. No guard was added. Other callers
  and the holds on 80023180 and 8002365C remain unchanged.

Run `python3 tools/run_trace.py panel_resources "$ROM"`. The probe starts
with occupied dynamic storage and follows the original dispatcher,
switch, panel bodies, file arena and resource routines through the
last page. Across forward and single-rewind-per-ordinary-page runs
it observed 502 page visits and 546 successful texture acquisitions.
It checks all 11 special cases, the bounds and the empty stack at
every page exit. Null entries run to return. The experiment models
DMA and decoding from the verified ROM, replaces text rendering with
its palette request, supplies button changes at waits and stubs
rendering, queue traffic, setup and audio dependencies. It does not
execute the post-book reload or establish hardware timing or safety
for arbitrary allocator states.
