# Can a short gameplay event survive a dropped draw?

This original C11 fixture tests one design choice for Omega V. A telescoping
beacon reaches a sensor at step 2, exceeds it for just step 3, and signals
ready at step 5. Contact requires strictly exceeding the sensor. No game
code, assets, console addresses or timing constants are inputs.

```sh
python3 -m unittest discover -s tests -p test_pose.py
```

The test compiles with GCC into a temporary directory. Each output line
contains a seven-step event trace and a sequence of drawn letters. Four
poses use four, two or one image. At each step the presentation side can
emit zero, one or two draws. The test checks both streams for all
3 × 3⁷ = 6,561 combinations, including a completely invisible cycle.
This is one synthetic trajectory under many schedules.

The expected events are `...T.R.` regardless of the output sequence.
Two deliberate faults both lose the event. Sampling only at draw time
misses the extension when that single draw is omitted. Indexing physical
reach by the image ID loses it even with every draw present on the
single-image sheet. These controls guard against a test that only checks
the number of draws or the final state.

For a future presentation layer, retain the timed pose and its gameplay
metadata when resampling images. The experiment exercises a possible
boundary in isolation. It establishes no console parity, real-time
scheduling, graphics backend, or playable PC target.
