# Operation Delta XIV · Visual fidelity

Aurora IV plays Temple from the original scheduler but draws it with its own
painter. In that painter Sub-Zero, the enemies, fallen pillars and impact
dust sink into the floor. This campaign finds the cause, measures Aurora's
presentation against the game's own draw queue over the whole Temple route
and supplies a reference fix that Aurora V can apply. The base is merged
`main` at `5d3e198` (Aurora IV, [#183](https://github.com/smeagol44/MKMSZ-Decomp/pull/183)),
which includes Delta XII ([#178](https://github.com/smeagol44/MKMSZ-Decomp/pull/178))
and the Sigma V reference route. No file under `src/`, `config/`, `asm/`,
`native/` or `ps1/` changes. The tools are in
[`experiments/delta14/`](../../../experiments/delta14/README.md) and every
number below is in [`results.json`](../../../experiments/delta14/results.json).

## Result

1. **The floor is painted over the sprites.** The console has no depth
   buffer. It links every scene face and sprite into one of 1,024 buckets
   and emits them from bucket 1023 down to 0. A face's bucket is its
   object's **authored layer** times 32 plus its depth; a sprite's is the
   actor's layer times 32 plus a bias and its depth. The floor strips that
   touch the fighters sit on layers 4 to 16 and the fighters on layer 2 at
   depth 512, so a floor strip in front of a fighter still lands in a
   higher bucket and is drawn first. Layers 0 and 1 hold the deliberate
   foreground. Aurora IV ignores the layer. It paints every quad
   whose summed depth is below 1,960 after all sprites
   ([`sdl_gpu.cpp`](../../../byward/render/renderer.cpp), `geometry(true)`).
   The floor strip between the camera and the actor plane has a mean depth
   near 300 to 490, so it covers the feet and the lower legs.
2. **The effect is large and route-wide.** Over all 4,461 steps, scene
   geometry ends up owning 8.0% of the fighters' sprite rectangles in
   Aurora IV and 2.1% on the console. These shares are over the 8,105 of
   Aurora IV's 8,836 sprite rectangles that the analysis pairs with a
   console sprite of the same size (§[2](#2-measuring-against-the-game-itself)). The console's 2.1% is real occlusion
   by foreground objects on layers 0 and 1. Fallen bodies, pillars and
   other wide sprites lose 26.5% in Aurora IV and 1.1% on the console. At
   the five retry points the fighters lose 8.7% against 0.5%.
3. **A reference fix reproduces the console's order.** The
   [Aurora V patch](../../../experiments/delta14/aurora-v.patch) keeps each
   face's live layer, replays the producers in actor-list order into a host
   form of the game's buckets, and adds the game's own shadows. On the
   paired rectangles (8,131 of 8,859 on the route, all 2,607 console
   sprites at the retries) it gives the console's coverage to within 0.1
   percentage points in every class. The widescreen run gives the same
   shares, measured inside the 4:3 view. The filtered order (one token per
   visible face, sprite, shadow, rope and layer run, keyed by texture slot
   and bucket) is identical to the console's on 4,382 of 4,461 route frames
   and 2,097 of 2,100 retry frames. Of 8,859 sprites and 5,520 shadows
   paired with the nearest console band group of the same slot, 8,853 and
   all 5,520 land within half a pixel. It costs 0.019 ms per presented
   frame.
4. **Five more differences change the picture.** Aurora IV draws without
   the impact screen shake, shows the scrolling layers on frames where the
   game hides them, draws ellipses where the game draws flattened
   silhouettes, leaves sprites unlit and draws actors one simulation step
   ahead of the console (§[4](#4-other-differences)). The patch corrects
   all but the lighting, which needs a hook removed from the runtime.
5. **The game's own draw producers can run in Aurora without changing
   play.** With the eight sprite, shadow, scene and layer producers
   restored, the interpreter reproduced every gameplay sample of the route
   and the retries, at about 1.0 ms more per 30 Hz step. A separate run
   (`--more-producers`) also restored five text entries and the stage
   lighting, with the same result. That makes a
   renderer that consumes the game's draw queue directly a practical target
   for the whole game (§[6](#6-a-renderer-for-the-whole-game)).

| Sprite pixels owned by scene geometry, paired rectangles | Aurora IV | Console | Aurora V patch |
|---|---:|---:|---:|
| Fighters (height 60 or more), route | 8.00% | 2.07% | 2.07% |
| Wide sprites: fallen bodies, pillars, debris, route | 26.48% | 1.05% | 1.06% |
| Small sprites: pickups, dust, torches, route | 3.56% | 2.22% | 2.15% |
| Fighters, retry points 1 to 5 | 8.68% | 0.52% | 0.51% |
| Fighter rectangles losing more than 2%, route | 4,135 | 291 | 291 |
| Rectangles paired, route | 8,105 of 8,836 | of 9,237 groups | 8,131 of 8,859 |

## 1. How the console orders a frame

[`actor_update_and_draw_list`](../../../src/n64/resident/render/actor_update.c)
walks the active actor list once per frame. Each actor calls one producer:
the scene tree for the camera-leaf actor, the scrolling layers, a rope strip,
or its sprite and then its shadow. Producers fill draw nodes and link them
with [`draw_submit_by_texture`](../../../src/n64/resident/render/draw_buckets.c),
which inserts a node before the first node of the same texture in its bucket
or else at the head. `draw_prepend_node` inserts at the head.
`draw_emit_buckets` then emits bucket 1023 first. No producer sets a depth
compare: faces use `0x0C084000`, sprites `0x0C087008` and translucent nodes
`0x00404240`. The order of the buckets is the whole depth test.

| Producer | Bucket | Source |
|---|---|---|
| Scene face | object layer × 32 + (sum of four view depths >> 4 >> 8009F718) | [`scene_clipped.c`](../../../src/n64/resident/render/scene_clipped.c) |
| Sprite | actor +EC + layer × 32 + (depth / 4 >> 8009F714) | [`sprite_bands.c`](../../../src/n64/resident/render/sprite_bands.c) |
| Shadow | same as its sprite, inserted before it | [`actor_sprite.c`](../../../src/n64/resident/render/actor_sprite.c) |
| Rope | min(depth / 4 >> 4, 31) + strip layer × 32 | [`actor_strip.c`](../../../src/n64/resident/render/actor_strip.c) |
| Scrolling layer piece | 1000, prepended | [`scene_layers.c`](../../../src/n64/resident/render/scene_layers.c) |
| HUD, text, inventory | 0 to 2 | `gameplay_hud.c`, `glyph_text.c`, `inventory_panel.c` |

In Temple both shifts are 4, the view rotation is the identity on every
step and the projection is a 320×240 frustum with a focal length of 256.
The layer is byte `+39` of each 72-byte scene record. It is not constant:
in the shaft the game moves objects between layers while you climb, so
the packaged value is wrong there. Faces are culled on integer screen
points and a zero area is kept, so nearly edge-on faces survive as slivers.

## 2. Measuring against the game itself

[`queue_probe`](../../../experiments/delta14/queue_probe.c) runs Temple twice
in lockstep from the owner's image. One instance keeps Aurora IV's hooks and
feeds [`visual.c`](../../../absolute-zero/game/visual.c) exactly as the
application does. The other re-enables the eight producers that the
production stage skips, so the recovered code fills the game's buckets; bucket
emission stays hooked, so the queue can be read after each step. The probe
compares the gameplay state of both instances on every step. It writes
coordinates, keys and identifiers only.

[`analyze.py`](../../../experiments/delta14/analyze.py) paints both orders on a
320×240 grid and counts, for each paired sprite, the pixels of its rectangle
that scene geometry owns at the end of the frame. A pair is an Aurora
rectangle and a console group of the same size, the console's nodes merged
by texture slot, at the nearest position; unpaired rectangles are not
counted, and the totals are in `results.json`. Rectangles include
transparent margins, so the shares are comparative, not silhouette
coverage. The grid is the 4:3 view, also for the widescreen run.
[`compare_order.py`](../../../experiments/delta14/compare_order.py) reduces both
orders to tokens and compares the sequences. A token is a tile or texture
slot and a bucket, not a unique node or actor: two faces with the same tile
in one bucket are interchangeable. Nodes that cover no pixel of the 4:3
view, and faces whose first corner triangle covers less than 8 square
pixels, are left out on both sides. Placement pairs each sprite or shadow
with the nearest console band group of the same slot.

The shipped probe restores eight producers. `--more-producers` adds the
five text entries and `actor_apply_stage_lighting` for a separate run; the
queue analysis above uses the default.

Aurora's projection already matched the console. On 446 sampled frames,
97.5% of the console's faces have an Aurora quad whose centre lies within
1.5 units; the rest fall on the shake frames or are slivers that Aurora
culls. Aurora's sprite rectangles had a median error of zero.

## 3. The Aurora V reference patch

[`aurora-v.patch`](../../../experiments/delta14/aurora-v.patch) applies to
`native/` at `5d3e198`. It is not applied in this PR. It changes no gameplay
file: the stage trace digest, the 11 media-free CTests and every alternate
path in `stage_paths` are identical with and without it.

| File | Change |
|---|---|
| `native/temple/painter.{c,h}` (new) | Host buckets with the console's insertion, prepend and emission rules, and the face and sprite key formulas |
| `native/player/temple.{c,h}` | Each `TempleQuad` carries its bucket key, tile ID, translucent flag and whether the 320×240 game would submit it. Faces use the console's integer culling. Objects that share a face table are walked together, as `scene_draw_camera_leaf` does. A `ScenePose` carries the live layer flags and live vertices |
| `native/temple/visual.{c,h}` | Records producers in actor-list order, uses the view offset at 802C0F6C (with shake), the pre-integration actor position at +38, sprite and rope keys, the scrolling-layer switch at 8009FBF0 and the flattened silhouettes. `StageView.order` lists every item in console order. `visual_classic` restricts the order to the 4:3 submission set |

The patch changes what the current presenter draws even before it switches
order: actors move to the pre-integration position, the camera follows the
shaken view offset, faces use the console's integer culling (keeping
slivers that Aurora IV dropped) and the scene uses live layers and
vertices. The order and silhouettes stay unused until Aurora V replaces the
background, `geometry(false)`, sprites and `geometry(true)` passes in
`temple_stage` with one loop:

```cpp
for (unsigned n = 0; n < v.order_count; ++n) {
    PaintItem item = v.order[n];
    switch (item.kind) {
    case PAINT_QUAD: draw_quad(v.scene->quads[item.index]); break;  // atlas, vertex tint
    case PAINT_SPRITE: draw_sprite(v.actors[item.index], white); break;
    case PAINT_SILHOUETTE: draw_sprite(v.silhouettes[item.index], IM_COL32(0, 0, 0, 192)); break;
    case PAINT_LAYER: draw_layer(v.layers[item.index]); break;
    case PAINT_ROPE: draw_rope(v.actors[item.index]); break;
    }
}
```

That loop is a sketch: this campaign did not build the SDL application. A
silhouette uses its sprite's texture with a black tint at alpha 192, and
the ellipse shadow goes. Keys come from the latest simulation sample, so
interpolated frames keep a stable order and only positions blend.

## 4. Other differences

| Area | Console | Aurora IV | Patch |
|---|---|---|---|
| Impact shake | Draws with the view offset at 802C0F6C, which shakes by up to 9 units for 16 steps at each of 6 impacts on the route | Uses the camera position at 80111E44, which does not shake | Uses the view offset |
| Actor position | View transform uses the position saved before the step's integration (+38) | Uses the integrated position (+2C): one step ahead, up to 44 screen units off during fast moves | Uses +38 |
| Shadows | The sprite's own image, black at alpha 192, squashed onto the floor sample (+0C); present on 3,621 of 4,461 route frames | Fixed ellipse for tall fighters | Silhouettes, including the 16-bit wrap that keeps a flipped fighter's shadow under it |
| Scrolling layers | Drawn only while 8009FBF0 is clear: 398 of 4,461 route frames | Always drawn behind the scene | Follows the switch |
| Rope | Textured strip, texture 16, actor palette | Brown rectangle | Keyed correctly; texture left to Aurora V |
| Sprite lighting | `actor_apply_stage_lighting` tints sprites from interpolated stage lights: channels 23 to 142, mean 69, where 128 is neutral | The hook skips it and sprites are drawn untinted | Not changed. Unhooking 80024F74 changed no gameplay sample on the route |
| Translucent sprites | Texture flags select one of four blends, alphas 128, 192, 64 and 32 | Opaque | Not changed |
| Scene faces | All Temple faces seen were opaque (`0x0C084000`) | Opaque | `translucent` flag recorded for other stages |
| Widescreen | Submits faces inside the 320×240 view only | Draws to ±256 by ±144 | Keeps the wider view; `classic` marks the 4:3 set |

The console's sprites are also split into horizontal bands to fit texture
memory. The bands do not overlap and a GPU needs none of them.

## 5. What still differs

* **Falling pillars.** During two pillar falls (steps 1461 to 1491 and
  2646 to 2659) 45 frames draw the falling pillar's faces at different
  screen points from the console. The scene records, live vertices and
  layer flags are byte-identical between the two instances, and the faces
  have the same depths. The cause is not yet identified.
* **Effects in their last frame.** Some effects are drawn and freed in the
  same step, so a sample taken after the step misses them: 79 sprite
  tokens on 16 frames at the opening jump.
* **Single faces.** Isolated faces near the culling threshold differ on 18
  further frames.
* **Six sprites** are more than half a pixel off, on steps 1875 and 1881.

These leave the coverage shares above unchanged to the precision shown.

## 6. A renderer for the whole game

The patch fixes Temple by re-deriving the producers' keys. Every other stage
adds producers of its own: models in range, particle emitters, water,
wall spikes that move single vertices, fire layers and stage gradients.
Re-deriving each one in host code repeats the problem this campaign found.
The probe shows the alternative works: with the producers running in the
interpreter, the game's own queue for each frame is available after the step
with no change to play.

| Step | Work |
|---|---|
| Aurora V | Apply the patch and the presenter loop. Unhook `actor_apply_stage_lighting` and multiply sprites by their vertex colours with the console's doubling. Add the four translucent blends. Texture the rope. |
| Queue renderer | Run the producers and read the 1,024 buckets after each step: view-space vertices, texture coordinates, colours, blend mode, texture and palette slots. Service `queue_image_upload` and `load_image_package` into host textures by slot. Draw nodes in order with one dynamic vertex buffer per frame, perspective from the frustum in `draw_begin_frame`, point sampling and no depth test. HUD, text and the inventory then come from the same queue. |
| High frame rate | Keep the order from the latest step. Interpolate camera and per-node positions only where a node has a stable identity (actor, object, face index). Leave shake, cuts and transitions unblended. The producers cost about 1.0 ms per step and the patched presentation 0.044 ms per frame on the measurement host. |
| Verification | Keep `queue_probe` as the oracle. Compare the host order with the console order on every route and retry, and add a GPU readback of node coverage once the queue renderer exists. RT64 and the Delta XII reference renderer remain the check for blending and texture filtering. |

## Reproduce

Build the media-free core twice and run the comparisons from the repository
root with your own clean image, read only:

```sh
ROM=/path/to/baserom.z64
cmake -S experiments/delta14 -B build/delta14 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/delta14 --target queue_probe
python3 experiments/delta14/prepare.py build/delta14-v/tree
cmake -S experiments/delta14 -B build/delta14-v -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNATIVE_DIR=$PWD/build/delta14-v/tree/native -DAURORA_V=ON
cmake --build build/delta14-v --target queue_probe
build/delta14/queue_probe "$ROM" --every 1 > build/delta14/aurora4.jsonl
build/delta14-v/queue_probe "$ROM" --every 1 --classic > build/delta14/aurora5.jsonl
python3 experiments/delta14/analyze.py build/delta14/aurora4.jsonl
python3 experiments/delta14/analyze.py build/delta14/aurora5.jsonl
python3 experiments/delta14/compare_order.py build/delta14/aurora5.jsonl
PYTHONPATH=tools python3 -m unittest tests.host.test_delta14 -v
```

Add `--retry N` for retry point N. `queue_probe "$ROM" --check --more-producers`
repeats the separate text and lighting run. Each full-route file is about
0.5 GB and stays under `build/`. `prepare.py` writes only a new directory or
one it marked before, and only while `native/` is still the `5d3e198` base.
