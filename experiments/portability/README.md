# Delta IV portability fixtures

Synthetic only. No game code, game data or ROM. Nothing here is included by
`src/` or linked into any N64 build. See [Delta IV](../../docs/campaigns/delta/delta4.md).

* [target_model.h](target_model.h): an explicit model of target storage. A
  32-bit target address is a number, never a host pointer. Reads assemble
  big-endian bytes, and accesses outside the modeled segment are counted
  and reported instead of dereferenced.
* [fixture.c](fixture.c): scenarios that compare a native overlay, the
  explicit model and records decoded into host structures, plus stream
  words, halfword lanes, bit fields and shift amounts.

Run `make portability-experiments`. The runner
([portability_experiments.py](../../tools/portability_experiments.py))
writes the synthetic big-endian image, decodes it independently in Python
and compares every reported line. It also builds two hazard variants under
UBSan and one negative control with the byte order deliberately reversed.
All three must fail. The 32-bit profile runs only where the host has a
32-bit C library.
