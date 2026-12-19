# Omega VIII · Scene draw paths

Two global N64 leaf/dispatcher ranges add 1,964 bytes. The caller passes
all listed parameters and discards the result. Both single-frame bodies
have one return and no open or shared edges in the stock census. Ends
below exclude the next function.

| Start | End | Caller site | Bytes | GCC 2.7.2 |
|---|---|---|---:|---|
| [8001A60C](../src/scene_layers.c) | 8001A8E0 | 8001855C | 724 | -O2 |
| [8001ACF4](../src/scene_clipped.c) | 8001B1CC | 8001A334 | 1,240 | -O2 -g |

## Layer sprites

Both historical N64 Trilogy and Windows MK3 final contain a screen test
in `MKOBJ.C` (`scrtst`). It subtracts a world origin and rejects objects
whose near or far edge just touches the outside bound. This is a useful
negative comparison. In MKMSZ the [actor pass](../src/actor_update.c)
calls 8001A60C on the 0x200 path with a clear 8009FBF0 gate. This path
subtracts a layer origin and per-piece offsets, narrows to signed
halfwords and uses texture dimensions. **Touching any of the four
edges passes.** Do not port the historical predicate, list layout,
signature or name. No direct homolog was established.

* [80063E70](../src/segment_wp_80063e70.c) publishes the offset
  table. [80063E90](../src/segment_wp_80063e90.c) and
  [80063FC4](../src/process_launch.c) assign it to actor +0x98.
  [80064788](../src/segment_wp_80064788.c) updates the first eight
  origins. The draw loop uses all 17 offsets. An offset addresses a
  16-byte header, then 24-byte pieces until byte 3 is nonzero.
* This resolves the [incoming s3 question](omega2.md) for the six
  identified initial files. All 73 pieces have recognized low nibbles.
  There are 59 opaque, five selecting 1, one selecting 2 and eight
  selecting 8. Nonzero nibbles trigger the [palette clear](../src/scene.c)
  and a selector reload. A selector of 4 is also recognized by the code.
  Other nibbles retain s3, initially the caller's bits. Keep this state,
  including 32-bit address arithmetic, without inventing a default.
* The [checker](../tools/trace_scene_draw.py) verifies initial texture
  and nonzero-selector palette references against the indicated bank
  upload records. [8001C6D0](../src/resources.c) sets the handle index
  to ID minus 128. Its pointer table at 802E71E0 indexed by the full
  ID aliases 802E73E0 indexed by that reduced value. The [band builder](../src/sprite_bands.c)
  reads the initialized position pair, RGB, texture, palette, flags,
  key, alpha, mode and combine. Its color scaler preserves byte 3.
* File 42 requests texture 790 from bank 47. Bank 6E omits that image.
  [Fortress setup](../src/fortress_start.c) still loads 42 on that path
  and selects [802EEDD0](../src/fortress_wp_802eedd0.c), which sets
  the skip gate. Slot 790 itself lies within the initialized table.
  No conclusion about later gate changes, resource lifetime or actual
  rendering on that path follows from file membership.

## Clipped faces

The [scene walker](../src/scene_tree.c) passes the object, either 1
or the [verified global shift](omega7-scene.md), the corresponding
tile table and a projection payload. The [parser](../src/scene_parser.c)
installs independent face and color pointers at +4 and +8. The
[alternate emitter](../src/scene_faces.c) now shares the post-dedup
[record view](../src/scene_geometry.h). The 17 inputs and all three
table paths follow [the earlier scene analysis](omega7-scene-tree.md).

* Across 146,355 face references including shared meshes, each signed
  tile ID indexes the paired file after subtracting 0x800. Each of
  7,712 color-flag lookups reads the signed slot at entry +2. All
  resolve to IDs 130 through 196 in the corresponding image banks,
  inside the [0x48C-slot table](../src/segment_wp_8001c98c.c).
  [Color scaling](../src/color_scale.c) leaves the flag byte intact.
  The null-table path instead needs a valid direct texture ID. None
  of the paired files supplies evidence for using its biased IDs there.
* This emitter accepts a zero low-word cross product. It writes the
  header before culling and fills the visible node before the 999-node
  test. The [queue](../src/draw_start.c) has a spare node at that limit.
  The four depth halfwords sum safely in a signed word.
* Starting from [the Omega VII trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122),
  GCC's allocation dump identified competition between the two
  induction cursors, projected corner and minimum X. Keeping the
  projection, first corner fields, palette and partial bounds live
  recovered all four without numbered bindings. The remaining changes
  separate the second blue and alpha stores and start the depth sum
  at the last corner. See the [constraint inventory](register-constraints.md).

## Reproduction

Run with the private USA Rev. 0 ROM. The 128 synthetic layer cases
retain the palette clear and stop sprite processing at 8001E578.
They test all 16 nibbles with incoming index 3 and distinct synthetic
mode values. The 96 clipped cases use collapsed faces, both table
paths, three shifts and queue counts 998 and 999. Neither test
establishes invalid-input safety, full gameplay reachability or GPU
output. The selected 17 units produce 32 exact outputs.

```sh
python3 tools/trace_scene_draw.py "$ROM"
python3 tools/trial.py "$ROM" scene_layers scene_clipped scene_tree scene_faces \
  actor_update actor_sprite scene_parser sprite_bands draw_start scene color_scale \
  segment_wp_8000353c segment_wp_8001c98c process_launch segment_wp_80063e70 \
  segment_wp_80063e90 segment_wp_80064788
python3 tools/register_constraints.py
```
