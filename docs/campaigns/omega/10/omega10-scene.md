# Omega X · Resident scene and presentation

## Two horizontal strips

Global 80023180–8002365C and 8002365C–80023A98 add 1,244 and
1,084 bytes to [scroll_panels.c](../../../../src/n64/resident/ui/scroll_panels.c).
[Book playback](../../../../src/n64/resident/ui/panel_book.c) selects them on times −5 and −6.
The names describe observed behavior. Both draw a 256-pixel image
next to a narrower strip, with a shared palette, text and four masks.
Each iteration waits two ticks. A new press of bit 2 can end either loop.

The [Omega hold](../01/omega.md) concerns a halfword store through a possible
−1 texture index. The [Omega VII resource argument](../07/omega7-render.md)
extends to both routines. They only run under the same stock dispatcher,
which resets storage and removes competing controllers. Both acquire
exactly twice before entering the draw loop. Even allowing all 256
palette buffers, the larger pair needs only (256 + 96) × 120 bytes
after width rounding. Both slots are released on either exit before
another page can acquire. The second slot is live at each draw-width
store (80023240 and 80023738). This does not assign an owner to
802E83E8 or change the unchecked failure behavior.

The extended [stock probe](../../../../tools/traces/inventory/trace_panel_resources.py) checks
that book 10 pages 3–6 are the only −5 dispatches. This accounts for
every path through the switch with no default initializer. The offsets
run 0→117, 117→117, 117→60 and 60→0 respectively. Only page 7 selects
−6 and advances 0→145. In addition to the previous forward and rewind
runs, the probe takes these five pages to timeout, checking both live
slots, second widths 44 or 72 and all 6,000 draw coordinates. The
extra run saw 26 allocations over 17 pages and a 64,000-byte peak.
The same rendering, decoding and button models as Omega VII apply.
This is evidence for the stock script and exclusive playback phase,
with successful loads. It does not establish hardware timing or safe
failure for arbitrary allocator states.

Recheck with `python3 tools/run_trace.py panel_resources "$ROM"` and
`python3 tools/trial.py "$ROM" panel_book scroll_panels`.
Both translation units match at ordinary GCC 2.7.2 -O2. Keeping the
left image origin in a local avoids introducing a separate induction
variable. Initializing y before the page switch preserves its spill.

## Opponent camera

[800167D8–80016B10](../../../../src/n64/resident/world/opponent_camera.c) adds 824 bytes at
GCC 2.7.2 -O2. The process spawned as class 0x51 sets the horizontal
limits to one position. Scale follows half the horizontal separation
shifted right seven, clamped to the launch range. The first scale
decrease switches the easing shift from 4 to 3 and the player-relative
radius shift from 5 to 7. Stage 9 with selector at least 8 applies
another ±0x4C500 clamp. A zero halfword at opponent controller +654
after waiting resets the scale and releases the two flags.

### Lookup precondition

The [earlier trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122)
lacked evidence for the last lookup. This is the stock contract for
the active fighter phase, with successful setup and allocation.

* All three addresses are built by [8000B8A0](../../../../src/n64/resident/ai/segment_wp_8000b8a0.c).
  Kind 12 supplies 600–750, kinds 11, 27 and 29 supply 512–800,
  and 13, 28 and 19 supply 512–600. Player and secondary launches
  via 80028EAC use kinds 4 and FFFF, and 8002F00C uses 8.
  The alternate 8002F264 calls the nonreturning current exit first.
* For [80071B20](../../../../src/n64/resident/actors/character_spawn.c), the
  [ordinary spawn](../../../../src/n64/resident/unclassified/8007/segment_wp_800719f0.c) skips occupied
  and queued classes. The slot limit at 800A5F50 starts at two.
  Its four observed direct stores use one (Water and Fire) or two
  (Wind and Earth). The queued 0x71/72 therefore maps to 2/3,
  tightening the general 2–5 normalization in the Randomizer Wiki
  [enemy analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md).
  The other four references use 0x71 (800658DC, Water 802ECF3C,
  Wind 802ED858) or class 3 with kind 7 (800635F4). Each fighter
  publishes its actor before restart. The player is installed by
  [8002ECF4](../../../../src/n64/resident/actors/segment_wp_8002ecf4.c) in stage setup.
* [Clone](../../../../src/n64/resident/mixed/controller.c) inserts the camera directly after
  the fighter with a one-tick wait. Normal dispatch advances to this
  child on the fighter's yield. The class scan excludes the camera
  itself and sees the still-linked fighter or an earlier class 2.
  In particular kind 29 can first insert a class-2 companion that
  inherits the same actor. Selection is **by class priority**, even
  when it differs from the spawning controller.
* No further searches occur. The saved controller is a slot of the
  resident pool. After each wait the halfword test precedes reuse
  of either actor. An active selected slot and live player remain
  required while the health word is nonzero. The explicit removals
  in 8003E5F8 and the [amulet path](../../../../src/n64/multi_scope/special.c) can end the
  camera separately. This does not predict timing, behavior after
  exceptional unlinking or reuse, or prove arbitrary pool states safe.

Run `python3 tools/run_trace.py opponent_camera "$ROM"` and
`python3 tools/trial.py "$ROM" opponent_camera segment_wp_8000b8a0`.
The probe checks references and direct store immediates, then follows
the original selector, constructor, restart publication, clone, lookup
and camera code for all seven kinds and both slots. It supplies actors,
models restart boundaries and changes positions at waits. Package and
animation work, audio and context switches are outside the slice.
Both sides of the stage gate give 28 cases and 168 updates. Computed
aliases are outside the store screen. The [constraints](../../../register-constraints.md)
introduce no instructions or incoming state.

## Raw actor quads

Global [80019228–80019C24](../../../../src/n64/resident/render/model_quads.c) adds 2,556 bytes with
GCC 2.7.2 -O2 -g. The [Omega VII experiment](https://github.com/smeagol44/MKMSZ-Decomp/pull/118)
provided the working order of operations and started at 600 edits.
The [standalone helpers](omega10-resident.md#three-view-helpers-fill-the-interval-before-the-queue-copies)
independently explain all three geometric operations. The matching
caller at [80019114](../../../../src/n64/resident/render/scene_model.c) passes a live actor model,
shift six and a null tile table. This is the only known call.

### Record and draw contract

* The [model](../../../../src/n64/include/scene_model.h) advances by one 36-byte RawFace
  and four RGBA words per iteration. The raw format shares the
  [pre-indexing layout](../../../../src/n64/include/scene_geometry.h). Stage geometry
  [deduplication](../../../../src/n64/resident/render/segment_wp_8000353c.c) overwrites those triples.
  The +0x18 transform supplies rotation and translation to the caller.
  Byte +0x39 contributes a layer scaled by 32.
* [800710F0](../../../../src/n64/resident/math/segment_wp_800710f0.c) installs nine Q12 coefficients
  as floats and two flags per coefficient. Only the first three
  corners use the zero and unit shortcuts. Clamp Z to 1 before
  projection. Reject projected signed area ≤0 using unrounded floats.
  The fourth corner always uses the full matrix. The visible quad
  keeps the unprojected, transformed positions.
* The halfword at +6 selects the texture, +14 the palette. Packed UVs
  at +22, +30, +32 and +34 give S in the low byte and T in the high
  byte, each scaled by 32. Bit 1 of the first color's low byte selects
  the texture mode and alpha tables. Otherwise use 0x0C084000 and 255.
  Each vertex copies the source color then overrides only alpha.
  [DrawQuad](../../../../src/n64/include/draw_queue.h) provides aligned packed and component
  views of the same four records. XY is also an aligned union in the
  stack scratch. Existing consumers retain the field-wise view.
* Add the four **narrowed signed** depths, shift right four and then
  by the caller's shift, add the layer contribution and mask to ten
  bits. The last node is writable even at count 999. Only smaller
  counts link it before the first matching texture or at the head.
  The alternate path looks up a signed slot at table +4 plus eight
  times the biased texture index, plus two. It stores the original
  selector in the node.

### Numeric limits

For a sufficient domain, assume installed translation magnitudes at
most 2³⁰, focal magnitude at most 400 and ordinary live faces, textures
and queue state. Three products of signed short input with signed Q12
have sum bounded by 786,432. Even the bound plus 2³⁰ is a representable
single-precision number below 2³¹. Depth is at least 1 for projection,
so the area computation also stays in float range. Only the transformed
positions undergo word conversion. The caller gates X and Y at ±8,500,
but has no equivalent check for Z. These are explicit sufficient
conditions, without a proof for arbitrary actors or matrix producers.
As elsewhere, the caller must also keep the earlier fixed-point matrix
composition within its own valid conversion domain.

Run `python3 tools/run_trace.py raw_model "$ROM"` for the linked
[stock exercise](../../../../tools/traces/render/trace_raw_model.py). The 128 cases compare
the live code with the separately emitted helpers and include 200
matrix-sweep quads. With a real builder, identity rotation and synthetic
Z=32,767, the far edge 32,847 becomes −32,689. A direct conversion from
float to short would be undefined here. The probe's non-null tile cases
are synthetic and establish no extra caller.

### Matching lessons

The fourth transform in its own static inline helper prevents GCC
from hoisting the matrix address into a saved base. All reads now use
the installed array directly. The inline winding helper retains the
three depth values while reloading X/Y on the accepted path. Inspect
the first 0x18 stack bytes for the three narrowed positions and the
next three 16-byte vector slots for transformed floats. The last
eight local bytes carry no identified value.

Keep the first multiplication on the coefficient declaration line
and the next two accumulations on one new line in each Y/Z block.
Those debug boundaries reproduce the assembler's floating-point
stalls. For narrowing, a direct explicit word cast and store changed
the register schedule. A short-returning inline helper with a word
cast gives GCC a separate halfword temporary in its intermediate
representation. This recovers the schedule and preserves the necessary
word-first conversion. The [register inventory](../../../register-constraints.md)
lists the remaining explicit bindings. All inputs are defined in C.

Recheck the matched units and packed layout consumers with the following
commands from the repository root.

```sh
python3 tools/trial.py "$ROM" scene_model model_quads segment_wp_800710f0 engine_math matrix_ops view_vector \
    $(grep -lE '(draw_queue|inventory_panel)\.h' src/*.c | sed 's@src/@@;s@\.c$@@')
python3 tools/run_trace.py display_contracts "$ROM"
python3 tools/run_trace.py draw_helpers "$ROM"
python3 tools/run_trace.py scene_draw "$ROM"
python3 tools/run_trace.py raw_model "$ROM"
python3 tools/register_constraints.py
```
