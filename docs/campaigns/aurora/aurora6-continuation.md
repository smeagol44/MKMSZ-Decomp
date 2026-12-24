# Aurora VI · Continuation

Branch `aurora/definitive-experience` on `85b811e7`. One review for Mark.
Leave unmerged. [Report](aurora6.md) · [Reproduction](../../../absolute-zero/README.md).

Done: looping sounds, settings, scene renderer, widescreen, vibration, story
pages with ending and credits, the causes of what Sagat and Entropy saw
(potion band, Polar Blast, Wind's bars). The report has cause, fix and
evidence of each.

Open
- Mark's review. All private checks passed on `d0957f1b`, see the
  [table](aurora6.md#verification). His one request so far, the origin of the
  pixel scaling, is answered by `cover` in `scene.hlsl`. RT64's code is gone.
- What nobody has tried: a physical Deck, Windows with a real GPU, vibration.

Rules that are easy to break
- The four reference digests and the WESS counts must not change:
  `7dc16d36`, `b1087c80`, `6d82f43a`, `f33831c0`.
- Live play meets story pages now. A test that waits for a stage has to turn
  them (`stage_reading`).
- Everything in `Hosted` is compared by `lift_compare`, so it may hold nothing
  that differs between two runs of a call, such as unset padding.
- `derive.py` rewrites `layouts.tsv` twice, first with a preliminary table.
  Don't commit in between.
- Randomizer work belongs to Entropy.
