# Rope climb and ledge hang for MKT-imported fighters: complete handbook

> **Preserved research.** This is the handbook of the design rounds in the MKMSZ-Randomizer project, as it
> was handed over for SOUL III, without its two appendices. They are beside it:
> [rope_ledge_frames.py](rope_ledge_frames.py) and [build_proof.py](build_proof.py). "You" is the owner,
> Smeag. Nothing in it had been played. What became of it, and what running it showed, is in
> [Poses that a fighter never had](../../soul-poses.md). The pictures and screenshots that it names show the
> games' art and stay out of this repository. Two names in its table are wrong: 4 is Johnny Cage and 25 is Baraka.

Status as of 2026-12-25. This covers everything done in the rope/ledge thread (2026-12-08 to 2026-12-09): the problem, where it lives in the ROM, every design round and what you decided, the final frame pipeline step by step, the whole-cast rule, the test-ROM builder, open issues, and the full scripts (appendices A and B).

Evidence labels follow the project convention. Nothing here is runtime-confirmed: no test ROM had been played when this was written. The ROM facts are static (read from the clean ROM and the build pipeline). The images are mockups composited on your screenshots.

---

## 1. Summary

- **Problem:** MKT fighters imported into MKMSZ show their first stance frame while climbing a rope or hanging from a ledge, because those stock animations point at Sub-Zero frames that the import doesn't replace.
- **Rope design (approved v20, extended through v24):** a hand-over-hand climb built from each fighter's own run frames.
  - The upper body comes from 6 run frames, as two 3-frame sets, one per arm, each played from the high reach down to the pull.
  - It is stitched onto the legs of the side-view standing frame (MKT animation 0x4B).
  - The body is tilted so the three fists of each arm line up with the rope, kept at a constant distance from the rope, and smoothed with RotSprite.
  - The head is tilted up 15 degrees and the waist seam is hidden with a dither.
- **Ledge design (approved v4b):** the 0x4B standing body with the low-punch arm turned 70 degrees up behind the torso. The head is tilted up 30 degrees and the feet are turned to dangle. It plays as a 4-step wobble: centre, right, centre, left (3 degrees about the hand).
- **Fixes after approval:**
  - v21/v02: removed the third arm (the standing frame's hanging hand) from the legs.
  - v22: filled the legs back to full width.
  - v23: gave Rayden a head from his low punch, because his run frames have a pitch-black face.
- **Whole cast (v24):** all 30 MKT fighters rendered.
  - Your picks are used for Kano, Rayden and the ninja sprite set.
  - A scripted rule picks the arm sets for everyone else.
  - Lean is capped at 30 degrees and always backwards.
  - v24 was waiting on your review when the thread paused.
- **Test ROMs:** v01 and v02 for Reptile and Rayden (randomizer off, minimap on, max XP). They are static-checked only. You then asked to stop building ROMs and iterate on images.
- **No PR has been opened for this feature.** PR #241 (Wiki notes) and PR #234 (transparent rope companion) are related but separate.

---

## 2. The problem

The MKMSZ host fighter file (file 0x87) holds Sub-Zero's animations as scripts of frame references. The MKT importer (`src/mkmszr/fighter_import/body_build.py`) rebuilds the file with the donor's frames. Every stock frame reference that the importer doesn't map is pointed at the donor's first stance frame (the "fallback"). Rope climbing and ledge hanging have no MKT equivalent (MKT has no ropes or ledges), so they fall back. The result is a standing fighter sliding up ropes and hovering under ledges.

Your requirements (2026-12-08):
- Design first. File space is not a concern yet.
- A 2-frame rope loop and 1 stiff ledge frame would be acceptable minimums.
- It must work for the whole MKT cast (Sheeva may be an exception) and be fully scripted, with no hand-drawn art per fighter.
- AI-generated art only as a last resort.

---

## 3. Where rope and ledge live in the ROM (static)

| Item | Value |
|---|---|
| Clean MKMSZ ROM | SHA-256 `9c18254a…73ffc6` (`CLEAN_SHA256`) |
| MKT donor ROM | `Mortal Kombat Trilogy (USA) (Rev 2).z64`, SHA-256 `30efdbe2…eaf7bb` |
| Host fighter file 0x87 | ROM 0x748920, size 0x459E0 |
| Type-5 frame area | 0x14AC to 0x41684 (`TYPE_START`/`TYPE_END`); palette at 0x4584C |
| Build budget | `new_end` must stay below `SAFE_END` 0x4E544; the product budget is the stock size |

### 3.1 Rope: player states P28 and P29

- **P28 (climb loop), file +0x32C..+0x38B:** eight token-16 triples `[0x10, companion, owner]`, then `1, 0x32C` (loop back).
  - The owner frame word is at `0x32C + 12k + 8` for k = 0..7.
  - The companion word is at `+4`.
- **P29 (rope hold), +0x394..+0x3B7:** three triples, then token 2 (stop, holds the last frame). The owner words are at `0x394 + 12k + 8`.
- **Companion:** a second actor drawn through a 32x64 texture slot (VA 0x8002ED54) with no size check. Binding a full body there overflows into other textures and the minimap block (your save state, 2026-12-01).
  - Since PR #234, the companion gets a transparent 8x8 frame (`attachment.py`, `ROPE_COMPANION`).
  - Never put a body frame there.

### 3.2 Ledge: secondary script S05 (state 0x30F)

- The pointer is at 0x118 and points to +0x290.
- Words 0..7 (0x290..0x2AC) hold the grab phase, stock a,b,c,d,e,f,e,d. Word 8 (0x2B0) is 0.
- Words 9..14 (0x2B4..0x2C8) hold a 6-frame loop, stock c,d,e,f,e,d, then `1, 0x2B4` (jump back to word 9).

### 3.3 Stock anchors (how frames are positioned)

A frame's anchor (x, y) is the offset from the image's top-left to the object position. y is negative when the anchor sits above the image.

- **Stance:** 44x110, anchor (20, -6). The feet are 116 px below the anchor.
- **P28 owners:** the anchor x is always 24, and the rope runs through it. The feet are always about 128 px below the anchor, so the body is fixed and the hands move. The gripping hand sits between 3 px above and 12 px below the anchor. The body hangs left of the rope, facing right.
- **S05:** the grab-phase frames are 144 px tall. In the loop, the anchor is the hand top + (-6, +5), and the feet are about 137 px below the anchor.
- MKT stance anchors use the same convention: Reptile's feet are 113 px below his anchor, Rayden's 120. So MKT anchors can be used directly.

---

## 4. Design history and your decisions

| Ver | What it was | Your verdict |
|---|---|---|
| v1 | Front-facing victory poses, mirrored to climb | Rejected: looks weird |
| v1b | Sub-Zero's stock rope frames recoloured with the import's head | Rejected: only Reptile OK, Rayden broken |
| v1c | Rotated lying frame / rotated leap (1A.1.0) | Rejected: arms end up down/forward |
| v2 | 0x4B side-view standing body + high-punch (0x0E) arm rotated 90 degrees up, behind the body at the shoulder | Liked the direction |
| v3 | Arm mirrored to lean forward; feet turned 60 degrees to dangle; ledge = 2 frames (centre + 3 degree tilt about the fist) | Asked for changes |
| v4 | Ledge = 4-step wobble (centre, right, centre, left); arm from the low punch (0x0F) widest frame, 70 degrees, unmirrored; rope arm at the shoulder front, ledge arm from the torso middle. v4b adds the head cut at 14% and tilted 30 degrees up | **Ledge v4b approved** |
| v5 | Rope: body pulls up over a 4-frame loop while the low-punch arm aims at a fixed fist | Liked |
| v6 | "Frankenstein" (your idea): run-frame upper bodies on 0x4B legs | Good direction |
| v7 | Script-picked run frames + an added raised arm | Rejected: a frame you didn't pick, plus the extra arm |
| v9 | Your rule: only your picked run frames, no added arm; tilt so the line through the 3 fists matches the rope | Picks were wrong (numbering mix-up) |
| v10-v11 | Your numbering = mortalkombatwarehouse.com run frames (1-based). Kano site 6,7,8 = game frames 6,7,8; robot site frames are every other one, so the robots got a 2-frame loop | Kano good; Sektor 2-frame OK |
| v12 | Sektor's 3rd frame synthesized (forearm rotated about 52 degrees about the elbow, stretched 1.35x); first pick rule | "Way better" |
| v13 | Two-arm 6-frame loop from your arm groups: Rayden fg 8,9,10 / bg 3,4,5; Reptile bg 6,8,4 / fg 2,1,9; played high to low per arm; common lean = mean of both arms' fist lines | Asked to keep the body near the rope |
| v14 | Kano other arm = 3,2,1; squash frames whose body drifts from the rope | Two frames now too close |
| v15 | Also stretch too-close frames; Kano low-fist arm stretch to straighten him to 25 degrees | Low-fist frames (Kano 6, Reptile 4) look bad |
| v16 | Distance metric = rope-to-chest gap, equalized to the median by squashing/stretching only the forearm band; Kano lean set directly to 25 | OK |
| v17 | Legs swing back when they'd cross the rope; RotSprite smoothing variant | Smoothing good, **leg swing rejected** |
| v18 | No leg swing; when the fist is at the waist cut, legs hang from the narrowest torso row (Kano 6/1, Reptile 4) | OK |
| v19 | 2nd arm's high frame gets a -4/-5 px gap target (the raised arm fooled the chest metric) | "Really really good" |
| v20 | Head +15 degrees on every frame; dithered, jittered waist seam | **Approved ("Marvelous!")** |
| ROM v01 | Reptile and Rayden test ROMs | You spotted the third arm on Reptile |
| v21 / ROM v02 | Legs taken from below the hanging hand (62% down) and stretched back | Legs too narrow; stop making ROMs |
| v22 | Legs filled to the standing frame's own outline; Rayden head from his low punch | Rayden's head was an empty hat |
| v23 | Head cutter keeps the face shading down to the chin | "Much better"; do the whole cast |
| v24 | Whole MKT cast, scripted picks for fighters without your picks | Awaiting your review |

Standing rules from these decisions:
- Use only the frames you chose. The script's own picks are proposals for you to check.
- No added arms.
- Fists go on the rope.
- "Parallel" means the line through one arm's three fist positions matches the rope.
- Keep the body at a near-constant distance from the rope.
- Don't rotate the legs.
- Smoothing: less grainy, not blurry (RotSprite).
- No ROMs until you ask again (2026-12-09 14:29).

---

## 5. The final frame pipeline, step by step

All of this lives in `rope_ledge_frames.py` (appendix A). Function names below refer to it. MKT frames are read through the repo's `fighter_icons._Donor` / `body_build`. `img()` renders a frame to RGBA with the donor palette (`pal()`).

### 5.1 Sources per fighter
- **Run frames:** MKT animation table-0 slot 0x4A (`run_frames`), cropped. Kano, Sonya, Nightwolf and the ninjas have 9 frames; Rayden, Sub-Zero, Stryker, Shang Tsung and Cage have 10; the robots have 6.
- **Legs:** the first frame of slot 0x4B, a stiff side-view stance that every MKT fighter has.
- **Ledge arm:** the widest frame of slot 0x0F (low punch).
- **Rayden's head:** slot 0x0F, phase 1, frame 0.

### 5.2 Choosing the 6 frames (two arms x 3)
- **Your picks** (`USERPICKS`, 1-based game run frames, listed high fist to low):
  - Kano: (8,7,6), (3,2,1)
  - Rayden: (10,9,8), (5,4,3)
  - Reptile set: (6,8,4), (2,1,9)
  - Fighters sharing a sprite set share picks (`SPRITESET`):
    - Ninjas 18-23, 26, 28, 29 use Reptile's.
    - Women 15, 16, 17, 27 share Kitana's.
    - Robots 7, 8, 14 share Sektor's.
- **Scripted rule** (`castpick.pick_groups`) for the rest. It reproduces Kano and Rayden exactly, and Reptile's foreground arm.
  1. For each run frame, find the forward fist relative to the waist (`cut_upper7`: the right-most pixel in rows 20-54%).
  2. Crossings are frames where the forward fist is at the hip: a local low with y > -8 px from the waist. If there are fewer than two, use the two lowest fists about half a cycle apart.
  3. An arc is the run of frames between two crossings. Keep the two arcs with the highest fists.
  4. In each arc, high = the first frame whose fist reaches 75% of the arc's top. The set = (high, high-1, high-2), wrapping around the cycle. In time order that is the arm rising into the reach; the loop plays it backwards, from reach down to pull.
  - Limitation: the rule can't tell which arm is which. Reptile's background arm is the case where it differs from your picks (it gives 5,4,3, you chose 6,8,4).
- **Loop order** = set 1 (high, mid, low), then set 2 (high, mid, low).

### 5.3 Cutting the upper body (`cut_upper7`)
- The cut is at 45% of the run frame's height (the waist row `wy`).
- Both arms are kept (your rule: keep the near arm).
- A hand that dips below the cut is kept by a small box around it: the forward fist, and the back hand if it's behind the waist.
- **Seam** (`SEAM=4`): within ±4 rows of the cut, torso pixels fade out through a 4x4 Bayer threshold. Each column's threshold is shifted by a fixed -2..+2 jitter (`(x*37+11)%5-2`), so the cut line isn't straight.
- The neck row is at 14% of height; its middle is the head pivot.
- The waist x is the middle of the waist row. With `LEGX_ONLY`, when the fist is within 4 rows of the cut, the legs hang from the narrowest torso row (44-56%) instead, because the forearm widens the waist row.
- **Rayden only:** `swap_head` replaces the black-faced run head with the low-punch head (section 5.7).

### 5.4 Tilting the body (lean)
- For each arm set, `fist_line` fits a line (principal axis) through its three fist positions relative to the waist and measures its angle from vertical.
- The lean is the mean of the two arms' angles, kept between -40 and +40 (`_lo`).
- The v24 `lean_of` wrapper always tilts backwards and caps at 30 degrees: `-min(30, |lean|)`. Kabal's raw angle came out +25, which hunched him forward.
- **Overrides** (`LEAN16`):
  - Kano 25: you asked for him straighter.
  - Rayden 38.05: the value you approved, above the 30-degree cap.
  - Reptile's set computes to 11.8.

### 5.5 Keeping the body at the same distance from the rope (`two_arm16`)
- For each frame, gap = the rotated fist x minus the chest front x. The chest front is the median rotated front edge over rows 20-40%, skipping ±7 rows around the fist (`chest_x`).
- The target is the median gap over the 6 frames, plus a per-frame adjustment (`GAPADJ`). Set 2's high frame gets -4 px (Kano frame 3 gets -5), because the raised arm makes the chest look closer than it is.
- A frame more than 1.5 px off its target gets its forearm band squashed or stretched horizontally (`band_scale`):
  - Only rows fist-5..fist+5 change.
  - The pivot is the narrowest front edge near the fist (`b_pv`).
  - The scale is clamped to 0.4..1.6.
  - This moves the fist without dragging the torso cloth.

### 5.6 Assembling each frame (`build7`)
1. **Legs** (`legprep`, from the 0x4B frame):
   - The feet are first turned 60 degrees about the ankle so the toes point down (`dangle_feet`, bottom 9% of the frame).
   - The legs then need the standing frame's hanging arm (which reaches about 60% of the frame height) removed. They're taken from 62% down (`LEGCUT`), Scale2x'd three times, and resampled into each row of the original 45%-to-feet outline (`LEGFILL`):
     - The back edge is the original.
     - Through the old arm rows, the front edge runs straight from the hip front at 45% to the thigh front at 62%.
     - Below that, it follows the original outline.
   - The legs start 4 rows above the waist (`SEAM`), behind the torso, so the dither shows legs, not background.
2. **Head:** the part above the neck row is turned 15 degrees up (`HEADREL`) about the neck centre.
3. **Body:** the whole upper body is rotated by the lean about the waist point.
4. **Rotation method:** every rotation uses RotSprite (`rotsprite`): Scale2x three times (8x), rotate with nearest-neighbour about the 8x centre, then sample back down to 1x. It adds no new colours and is less grainy than a plain rotation.
5. **Output per frame:** the image, the fist point (it goes on the rope), the waist point, and their offset.

### 5.7 Rayden's head (`swap_head`, `head_parts`)
- **Run frame (to clear):** the rows down to 22% of the height.
  - The hat is the light pixels down to the "hat bottom" (the first row that has dark pixels and is under 50% light).
  - The face is the dark pixels below it.
  - The brim tip is flood-filled through the hat colours.
  - Cyan (shirt) pixels are never touched.
- **Low-punch head (to paste):** the rows down to 21% (`HEADROWS`). That is the hat, plus every non-cyan, non-shirt-white pixel below it (`SHIRT_WHITE`), limited to the columns under the front 80% of the hat. This keeps the grey and gold face shading; v22 had dropped it.
- **Alignment:** the pasted head is rotated so its hat's principal axis matches the run hat's angle, then centred on the run hat. The hat comes out white, his normal colour; the run frames' hat is gold.
- **Other fighters:** every other fighter's run-frame face was checked against a side-view frame and is fine.

### 5.8 Game anchors (`rope_frames`, `ledge_frames`)
- **Rope:**
  - x = the fist x, so the rope passes through the anchor as in stock.
  - y = the feet minus (stance feet + 12), matching stock's 128-vs-116 relationship.
  - Result: the body sits where Sub-Zero's would, with the fists 35-50 px lower on the rope than his, because run-frame arms grip at chest height.
- **Ledge:**
  - Body: `hang(d, P, which="full", head=30, slot=0x0F, rot=70, mirror=False, shoulder_mode="mid")`. That is the 0x4B body with the feet dangled, the head cut at 14% and turned 30 degrees up, and the low-punch arm rotated 70 degrees, its base at the torso middle, 19% down, drawn behind the body.
  - Frames: C = as is; R and L = rotated -3 and +3 degrees with RotSprite about the hand top (the top-most pixel row's middle).
  - Anchor = hand top + (-6, +5).
- Frames are exported in donor palette indices (`to_indices`). The importer reduces the palette to 16 colours on its own.

### 5.9 Mockups (`mock`)
- The background is your stock rope screenshot (`screens/rope_shaft_stock.png`), with Sub-Zero painted out by copying the rope shaft 114 px left, with gain matching.
- The rope column is at x=494 and the waist at y=420.
- Mode "a" (used from v13 on): the body stays still and the fist sits on the rope. This matches how stock P28 keeps the feet fixed to the anchor.
- Mode "b" (fist fixed, body pulls up) also exists in `place`.

---

## 6. The cast (v24)

| Id | Fighter | Sprite set | Arm sets (1-based run frames) | Source | Lean |
|---|---|---|---|---|---|
| 0 | Kano | own | (8,7,6) (3,2,1) | yours | 25 |
| 1 | Sonya | own | (4,3,2) (9,8,7) | rule | 30 |
| 2 | Jax | own | (2,1,8) (6,5,4) | rule | 30 |
| 3 | Nightwolf | own | (6,5,4) (1,9,8) | rule | 30 |
| 4 | Sub-Zero (unmasked) | own | (6,5,4) (1,10,9) | rule | 29.5 |
| 5 | Stryker | own | (7,6,5) (1,10,9) | rule | 28.1 |
| 6 | Sindel | own | (4,3,2) (7,6,5) | rule | 30 |
| 7, 8, 14 | Sektor, Cyrax, Smoke (robot) | robot | (1,6,5) (4,3,2) | rule | 28.6 |
| 9 | Kung Lao | own | (5,4,3) (1,9,8) | rule | 29.5 |
| 10 | Kabal | own | (4,3,2) (1,6,5) | rule | 24.8 |
| 11 | Sheeva | own | (2,1,8) (6,5,4) | rule | 30 |
| 12 | Shang Tsung | own | (6,5,4) (1,10,9) | rule | 29.4 |
| 13 | Liu Kang | own | (6,5,4) (1,9,8) | rule | 30 |
| 15, 16, 17, 27 | Kitana, Jade, Mileena, Khameleon | women | (5,4,3) (8,7,6) | rule | 30 |
| 18-23, 26, 28, 29 | Scorpion, Reptile, Ermac, Classic Sub-Zero, Human Smoke, Noob Saibot, Rain, two dark ninjas | ninja | (6,8,4) (2,1,9) | yours | 11.8 |
| 24 | Rayden | own | (10,9,8) (5,4,3) | yours | 38.05 (+ head swap) |
| 25 | Johnny Cage | own | (4,3,2) (10,9,8) | rule | 29.7 |

Ids 30+ (bosses and others) don't decode as fighters with a run animation and are not covered. The names for 28/29 are my guess from their look.

---

## 7. Test ROMs (static evidence only)

Builder: `MKMSZR_build_rope-ledge_proof_v03.py` (appendix B). It is the standalone port of v02 and takes its frames from appendix A.

- **Base:** `patch_bytes(clean, RandomizerConfig(seed, fighter, edition_name, randomizer=False, minimap=True), fighter_donor=mkt)`. That is the production "randomizer off" build with the minimap.
- **Frame injection:** the builder wraps `body_build.build_body` so the fighter build gets an `Extras` with:
  - the 9 new frames (6 rope + ledge C/R/L) as one extra entropy group, `ropeledge`;
  - a script hook that writes the owner words:
    - P28 = h1, m1, l1, l1, h2, m2, l2, l2 (8 slots for a 6-frame loop, so each arm holds its pull for one beat);
    - P29 = m1, h1, h1;
    - S05 grab = C, C, C, R, R, C, L, L;
    - S05 loop = C, R, R, C, L, L (the extremes hold longer, like a pendulum).
  - The hook asserts every target word is a stock frame reference and that the scripts' tokens are stock.
  - The transparent companion is still applied after the hooks.
- **Max XP:** inserts `lui at, hi(0x8011200C); addiu t0, zero, 20000; sw t0, lo(0x8011200C)` before the loader stub's epilogue at ROM 0x9AD84. The same method as Cryo Overdrive v04 sets XP to 20000 at every arena setup. The stub must stay within 0x60 bytes, and the bytes it grows into are guarded as zero.
- **CRC:** `RomImage.update_header_crc()`.
- **Static checks** built into the builder:
  - all 25 edited words decode back to the injected frames, with matching size and anchor;
  - the companion is unchanged;
  - the stub bytes are as written.
  - The v01/v02 builds: no appended bytes, file end within the stock size (0x459E0), budget 0x4E544.

| ROM | SHA-256 | CRC1 / CRC2 | Notes |
|---|---|---|---|
| `MKMSZR_rope-ledge_reptile_proof_v01.z64` | 14ad7129d0b5d8bfee6b83d16d505573f345e7dc4c273ccad54a34de20dc0572 | 63EB09F7 / 2BAEB2C2 | v20 frames; third arm in legs |
| `MKMSZR_rope-ledge_rayden_proof_v01.z64` | f755cd688aef27dddff2b6a77c628e8c84dfc4099293f6a49b6dcc9d743c7a72 | 8EA3E29F / 2E15C862 | v20 frames |
| `MKMSZR_rope-ledge_reptile_proof_v02.z64` | dcf21e7d1ab2baa4f41cf6588ca1f3e905020b776834c717ad89c6857f1f0a48 | E30A4A86 / 3F9ABF4A | narrow legs, no third arm |
| `MKMSZR_rope-ledge_rayden_proof_v02.z64` | 68c94fa4ff2d6df8313c3e35f004699bc832cebf7f46909ca52d45bf126ad6cd | 8AA261B6 / DAB3C7F1 | narrow legs, black face |

v02 predates the filled legs (v22) and Rayden's head (v23). A v03 build would include both. The v03 builder was test-run once (2026-12-25, Reptile) to make sure it works: it passed all its static checks. That ROM was thrown away and not delivered, per your stop-ROMs instruction.

---

## 8. Open issues and next steps

1. **Review v24:** confirm the scripted arm sets, fighter by fighter. Mixed arms are the risk, and only you can spot them so far.
2. **Robots (Sektor, Cyrax, Smoke):** their high frames (#1 and #4) have the other arm flung far behind. Earlier you accepted a 2-frame robot loop and a synthesized 3rd frame (v12, `sek3.synth_mid`, not in the final pipeline).
3. **Sonya #2:** back arm flung behind.
4. **Sheeva:** her four arms make it busy. She is the agreed possible exception.
5. **Ledge:** the frame build is approved and wired, but never seen in game.
6. **Runtime:**
   - Check the hand position on the rope against the stage art, and any jump when grabbing or letting go (anchor guesses, section 5.8).
   - Check the ledge hand on the edge.
   - Check the P28 timing with 8 slots.
7. **Production:** move the generator and the script hook into `body_build` / `fighter_build` as a real feature, with tests and a Wiki update (owner pages: Fighter-Recompiler-Status, MKT-Fighter-Asset-Translation). Then open a PR. Not started, by your choice.

---

## 9. How to run

```
# needs: MKMSZ-Randomizer checkout, Python 3 with Pillow + numpy, the MKT ROM,
# and for --mock the screenshot rope-ledge/screens/rope_shaft_stock.png
export MKMSZR_REPO=/path/to/MKMSZ-Randomizer
export MKT_ROM="/path/to/Mortal Kombat Trilogy (USA) (Rev 2).z64"
export ROPE_OUT=/path/to/rope-ledge/          # where screens/ lives and outputs go

python3 rope_ledge_frames.py --mock                      # all 30 fighters, GIFs + strips
python3 rope_ledge_frames.py --mock KANO,RAYDEN --tag t1 # selected fighters
python3 rope_ledge_frames.py --export frames/ REPTILE    # PNGs + anchors.json

# test ROM (only when you want ROMs again)
python3 MKMSZR_build_rope-ledge_proof_v03.py MKMSZ.z64 "Mortal Kombat Trilogy (USA) (Rev 2).z64" \
    MKMSZR_rope-ledge_reptile_proof_v03.z64 --fighter reptile    # reptile | rayden | cyber-smoke
```

About 5 seconds per fighter, about 2.5 minutes for the whole cast.

**Verification of this standalone copy:** for all 30 fighters, it produced byte-identical rope frames, ledge frames, anchors and lean to the original scratch pipeline (`verify.py`, 2026-12-25).

---

## 10. Files

All under project files `rope-ledge/`:

- **Standalone** (`standalone/`):
  - `rope_ledge_frames.py` (appendix A)
  - `MKMSZR_build_rope-ledge_proof_v03.py` (appendix B)
  - this handbook
- **Original scratch scripts** (`scripts/`): the exec-chained history, kept for reference. The order is scene → arm → compose → v4 → realmock4 → rope5 → frank → frank3 → frank5 → frank6 → cut7 → v13 → v14 → v15 → v16 → v17 → rl_frames → castpick → v24cast. Builders v01/v02 and preview.py are there too.
- **Mockups:** `v2_*` … `v20*`, `v21_rope_no-third-arm_before-after.png`, `v22*`, `v23*`, `v24_all_{1..5}_rope_climb.gif` / `_strips.png`. Ledge: `v4b_ledge_wobble.gif`, `v4b_ledge_real_mock.png`.
- **Screenshots:** `screens/rope_shaft_stock.png`, `screens/ledge_fire_stock.png`, `screens/ref_kano.png`, `screens/ref_sektor.png`.
- **Test ROMs:** `MKMSZR_rope-ledge_{reptile,rayden}_proof_v0{1,2}.z64`.
