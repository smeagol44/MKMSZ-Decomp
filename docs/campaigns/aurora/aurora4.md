# Aurora IV · Temple

The default ROM launch now plays Temple from the opening jump to the
transition to Wind. You can move, fight, earn XP, use inventory and powers,
die, retry, defeat Scorpion, operate the map and climb out. Wind does not
load. This is a native application with **hybrid game execution**. The
original scheduler drives play. Some calls enter recovered C directly.
The remaining stage instructions run from your own image through a small
C interpreter. No recorded poses, AI script or forced progression drive a
live game.

[Build](../../../absolute-zero/README.md) · [Controls and walkthrough](../../../absolute-zero/RUN.md) ·
[Reference route](../sigma/sigma5.md) · [Review](https://github.com/smeagol44/MKMSZ-Decomp/pull/183)

## Play

Extract the entire package. Run `./aurora --rom "/path/to/MKMSZ.z64"`
or `.\aurora.exe --rom "D:\Games\MKMSZ.z64"`. A plain launch looks beside
the executable for `MKMSZ.z64`. The game requires a clean big-endian USA
Rev. 0 image. It is read into memory, checked before use and never written.
No image, decoded assets, sound bank, footage or screenshots ship.

Wait about eight seconds for control. Head right. Leave the bar to the
right and drop into the pit. Turn left on the lower floor. Defeat Scorpion,
then stand at the far left facing left and press D or click the left stick.
Return to the rope and climb until you can leave to the right. F1 shows
diagnostics. R restarts. Use `--checkpoint 3` to go straight to the boss
with fresh stats. The five direct starts are practice aids. Death during
a normal run follows the game's own retry path.

**Windows.** The [Delta XII investigation](../delta/delta12.md) recorded
three failed D3D12 duels and three successful Vulkan runs. Windows now tries
Vulkan first unless an explicit driver has been selected. D3D12 remains
an initialization fallback. Use `--gpu vulkan` to require Vulkan, or
`--gpu d3d12` for a deliberate comparison. No recovery is attempted after
a driver crash. The underlying D3D12 fault is unresolved.

## What runs where

| Responsibility | Execution and evidence |
|---|---|
| Frame and process scheduling | [Stage](../../../absolute-zero/game/stage.c) starts at the Sigma V boundary, seeds the pools and RNG and launches the stage process. The original dispatcher, waits, linked controllers, replacement, stack switches and teardown run in the guest address space. The host services the retrace wait at 80014280 with 80015950. |
| Gameplay | Original controller and overlay paths handle input, action dispatch, enemy decisions, collision and floor state, damage, reactions, animation, switches, gates, pillars, pickups, XP, retry and boss progression. A subset of calls crosses the [typed bridge](../../../absolute-zero/game/bridge.c). The duel policy and flat practice floor are absent here. |
| Memory and I/O | The game allocates from its own pools and loads its overlay. The host supplies checked memory spans, synchronous local file transfers, pad reads and selected services in place of device I/O, drawing and console sound. Held input comes from SDL, or from the reference tape only when explicitly replaying or testing. |
| Scene | [Snapshots](../../../absolute-zero/game/visual.c) feed the [mesh and texture reader](../../../absolute-zero/practice/temple.c) and [SDL_GPU presenter](../../../byward/render/renderer.cpp). Camera, actor, layer and moving object values come from live memory. |
| Inventory | The guest menu job runs, including its power-tier update and item consumption. The host observes the arguments at 800728B0, copies bounded captions from local memory and draws the panel. Controller Pak probes and rumble are suppressed. |
| Sound | The game's constructors produce sound requests. [Message capture](../../../absolute-zero/game/sound.c) copies values including tag, bend, level and pan into the [native output path](../../../byward/audio/mixer.c). The WESS sequencer, VADPCM decoding and host synth run locally. |

### Why keep an interpreter?

[Sigma V](../sigma/sigma5.md#what-aurora-iv-needs) observed hundreds of
resident entries on one route, including calls that suspend on process
stacks. A handwritten substitute for each continuation would put the
enemy, collision, clock and resource contracts back in host code. The
[interpreter](../../../byward/execution/machine.c) keeps these interactions
together while individual functions move to readable C. It covers a
subset of user-mode instructions with delay slots, big-endian access to
8 MiB of private RAM, instruction budgets and explicit failure on unknown
operations. It generates no executable code. It is specific to the checked
revision and service boundary. It does not boot a console or model an
entire machine. The installed executable has no Python or Unicorn dependency.

[Projection](../../../absolute-zero/practice/project.py) selects **23** maintained
definitions for the gameplay bridge. Its generated address list and C
bodies stay in the build directory. The adapter reads the fields each
function uses, supplies native locals and writes back specific results.
Overlay calls require the Temple bank and stage 0. A sound-enabled run
entered 22 addresses directly, 279,035 calls in all. `random_step` is
also called inside the projected random code. The entry mask was
`007ffffd`. This count excludes the separate media, rendering and WESS
helpers. It confers no new N64 matching credit.

| Group | Projected functions |
|---|---|
| Random | `random_seed`, `random_step`, `random_word`, `random_uniform`, `random_spread` |
| Bounds | `actor_top_pixels`, `actor_bottom_pixels`, `actor_left_pixels`, `actor_right_pixels` and the four corresponding `_fixed` functions |
| Motion and combat | `player_set_horizontal_velocity`, `actor_clear_motion`, `animation_rate_init`, `contact_inset_horizontal`, `strike_test_action_block`, `controller_apply_damage` |
| Progression and overlay | `evaluate_power_tier`, `temple_player_overlaps_trigger`, `temple_player_overlaps_trigger_13`, `temple_end_boss_defeat` |

### Timing and presentation

The application advances at 30 steps/s with the original three-tick wait
charge and reaction paths together, as measured in [Sigma IV](../sigma/sigma4.md).
Solo and duel retain their previous timing for regression. Render frames
can interpolate camera, object translation and surviving actor positions.
Visibility changes, large jumps and actor identity changes prevent blending
across transitions. Pose selection stays on the simulation clock. There
is no optional console slowdown.

The scene uses the original packaged geometry, indexed texture data,
camera tree and scrolling backgrounds. Sprite decoding includes fighter
frames, bounded type 2 and 4 effects and preinstalled file 64 pickup slots
605–614. The latter restored an easy-difficulty pickup that initially
failed to decode on 361 frames. A zero decode-miss count tests submissions
from the selected actor list. It cannot establish complete visibility or
pixel agreement. This is a host painter with approximate depth, clipping,
lighting, effects, shadows, rope, HUD, inventory and transitions. Missing
palettes can use a flat fallback. The bar crossing, overlapping fighters
and shaft are priority visual comparisons. RT64's microcode recognition
and Delta XII graphics experiment leave live display lists unverified.

### Audio boundary

[Delta XIII](../delta/delta13.md) and [Echo I](../echo/echo1.md) underpin
the [WESS library](../../../byward/audio/README.md). Predecode waveforms
before starting SDL output. The simulation publishes value copies to a
bounded queue. The output clock consumes 184-frame stereo blocks at
22,047 Hz with a four-block lead. Stops, tag updates and master gains
reach the player. Audio uses separate random state so muting it cannot
alter the fights compared with the silent lab. This is a deliberate
adaptation. Other driver calls can be suppressed. Full queue semantics,
pause, hardware resampling, envelope rounding, auxiliary effects and
voice stealing remain approximate or absent. Use `--mute` for comparison.

**Review follow-up.** The first version clamped an already late command
to the producer's idea of the current block. The revised queue retains
the original deadline and counts late commands once at consumption.
`worst_blocks` reports the largest overrun. Restart locks the SDL stream,
clears queued PCM, resets the command queue, clock, sequencer and active
voices, then reuses the decoded bank. An ordinary in-game WESS stop can
still fade. Samples already delivered to a device cannot be recalled.

The corrected diagnostic exposed a startup offset. SDL could begin
rendering silence before the window and pipelines were ready. Start
the stage audio timeline on its first simulation step, including after
a restart. Two short 60 FPS probes (about 500 steps) on the same host
went from 56 late commands with an 18-block maximum to three with a
one-block maximum. These measurements include host scheduling noise.

The [media-free callback test](../../../byward/tests/mixer.c) compares
1,104 stereo frames from six linear blocks with a real unbound SDL
stream read in chunks of 1, 197, 71, 2, 400 and 433 frames, interspersed
with two zero requests. PCM matched exactly. Empty requests changed
neither cursor nor backlog. A command posted two blocks late registered
one delay of two blocks. With an active looping voice, pending command
and PCM backlog, restart cleared all three and the next block was silent.

**Slow output.** At `5c7e35a`, a diagnostic 144 FPS run ended at audio
block 17,484 against a nominal 17,817. Two commands were still pending.
Using only nominal timestamps could therefore add about 2.8 seconds of
latency under load, even with no ring overflow. Live commands now become
eligible at the earlier of their nominal deadline and four blocks beyond
the producer's last observation of the mixer cursor. Both clocks advance
monotonically between resets. This limits how much future audio a command
waits behind. It cannot bound a blocked device or the OS playback buffer.
The nominal deadline remains available to measure lateness. Offline timing
is unchanged. `retimed`, `max_trim_blocks` and `pending` distinguish
adjustments and backlog from missed deadlines and drops. The test also
forces two ordered commands 90 and 91 simulation steps into the future,
checks four untouched blocks, then verifies the new level and an empty queue.

To repeat the slow-output check on Linux, launch the Temple replay with
`SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_AUDIO_DUMMY_TIMESCALE=1.1`
and `--compact --fps 60`. With the dummy delay scaled up 10%, all four
music requests, 446 effects and 1,517 updates were consumed. There were
1,988 retimed commands, a maximum trim of 1,550 blocks, zero drops, zero
late commands and an empty queue at shutdown. The mix started 2,577 voices.
The number of voice starts depends on the output clock and how long voices
can overlap. Keeping control changes close to play does not correct device
rate or promise an identical mix.

## Verification

Start with merged `77c5c0a`. The runtime and refreshed owner packages
use `f005e4b8bed82c7a8b934eb8869e35fc62eadb7d`. The live input driver
is a separate test-only target. Mark independently checked the initial
`3d818c3` stage and Linux and Steam Runtime packages. The audio follow-up
below supersedes that build.

* Reproduced all **58** reference events and compared **4,461** ordered
  samples before and after C substitution against the separate Unicorn
  lab. Compared 420 more steps at each of retry points 1–5. The stream
  includes stage, selector, lock, gates, finish, lives, player action,
  integer X/Y and HP, four column positions and active enemy slot,
  kind, coordinates, HP and action. This is a shared starting setup and
  service model. The comparison excludes full RAM, camera pixels, sound
  samples and unsampled register state.
* [Replay](../../../absolute-zero/app/play.c) verified 4,317 active player steps,
  4,054 sprite decodes, zero misses, stage 1 at **4,381**, final digest
  **`b1087c80`** at 4,461. The live game stops at the first handoff.
  [Live input test](../../../absolute-zero/tests/temple_live.c) sent virtual
  keyboard or gamepad transitions through normal event routing at
  simulated 60, 120, 144 and 240 Hz. Each produced **`2c02fb00`** at
  4,381, zero late inputs and a successful low-punch restart. These are
  simulated presentation schedules.
* [Alternate inputs](../../../absolute-zero/tests/stage_paths.c) exercised 12
  fixed or seeded paths from all six selectors, plus the first 1,800
  steps on each difficulty. The idle boss run retried twice and reached
  game over at 5,686. Three branches from step 2,308 (XP 110, tier 1)
  triggered Ice Blast (action 1A, mana 166 to 134), opened the power
  page and consumed herbs (HP 102 to 166). No forced player state.
  These are checks of native behavior, without an independent comparison
  of every branch or every special.
* Private scene inspection sampled the entrance, pillars, bar and moon,
  lower enemies, Scorpion, map, climbing and both inventory pages.
  No captures are distributed.
* Offline WESS reported 4 music requests, 446 effects, 1,517 updates,
  2,870 voice starts, peak 9,071 and no dropped or delayed messages.
  The local 144 FPS SDL dummy run processed the same request counts
  and started 2,833 voices. Three commands missed their nominal
  deadline by one block, 1,981 were retimed, none dropped or pending.
  Listening, device latency and PCM agreement with the console remain open.
* The original fight tables reproduced 25 moves, 60 exchanges, 157
  attacks and 346 reactions. A Clang 19 multilib build under qemu-i386
  passed 56 Temple overlay scenarios with both zero and seeded state
  across 24 units. Solo matched 931 snapshots on 20 fields. Duel
  matched 8,214 strike queries and completed four 20,000-tick runs.
  Installed practice replays retained `f33831c0` and `6d82f43a`.
  Night Signal retained `a7755c63`.
* GCC Release and Clang sanitizer builds passed 14 CTests. The integrated route
  and alternate inputs passed ASan and UBSan. A 16 MiB zero-filled
  file was rejected before stage startup. Leak detection was disabled
  in this environment. The [media-free matrix](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51227862778)
  passed on Linux GCC, Linux Clang, Windows clang-cl and Steam Runtime 3.
* No matching source, linker layout or historical toolchain change.
  Assembly, mixed and external SDK images all compared byte for byte
  with the supplied ROM. The repeated SDK check resumed with
  `make verify-sdk`. Both reports matched the intake. Retained 2,277
  exact functions, 757,136 / 811,908 mapped CPU bytes (93.2539%),
  zero maintained nonmatching functions. ROM SHA-256
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.

### Owner packages

The archives come from the [native workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51227862778).
Verified the downloaded artifact digests and the contents of each package.
The two tarballs retain the executable bit. Each package contains only the
application, SDL library, SDL and ImGui notices and RUN.md.

| Package | SHA-256 |
|---|---|
| Aurora-IV-Linux-x64.tar.gz | `a6c4c6d59db92ac77ff5b4cd5318de15c9df31175bfddbcc6597c3624f8c92ac` |
| Aurora-IV-Windows-x64.zip | `08e847929533b5f40496d352cc3bb7a9e20e7ffd70f2583b86975ff8390698fb` |
| Aurora-IV-Steam-Deck.tar.gz | `e0e8e23b480946edcef8ed1b9b9af9207c3ebbaeae126abc44e8c72a507ea200` |

| Downloaded binary | Local execution | Temple submissions/s |
|---|---|---|
| Linux GCC | Private verification and SDL window replay, compact offscreen Vulkan | 59.83 at cap 60 |
| Steam Runtime 3 | Same tests on the Linux host outside Gaming Mode | 118.72 at cap 120 |
| Windows x64 | Media-free CI execution only. A local Wine session could not start. | Unmeasured |

| Audio run | Effects | Updates | Voices started | Retimed | Max trim in blocks | Late | Worst late in blocks | Dropped | Pending |
| ---|---:|---:|---:|---:|---:|---:|---:|---:|---: |
| Linux GCC at 60 | 446 | 1517 | 2824 | 1980 | 257 | 3 | 1 | 0 | 0 |
| Steam Runtime at 120 | 446 | 1517 | 2830 | 1983 | 229 | 0 | 0 | 0 | 0 |

The separate Linux Clang download also passed private verification.
The local release build at the same runtime revision also completed the
route at 142.12 submissions/s with a 144 cap.
Window runs used llvmpipe and dummy audio. They measure frame submissions to SDL. Real display cadence, speaker output, controller latency,
Steam Input, suspend, Windows game rendering and physical Deck remain
owner tests. Record OS, driver, backend, input, cap and first differing
event. Keep game media and captures private.

### Reproduce

Follow the [build prerequisites and presets](../../../absolute-zero/README.md#build).
Set `ROM` to your own clean image, `ULTRA` to the project SDK checkout and
use the project's Python environment for the independent lab. For the
overlay comparison use a compiler with a working 32-bit environment.
Set `PREVIOUS` to an external copy of the merged baseline's
`build/functions-O2.json` for the last command. Run these from the
repository root after installing the Linux GCC build.

```sh
B=build/aurora-linux-gcc
A=build/aurora-installed/aurora
ctest --test-dir "$B" --output-on-failure
"$A" --rom "$ROM" --temple --verify
"$A" --rom "$ROM" --temple --replay --fps 144 --compact
"$B/temple_live" "$ROM"
"$B/temple/stage_paths" "$ROM"
python3 tools/run_trace.py temple_run "$ROM" --check
python3 native/tests/temple_run.py "$B/temple/stage_trace" "$ROM" --retries
python3 tools/run_trace.py fight_reference "$ROM" --check docs/campaigns/sigma/sigma4
python3 tools/overlay_host.py "$ROM" --stage temple
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$PREVIOUS"
```

The native build
itself needs neither SDK nor N64 build. Run the [practice comparisons](../../../absolute-zero/README.md#optional-comparison-with-the-original-instructions)
separately.

## Recommended sequence

1. Test the packages on Bazzite, Windows and physical Deck. Compare
   stereo direction, bar visibility, overlapping actors, finish timing
   and the rope ascent against private gameplay. Collect D3D12 diagnostics
   independently of the Vulkan workaround.
2. Capture alternative fight, pickup, death and power traces, then compare
   more state including subpixel velocity, camera, inventory and sound tags.
   Replace additional guest calls with typed C in small verified groups.
3. Validate a live scene against the original graphics task and compare
   output samples with an independent audio reference. Establish a Wind
   loader and retry trace before expanding the playable boundary.
