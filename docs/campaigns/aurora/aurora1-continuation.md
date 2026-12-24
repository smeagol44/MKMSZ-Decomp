# Aurora I continuation

PR #168, `aurora/native-shell`, base `3496034`. Start with the
[report](aurora1.md), [reproduction](../../../absolute-zero/README.md)
and [owner checklist](../../../absolute-zero/RUN.md). Mark reviews. Do not merge.

The runnable code and [verified packages](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50967969374)
are at `bba1421`. CTest, 24 pacing runs and both HUD modes passed.
Linux and Windows used software GPU drivers. The SDK 3 binary executed
in Steam Runtime 4. The older SDK 3 Mesa 20.3 test driver was rejected.
The shell uses no game files. Expect 90 ticks, no late inputs and trace
`a7755c63` from `--replay`.

N64 inputs unchanged, two three-image comparisons passed, 2,254 exact
and 722,116 bytes preserved. 409 local repository tests passed. Keep
target layout assertions unconditional. The selection experiment and
synthetic fighter have narrower evidence than a port.

Next check current-head CI and review feedback. Collect physical latency
on all three platforms plus Deck controls, suspend and actual refresh
behavior. Preserve the split between software timing and device evidence.
No gameplay work or licensing change is implied.
