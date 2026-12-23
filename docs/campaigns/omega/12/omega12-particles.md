# Omega XII · Particle model lifecycle

Global 80039564–8003A2E4 is a 3,456-byte GCC match. The incoming
census at 5f16fbc has a single unshared range. Its three open calls
correspond to the emitter callbacks in [Omega XI](../11/omega11-process.md).
The paired PS1 process is 8005548C. The name
[run_particle_emitter](../../../../src/n64/resident/actors/particle_emitter.c) is descriptive.

## Actor publication and failure

After waiting four ticks this process gets a shared descriptor from
controller +6F4. It allocates one arena payload, threads a free list
and builds a 72-byte model at sp+28 in the controller frame. It requests
one actor regardless of capacity. The original null test at 800398B0
comes **after** the following operations.

| PC | Access |
|---|---|
| 80039874 | Save allocation result A at sp+7C |
| 80039880 | Word store of A+108 to A+7C |
| 80039888 | Publish A at current controller +6E0 |
| 8003988C | Word store of the model address to A+98 |
| 80039894 | Halfword store of 0x80 to A+8C |
| 800398A0 | Store halfword 4 at model +38 in the branch delay slot |
| 800398A8 | Repeat with 1 at stage zero, otherwise 4 |

Offsets in the table are hexadecimal. The three accesses based on A
use [target-specific address arithmetic](../../../../src/n64/include/target_access.h).
The initial actor and stage snapshots preserve the order across the
volatile stores. No early exit or extra null test has been inserted.

The [probe](../../../../tools/traces/actors/trace_particle_emitter.py) runs the original
allocator with one or zero free actors and a nonempty active list.
It decodes store operands before execution. With page zero protected
against writes and the free list empty, Unicorn stops at 80039880
attempting to store 0x108 at 0x7C. The arena and model already exist.
The controller still points to its previous actor. With a writable
low page the stores complete. The branch then skips both insertion
and the countdown test. [Removal](../../../../src/n64/resident/mixed/actors.c) searches the
nonempty list for zero, misses, and leaves the list intact. These are
synthetic access tests. Neither the occurrence of exhaustion in play
nor a writable page zero on hardware follows.

On success the model address stays in the linked actor during waits.
Normal termination removes the actor before controller exit. The actor
word in the controller is left intact. No arena rewind is performed.
This establishes neither safe external removal of a suspended controller
nor exclusive access to the descriptor. The two seven-emitter groups in
[Wind setup](../../../../src/n64/overlays/wind/wind_stage_events.c) and its [encounter](../../../../src/n64/overlays/wind/wind_encounter.c)
belong to different selector branches. Their existence alone does not
demonstrate concurrent reuse.

## A skipped update and a final visible key

A retained node steps even when its signed tick count equals lifetime.
When the head expires, 80039A90–80039AB0 promotes its successor and
branches directly to 80039AE0. This skips the successor's expiry test
and step but **still draws its quad**. An interior removal instead
resumes from the predecessor. In a synchronized group of three over-age
nodes the middle node therefore survives one extra model submission.

The model uses the low bytes of texture draw width and height minus
one. The signed position triples shift right three. The stepped age
selects an adjacent pair among four RGB and extent keys. Bits 8–11 of
the quotient choose the pair, saturating at pair two, and the low byte
weights the second key out of 256. The same interpolated side length
extends both axes. The color helper brightens all four vertices afterward.
Reaching the nominal lifetime can select the next pair, so the test
covers all three arms even with only two or three declared keys.

The test reads the 20 paired records identified in XI and runs their
N64 callbacks and model paths. It forces a cohort of three, a fixed
random word and a bounded countdown. Wait boundaries are observed
without running other controllers. It checks face coordinates, texture
flags, palette, UVs, RGB, list order and unlinking. No visible effect
or launch of every descriptor in play is assumed.

```sh
python3 tools/run_trace.py particle_contracts "$ROM" "$PS1_ZIP"
python3 tools/run_trace.py particle_emitter "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" particle_emitter
```
