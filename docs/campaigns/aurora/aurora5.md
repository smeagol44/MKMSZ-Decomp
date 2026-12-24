# Aurora V · Beyond Temple

[Play and controls](../../../absolute-zero/RUN.md) · [Build and reproduce](../../../absolute-zero/README.md) · [Continuation](aurora5-continuation.md)

A normal ROM launch now runs the live campaign. There is no stop at
Wind or at the end of the recording. The engine retains its running
processes and game state across loads. The most thoroughly checked path
is the five-stage **reference** clear through entry to Prison. Its random
stream differs from live play. No human clear or console comparison is
claimed.

## What ran

[The Sigma VI route](../sigma/sigma6.md) feeds pad samples to one
machine, including the bosses, puzzles, inventory and transition prompts.
No state from a trace is injected at the stage boundaries. The independent
lab and native driver agreed on every sampled step. The first visible
change in the stage field precedes completion of the loader.

| Stage cleared | Next stage | Step of stage change | XP carried |
|---|---|---:|---:|
| Temple | Wind | 4,381 | 199 |
| Wind | Earth | 11,904 | 318 |
| Earth | Water | 19,877 | 631 |
| Water | Fire | 30,938 | 1,054 |
| Fire | Prison | 37,090 | 1,589 |

The extra 286 steps reached Prison selector 2 with two lives. The
37,376 scalar rows include the campaign fields, XP, ten item slots,
player action, position and health, and enemy records. The lab also
reproduced the 249 reference events. The public regression pins the
row digest. Pass `--oracle` to [campaign_run.py](../../../absolute-zero/tests/campaign_run.py)
to regenerate the comparison privately. The tape is an input fixture.
There is no video player, route bot or built-in solution in live mode.

### Live play and persistence

* Live requests, including muted requests, execute the original sound
  selection and pitch logic on the gameplay random stream. Sigma VI
  found the first RNG change on step 48, enemy difference on 369 and
  position difference on 445. Our live-policy comparison matches the
  lab with stock requests for 1,300 steps. Reference mode deliberately
  retains isolated requests and lab brightness for the long recording.
  Replaying that input unmodified with shared randomness cannot certify
  a live clear.
* [campaign_paths.c](../../../absolute-zero/tests/campaign_paths.c) exercises
  all eight entrances and 62 checkpoint selectors under the live policy,
  including Water 4's rope start. Direct placement warms the normal
  loader before a stock reload so boss code is present. Practice stats
  use fresh items and handoff XP, carrying the last measured value into
  Bridge and Fortress. Normal progression never uses that preset.
* Placed life loss and transitions test the stock retry and cleanup
  routines. All seven next-stage loads retained the test XP, lives and
  ordinary items while removing stage-specific items. Entering Prison,
  Bridge and Fortress or assigning an exit does not prove a path through
  them. Return to title ends this session. Full menus and endings remain
  outside the application.
* Answer Yes at the game's save panel and use `--continue` on the next
  launch. Storage emulates a single file below the original save wrappers.
  The game packs the record, manages the 14 slots and checks the buffer.
  The app saves 2,048 bytes via a sibling temporary file and rename.
  On continue it checks occupied records and hands the newest sequence to
  the original restore job at `80078A18`. Two consecutive placed saves
  restored Wind and Earth in fresh machines with inventory, XP, difficulty
  and lives. A damaged record failed. There is no physical Controller Pak,
  slot browser, manual mid-stage save or multi-instance locking. Back up
  the file before using practice starts. Replay and verification bypass it.

## Execution boundary

[Prometheus I](../prometheus/prometheus1.md) now emits host C for
eligible definitions from all eight overlays and resident code. It still
uses the checked big-endian memory model, O32 layouts and original
calling convention. Unconverted functions execute their original
instructions from the local image. The interpreter, manual C bridge,
generated calls and profiler all need the same overlay identity.

* File DMA into `802ECE30` selects the bank. The stage field can already
  be negative or refer to the next scene. A hook only hints at a lookup.
  The loaded file and PC select the entry even between native calls.
  The ROM-free lift fixture includes overlapping starts in two overlays
  and an unloaded-bank miss.
* Texture groups are gameplay. Running `80002DA8` installs the Earth
  collapsing-floor and Prison gate processes. The original producer and
  texture upload path stays active even for headless verification.
* The first failing Wind call at step 5,046 exposed a register input.
  At `80024CA8` the recovered contact caller passes its actor index
  from `s0` in `a2`. The interpreted rope path also reads that saved
  register on entry. The lift adapter sets it for this edge only.
* The strict checker journals both executions and compares the union of
  touched addresses, including aliases, with registers and recorded
  service effects. Its scratch comparison map is allocated only in
  verification. It compares outer entries, including effects of nested
  calls. Nested native calls count separately in the execution total.

### Paired native execution measurement

[Machine-readable receipt](../../../tracker/records/campaign-execution.json)
at `83501a1`, before adding local live save support. The interpreter
control, recovered C run and strict comparison produced identical
campaign rows. The metric counts guest instruction fetches, including
delay slots, on this one workload. It does not measure elapsed time,
percentage of game content, or the matching progress of the N64 build.

| Measurement | Result |
|---|---:|
| Generated / eligible after binding / executed lifted functions | 971 / 731 / 374 |
| Additional hand-bridged functions executed | 22 |
| Native lifted / hand-bridged calls | 86,024,679 / 5,677,099 |
| Outer lifted calls compared / differences | 24,119,628 / 0 |
| Interpreter-only instruction fetches | 19,315,551,878 |
| Fetches with recovered C | 1,352,392,405 |
| Fetches avoided | 17,963,159,473 (93.00%) |
| Distinct matching identities using native C / observed | 396 / 914 |

One identity ran both ways. The 519 matching identities entered in the
interpreter account for 1,597,682 entry fetches. Native calls include
nested C calls. The two counts measure different kinds of entry.
Examples actually lifted include `temple_begin_boss_defeat`,
`wind_apply_window_trigger`, `earth_find_near_collapsing_floor`,
`earth_allow_four_squares_use`, `water_distance_volume` and
`fire_icon_award`. Keep the original Temple receipt separate because
this run executes additional drawing and stage work.

## Image and sound

[Delta XIV](../delta/delta14.md) isolated the erroneous floor placement
in the old split scene. [queue.c](../../../absolute-zero/game/queue.c)
consumes the actual input of `draw_emit_buckets`, from bucket 1023 down
and in linked order within each bucket. The game's geometry, sprite
bands, shadows, ropes, lighting, HUD, inventory, panels and glyphs share
that ordering. This removes the unconditional layer split responsible
for floors covering the player. The old renderer remains only for the
short Temple regression.

Direct entry primes font file 5D in temporary expansion RAM before the
first loading panel. The host resolves tile selectors, all 0x48C texture
slots and live palettes into a per-step atlas. A 4:3 aperture preserves
the 320 × 240 composition. Presentation interpolates matched shapes
and actor anchors between fixed 30 Hz samples. New geometry, stage and
object changes, large camera jumps and visibility changes restrict
interpolation. Rendering runs at the independent display cap.

The full headless check resolved 918,971 texture references with zero
misses and ended at digest `7dc16d36`. Private Vulkan spot checks
included actors on floors, transitions, the HUD and inventory. The GPU
uses textured triangles with nearest sampling. Affine projection, tint,
alpha, clipping, edge coverage and command interpretation remain
approximations. Binding counts cannot prove correct pixels or rule out
local occlusion errors.

Native WESS renders locally supplied banks. Offline replay recorded 20
music requests, 12,456 effects, 27,413 updates and 13,834 starts with
zero dropped, delayed or pending commands. The Linux packaging job now
installs ALSA, PulseAudio and PipeWire development libraries before SDL
configuration. Both Linux jobs run the installed binary's `--check-audio`
and reject a dummy/disk-only build. A driver list alone cannot prove
audible, correctly timed playback.

## Verification and follow-up

The short Temple run still exits at 4,381, with 4,461 matching samples,
five further 420-step retry comparisons, digest `b1087c80` and 814,720
strict calls without a difference. Solo and duel verification, the
20,000-tick encounter stress, 931 movement samples, 8,214 contact
comparisons and media-free component checks passed. Launch instructions,
the legacy modes, high refresh tests and the owner device checklist
are in [RUN.md](../../../absolute-zero/RUN.md).

### Package and device evidence

The [package run](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51301920141)
targets `1254ddf`. The owner archives use Linux GCC, Windows clang-cl and
the Steam Linux Runtime 3 SDK. Each contains the executable, the SDL
library, instructions and two notices. No user image, save, extracted
art, sound bank or original reference capture belongs in any archive.

| Owner archive | SHA-256 |
|---|---|
| Linux x64 tar.gz | `79e50cd37aab90c659448d30e109aad4fc2cc89e23bb09f23b4f4537030dfb52` |
| Windows x64 zip | `d34d23d5aba016cfd77d08d0daee4f83b6e5f94cb1d904a07e9278a3a2dae144` |
| Steam Deck tar.gz | `bb6b5f7250208f99cf4bf270dbdcb554acdf638c2700b294c72e81dfa2078a4b` |

* The Linux x64 and Steam Runtime binaries were exercised on x86-64
  Linux with the SDL offscreen driver and Mesa llvmpipe Vulkan. Both
  passed the full offline campaign and the original Temple check,
  completed the 2,492-frame installed tour with the save unchanged
  and resumed the Earth save in a live window. Both bundled libraries
  expose PipeWire, PulseAudio and ALSA. The Steam
  build also lists JACK. ALSA null-device runs exercised stream opening
  and playback without physical speakers. That device consumes samples
  without real-time pacing and logged late commands. Verify a normal
  output device for timing, level, stereo and dropouts.
* A real-time window run at `83501a1` with `--campaign --replay --compact
  --fps 144` submitted 175,138 frames over 37,376 steps (140.58 per
  second), zero late inputs and digest `7dc16d36`. This measures
  submissions on software Vulkan. The dummy device reported zero dropped
  or late commands but retimed 42,393 deadlines to its slower cursor.
  The largest adjustment was 3,236 blocks and 13,538 starts were logged.
  This differs from the offline mix. Verify real audio before drawing
  conclusions about long-session drift. The accelerated muted tour
  presents every fifteenth simulation step and the final sample.
* Windows CI ran the media-free window on Microsoft Basic Render Driver
  through D3D12 and passed 16 CTests including the SDL write test. The
  local Wine server failed during initialization before launching the
  game. There is no Windows campaign or hardware result. Vulkan remains
  preferred. The reported D3D12 duel failure needs a separate device
  reproduction. Steam Input, suspend, latency and physical display
  testing on Deck are also open.
* The [launch test](../../../absolute-zero/tests/launch.py) checks a first save,
  replacement and rejected write in a temporary folder with the actual
  SDL file implementation, plus the installed reference tour's effect on
  an existing file. Explicit `--temple` selects the older live mode with
  its checkpoint and difficulty controls. Plain ROM launch and
  `--stage temple` use the campaign. The selector test exercises both
  orders of options and rejects mixed modes.
* In a separate private integration check we connected the two placed
  transitions in `campaign_paths` to `open_save_file`, reopened and checked
  the persisted bytes at each boundary and started the installed Linux
  program with `--continue` on the resulting Earth save. Strict checking
  suppressed duplicate writes during shadow execution. This is additional
  spot evidence. The checked-in guest test keeps its in-memory callback
  so it also runs without SDL.

### Historical target and test scope

No target source, manifest, toolchain input or accepted match changed.
`make n64-check` against the intake report passed. Assembly, mixed and
external SDK each matched the 16 MiB image, SHA-256
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
Mixed and external matching reports compared equal. The census, dashboard,
label vectors and prior report check retained 2,277 exact functions,
757,136 of 811,908 mapped CPU bytes (93.2539%) and zero maintained
nonmatching C. No lift generates matching or unmodified-unit credit.

The repository test run at `8f89266` covered 587 tests, with 580 passing
and seven skips. The Delta XIV raster cases, WebAssembly and MinGW tests
also passed in targeted local reruns with optional dependencies. The
historical patch-application test targets a different native tree. The
32-bit static frame harness remained unavailable. The tracker includes
separate execution receipts with a validation test and browser checks.

### Next comparisons

1. Record a live-sound input route and extend the independent stage lab
   through Prison, Bridge, Fortress and the end sequence. Compare deaths,
   unusual inventories, a full save device and late-stage loads.
2. Check the original display against the sampled draw queue at the feet,
   layer boundaries and fast camera changes. In particular, a private
   Fire frame at step 33,345 showed a wide black band between levels
   during a rope climb. Determine whether the original shows the same gap.
3. Profile real device audio clocks and compare a timed PCM capture to
   the reference mixer. Exercise the Windows duel on the reported GPU.
4. Start further lift work at `scene_draw_camera_leaf` and
   `actor_update_and_draw_list`, which together still cost over 530 million
   fetches here. Preserve the strict comparison and the independent
   trace when changing saved-register and process boundaries.
