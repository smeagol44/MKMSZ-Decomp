# Sentinel II · Instant replay

Base `5ed51fe` after Sentinel I and Atlas VII. This is an application feature.
The N64 implementation, reference movies, native execution methodology and
matching inputs are unchanged. See [player instructions](../../../absolute-zero/RUN.md#instant-replay).

## What the player gets

**F6**, **right-stick click** or **Pause → Save Replay** saves the latest
450 completed ticks or the available shorter history. A two-second
**Replay saved** notice follows a successful file replacement. Bindings
are editable. An older assignment keeps priority over a new default. The
application map has no restart action, so R and Share are available too.

**Extras → Replays** shows the newest recording first. Select a card to play
or delete it. Confirmation starts on Cancel. Use Space, Enter, A or Start
to pause or resume, Escape, Backspace or B to return. The gallery retains
the selection through playback, cancellation and errors. Open Replays Folder
uses the local file manager. There is no uploader, cleanup quota or automatic
deletion.

## Reconstruction and the Prometheus boundary

The [SOUL rewind experiment](../../soul-instances.md) can restore one
interpreter configuration with host threads disabled. A live threaded game
also has suspended native call stacks. Copying a memory arena cannot
restore those across processes. Instead the game opens a fresh stage from
its logical entry, feeds a prefix without showing it and plays the last
15 seconds through the usual 30 Hz stage, visual interpolation and WESS
paths. Each successful tick observes the same resolved pad as Sentinel I,
after control assignment and page handling. The diagnostic path still sees
attempted inputs before a failure. The two histories are independent.

- [Play](../../../absolute-zero/app/play.c) stores one 16-bit logical pad per
  tick and a ring of 450 cumulative post-step checks. A failed simulation
  tick never enters a clip. The clock advances only while playing. Death,
  retries and transitions within a stage runner remain continuous. A new
  runner or explicit restart begins a fresh entry with its current progress.
  A stage of -1 at the continue screen keeps the last stage label. The
  check still includes the exact stage value.
- [Desk](../../../absolute-zero/randomizer/desk.c) captures effective settings
  and dependencies. The [run observer](../../../absolute-zero/randomizer/run.c)
  records external item grants, received cursor changes, location and stage
  reconciliation and DeathLink at the next input boundary. A pending event
  without its step is excluded. Server addresses, credentials, player chat,
  room messages, slot names and raw keyboard events stay out.
- Loading resolves SOUL IDs against the installed roster and compares package
  digests. The normal resource loader validates the fixed MKMSZ revision
  and any required Trilogy bank. Playback builds separate characters,
  stage, Randomizer, HUD and map. A private save callback acknowledges the
  game's updates in memory. The viewer has no profile, desk or network
  callbacks for the running game. The outer window routes focus, device
  and transport events only. It never forwards gameplay inputs.
- [Viewer](../../../absolute-zero/app/viewer.c) advances preparation in
  roughly 10 ms batches, accepting cancellation. The mixer advances offline
  through the prefix, preserving song position, voices and effects. It
  joins the device at the visible boundary with the player's current levels.
  The last hidden tick seeds interpolation. Presentation follows the current
  frame cap and display settings. No unverified frame is submitted after a
  mismatch. Pausing freezes elapsed time and the device.
- The rolling check extends the existing stage digest with XP, power and
  inventory data, render counts and run state including collected places,
  boxes and multiworld progress. The first visible comparison includes the
  entire prefix. Every visible tick is checked even if several are due in
  one frame. These are selected simulation observables. They do not prove
  pixel, audio-sample or entire machine identity.

The replay contract has no RAM size, guest address table, instruction
pointer, serialized thread, host pointer, texture atlas or VM dump.
The sole legacy binary dependency is the game's existing persistent
2,048-byte campaign save when one was present. Its size is checked at
compile time. A future save model needs a reader for this record. A memory
model change alone need not change the wire format. Keep the independently
versioned simulation contract stable if entry, events and tick observations
still agree. Require cold playback against known older clips to demonstrate
that. A later logical checkpoint can shorten preparation provided it
reproduces the same checks and sound timeline.

## Storage and compatibility

[Codec and writer](../../../absolute-zero/app/clip.c) use little-endian
fixed-width fields with explicit validation. The file lives in
`replays/` under the current data folder. All session data is private,
including the normalized seed, placement information and save progress.
Keep clips, previews and test profiles out of diagnostics, Git, CI and
packages.

| Part | Version 1 contract |
| --- | --- |
| Identification | `AZR`, one byte format, independent 32-bit simulation revision 1 at this checkpoint. [Prometheus IV](../prometheus/prometheus4.md) also reads and writes revision 2 for imported players. The build label is informational. |
| First 256 bytes | Build label, UTC nanoseconds, completed tick count, last stage, mode, entry stage, retry, difficulty, resume flag, hero and rival IDs, display names and 64-bit SOUL package digests. The gallery converts time to local time. |
| Entry | Save presence and availability for Story, then the save if present. Randomizer and network entries store the effective plan, inventory, progress, and if applicable the seat ledger and placements. Extended games carry scalar move, outfit, HUD and Trilogy choices. |
| Timeline | Event count and ordered zero-based pre-step events with typed payloads, one pad per tick, then up to 450 32-bit checks in chronological order. The first visible tick is `max(0, ticks - 450)`. |
| Integrity | SHA-256 over all preceding bytes. Enforce exact length, supported tags, counts, strings, pad bits, ranges and cross-field constraints independently. Validate plan construction before starting a stage. The checksum detects damage and provides no origin guarantee. |
| Optional preview | A separate `.azclip.preview` file, `AZT1` and 240 × 144 RGB565 pixels. A local [thumbnail renderer](../../../absolute-zero/app/preview.c) samples the last scene before the menu, with nearest texels and simplified shading. Missing or invalid previews use a medallion. No video, sampled audio, donor, bank or character images are stored in the replay. |

Saving copies the active tape and completed checks. A worker serializes,
checksums and publishes through a temporary file and rename. A preview
failure leaves the clip playable. Game teardown waits for outstanding
writers. The overlap limit is eight concurrent writes. There is no limit
on the number of saved files. Per-recording bounds are 24 hours of entry
history, 65,536 external events and a 10 MiB file. Exceeding recording
capacity leaves play running and reports recording unavailable on save.

[Gallery](../../../absolute-zero/app/gallery.c) indexes regular files on a
worker, sorts by capture time with a filename tie-breaker and caches the
three nearest previews. It refreshes on entry, return and directory change.
Deletion checks the indexed size and modification time before removing the
selected local file. The browser can display a damaged entry and remove it
after confirmation. Playback always reads and checks the file anew.

## Verification

Linux x64, release optimization, lifted gameplay, normal host threads,
offscreen Vulkan on llvmpipe and SDL dummy audio. From the repository root,
build as in the [desktop guide](../../../absolute-zero/README.md). Use
private paths `b`, `ROM`, `DONOR` and `cast` as described there.

```sh
ctest --test-dir "$b" -R '^(platform|frontend|shell)$' --output-on-failure
python3 absolute-zero/tests/installation.py "$b" "$ROM" "$DONOR"
python3 absolute-zero/tests/sentinel.py "$b" "$ROM" "$cast"
python3 absolute-zero/tests/launch.py "$b/launch_test" --installed "$b/absolute-zero" --rom "$ROM"
"$b/absolute-zero" --campaign --rom "$ROM" --verify
"$b/absolute-zero" --temple --rom "$ROM" --verify
```

- Frontend, shell and virtual-pad tests passed. They cover old conflicting
  assignments, editable defaults, pause saving, browsing, rescan, preserving
  selection, cancel and confirmed deletion. Corrupt, truncated, unknown
  version, invalid pad and excessive length cases include checksummed
  malformed fixtures. Wrong or missing SOUL, missing donor and intentional
  state drift stop playback.
- Three Temple checkpoint 2 Jax strings against the armed monk passed
  fresh-process review at 60, 144 and 240 Hz presentation sampling.
  The short and full windows overlap. Six additional concurrent saves
  produced distinct files and thumbnails. Sentinel I controlled failure,
  reproduction, prefix truncation, fatal signal, recovery, privacy and
  export checks passed.
- With both temporary ROM copies deleted, separate launches recorded and
  reconstructed 840 ticks each of stock Story, Cyrax Story, Randomizer with
  Trilogy events and an offline Archipelago seat. The seat received item,
  check, clear, cursor and death events. The entire non-diagnostic file tree
  matched before and after playback. The longer live test crossed loss of
  lives and the continue screen and checked a new entry on restart.
- The separate Temple regression crossed its exit at step 4,381 with
  `2c02fb00` at 60, 120, 144 and 240 Hz. The full Temple and campaign
  verifiers retained `b1087c80` and `7dc16d36`, respectively. The 37,376-tick
  campaign reported zero missing textures, mismatches or unproven calls.
  The windowed reference launch preserved the existing save and timestamp.
- A private SDL event driver exercised the application session and viewer
  on Vulkan. F6 saved at tick 44. Two pause saves both contained 73 ticks
  and the same final check. The gallery showed actual local combat previews,
  play and delete choices, and Cancel selected in the confirmation. Pause,
  resume, quit, automatic return to the same index and repeated playback
  worked. The viewer also completed a clip with 230 hidden ticks. Local
  captures and the disposable profile are excluded from the repository.

## Measurements and limits

| Measurement on this host | Result |
| --- | --- |
| Recorder hot path | A private timing probe repeated the live state check and append 256 times on each of 2,000 stock ticks after warmup. Mean 42 ns per append and check, against 401 µs per live advance, about 0.011%. This microbenchmark excludes growth, opening and file I/O. |
| Resident recorder storage | 4,800 bytes per clip object plus an initially 8 KiB pad array that doubles, 60 bytes per second used. At 5,757 ticks the total allocation was 21,184 bytes. External events use 28 bytes per allocated slot. Each pending save owns its own copy. |
| Files | Stock 44 ticks 558 bytes, 73 ticks 732 bytes. Jax 402 ticks 2,726 bytes, 680 ticks with a full 15-second window 3,474 bytes. Stock 5,757 ticks 13,608 bytes. Each optional local preview adds 69,124 bytes. |
| Save cost | Two Jax snapshots took 2.24 and 2.02 ms on the caller. Across 100 stock preview renders the median was 1.39 ms and p95 was 1.61 ms. Disk completion is asynchronous. |
| Gallery | A local warm-cache fixture with 4,096 directory entries pointing to one clip took 36 ms to index. 344 bytes per card plus path and up to three 135 KiB decoded images across the whole gallery. |
| Preparation | 230 hidden ticks took about 42 ms muted and 77 ms with synthesis. 5,307 took about 2.64 s with synthesis in the direct test. Presentation and scheduling add time in the interactive viewer. |

Long sessions take longer to open because all earlier inputs since the
entry are needed. The viewer cannot step into a prior game after leaving
it. Missing or modified character packages require restoring that version.
An incompatible simulation, an unexpected original save-device failure
or divergence can prevent playback. Playback deliberately omits network
messages and live connection indicators. The local preview approximates
the image and can be absent during a fade. There is no automatic disk
cleanup.

Remaining field checks include physical Windows and Steam Deck input,
speaker output and device pacing, a connected multiworld, and longer
runs with uncommon moves, throws and freezing. These checks do not
establish cross-build or cross-platform determinism for every state.
No rollback, training tools, replay takeover, video export or online
sharing are included.

## Replay exchange

Follow-up on x64 from merged Sentinel II `bbf2fe5`, reconciled with
[Prometheus IV](../prometheus/prometheus4.md) at `19859c8`. See the
[player procedure](../../../absolute-zero/RUN.md#watching-a-friends-replay)
and [private reproduction](../../../absolute-zero/README.md#instant-replay).

With the [earlier readers](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51939007353),
the Windows and Linux gameplay checks agreed but Linux refused independently
imported Cyrax and Jax. CMake embedded the checkout's line endings in the
fighter JSON. CRLF changed those files and their `imported.json` provenance.
The replay correctly saw a different full package digest. Using the same
package on both machines made playback work.

The build now embeds LF from either checkout. Forced CRLF inputs produced
identical generated C tables to LF inputs. For existing installations,
[the compatibility table](../../../absolute-zero/app/clip_imports.inc) lists
only the two full `soul_digest(package, NULL)` values per stock SOUL V ID.
To verify the rows, import the same clean Trilogy revision at `259937c`
with LF and CRLF checkouts. Change only the copied templates' LF to CRLF
in a disposable copy of the first tree and regenerate its import record.
All 28 resulting file trees exactly matched the Windows output. Both
directions passed for all pairs. Changing a digest bit broke each match.
All other packages still require an exact digest match. Matching uses
the same rule for player and rival. It never rewrites installed files,
changes the simulation or relaxes any recorded state check.

### Revisions and checks

Format 1 supports both simulations. As in Prometheus IV, the recorded
revision selects the pool policy independently of the build label or
character digest. Simulation 1 covers earlier files, stock and rival-only
play. New clips with an imported player use simulation 2. A pre-Prometheus
Steam Runtime reader played the new stock clip and refused the Cyrax clip
with “Incompatible replay version”. A revision 2 file without an imported
player is invalid.

[Windows Server 2022, Ubuntu and Steam Runtime 3](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51942717527)
load a fixed synthetic Story file for each revision, check the decoded pool
policy and require a byte-identical rewrite. CI has no game data.
The private `watch-v1` test expects original pools for older imports.
The ordinary installation test requires revision 2 for new imported players.

A local Linux harness called `watch_open` on disposable Cyrax and Jax
clips and ran the [capacity test](../../../absolute-zero/tests/capacity.c)
on the resulting stage before stepping. Old files stopped at 80 actors
and 65 controllers. New files reached 160 and 130. Normal playback used
separate processes without induced pressure.

### Private exchange results

Linux GCC 14, the Deck's Steam Runtime 3 build on Linux and Windows
clang-cl binaries under Wine 10 in an offline x64 QEMU guest exchanged
six files per direction. Native Windows with game data and physical
Steam Deck play still need field confirmation. Rates are simulated
presentation samples, independent of display performance.

| Producer | Reader | Original run | After #216 |
| --- | --- | ---: | ---: |
| Desktop Linux | Steam Runtime | 90 Hz | 90 Hz |
| Steam Runtime | Desktop Linux | 240 Hz | 240 Hz |
| Desktop Linux | Windows under Wine | 60 Hz | 165 Hz |
| Steam Runtime | Windows under Wine | 120 Hz | 90 Hz |
| Windows under Wine | Desktop Linux | 144 Hz | 144 Hz |
| Windows under Wine | Steam Runtime | 120 Hz | 120 Hz |

The original run used matching packages or the
[fixed reader](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51940980407)
at `1d2e2ec`. The second run at `113dd52` used fresh recordings with
legacy Windows imports and LF Linux imports. The new readers also played
unchanged v1 Windows files on both Linux builds and v1 Steam Runtime files
under Wine. Three earlier development clips and a renamed Cyrax archive
with unchanged contents passed in the original Linux tests.

The four modes each covered 840 ticks with 390 hidden and 450 checked.
Final checks were `2b156530` for stock Story, `e212b238` for Cyrax,
`0803b36f` for Randomizer with Trilogy sounds and `a01b232c` for an
offline Archipelago seat with external events. Two Jax combo clips
(402 and 680 ticks) ended at `9b7f5e4f` and `21659096`. Jax playback
sampled at 60, 144 and 240 Hz. All 2,652 recorded checks per set agreed
across producers and revisions for these inputs. They did not exhaust
the pools. In the second run, only build label, timestamp, legacy fighter
digest and trailing checksum could differ between producers.

The checks cover simulation state. Audio queue counts varied at shutdown during
accelerated playback. An isolated retry drained the queue with zero
drops. Pixel and audio sample identity across devices remain untested.

The Linux gallery played both sets of six Windows files without thumbnails
on offscreen Vulkan with dummy audio and returned to each selection.
All 7,193 non-diagnostic files stayed identical. Missing game or Trilogy
resources, missing or edited fighters with the same ID, unsupported
revisions, truncation and checksum damage stopped cleanly. With valid
checksums, incorrect first and last state checks stopped at steps 391
and 840 respectively for both revisions. The installed campaign retained
`7dc16d36` across 37,376 ticks.
