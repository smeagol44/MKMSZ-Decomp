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

The trial moved to production in Omega XVII as
[wess_notify_marker](../../src/n64/resident/audio/wess/wess_notify_marker.c).
The open questions about its producer and target are unchanged and are
recorded with [its evidence](../../docs/campaigns/omega/17/omega17-audio.md).
