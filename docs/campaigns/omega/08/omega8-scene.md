# Omega VIII · Scene draw paths

Three global N64 functions add 2,568 bytes. All three ranges
have one return and no open or shared edges in the stock census. Ends
below exclude the next function.

| Start | End | Caller site | Bytes | GCC 2.7.2 |
|---|---|---|---:|---|
| [8001A3B0](../../../../src/n64/resident/render/scene_vertices.c) | 8001A60C | 8001A18C | 604 | -O2 -g |
| [8001A60C](../../../../src/n64/resident/render/scene_layers.c) | 8001A8E0 | 8001855C | 724 | -O2 |
| [8001ACF4](../../../../src/n64/resident/render/scene_clipped.c) | 8001B1CC | 8001A334 | 1,240 | -O2 -g |

## Layer sprites

Both historical N64 Trilogy and Windows MK3 final contain a screen test
in `MKOBJ.C` (`scrtst`). It subtracts a world origin and rejects objects
whose near or far edge just touches the outside bound. This is a useful
negative comparison. In MKMSZ the [actor pass](../../../../src/n64/resident/render/actor_update.c)
calls 8001A60C on the 0x200 path with a clear 8009FBF0 gate. This path
subtracts a layer origin and per-piece offsets, narrows to signed
halfwords and uses texture dimensions. **Touching any of the four
edges passes.** Do not port the historical predicate, list layout,
signature or name. No direct homolog was established.

* [80063E70](../../../../src/n64/resident/render/segment_wp_80063e70.c) publishes the offset
  table. [80063E90](../../../../src/n64/resident/render/segment_wp_80063e90.c) and
  [80063FC4](../../../../src/n64/resident/mixed/process_launch.c) assign it to actor +0x98.
  [80064788](../../../../src/n64/resident/render/segment_wp_80064788.c) updates the first eight
  origins. The draw loop uses all 17 offsets. An offset addresses a
  16-byte header, then 24-byte pieces until byte 3 is nonzero.
* This resolves the [incoming s3 question](../02/omega2.md) for the six
  identified initial files. All 73 pieces have recognized low nibbles.
  There are 59 opaque, five selecting 1, one selecting 2 and eight
  selecting 8. Nonzero nibbles trigger the [palette clear](../../../../src/n64/resident/render/scene.c)
  and a selector reload. A selector of 4 is also recognized by the code.
  Other nibbles retain s3, initially the caller's bits. Keep this state,
  including 32-bit address arithmetic, without inventing a default.
* The [checker](../../../../tools/traces/render/trace_scene_draw.py) verifies initial texture
  and nonzero-selector palette references against the indicated bank
  upload records. [8001C6D0](../../../../src/n64/resident/render/resources.c) sets the handle index
  to ID minus 128. Its pointer table at 802E71E0 indexed by the full
  ID aliases 802E73E0 indexed by that reduced value. The [band builder](../../../../src/n64/resident/render/sprite_bands.c)
  reads the initialized position pair, RGB, texture, palette, flags,
  key, alpha, mode and combine. Its color scaler preserves byte 3.
* File 42 requests texture 790 from bank 47. Bank 6E omits that image.
  [Fortress setup](../../../../src/n64/resident/unclassified/8001/fortress_start.c) still loads 42 on that path
  and selects [802EEDD0](../../../../src/n64/overlays/fortress/fortress_wp_802eedd0.c), which sets
  the skip gate. Slot 790 itself lies within the initialized table.
  No conclusion about later gate changes, resource lifetime or actual
  rendering on that path follows from file membership.

## Clipped faces

The [scene walker](../../../../src/n64/resident/render/scene_tree.c) passes the object, either 1
or the [verified global shift](../07/omega7-scene.md), the corresponding
tile table and a projection payload. The [parser](../../../../src/n64/resident/render/scene_parser.c)
installs independent face and color pointers at +4 and +8. The
[alternate emitter](../../../../src/n64/resident/render/scene_faces.c) now shares the post-dedup
[record view](../../../../src/n64/include/scene_geometry.h). The 17 inputs and all three
table paths follow [the earlier scene analysis](../07/omega7-scene-tree.md).

* Across 146,355 face references including shared meshes, each signed
  tile ID indexes the paired file after subtracting 0x800. Each of
  7,712 color-flag lookups reads the signed slot at entry +2. All
  resolve to IDs 130 through 196 in the corresponding image banks,
  inside the [0x48C-slot table](../../../../src/n64/resident/render/segment_wp_8001c98c.c).
  [Color scaling](../../../../src/n64/resident/render/color_scale.c) leaves the flag byte intact.
  The null-table path instead needs a valid direct texture ID. None
  of the paired files supplies evidence for using its biased IDs there.
* This emitter accepts a zero low-word cross product. It writes the
  header before culling and fills the visible node before the 999-node
  test. The [queue](../../../../src/n64/resident/render/draw_start.c) has a spare node at that limit.
  The four depth halfwords sum safely in a signed word.
* Starting from [the Omega VII trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122),
  GCC's allocation dump identified competition between the two
  induction cursors, projected corner and minimum X. Keeping the
  projection, first corner fields, palette and partial bounds live
  recovered all four without numbered bindings. The remaining changes
  separate the second blue and alpha stores and start the depth sum
  at the last corner. See the [constraint inventory](../../../register-constraints.md).

## Vertex projection

All five calls from [the scene walker](../../../../src/n64/resident/render/scene_tree.c) at
8001A18C, 8001A1E4, 8001A254, 8001A2BC and 8001A314 take a pointer
and count from paired arrays. The [deduplicator](../../../../src/n64/resident/render/segment_wp_8000353c.c)
supplies signed halfword triples. The checker bounds every original
mesh's vertex count by four times its face count, below 32,768.
The [arena](../../../../src/n64/resident/world/arena.c) allocates ten bytes per vertex before
the loop test, even at count zero. Both face consumers read the same
five halfwords at this stride.

The [earlier trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/118)
had 79 edits. Separate multiply and accumulate lines under the GCC
debug profile recover the floating-point schedule. The nine matrix
entries survive allocation, three in integer registers. The three
translation floats share one base after the matrix. Grouping the
divide with the screen products on a single line avoids an extra
instruction after the divide. All five conversions truncate to signed
word first and then keep its low half. The projection uses floating
coordinates before truncation, with depth clamped to at least 1.
This differs from [80070FD0](../../../../src/n64/resident/math/matrix_ops.c), which projects
integer components and adds the screen center.

### Conversion domain

The [matrix installer](../../../../src/n64/resident/math/segment_wp_800710f0.c) divides signed
halfwords by 4096. Each component of a matrix times a vertex therefore
has magnitude at most 3 × 8 × 32,768 = 786,432. For installed translations
of magnitude at most 2²² and a focal magnitude at most 400, even a depth
of 1 gives a screen magnitude at most 1,992,294,400. Both bounds are
representable in single precision and strictly inside signed word range.
[80071088 and 80070804](../../../../src/n64/resident/math/engine_math.c) install translations and
focal length from integers.

The [checker](../../../../tools/traces/render/trace_scene_draw.py) tests a sufficient input
domain for those bounds, including the extra rotations before projection.

* For the 17 files the largest initial translation is 50,876. The
  32-byte [animation frames](../../../../src/n64/resident/render/scene_frames.c) reach
  47,107. For [relative](../../../../src/n64/resident/render/scene_frames.c)
  [playback](../../../../src/n64/resident/render/scene_frames.c), the maximum absolute
  origin plus the span of all frame translations per axis in the
  same file bounds every such combination by 97,763.
* Allow a camera translation and an auxiliary actor position of
  up to 65,536 per component after shifting actor coordinates, and
  auxiliary scale magnitude at most 0x100 in 8.8 fixed point.
  The largest tree endpoint is 50,876. The five auxiliary files have
  initial translations at most 1,633 and no frames. For examples see
  [Bridge](../../../../src/n64/resident/world/stage_start_w1.c), [Fortress](../../../../src/n64/resident/unclassified/8001/fortress_start.c)
  and [8006F870](../../../../src/n64/resident/render/segment_wp_8006f870.c).
* Each [rotation](../../../../src/n64/resident/math/view_vector.c) multiplies a component bound
  by at most 24, allowing the full signed Q12 coefficient range.
  On the auxiliary path apply this factor before adding the actor and
  camera, then once more for the view. On the primary path apply it
  once after the camera offset. The largest resulting bound is
  4,086,336, below 2²².
* The test covers focal values 200, 256 and 400 seen in the [stage
  initialization](../../../../src/n64/resident/world/stage_view_init.c) and [Wind event](../../../../src/n64/overlays/wind/wind_event.c).
  These are explicit preconditions. Tree endpoints do not clamp the
  camera. This calculation does not exhaust all camera motion, runtime
  actor changes, [focal blends](../../../../src/n64/resident/math/segment_wp_8003baf0.c) or
  out-of-range floating exceptions.

## Reproduction

Run with the private USA Rev. 0 ROM. The 27 projection cases use
the stock installers, projection and arena with no stubs. They compare
a single-precision model with all five fields for fractional inputs,
clamped depth, halfword narrowing and the extreme Q12 coefficients.
The 128 synthetic layer cases
retain the palette clear and stop sprite processing at 8001E578.
They test all 16 nibbles with incoming index 3 and distinct synthetic
mode values. The 96 clipped cases use collapsed faces, both table
paths, three shifts and queue counts 998 and 999. These checks do not
establish invalid-input safety, full gameplay reachability or GPU
output. The selected 25 units produce 57 exact outputs.

```sh
python3 tools/run_trace.py scene_draw "$ROM"
python3 tools/trial.py "$ROM" scene_layers scene_clipped scene_tree scene_faces \
  actor_update actor_sprite scene_parser sprite_bands draw_start scene color_scale \
  segment_wp_8000353c segment_wp_8001c98c process_launch segment_wp_80063e70 \
  segment_wp_80063e90 segment_wp_80064788 scene_vertices arena engine_math \
  segment_wp_800710f0 view_vector segment_wp_800380ec segment_wp_800382dc \
  segment_wp_80038488
python3 tools/register_constraints.py
```
