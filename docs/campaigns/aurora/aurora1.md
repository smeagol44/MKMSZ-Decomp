# Operation Aurora I · First native foundations

Night Signal opens an SDL3 window, animates an original mountain lake
and lets the user move, flash or warp a beacon. All geometry, colors,
controls and effects are synthetic. The application needs no original
media. [Build](../../../absolute-zero/README.md) · [Run and test](../../../absolute-zero/RUN.md) ·
[Delta VII acceptance](../delta/delta7.md#5-aurora-i-acceptance-criteria).

## Design decisions

* The [C11 simulation](../../../byward/simulation/clock.c) owns a stable
  simulation tick, held state per input source, previous and current
  snapshots and a rolling fingerprint. It has no SDL time calls, renderer
  state, asset addresses or historical compiler dependencies. It counts
  completed ticks as floor(t × 30 / 10⁹) using quotient and remainder
  separately. A tick is a half-open interval. The next tick consumes an
  event exactly on the boundary. Late events apply at the next opportunity
  and increment a counter. Equal timestamps keep queue order. Overflow
  fails explicitly. The loop catches up every elapsed tick after a stall
  and skips missed presentation deadlines. There is no slowdown option.
* [The adapter](../../../byward/platform/devices.c) subtracts an SDL nanosecond
  epoch from event timestamps. D-pad, analog stick with hysteresis, and
  keyboard have independent held bits. Focus loss releases all three.
  Unplugging releases pad and stick, then selects another available pad.
  The eight-byte AUR1 preferences record uses a fixed cap index and three
  flags. It validates size and fields, then saves via a sibling temporary
  file and rename. A missing or invalid record leaves the defaults intact.
* [The renderer boundary](../../../absolute-zero/app/picture.h) takes a const frame.
  The synthetic scene uses an independent logical canvas. SDL_GPU owns
  swapchain acquisition, render pass, submission and optional readback.
  Mailbox is preferred, immediate can tear, and vsync can constrain
  presentation. The backend shares Dear ImGui's primitive tessellator
  and SPIR-V/DXBC pipeline with the scene to avoid a second shader
  toolchain. Hiding the HUD removes the panel and plots. ImGui remains
  a renderer dependency in this backend. The scene and simulation can be
  exercised independently of it. Player menus, RmlUi, RT64 and audio
  playback are deferred.
* Interpolation delays continuous motion by one simulation state. The
  flash, held inputs and color use current state immediately. A warp
  samples its destination directly, even at alpha zero. The optional PNG
  uses a separate texture, blits it to the window and waits for readback.
  It is excluded from the pacing sweep. The CSV records frame sample and
  submission times, tick and step count, interpolation, cuts, late input,
  cap and digest. The HUD shows a rolling 120-interval window.
* SDL 3.4.22 and Dear ImGui 1.93.1 are pinned by commit and archive
  digest. The package includes their zlib and MIT notices. The project
  license remains undecided. No GPL runtime or framework was selected.
  These choices work for the bounded application. Later draw formats,
  accessibility, audio transport and menus need their own evaluation.

## Simulation and latency

[The script](../../../absolute-zero/app/replay.h) contains 22 edges over three
seconds, including ±1 ns cases, simultaneous press/release and two warps.
The SDL adapter pushes key and gamepad events through the actual queue,
checks every recovered time, source, action and direction and supplies
them to the same core used for live input. The separate schedule test
delivers inputs as each frame becomes due. Both terminate at 90 ticks
and trace `a7755c63`. The fingerprint covers the tick sequence, per-source
held state, consumed count, position, flash count and cuts. The comparison
covers this script only.

The [schedule oracle](../../../absolute-zero/tests/night_signal.c) checks every frame
through full response for 16 phases at eight schedules, using independent
integer thresholds for discrete feedback, first nonzero motion and the
first full displacement. Equality at a tick boundary matters. These are
means in **milliseconds of schedule time**. Latest-state motion and full
response coincide with the pose.

| Schedule | Pose, both policies | Blended first motion | Blended full response |
|---|---:|---:|---:|
| 30 | 40.625 | 51.042 | 73.958 |
| 60 | 29.167 | 34.375 | 62.500 |
| 75 | 25.208 | 27.708 | 58.542 |
| 120 | 23.438 | 26.042 | 56.771 |
| 144 | 21.528 | 21.962 | 54.948 |
| 240 | 20.573 | 20.573 | 53.906 |
| 1,000 | 18.063 | 18.375 | 51.375 |
| Jitter, 1–50 ms | 38.125 | 38.125 | 73.313 |

**Physical input-to-photon record, §7b.** Linux, Windows and Steam Deck
remain unmeasured. The [device procedure](../../../absolute-zero/RUN.md#device-record)
specifies contact-to-white-flash capture, sample reporting and uncertainty.
Neither ideal timing nor driver submission includes the entire physical
path. No pass threshold has been set.

## Components and authored content

* [Hosted comparisons](../../../tests/host/components/run.py) run the six
  Delta VI fixtures, five Delta VII fixtures and one audio harness. At
  [cca2b68](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50964197501)
  all twelve ran on GCC and Clang Linux x64 and clang-cl Windows x64.
  The x64 builds request SSE2 and disable contraction. Windows additionally
  uses `/fp:precise`. All 713 production transform lines, including all six
  sensitive binary32 lines, compare strictly. Out-of-range float casts from
  Delta VII are excluded. Their undefined behavior remains a hold.
* Four further unchanged global units have no diagnostics under both
  GCC width probes. They are audio_rate (8007CCA0), audio_enable
  (80083C2C), audio_clock (80083D38) and audio_index (80087FFC).
  [Audio fixture](../../../tests/host/components/audio.c) observations include
  fractional carry, elapsed/tick wrap, active gating, queue-before-track
  order, range endpoints and sample delay alignment. The Python oracle
  computes elapsed time from the initial phase and total ticks and rounds
  rate products to binary32. All 2,445 lines including the header matched.
  Perturbing the fractional increment, order, endpoint or alignment caused
  a mismatch each time. The callbacks log order only. No mixer or device
  audio is emulated.
* [Assertion decision](../../architecture.md#native-layout-policy).
  Retain unconditional target checks. First prove inventory selection
  fails with the real header. Then run an explicitly separate opaque-type
  variant with no Actor or Controller layout available. All 2,049 lines
  pass there. No production edit or 64-bit target layout claim follows.
* [AZP1](../../../absolute-zero/rules/README.md) defines complete big-endian
  placement tables, resolved settings, domain, seed and version. The
  pure C11 rules handle both 85 and 92 checks, fixed-point spheres,
  bounded retries and refusal-safe grants. Python and C agree on all
  four [synthetic goldens](../../../absolute-zero/tests/placements.py) at accepted
  attempts 2, 8, 0 and 14. The optional comparison also passed on both
  Linux compilers against the logical modules of
  [MKMSZR 6c86468](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468/src/mkmszr/global_generation.py)
  at attempts 0, 0, 1 and 2. The [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468/wiki/Global-Item-Materialization-and-Solvability.md)
  distinguishes the V3 playtest from default V2. No ROM mapping, save
  codec or full frontend configuration is part of this comparison.
* [Ventus](../../../absolute-zero/characters/ventus.json) works through Delta
  VII's source and resource checks. The [fighter/1 review](../../../absolute-zero/characters/README.md)
  binds the formerly opaque native target to complete rows and checked
  indices following [Sigma II](../sigma/sigma2.md#recommended-character-framework-interfaces).
  The generated pattern resolves in memory. Tampering, 13 schema mutations
  and duplicate properties are rejected. A future executor must still
  enforce interruption, cleanup and payment. There are no commercial
  characters, animations, resources or target callback addresses here.

## Executed builds and pacing

At [bba1421](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50967969374)
Linux x64 GCC and Clang ran on X11/Xvfb with Vulkan llvmpipe, and Windows
x64 clang-cl ran on D3D12 with the Microsoft Basic Render Driver. These
are all software GPU implementations. Each ran the installed application,
captured PNGs with HUD enabled and disabled, checked the replay fingerprint,
and recorded six **separate** pacing logs without screenshots. The Windows
test was on Windows. A separate successful MinGW cross-link carried no
execution credit. Local Linux runs also exercised SDL's offscreen Vulkan
window and GPU readback. A local Xvfb launch was unavailable because the
execution environment disallowed Unix sockets.

Three-second, 640 × 360 sweeps on separate CI runners follow. Each cell is
**submissions per second / p95 interval in ms**. The first submission has
no preceding interval. Each of the 24 runs ended with 90 ticks, zero late
events and the same fingerprint. The values include stalls. Different
runners have different load and drivers, so this is not a compiler benchmark.

| Requested cap | Linux GCC | Linux Clang | Windows clang-cl | Steam Runtime |
|---|---:|---:|---:|---:|
| 30 | 30.10 / 34.37 | 30.14 / 34.28 | 30.03 / 33.84 | 30.11 / 34.11 |
| 60 | 60.20 / 17.41 | 60.29 / 17.67 | 60.07 / 17.36 | 60.20 / 17.23 |
| 120 | 120.12 / 9.08 | 119.89 / 9.15 | 65.05 / 17.35 | 120.10 / 9.20 |
| 144 | 143.47 / 7.76 | 125.10 / 9.02 | 64.56 / 16.56 | 136.68 / 8.14 |
| 240 | 147.76 / 7.55 | 140.50 / 8.38 | 64.30 / 16.66 | 136.53 / 8.15 |
| Uncapped | 147.80 / 7.48 | 126.17 / 8.82 | 64.80 / 17.65 | 135.56 / 8.14 |

These logs measure CPU submissions through SDL_GPU. Actual presentation
depends on vsync, compositor, driver and monitor. No physical refresh-rate
or input-to-photon result follows. The Windows runner saturated near 65
submissions/s. A requested 240 cap did not produce 240 submissions/s.

### Steam Runtime and hardware

All four CTests passed in the pinned Steam Linux Runtime 3 SDK. The bare
SDK had no GPU backend. Its distro Mesa 20.3 lavapipe was also rejected by
SDL_GPU even with X11 services. The SDK 3 binary ran with modern Mesa on
Linux. We retained the older package ABI and separated build and graphics
test environments. In [the Steam job](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50967969374/job/157346146739),
the same SDK 3 archive was unpacked in a pinned Steam Runtime 4 SDK
container. X11, Vulkan and llvmpipe ran both HUD modes, produced GPU
captures and passed all six pacing sweeps there. The [native workflow](../../../.github/workflows/native.yml)
records the exact image digests. This qualifies as container execution
under §3. Physical SteamOS and Gaming Mode remain unverified.

### Input and settings

The [SDL platform test](../../../absolute-zero/tests/platform.c) checks every
script timestamp, virtual analog motion and button input, disconnection
and state release. It saves, replaces and reloads settings and rejects
truncated and overlong records. A separate four-way Linux replay at
60 FPS paired each interpolation setting with each HUD setting. All
four returned the same digest. Live keyboard hardware, gamepad mappings,
physical hot-plug, focus, fullscreen, Deck controls and suspend/resume
need the owner checklist. Synthetic event injection cannot verify those.

## Preservation

Base [3496034](https://github.com/smeagol44/MKMSZ-Decomp/commit/34960349ff102cfc21e748a54d143fdb240615bf)
includes Omega XIV and the #167 verification follow-up. `make n64-check`
ran twice with the clean, read-only USA Rev. 0 input and the pinned
ultralib e24c836. The second run used `PREVIOUS` pointing outside the build
to the retained intake report. The N64 inputs remained identical throughout
this PR. Neither run uploaded media or proprietary output.

* Assembly, mixed and external SDK outputs all compared identical to stock.
  SHA-256 for each was `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
* The mixed, external and retained reports are byte-identical.
  2,254 / 2,254 exact, 722,116 / 811,908 bytes (88.94%), zero maintained
  nonmatching C. No matching or semantic credit. Census, dashboard and
  source ownership passed. No change to the historical Makefile, `src/`,
  assembly, config, manifests or digests. Delta VI now includes the same
  SHA-256 helper from a shared freestanding header.
* Clang ASan and UBSan passed the clock and placement tests. Leak detection
  could not run under the local tracing environment. No sanitizer claim
  for external graphics drivers or the full application.
* In a detached worktree at `0c5bd95`, `make test` passed all 409 local
  tests (no skips, ASan leak detection disabled). [Media-free CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50966809052)
  passed 408 and skipped one MinGW availability test on the same
  revision. At `bba1421` the four CTests, host probes
  and installed application checks passed in their respective jobs.
  The 18 tracker tests and static preview passed locally. The tracker
  workflow checks the proposed preview in Chrome on the PR head.

## Package record

[Workflow 50967969374](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50967969374)
produced the review builds. Linux and Deck retain the inner executable
tar archives, Windows uses the artifact ZIP. Each has the executable,
its SDL library, both license notices and the device procedure. Packages
are unsigned. Keep them outside Git. The source and build commands remain
available after CI artifacts expire.

| Package | SHA-256 |
|---|---|
| Linux x64 GCC | `2a41fd8a3041ed7371168c7cb12a8538db14de81ff9aeff3d20c6cd1b8552ddb` |
| Windows x64 clang-cl | `fb2ffd6e5dfd5dd1218694909312deb86daa53119a2f1aa7b3fc4c911eebcefb` |
| Steam Deck, SDK 3 | `125fc85a30cec330c08d1ff7acad27cc8ff773552cb3f5bd25396e785f2a5dc4` |

## Acceptance and next steps

| Delta VII §5 | Disposition |
|---|---|
| 1–2, preservation | Verified on the unchanged matching inputs. Native packages and CI contain no game assets. |
| 3–6, application | Linux, Windows and Steam container execution recorded above. Timestamp and controller automation passed. Physical controls and display checks remain open. |
| 7–8, response and overlay | Schedule oracle and overlay invariance passed. Physical input-to-photon records outstanding on all three platforms. |
| 9–11, components | Windows fixtures and four additional audio units passed within the stated boundaries. Host layout policy proposed for independent review. No target source change. |
| 12–13, portable data | Golden placements and synthetic fighter binding verified. Independent schema review remains open. |
| 14–15, owner decisions | No project license change or GPL adoption. Stable 30 Hz only, slowdown deferred. |

Mark's independent review and the hardware evidence remain open. Start
with the device record, compare jitter and missed frames on real displays
and investigate input delivery when the OS queues a late event. Next
review stable item identity and atomic grant/save behavior, then test
special cancellation at every wait using synthetic resources. Keep
gameplay integration, donor codecs and presentation enhancements separate.
