# Aurora IV · review handoff

Branch `aurora/temple`, [PR #183](https://github.com/smeagol44/MKMSZ-Decomp/pull/183).
Mark reviews independently. Leave merging to the owner. Base `77c5c0a`.
[Report and reproduction](aurora4.md) · [Build](../../../absolute-zero/README.md) ·
[Play and device checks](../../../absolute-zero/RUN.md).

* Owner packages and runtime at `f005e4b`, [workflow 51227862778](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51227862778).
  Later changes cover instructions, tracker and evidence only.
* `2b52f26` retains sound deadlines and clears queued PCM on restart.
  `5c7e35a` anchors the clock at first play. `f005e4b` bounds the live
  lead on slower devices. Keep the synthetic music CTest.
* Preserve the live step 4,381 handoff (`2c02fb00`) and 4,461-step replay
  (`b1087c80`). Six starts agree with Sigma V on sampled state. Keep
  solo, duel and Night Signal separate. Three ROM comparisons passed
  with all 2,277 matches retained.
* Only clean local Rev. 0 media. Next test physical controls, audio sync,
  scene fidelity and Windows backends. Vulkan is preferred on Windows.
  Check final CI and Mark's review before further changes.
