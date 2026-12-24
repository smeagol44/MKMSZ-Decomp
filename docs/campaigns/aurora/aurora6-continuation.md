# Aurora VI · Continuation

Branch `aurora/definitive-experience` on `85b811e7`. One review for Mark.
Leave unmerged. [Reproduction](../../../absolute-zero/README.md).

Done
- Looping sounds end. The live game now follows the original driver's
  request queue and status answers. `live_sounds` compares all 70
  placements, `trace_native_audio.py --scripts N` random requests with the
  stock driver.
- Settings on four pages, before and during a game, with keys and buttons
  of the player's choice. `--set KEY=VALUE` takes any of them.
- Quads are drawn in space (`byward/render/scene.*`, RT64's pixel scaling)
  with the game's own focal length at `800BF304`.
- Widescreen: `game/scenery.c` walks the stage's scenery again after each
  step and changes nothing in the machine. Sky bands go on mirrored. The
  camera leans away from a stage's end (`scenery_lean`).
- Vibration: the host keeps the rhythm (`game/pulse.c`), the machine still
  finds no Rumble Pak.
- Story pages, ending and credits run in live play. Every earlier version
  skipped them at `8000E000`. `--stage ending` starts there.

Checked with the image on `4d67594c`, before the story pages: the four
digests, WESS counts, 70 campaign paths, 70 sound placements. The
campaign `lockstep` had no unpaired or wrong reads, but its count of
differing steps was not kept. `lift_compare` had not finished.
With the story pages: `lockstep --shared --stage=0`, `--entered --stage=3`
and `--entered --stage=4` agree.

Open
- Seen by Sagat in Fire with the Aurora V build, one to three frames,
  reproduction unknown: a band of green and orange across the whole
  picture while a potion shows below the bars. Hypothesis: the potion's
  quad with wrong corners for a step. Not checked in the new renderer.
- Polar Blast also left its sound looping while charging. The general fix
  should cover it, but no check plays that power yet.
- `lockstep --shared --stage=11` differs in the credits (step 9926):
  `panel_fade_in` has two unproven places (s5, b1) in `layouts.tsv`. The
  route is in `derive.py` already and has not been run. Use `--stale`, then
  `--refine` on two unused seeds. Play goes on past it meanwhile.
- Let the attack buttons turn story pages. Only Use does now.
- Repeat the digests, `campaign_paths`, `live_sounds` and `lift_compare` on
  the last commit. `campaign_paths` runs live and now meets story pages.
- Packages from CI, the report `aurora6.md`, READMEs, RUN.md, tracker, PR
  text. Mention that RT64's pixel filter names a Shadertoy source.

Limits to report
- Objects that the game itself removes or creates right outside of 320
  pixels do so in sight at 16:9: 185 sprite quads in the 37,376 steps of
  the campaign tape, mostly thrown ice.
- Flood water is drawn by the game from its own edge of the screen on.
- 5 of 2,000 random sound scripts differ from the stock driver. The three
  looked into resume without a pause before.

Rules that are easy to break
- The four reference digests and the WESS counts must not change:
  `7dc16d36`, `b1087c80`, `6d82f43a`, `f33831c0`.
- Anything in `Hosted` is compared by `lift_compare`, so it may hold no
  pointers and no unset padding.
- Randomizer work belongs to Entropy.
