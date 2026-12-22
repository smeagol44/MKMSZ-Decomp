# Strike core · the four saved vertices

The [excluded trial](../../../../experiments/omega11/global_8002BADC.c)
still spans a target of 9,520 bytes at global 8002BADC–8002E00C
(exclusive). Keep the stock assembly. The trial now agrees with two
long runs of the three-target branch **one instruction early**. Its
aligned distance fell but its positional mismatch count rose. Neither
measure changes matching coverage.

| Pinned GCC 2.7.2, -O2 | [XIII](../13/omega13-collision.md) at Atlas intake | XIV | Stock |
| --- | ---: | ---: | ---: |
| Length in bytes | 9,512 | 9,516 | 9,520 |
| Different word positions | 1,618 | 1,995 | 0 |
| Workbench aligned edits | 178 | 103 | 0 |
| Ordered JALs | 108 | 108 | 108 |

## What changed

The XIII compiler loop dump identified the translation base at
802C1108 and the candidate addresses for attack vertices 0–7.
In the 1,099-instruction loop, GCC moved 0–6. The individual motion
records for 4–6 reported lives of 69, 65 and 73. Vertex 7, life 44,
stayed local. The stock code computes **all four** from the translation
address using offsets −0x50 through −0x20. An address computed early can
still be materialized many times after a spill.

* Keep the regular geometry for the other three volumes. For the
  three-target attack, retain the last four output pointers from their
  rotation through the normal calls, in s2, s1, s3 and s4 in index order.
  Continue reading the face anchor coordinates from the fixed arrays.
  Explicit expressions relative to row 9 and simple array subscripts
  gave the same linked result. Keep the subscripts.
* Hold the normal destination base in s0 with a tied, initialized
  input. Retaining only the rotation arguments loses the addresses
  needed by later faces. Keeping those four pointers without the hull
  constraint left repeated materialization of 80111F08 and an oversized
  body. The new 1,100-instruction loop still moves 0–3. Pointers 4–7
  no longer appear as that sequence of movable temporaries.
* Place the scratch pointer before the outer target loop. Share the
  early invalid-descriptor and missed-contact exit beside the overlay
  returns using an empty scheduling barrier. Bind the shifted source X
  to v1 in the bounds macro. No instruction text, extracted table or
  post-link edit is part of the solution. These choices explain a
  compiler experiment. They do not establish original source syntax.

The [contact checks](../../../../tools/traces/combat/trace_contact_bounds.py)
compare every linked byte in the following two spans at displacement
−4. Both failed this comparison at intake. They include the saved
vertex calculations, normal calls and much of the paired volume and
contact work. In the intervening eight words GCC moves the s0 address
pair from the stock position at 8002D2B4 to before the first three
normal arguments. Changing the placement of that address pair alone
cannot eliminate the earlier displacement.

| Stock start | Exclusive end | Length | Trial start |
| --- | --- | ---: | --- |
| 8002CE80 | 8002D29C | 1,052 | 8002CE7C |
| 8002D2BC | 8002DC70 | 2,484 | 8002D2B8 |

## Behavioral limits

The intake and revised trials passed the stock comparisons below. They
include 140 player and 260 opponent queries, four constructed non-query
cases, five projectile routes, ten conditional Fire traces and
[all three AI query entries](queries.md). Each trial is private, fits
the interval and has the stock call sequence. The linked calls that
correspond to 8002DC54 and 8002DF84 are now four bytes early. Rechecked
the PC and value of every relative guest store with one free slot and
an empty writable pool, and the first fault with write protection.
The first path still places its final store in a delay slot. The two Y
reload pairs and the prior projection, residue and block controls pass.

These slices do not prove identical outcomes for every target or
callback. Preserve the kind-12 query exception, the inherited XY
contract and the separate effect schedules. An exact future body
would still need review of every guest access, stack lifetime, overlay
callback and declaration. The independent Ice Clone promotion uses
a different contact test.

## Next discriminator

Start at 8002BC28 in the opponent path. Stock loads the player
controller in t1 and gets the first Y from SP+20 before reading
the actor's X. The trial uses v1 and postpones that Y load. Stock
then reloads the source pointer from SP+6C into t3 at 8002BCF8.
The trial reloads the saved body X from SP+84 earlier and reuses t2
for the actor. Compare that pair with 8002CDF8 before changing
either bounds expansion. Inspect the first use of each spilled
value in the allocator dump. Removing the initialized bounds inputs
or clobbering s6 disrupted other loads. The reverse vertex at
8002C490 still uses s6 where stock materializes the address directly.
Require fewer aligned edits, check positional changes separately,
and replay both directions. Never run an oversized body in place.

## Reproduce

Use the project compiler environment at the repository root.
The workbench reports a deliberate difference. The dump is optional
and must stay outside version control.

```sh
python3 tools/workbench.py --rom "$ROM" check global 8002BADC 8002E00C \
    experiments/omega11/global_8002BADC.c --ld experiments/omega11/collision.ld --diff
python3 tools/run_trace.py contact_bounds "$ROM" --compare
python3 tools/run_trace.py strike_queries "$ROM" --compare
python3 tools/run_trace.py fire_freeze "$ROM" --compare
PYTHONPATH=tools python3 - <<'PY'
from pathlib import Path
from tempfile import mkdtemp
import native
native.OUT = Path(mkdtemp(prefix="omega14-"))
src = Path("experiments/omega11/global_8002BADC.c")
dict(native.compile_unit("trial", "-O2", src, unit_flags=["-dL", "-dl", "-dg"]))
print(native.OUT)
PY
```
