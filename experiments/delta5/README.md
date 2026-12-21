# Delta V · Experiments kept from the Omega VII research PRs

No manifest rows, digests, layout or coverage. Run from the repository
root with the research dependencies and the clean USA Rev. 0 ROM in
`ROM`. These are the only parts of the Omega VII research PRs
[#118](https://github.com/smeagol44/MKMSZ-Decomp/pull/118) and
[#122](https://github.com/smeagol44/MKMSZ-Decomp/pull/122) that still
carry evidence absent from `main`. Every other candidate in those PRs is
now maintained C. See the [disposition report](../../docs/campaigns/delta/delta5.md).

## Water signed wait

[water_wait.py](water_wait.py) is #118's `experiments/omega7-water/check.py`
unchanged apart from its docstring. It is the counterexample cited by
[the Water selector-six match](../../docs/campaigns/omega/10/omega10-water.md#why-the-first-clone-has-a-slot).

```sh
PYTHONPATH=tools python3 experiments/delta5/water_wait.py "$ROM"
```

* In selector modes 6 and 0x1A, every distinct non-null callback in the
  64-entry table at 8009A9D8 runs to self-removal at 80028564 without
  dispatching, waiting or spawning. #118 and Mark's review of it counted
  43 per mode.
* At the signed halfword update in dispatch (80028664), an accumulated
  0x8001 retraces leaves a fresh wait of 1 positive (32767) and turns a
  wait of 64 negative (−32706). With 0 or 0x8000 the expected branch
  is taken.

This tests the arithmetic in a bounded stock slice with synthetic memory.
It models no interrupts or scheduler and does not show a reachable stall
or pool exhaustion. Omega X bounds the Water clone in a narrower domain
(at most 32,768 retraces between dispatch reset and each wait-one test).
This counterexample is what lies outside it.

## WESS marker callback at 80084C44

[wess_notify.c](wess_notify.c) and [check_notify.py](check_notify.py)
come from #122's `experiments/omega7b`. The only change is that the
trial reads `markerCount` and `markers`, the current names of the
`SequenceState` fields it used as `pad8[1]` and `field10`. The private
`EventRecord` view with a callable target is the trial's hypothesis.
`main` keeps that word opaque in `AudioMarker`.

```sh
PYTHONPATH=tools python3 experiments/delta5/check_notify.py "$ROM"
```

The check links IDO -O2 output into a temporary directory with a
process-local static layout at 800BC9C8 and compares all 292 bytes. It
changes no manifest or IDO placement table. A byte read of the record
key at +1 settles the equality operand order.

**Keep it in assembly.** [Registration](../../docs/campaigns/omega/08/omega8-api.md)
stores the target word but leaves the record inactive, and no producer
of an active record with a compatible callable target is known. The
isolated match proves neither the record view nor the signature. The
hold is `callback:omega8-api` in the [gap audit](../../tools/gap_audit.py).
