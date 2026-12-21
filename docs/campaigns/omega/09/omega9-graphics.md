# Omega IX · From scene files to display buffers

These are project descriptions of **global** USA Rev. 0 entry points.
The [reviews](../../../../config/semantics/graphics.tsv) and [contracts](../../../../config/contracts/graphics.tsv)
keep the evidence for each claim. The measurements cover ordinary stock paths
and explicitly bounded synthetic inputs. They do not supply original symbols.

## Who releases which buffer?

Two independent pairs of slots coexist. The [setup](../../../../src/n64/resident/render/display_setup.c)
and [submission analysis](../07/omega7-early.md) establish the strides.
The [new probe](../../../../tools/traces/platform/trace_display_contracts.py) deliberately pairs
list 0 with framebuffer 1, then list 1 with framebuffer 0.

| Resource | Acquisition | Use | Release |
|---|---|---|---|
| Command list at 802C1B38, stride 0x14 | 800008E4 clears +0xC and installs +0 as the write cursor. Reselecting resets the cursor. | 800009AC publishes the index and byte length at +8. 80001228 copies +0 and +8 to the graphics task at +0x30 and +0x34. | 80000B6C writes 1 through 802C1B44, the +0xC interior alias. An actual SP yield retains the list. |
| Framebuffer at 80111FE0, stride 8 | 80000F4C clears +4 on the first available record. | 80001228 converts +0 to the physical address in the command stream. 80000C5C passes the virtual address to VI. | 80000E24 detects a change of displayed address and releases the **previous** slot by setting +4. |

The latter record appeared under both `PakSlot` and `Seg8`. The addresses
start at 80300000, spaced by 0x25800 bytes, consistent with 320 × 240 × 2.
The observed address transfer, swap and release are the decisive evidence.
Two separate checks are needed before a new pending list can run. The previous
list must be free of SP work and the framebuffer index awaiting DP must be clear.

[Thread 4](../../../../src/n64/resident/render/segment_wp_80000a70.c) receives tokens 1, 2 and 5 for SP,
DP and pre-NMI respectively. Setup binds OS events 4, 9 and 14 to those
values. Token 3 comes from VI once per retrace. The [SDK catalogue](../../../../config/sdk_external.tsv)
identifies the event setters, yield request, yield status check, message send
and VI swap. The [scheduler wakeup](../../../../src/n64/resident/mixed/controller_io.c) posts token 4,
which runs 80000F4C. Audio from [8007D3FC](../../../../src/n64/resident/audio/8007d/audio_8007D3FC.c) can request
a graphics yield. On SP notification the graphics task might already have
finished. Only a task that yielded should restart after the audio task finishes.

[Input setup](../../../../src/n64/resident/platform/input_setup.c) registers a callback address via 80000F3C.
The handler for token 3 calls it when the TV type is nonzero. TV type zero
gets [thread 8](../../../../src/n64/resident/render/segment_wp_80000b20.c) and a separate timer queue.

The probe starts from synthetic slot contents. It executes the stock handlers
in a prescribed order with a synthetic audio task, intercepting message sends,
task launches, SP yield requests and status, and VI address queries and swaps.
Both yield outcomes are tested on each pairing. It bypasses mode reconfiguration,
the frame callback and new audio production. This establishes local control
and data flow, without exercising actual interrupts or proving race safety.

## Filling and submitting a draw node

The [Wiki registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
calls 8002018C a render-node allocator.
The [HUD notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md)
identify the submission site and the texture and palette selectors.
Stock code separates the operations. **8002018C only reads the cursor.**
The producer fills the writable record. Successful submission advances
the cursor by 0x58. Each [frame slot](../07/omega7-draw-start.md) has 1,000
records but at most 999 become linked. The last slot remains writable.
The submitter reads the count at **802E8234**. The registry's 802F8234
in the scene-emitter note differs from the N64 instruction operand.

For a key with high bits set, the synthetic test seeds bucket 7 with
two different textures. 80017E80 and 8001EAE4 insert immediately before
a matching second node or at the head on a miss. 8001EBB8 always prepends.
The test exercises all three entries with and without a texture match at
counts 998 and 999. The two searching functions have different linked
hashes. Their shared behavior supplies no evidence of a historical name.

[8001EC20](../../../../src/n64/resident/render/draw_buckets.c) runs the optional brightness pass
before the [three renderer paths](../02/omega2-resident.md). At 8001D754 the old
local color view began at +0x10 with RGB at +4. This matches the node's
vertex base +8 and each vertex's RGB at +0xC. Four scale values exercise
all twelve channel bytes and preserve the rest of the node, including alpha.
The [cursor sprite](../../../../src/n64/resident/render/segment_wp_8001d520.c) and [text](../../../../src/n64/resident/render/glyph_text.c)
both submit kind 2. The second argument of 8001D520 selects a palette.
The key passed to submission is zero. The separate numeric text wrappers
retain their address names because apparent multi-digit behavior is unresolved.

## Scene records and transform arithmetic

The [parser](../../../../src/n64/resident/render/scene_parser.c) supplies four raw corners per 36-byte
face to the [index builder](../../../../src/n64/resident/render/segment_wp_8000353c.c). It replaces
each XYZ triple with an index and two texture coordinates shifted left five.
The [projector and emitters](../08/omega8-scene.md) use the resulting six-byte
vertex and ten-byte projected layouts. The [camera-leaf traversal](../07/omega7-scene-tree.md)
still carries the original saved-register state through a skipped projection.

The [playback view](../../../../src/n64/include/scene_playback.h) covers the 32-byte frame
variant only. The five resident playback routines share a 0x48-byte
object stride, transform at +0x18 and frame count at +0x3A. The four
single-step entries store their index on the target. A distinct source
sets the loop bound and supplies translation relative to **frame 1**.
The [gate callers](../../../../src/n64/overlays/temple/temple_gates.c) consume the returned step.
The synthetic test covers forward and reverse, a normal step and wrap,
and direct, same-ID and different-ID paths. Different-ID cases give
the target its own count and no usable frame pointer.

A full revolution has 4,096 angle units. The two sine and two cosine
wrappers preserve separate entries. Quarter-turn outputs agree with
the [rotation constructors](../01/omega-matrix.md) and [circular motion](../../../../src/n64/overlays/water/water_orbit.c).
All 1,024 signed table words at 800A4E30 differ from the corresponding
Q12 tangent by less than one unit. The search at 80071394 uses a strict
upper bound and returns **positive** 1024 even for a sufficiently negative
slope. Eight directional cases test the inverted second axis and quadrant
offsets at 80003158. Axis projection at 80027E90 uses the low product
word before the arithmetic shift. Twelve cases include wrapping products.
Keep the signed quotient domain and target right-shift behavior. The
[PS1 comparison](../08/omega8-projection.md) separately constrains the split
transform and the range checks.

## Reproduce

Use the research environment and privately supplied images. The first
two commands use only the N64 ROM. The third also needs the PS1 input.
These are CPU-level checks. They make no claim about final GPU output.

```sh
python3 tools/run_trace.py display_contracts "$ROM"
python3 tools/run_trace.py scene_draw "$ROM"
python3 tools/run_trace.py projection "$ROM" "$PS1"
python3 tools/register_constraints.py
```
