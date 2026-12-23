# Aurora IV · review handoff

Use branch `aurora/temple`, [PR #183](https://github.com/smeagol44/MKMSZ-Decomp/pull/183).
Mark reviews independently. Leave the merge to the owner. Base `77c5c0a`.
[Report and reproduction](aurora4.md) · [Build](../../../native/README.md) ·
[Play and device checks](../../../native/RUN.md).

* First owner builds at `3d818c3`. Mark independently verified these.
  Review follow-up preserves original sound deadlines and hard-resets
  queued PCM, commands, voices and sequencer under the stream lock.
  The synthetic music check and all 14 CTests passed. Refresh the
  packages and report at the audio checkpoint before delivery.
* Preserve the step 4,381 handoff (`2c02fb00`) and 4,461-step replay
  (`b1087c80`). All six Sigma V starts agree with the original lab on
  sampled state. Keep practice and Night Signal separate.
* Three byte comparisons passed with all 2,277 matches preserved. Use
  only the local clean Rev. 0 image. No other stage is enabled.
* Review the C bridge, interpreter, audio queue and service boundaries.
  Physical Windows, Linux and Deck controls, sound, visual fidelity and
  the D3D12 cause remain open. Check final CI and tracker on the PR.
