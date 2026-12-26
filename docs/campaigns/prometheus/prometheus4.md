# Prometheus IV · Beyond the memory map

[Architecture](../../architecture.md#memory-ownership) · [Reproduction commands](../../../absolute-zero/README.md#memory-and-allocation-checks) · [SOUL instances](../../soul-instances.md) · [Sentinel II](../sentinel/sentinel2.md)

The PC game can now allocate character data and additional gameplay
records outside its 8 MiB core. Two oversized fighters ran together in
Temple. The core, original address identities and console build are
unchanged. The next constraint on multiple playable fighters is ownership
of moves, input, effects and targets.

This work starts at Sentinel II (`bbf2fe5`). The execution receipts are
from `a30cd05`. The last implementation checkpoint (`df54c61`) adds a
fragmented replacement fix and repeatable oversized fixture. It leaves
the stock measurement inputs unchanged. Only aggregate results belong here.

## What moved

| Area | At intake | After this work |
|---|---|---|
| Execution and data | PC already backed 8 MiB, including the console's 4 MiB layout | Same core, plus up to 504 MiB of direct-address space for separately backed data. No allocation for holes |
| Player and rival | Fixed 704 KiB and 960 KiB build buffers and fixed destinations inside the core | Exact-sized templates in a loadout, private writable copies per machine. One live player and one Temple rival are bound |
| Move state | Big-endian notes and texture leases at fixed offsets next to the dispatch instructions | Ordinary C fields in stage-owned `ActNotes` and `KeptTexture`. No guest allocation for them |
| Execution contexts | Index embedded 128 thread records | Stable, individually owned records and an expanding index. 160 suspended synthetic workers tested |
| Actor and controller lists | 80 and 65 records | Original capacity for stock play. Imported-player requests can extend the shared lists to 160 and 130 respectively |
| Snapshots | Two test copies assumed all data fit in core memory | Shared test helper captures the live layout, bytes and native stage state with guest switching enabled |
| Instant replay | Format 1, simulation 1 | Same format. New imported-player clips use simulation 2. Earlier clips keep their original exhaustion policy |

## Address and lifetime rules

[Byward](../../../byward/include/byward/regions.h) owns the mechanism.
The first possible extra address is `0x80800000`. The end is
`0xA0000000`, exclusive. This is an address budget, with no mapping of
the whole range. A first-fit search in ascending address order selects a
4 KiB aligned base. Only the requested length is backed. Reuse and new
bytes are zeroed. Growth preserves the base or fails without moving
neighbors. The backing pointer can move. A removed address can be reused.
Release or invalidate every outstanding reference before removal.

Physical offsets and both direct segments resolve to the same bytes.
Accessors preserve target widths, byte order and alignment conventions.
A hole, out-of-range address or span crossing allocations fails, even if
the next region is adjacent. Instruction fetch and extension hooks are
confined to the core. The 2 MiB hook table remains one byte per core
instruction word. The interpreter, generated C and hand bridges use the
same data accessors. Overlay code still requires both the bank and PC.
The host call stacks and original parallel local storage in the high core
are still in use. Former SOUL windows are not a new general-purpose arena.

The strict comparator identifies each written byte by canonical address.
It journals both paths, restores the original bytes and compares the
results, including native state. Its 16 MiB core comparison buffer is
still lazy. An additional region costs two comparison bytes per data byte
only when a comparison first needs that region. Local stack spills use
an explicit parallel area. Tests include a one-sided write through an
uncached alias that must be reported. The same write leaving identical
contents must pass.

### Character resources

[The builder](../../../absolute-zero/soul/build.c) grows each template
geometrically and trims it when complete. Its fixups use guest addresses
or file offsets across growth. If another body blocks a larger replacement,
the builder discards only that attempt and repeats with the minimum size
that failed. The minimum increases past the obstructed gap. Allocation
errors propagate. An initial test reproduced a failed replacement with
ample space beyond the last body. The test now covers both a smaller
replacement in the hole and a larger one beyond the existing bodies.

The loadout retains immutable templates across retries. At stage open the
machine takes a private copy. File 87 arrival rewrites the player's relative
links for the actual stage destination, refreshes both bodies and clears
move notes. The game's mutable texture words preclude sharing these live
bytes. The rival's allocation also covers a full 256-color read from the
late frozen palette. The first migration exposed a read past the file end
on an old Jax clip in both execution modes. A regression now checks the
backed tail. Only the shared move dispatch code remains at `0x80610200`.

Stage teardown releases its live mapping and suspended fibers. Loadout
teardown releases templates, fixups and compiled programs. The private
32 MiB image used for guarded Randomizer and character edits remains
separate. File tables, the active overlay, texture slots, effect reserves,
palette handles, sound banks, 512-sprite package limit and per-move
tables still have their prior constraints. Building a body is independent
of binding an enemy kind. No new cross-stage spawn or mid-move replacement
policy has been introduced.

### Actor and process ownership

The [actor reset](../../../src/n64/resident/actors/fighter_lifecycle.c)
links 80 records of 0x118 bytes at `0x8010BD20`. The
[controller reset](../../../src/n64/resident/mixed/controller.c)
links 65 records of 0x720 bytes at `0x800EED80`, including the terminal
record. A controller carries its process context and a downward-growing
stack. The active sentinel is separate. The game pops the free head,
inserts a child behind the current process and recycles at the head.
The [exhaustion research](../omega/14/omega14-actors.md) shows why a null
pop cannot be presumed safe in every caller.

[Absolute Zero](../../../absolute-zero/game/pools.c) checks the relevant
free head immediately before a SOUL process creation or actor construction.
Only an empty list permits growth. The first request allocates a block,
links records in increasing address order and hands it to the existing
allocator. Thereafter all callers of that list can see those records.
No new random choice or alternate scheduler is involved. Existing optional
effect reserves still apply. The two blocks cost 22,400 and 237,120 bytes
including an equal parallel area for the new controllers' native locals.

The original reset detaches a block. The next expansion can reuse its
storage. Record recycling within a lifetime retains prior stack contents.
A second exhausted native request or host allocation failure raises a
machine error. Unmodified stock callers still have their original empty
list behavior. This is intentionally bounded. Traversal guards, targeting
classes, collision coverage and burst limits have their own semantics.
Growing the lists gives no evidence that every scene can handle twice
its normal enemies.

[Contexts](../../../byward/execution/context.c) preserve first-open
lookup and last-in-first-out reuse. Only the index reallocates. A live
fiber retains its record address. A host stack requests 256 KiB of
virtual space, plus a guard page on POSIX. The pressure test opened 131
stacks, about 32.75 MiB before guards. Stack reservation, requested heap
backing and resident pages are different measurements.

## Replays and restoration

The [clip](../../../absolute-zero/app/clip.c) records the simulation
revision independently of the format and build label. Stock, rival-only
and existing revision 1 sessions retain the original rules. Revision 2
needs an imported player. Unsupported versions fail at load. Replay
still reconstructs the hidden prefix and validates logical ticks.
No region descriptors, raw RAM or host pointer values enter clips,
settings, package definitions, saves or Archipelago messages.

[Local experiments](../../../absolute-zero/tests/moment.h) copy 8 MiB
of core, 2 MiB of hooks, live region bytes and host state, plus registers
and bank information. Same-layout restores reuse buffers. Topology changes
rebuild the destination before discarding its old layout. Neither test
captures suspended host stacks. Use `BYWARD_THREADS=off` for this test.
A future rollback implementation will need deterministic owner lifetimes,
dirty data tracking, reconstruction of suspended continuations and a
commit boundary for sound and external effects. Byte hashes of these
private snapshots are unsuitable as a portable wire contract.

## Measurements

Private Linux x86-64, GCC 14, Release with `-O2 -g1 -DNDEBUG`. Compare
`bbf2fe5` and the final implementation using the same headless probe,
inputs, machine and compiler flags. The two probes were run alternately
as separate processes with `--digests 1`. CPU is user plus system time,
wall time includes startup and encoding, and RSS is Linux `wait4` peak
resident memory for that process. These runs exclude the desktop renderer
and device. The hardware was shared. Differences of a few percent should
not be read as a general speed change.

| Workload | CPU seconds, before → after | Wall seconds, before → after | Peak RSS KiB, before → after |
|---|---:|---:|---:|
| Full stock campaign, 37,376 ticks, one pair | 23.454 → 22.837 | 23.464 → 22.901 | 28,160 → 27,724 |
| First 4,461 campaign ticks, median of 5 | 2.338 → 2.294 | 2.339 → 2.297 | 27,404 → 27,360 |
| Jax and Scorpion, 4,000 ticks, median of 11 | 2.639 → 2.755 | 2.651 → 2.766 | 72,540 → 73,056 |
| Enlarged pair, same input, median of 5 | Exceeded old windows → 2.880 | Exceeded old windows → 2.890 | Exceeded old windows → 91,984 |

The repeated runs discard a warm-up. The first 4,461 campaign ticks are
a prefix of Sigma VI, separate from the Sigma V Temple tape. An initial
five-pair run on the imported fight measured 2.676 → 2.860 CPU seconds.
Repeating with both binaries pinned to the same CPU gave the longer series
above, a 4.4% increase and 516 KiB more peak RSS. The CPU ranges overlap
(2.317–2.821 and 2.353–3.035 seconds). Each non-core access now searches
the small sorted region list. Profile that cost before adding a cache.
The larger run also includes the extra temporary pictures, dictionary and
encoder allocations. Its RSS increase is larger than the live data.

Use the [probe commands](../../../absolute-zero/README.md#memory-and-allocation-checks)
with seed A and the indicated retry and heal controls. Measure memory in
a separate pass with `--memory 1`. These counts sample linked actors and
processes **between** ticks. They exclude detached records and transient
peaks. Stack counts include retained contexts available for reuse.

| Route | Live region payload | Actor peak | Controller peak | Host stacks |
|---|---:|---:|---:|---:|
| Stock campaign | 0 | 58 | 64 | 66 |
| Jax vs Scorpion | 419,764 + 587,472 bytes | 13 | 23 | 25 |
| Jax vs Jax | 419,764 + 675,180 bytes | 13 | 23 | 25 |
| Both tables filled to 512 poses | 1,285,892 + 1,502,892 bytes | 13 | 23 | 25 |

The normal pair owns another 1,007,236 bytes of template payload.
Previously the two builders requested a combined 1,703,936 bytes and
used the already backed core for their live destinations. The new pair
uses 2,014,472 bytes of template plus live payload, with no resizing of
the core. These are application-visible lengths. Allocator rounding,
uncommitted pages, metadata and temporary compression buffers are separate.
The host state captured by the probes was 12,624 bytes for stock and
13,336 bytes with the loadout. The diagnostic comparison buffer was absent
in normal play. The strict imported probe reported 16,777,216 bytes.
This observation only covers the regions written by compared calls on
that route.

## Evidence

- Solo `f33831c0`, duel `6d82f43a`, Temple `b1087c80` and campaign
  `7dc16d36` passed. The full campaign ended with zero missing textures,
  unproven calls or dropped sound events. All 37,376 pre-input checks
  also matched the baseline probe.
- Strict comparisons covered 261,259 Temple calls, 5,576,706 campaign
  calls and 1,937,576 assembly equivalents with zero mismatches. Independent
  native, instruction-only and checked traces agreed in both execution
  measurements. Native runs fetched zero interpreted instructions on
  these two tapes. Other routes can still require interpretation.
- Campaign lockstep found no differing steps, unpaired, unassigned or
  wrong reads. It counted 29,601 differing suspended-frame words out of
  52,419,808 sampled. The entire report was byte-identical to a fresh
  baseline control, including those differences. Shared-randomness ending
  (15,600 ticks) and entered Fire (900 ticks) also agreed. The stage and
  live sound tests each passed 70 cases, including checkpoint and ending
  paths in the former, two successful save restores and corrupt-save rejection.
- All 117 move starts, 28 pairings at 5,000 ticks each, 224 imported
  character/stage cases at 1,500 ticks, 22 disarm scenes and stride sound
  checks for 29 fighters passed. The pair sweep was repeated after the
  fragment fix. Both the ordinary and enlarged Temple pair matched every
  baseline pre-input check and ended with the same combat notes. Unused
  poses exercise real encoding, references and playback without adding
  new moves. The added poses stay outside the visible animation sequences.
- The media-free fixture held **32** independently writable bodies from
  one starter (10,292,864 live bytes), preserved the templates and tested
  two replacements. Engine controls include a 12 MiB allocation, 2,000
  reuse cycles, aliases, bounds, invalid execution, blocked growth,
  snapshot replacement and invalid stack regions.
- [Capacity test](../../../absolute-zero/tests/capacity.c) used the
  recovered list operations and scheduler, synthetic wait/exit jobs and
  two stages per policy with the same imported package on both sides.
  It checked stable ties, reverse recycling, resets, empty returns and a
  second native exhaustion. Both strict native and instruction-only runs
  passed. 130 simultaneous waits used 131 host stacks or zero with guest
  switching. This is controlled pressure, separate from the gameplay peaks.
- Randomizer and simulated multiworld sweeps (case 0, all eight stages)
  reported zero failures. Some locations are unreachable in those test
  placements. No external Archipelago server was contacted.
- Fresh install, migration, damaged resource recovery, cold restart
  without the temporary originals, customized files and playback of
  four modes passed. The test checked 7,185 character files. Sentinel
  covered overlapping writes, three Jax strings, controlled failures,
  divergence, a missing prefix, restart and redaction. Older stock and
  Jax clips recorded before the migration loaded in new processes. Jax
  playback passed at 60, 144 and 240 Hz. On the 4,000-tick pair, speculative
  input every seven steps and restore produced the same pre-input lines,
  final memory hash and combat notes as straight play.
- The receipts in [tracker/records](../../../tracker/records) changed
  revision only. Matching sources, original layouts, identities and build
  inputs did not change. The merged ROM comparisons remain the evidence
  for that independent target. No matching gain is claimed.

### Playable PR builds

[Native build 51940203497](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51940203497)
produced the three media-free packages. They identify themselves as
`v0.7.3-pr.216+g08f947cf2e47`. GitHub's test merge `08f947c` has the
same tree as `df54c61`. The follow-up changes are documentation and
tracker receipts only. These are development artifacts with the normal
one-time installation requirement.

| Target | Checks on these builds |
|---|---|
| Linux x64 AppImage | Version, audio drivers, full campaign and install/restart with the packaged application |
| Steam Deck x64 AppImage | Steam runtime CI, version, audio drivers and full campaign on a Linux host. No physical Deck session |
| Windows x64 | Hosted Windows fixtures, CTest, packaged version, window, replay and pacing. Local Wine could not open its server socket. No Windows campaign with private media |

Both AppImages returned `7dc16d36` with zero missing textures or dropped
sound events. The local display used offscreen Vulkan and a dummy audio
device. Driver enumeration does not establish physical sound output.
All three downloaded ZIP files passed integrity checks and matched their
Actions SHA-256 digests. No user media or diagnostics are required by CI.

## Where to go next

For Gemini, use a stage-owned identity for a fighter and a generation
for each recycled controller association. Propagate it through child jobs,
projectiles, grabs and effects. A shared dispatch PC identifies the move,
and a file identifies a body. Neither uniquely identifies the current
fighter. Start with two simultaneous users of the same package. Test
cancellation during a hold, a delayed hit after reuse, death, a reload and
a stage change. Audit class filters, terrain coverage, command tables,
the single player globals and the sound-event budget separately.

For further native conversion, use the lifter's existing lowered loads,
stores, scoped symbol information and verified layout rows to inventory
which readers can still observe a field. Start with native-only consumers
and generated, width-checked adapters for mixed readers. Keep the original
encoded representation authoritative while instructions, DMA-style
transfers, scripts or comparison can still reach it. A 64-bit cast of an
actor would change pointer widths, padding, byte order and observed offsets.
The interpreter remains the independent control. Replacing it or the whole
core requires evidence on uncovered paths as well as the two stock tapes.
