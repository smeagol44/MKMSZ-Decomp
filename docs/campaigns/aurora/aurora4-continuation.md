# Aurora IV · review handoff

Branch `aurora/temple`, [PR #183](https://github.com/smeagol44/MKMSZ-Decomp/pull/183).
Mark reviews independently. Leave merging to the owner. Base `77c5c0a`.
[Report and reproduction](aurora4.md) · [Build](../../../native/README.md) ·
[Play and device checks](../../../native/RUN.md).

* Pre-drift-check owner builds at `5c7e35a`, [workflow 51226600427](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51226600427).
  Replaced after the slow-device check below.
* `2b52f26` keeps unclamped audio deadlines and clears PCM, commands and
  voices on restart. `5c7e35a` anchors the clock to the first step after
  GPU initialization. Keep the uneven-request and restart CTest.
* Preserve the live step 4,381 handoff (`2c02fb00`) and the 4,461-step
  replay (`b1087c80`). Six starts agree with Sigma V on sampled state.
  Keep solo, duel and Night Signal separate. Three byte comparisons
  passed with all 2,277 matches retained.
* Only clean local Rev. 0 media. The next work is physical controls,
  audio sync, scene comparison and D3D12 diagnosis. Windows prefers
  Vulkan. Check final CI and Mark's review before any further changes.

A follow-up simulated slow output. The 144 FPS probe sometimes ended 333
blocks behind. Bound the live queue to four blocks ahead of its consumer,
retain the original deadline for diagnostics and track retimed and pending
commands. Regenerate owner receipts from this runtime before delivery.
