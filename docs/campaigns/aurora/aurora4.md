# Aurora IV · Temple

The default ROM launch now plays Temple from the opening jump to the
transition to Wind. You can move, fight, earn XP, use inventory and powers,
die, retry, defeat Scorpion, operate the map and climb out. Wind does not
load. This is a native application with **hybrid game execution**. The
original scheduler drives play. Some calls enter recovered C directly.
The remaining stage instructions run from your own image through a small
C interpreter. No recorded poses, AI script or forced progression drive a
live game.

[Build](../../../native/README.md) · [Controls and walkthrough](../../../native/RUN.md) ·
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
| Frame and process scheduling | [Stage](../../../native/temple/stage.c) starts at the Sigma V boundary, seeds the pools and RNG and launches the stage process. The original dispatcher, waits, linked controllers, replacement, stack switches and teardown run in the guest address space. The host services the retrace wait at 80014280 with 80015950. |
| Gameplay | Original controller and overlay paths handle input, action dispatch, enemy decisions, collision and floor state, damage, reactions, animation, switches, gates, pillars, pickups, XP, retry and boss progression. A subset of calls crosses the [typed bridge](../../../native/temple/bridge.c). The duel policy and flat practice floor are absent here. |
| Memory and I/O | The game allocates from its own pools and loads its overlay. The host supplies checked memory spans, synchronous local file transfers, pad reads and selected services in place of device I/O, drawing and console sound. Held input comes from SDL, or from the reference tape only when explicitly replaying or testing. |
| Scene | [Snapshots](../../../native/temple/visual.c) feed the [mesh and texture reader](../../../native/player/temple.c) and [SDL_GPU presenter](../../../native/app/sdl_gpu.cpp). Camera, actor, layer and moving object values come from live memory. |
| Inventory | The guest menu job runs, including its power-tier update and item consumption. The host observes the arguments at 800728B0, copies bounded captions from local memory and draws the panel. Controller Pak probes and rumble are suppressed. |
| Sound | The game's constructors produce sound requests. [Message capture](../../../native/temple/sound.c) copies values including tag, bend, level and pan into the [native output path](../../../native/app/music.c). The WESS sequencer, VADPCM decoding and host synth run locally. |

### Why keep an interpreter?

[Sigma V](../sigma/sigma5.md#what-aurora-iv-needs) observed hundreds of
resident entries on one route, including calls that suspend on process
stacks. A handwritten substitute for each continuation would put the
enemy, collision, clock and resource contracts back in host code. The
[interpreter](../../../native/temple/machine.c) keeps these interactions
together while individual functions move to readable C. It covers a
subset of user-mode instructions with delay slots, big-endian access to
8 MiB of private RAM, instruction budgets and explicit failure on unknown
operations. It generates no executable code. It is specific to the checked
revision and service boundary. It does not boot a console or model an
entire machine. The installed executable has no Python or Unicorn dependency.

[Projection](../../../native/player/project.py) selects **23** maintained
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
the [WESS library](../../../native/audio/README.md). Predecode waveforms
before starting SDL output. The simulation publishes value copies to a
bounded queue. The output clock consumes 184-frame stereo blocks at
22,047 Hz with a four-block lead. Stops, tag updates and master gains
reach the player. Audio uses separate random state so muting it cannot
alter the fights compared with the silent lab. This is a deliberate
adaptation. Other driver calls can be suppressed. Full queue semantics,
pause, hardware resampling, envelope rounding, auxiliary effects and
voice stealing remain approximate or absent. Use `--mute` for comparison.

## Verification

Start with merged `77c5c0a`. Runtime and packages were built at
`3d818c31693377589272497df7aba69536fea066`. The subsequent private live
driver is a test-only target. The packaged application sources are unchanged.

* Reproduced all **58** reference events and compared **4,461** ordered
  samples before and after C substitution against the separate Unicorn
  lab. Compared 420 more steps at each of retry points 1–5. The stream
  includes stage, selector, lock, gates, finish, lives, player action,
  integer X/Y and HP, four column positions and active enemy slot,
  kind, coordinates, HP and action. This is a shared starting setup and
  service model. The comparison excludes full RAM, camera pixels, sound
  samples and unsampled register state.
* [Replay](../../../native/app/play.c) verified 4,317 active player steps,
  4,054 sprite decodes, zero misses, stage 1 at **4,381**, final digest
  **`b1087c80`** at 4,461. The live game stops at the first handoff.
  [Live input test](../../../native/tests/temple_live.c) sent virtual
  keyboard or gamepad transitions through normal event routing at
  simulated 60, 120, 144 and 240 Hz. Each produced **`2c02fb00`** at
  4,381, zero late inputs and a successful low-punch restart. These are
  simulated presentation schedules.
* [Alternate inputs](../../../native/tests/stage_paths.c) exercised 12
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
  The SDL dummy runs below recorded 2,869 starts by shutdown. They do
  not flush the offline tail. One delayed command occurred at 60 FPS,
  none at 120 or 144, with zero drops. Listening and device latency are
  unverified. No PCM equality claim.
* The original fight tables reproduced 25 moves, 60 exchanges, 157
  attacks and 346 reactions. A Clang 19 multilib build under qemu-i386
  passed 56 Temple overlay scenarios with both zero and seeded state
  across 24 units. Solo matched 931 snapshots on 20 fields. Duel
  matched 8,214 strike queries and completed four 20,000-tick runs.
  Installed practice replays retained `f33831c0` and `6d82f43a`.
  Night Signal retained `a7755c63`.
* GCC and Clang sanitizer builds passed 13 CTests. The integrated route
  and alternate inputs passed ASan and UBSan. Leak detection was disabled
  in this environment. The [media-free matrix](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51223449967)
  passed on Linux GCC, Linux Clang, Windows clang-cl and Steam Runtime 3.
* No matching source, linker layout or historical toolchain change.
  Assembly, mixed and external SDK images all compared byte for byte
  with the supplied ROM. The repeated SDK check resumed with
  `make verify-sdk`. Both reports matched the intake. Retained 2,277
  exact functions, 757,136 / 811,908 mapped CPU bytes (93.2539%),
  zero maintained nonmatching functions. ROM SHA-256
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.

### Owner packages

The archives come from the [native workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51223449967).
Verified the downloaded artifact digests and the contents of each package.
The two tarballs retain the executable bit. Each package contains only the
application, SDL library, SDL and ImGui notices and RUN.md.

| Package | SHA-256 |
|---|---|
| Aurora-IV-Linux-x64.tar.gz | `cc44ffcac735040ba8b49fbc5128d590fde93295847be1be744dbb0748cc9d60` |
| Aurora-IV-Windows-x64.zip | `66d6f1fdb6275c741f6d2350999f3424e1d0799b5df85fbc09486a2c24d6066e` |
| Aurora-IV-Steam-Deck.tar.gz | `8462793a9b5438cba930f3f140b87bfabc469889ed7af4c0bd2a7f9b2ce78962` |

| Downloaded binary | Local execution | Temple submissions/s |
|---|---|---|
| Linux GCC | Private verification and SDL window replay, compact offscreen Vulkan | 59.66 at cap 60, 141.99 at 144 |
| Steam Runtime 3 | Same tests on the Linux host outside Gaming Mode | 117.21 at cap 120 |
| Windows x64 | Media-free CI execution only. A local Wine session could not start. | Unmeasured |

The separate Linux Clang download also passed private verification.
Window runs used llvmpipe and dummy audio. They measure CPU-side
submissions. Real display cadence, speaker output, controller latency,
Steam Input, suspend, Windows game rendering and physical Deck remain
owner tests. Record OS, driver, backend, input, cap and first differing
event. Keep game media and captures private.

### Reproduce

Follow the [build prerequisites and presets](../../../native/README.md#build).
Set `ROM` to your own clean image, `ULTRA` to the project SDK checkout and
use the project's Python environment for the independent lab. For the
overlay comparison use a compiler with a working 32-bit environment.
Run these from the repository root after installing the Linux GCC build.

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

Set `PREVIOUS` to an external copy of the merged baseline's
`build/functions-O2.json` before running the final line. The native build
itself needs neither SDK nor N64 build. Run the [practice comparisons](../../../native/README.md#optional-comparison-with-the-original-instructions)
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
