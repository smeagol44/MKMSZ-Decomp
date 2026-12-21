# Platform boundaries and native PC feasibility

**Decision proposed for review.** Keep one repository and three explicit
platform identities. Preserve the N64 reconstruction as a reference.
Give PS1 a separate build and analysis path. Reserve PC for future work
on Linux and Windows. It has no executable, runtime or shared-engine
dependency today. [Working entry points](targets.md) and
[the source audit](engineering.md) accompany this proposal.

## Alternatives

| Option | Strength | Cost and reason for the decision |
|---|---|---|
| Branch or fork per platform | Independent release cadence and clean native toolchains | Low startup cost. Ongoing cherry-picks and divergent metadata make it harder to reproduce a paired experiment. Reject while the same reviewers maintain all evidence. |
| Move everything into a shared core with compile-time platform switches | A single apparent implementation of each system | High initial cost across 1,079 C units, include paths, compiler selectors, linker manifests and historical commands. Conditionalized layouts can silently change offsets. Reject until contracts are demonstrated. |
| Keep the console layouts, add separate platform workflows and extract shared components by evidence | Existing projects and commands keep working. Each domain can advance independently. | Low initial cost. Some tools and declarations remain duplicated. Future extraction needs two independent consumers, ownership and regression evidence. Recommended. |
| Run generated guest code under a host compatibility layer | Could preserve guest addresses and provide a differential reference before all algorithms are understood | Adds a dispatcher, service emulation, overlay lifetime and asset dependencies. Useful as a comparative experiment. A poor basis for assuming maintainable native source. Defer. |

### Directory ownership

| Location | Rule and timing |
|---|---|
| Root Makefile, src, asm, config and tools | Keep the N64 layout and current paths. Only the N64 chain produces matching measurements. Keep GCC, IDO, relocation, BSS and SDK choices here. |
| ps1, ps1/ghidra and ps1/task3 | Keep media validation, PS-X EXE reconstruction, sector and Ghidra analysis together. N64 requires Python. Only PS1-specific packages and the JDK are optional for N64. |
| tests and ps1/test_* | Keep synthetic tests close to current owners. Separate host diagnostics, private media checks and evidence generation in CI. |
| build and an external private analysis directory | Existing build outputs are disposable. Use isolated worktrees or distinct jobs. Preserve large Ghidra projects outside make clean. |
| Future targets/pc and tests/host | Create only after review. Own OS, window, timing, device, file and build integration. The matching compilers must never include host device headers. |
| Future shared/formats or shared/logic | Start with a second proven consumer. Accept bounded byte spans or typed values, explicit widths and documented error semantics. No ambient console globals, game addresses, SDL types or Ghidra dependency. |

Keep Make as a small dispatcher. Do not replace the period toolchain
with CMake or combine host and console flags. A future host build can
use CMake presets for Linux and Windows behind its own goal if the team
chooses it. Split the Makefile into includes only when target recipes
begin to duplicate policy. Stage any eventual path changes one subsystem
at a time with compatibility goals, clean builds and historical replay.

### Evidence and input boundaries

Use a tuple of platform, media digest, resident or stage scope and address
for functions. For resources include package and local selector. Resolve
a reference only inside its owning image. The N64 overlay base is
802ECE30. The PS1 stages reuse 80130FF8. Even within PS1 the historical
[validation table](../ps1/task3/validation.tsv) uses 80133500 for both
Bridge and Fire with different N64 partners. A global address dictionary
would silently collapse them. Only eight stage IDs have the documented
translation in the [PS1 map](../ps1/README.md#runtime-layout-and-overlays).

Keep a pinned oracle panel, live candidate rankings and semantic signoff
as distinct records. [Task 3](../ps1/task3/README.md) provides scoped
leads. Validate boundaries, ABI, control flow, reads, writes, observed
calls and unusual cases on each machine. Matching effects under stubs
alone cannot transfer a struct or prove equivalence. The panel's 15
oracle rows remain the only seeds for that workflow. Never seed a
fresh ranking as if it were independently verified.

Media flow should be local and one-way. Authenticate the user's input,
identify platform and revision, validate ranges and compression, then
build disposable outputs under a revision-specific cache. Reuse the
[N64 layout checks](../tools/layout.py) and [PS1 input validation](../ps1/ghidra/psx_analysis.py).
Keep the original intact. A future PC importer must reject traversal,
truncation, case collisions and stale caches. Preserve separate global
and stage-local resource indices as documented in the
[canonical overlay research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/ROM-Overlay-and-Resource-Map.md).
Only version source, synthetic fixtures, schemas and reviewed evidence.
No extracted packages, disc sectors, compiled assets or project databases.

## Native PC feasibility

A native target is plausible as a sequence of verified subsystem
replacements. There is insufficient evidence to estimate a full port.
The hard problems are observable game state at context changes, lifetime
of references into reused memory, and reconstructing device behavior.
Changing compiler flags cannot solve them. Matching percentage is a
poor effort estimate for these dependencies.

### Dependency map

| Work | Depends on | Evidence required before the next step |
|---|---|---|
| A. Host value and address model | Source audit and register inventory | Check signed arithmetic, narrow/wide conversion, endian loads and failed lookups on synthetic examples. |
| B. Media index and immutable buffers | A and per-revision digest checks | Reject out-of-range spans, invalid compression, wrong platform, namespace collisions and cache mismatch. |
| C. Overlay resolver and allocation lifetimes | A and B | Resolve two banks at the same guest address. Unload, reload and reject stale callbacks. Verify pool order and explicit failure cases. |
| D. Simulation clock, input and process transitions | A, context/interrupt contracts, then C for stage execution | Feed the same input log under different presentation rates. Compare update order, histories, waits and resumed state at every tick. |
| E. Graphics and sound | B for isolated decoders, C and D for game integration | Compare normalized draw commands and audio event/sample timing before pixels or device playback. |
| F. First end-to-end experiment | A through E, independent approval and available stock observations | Repeat one bounded interaction with state and output checkpoints on both operating systems. Stop on unexplained divergence. |

A research spike for D can use a synthetic scheduler in parallel with
B. E can start with independent fixture formats. No implementation of
these proposed host components is included.

### Design choices to test later

**Memory and execution.** Keep guest addresses as fixed-width values.
Translate checked spans through a resolver that knows bank and lifetime.
Compare a contiguous guest-memory image, easier to trace, with typed
host-owned objects plus handles, easier to maintain but harder to
correlate with aliasing. Start with the former in tests. A host pointer
cannot stand in for a guest word or be persisted to disk. Never
dereference a low guest address on the host. Represent a fault as
an observed outcome until the platform's behavior is known. Pool
capacity, actor identity and allocation order can affect game state.

[Context assembly](../asm/context.s) saves stack and saved registers.
Its restart path differs from a full restore. An explicit state machine
makes waits and replay visible. Fibers reduce manual transformation
but complicate stack lifetime, determinism and platform parity.
Use a deterministic simulated tick first. [Retrace input](../src/n64/resident/runtime/retrace_input.c)
has a 55/60 conversion and multiple reads. Preserve the sampling order
and wrap rules. Measure mode-specific cadence rather than deriving it
from monitor refresh. Queue timestamped input changes, latch them on
the correct tick, and test reconnect, simultaneous buttons, analog
thresholds, pause and lost focus. Distinguish controller identity from
device enumeration.

**Rendering.** [Draw nodes](../src/n64/include/draw_queue.h) contain four vertices,
texture and palette references and combine state. Capture sort order,
clipping, coordinates, alpha and palette choice before translating to
any API. Preserve command and buffer lifetimes, including resource reuse.
A deterministic software reference is valuable for small golden scenes.
A modern GPU backend should be compared against it for blend order,
fixed-point rounding, transparency seams and upscale policy. The PS1
command format and texture addressing require separate evidence.

**Audio.** Separate the sequence clock, queue ordering, voice state,
sample decoding and the output device. The [N64 boot and DMA evidence](campaigns/omega/02/omega2-audio-boot.md)
describes asynchronous buffers. A synchronous host file read inside
the audio callback can change timing. Test synthetic event logs and
offline PCM with different buffer sizes, underruns, voice exhaustion
and a device rate change. Do not make the audio callback the game clock.
A device library supplies transport. It cannot supply the missing
synthesizer or determine the correct mix.

| Technology option | Potential benefit | Risk or comparison to run |
|---|---|---|
| SDL3 [GPU](https://wiki.libsdl.org/SDL3/CategoryGPU), [gamepad](https://wiki.libsdl.org/SDL3/CategoryGamepad) and [audio streams](https://wiki.libsdl.org/SDL3/SDL_OpenAudioDeviceStream) | A single family of host interfaces for both operating systems | Check shader variants, mapping overrides, input latency and resampling. Keep APIs out of simulation. |
| [GLFW](https://www.glfw.org/docs/latest/) plus OpenGL or Vulkan and [miniaudio](https://miniaud.io/docs/manual/index.html) | Smaller window/input boundary and separate audio choice. OpenGL allows an early renderer experiment. Vulkan offers explicit resource control. | More integration and synchronization work. Compare driver variability, packaging, callback jitter and teardown. |
| Native graphics and audio backends per OS | Precise platform controls and device diagnostics | Two implementations, divergent behavior and a larger validation matrix. Require a measured deficiency before adopting. |

Defer library selection until the same fixture can compare correctness,
cold start, latency and maintenance burden. No backend was benchmarked.

**ABI and platform tests.** Target Linux x86-64 GCC and Clang, then
Windows x64 MSVC and clang-cl on the same original fixtures. Linux
LP64 and [Windows LLP64](https://learn.microsoft.com/en-us/windows/win32/winprog64/abstract-data-models)
differ on long. Use explicit-width serialized fields, unsigned operations
for defined wrap and byte-wise reads or aligned copies plus conversion.
Do not serialize host structs, bit-fields, paths or pointers. Test file
case, non-ASCII names, separator handling, binary mode and atomic save
replacement. Track floating-point contraction, rounding and evaluation
order with edge fixtures. Run ASan and UBSan where supported on the
future host layer. Include malformed input and forced allocation failure.
Use deterministic traces as the primary gate, then a tolerant presentation
comparison where device behavior varies. The current GCC probe does
not execute console code, exercise MSVC or certify any native target.

## Review and migration order

1. **Now, in parallel.** Review the [P0 and P1 issues](engineering.md#prioritized-debt-and-work-order).
   Keep unrelated matching work moving with seeded caller evidence,
   exact linked bytes, unchanged prior function reports and all three
   comparisons. Refresh PS1 hypotheses in isolated projects. Track
   compiler constraints at each addition.
2. **After these contracts are accepted.** Propose one bounded decoder
   fixture with explicit platform and byte order. Review an ABI repair
   separately. Agree an owner for each schema and one direction of
   dependency. Do not make console source import a host library.
3. **After cross-platform evidence.** Run the same independent oracle
   on both candidates. Extract only pure calculations with verified
   equal semantics. Keep different implementations if load timing,
   signedness, aliasing or resource lifetime differs.
4. **After explicit native-target approval.** Build the synthetic A–D
   checks, then the E comparisons and finally F. A native milestone
   needs OS-specific validation, deterministic state evidence and a
   documented asset requirement. A successful compile alone is insufficient.

**Review outcome.** A second read-only review found a collision between
the replay and live panel outputs. The two paths now write separate
tables. They still share analysis scratch files, so parallel jobs need
isolated worktrees. The review also clarified the Python requirement,
the [baseline comparison](campaigns/omega/03/omega3-validation.md) and the limits of the
[signature and register checks](engineering.md). None of those checks
is sufficient to approve a cross-platform extraction.

**Challenge to the recommendation.** Keeping the legacy tree can make
new shared code hard to find. Use an ownership index and reconsider
moving a directory only when two workflows need the same module and
a migration can preserve history and command compatibility. Conversely,
a useful counterexample to premature sharing is the paired empty-list
store in [Task 11](../ps1/README.md#immediate-n64-evidence). The offsets
and intervening cleanup differ. If the proposed shared API needs a
platform flag to express different semantics, leave that behavior in
the target adapter. Revisit the single-repository decision if platform
release or distribution restrictions actually diverge.
