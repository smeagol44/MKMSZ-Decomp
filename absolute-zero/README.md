# Absolute Zero

Mortal Kombat Mythologies: Sub-Zero as a PC application on
[Byward Engine](../byward/README.md). [Play](RUN.md) with your own clean USA
Rev. 0 big-endian cartridge image. A plain launch opens the application: the
ROM screen the first time, then the main menu, the Byward Engine splash and the
campaign. `--rom PATH` or a positional path goes straight into the campaign.
The game runs [recovered C natively](lift/README.md), with the engine's
interpreter for code that has none and for the few functions that only it keeps
exact. [Atlas II](../docs/campaigns/atlas/atlas2.md) describes the application
and its packages, [Atlas III](../docs/campaigns/atlas/atlas3.md) its separation
from the engine, [Aurora V](../docs/campaigns/aurora/aurora5.md) the
five-stage reference run and live play, and
[Aurora VI](../docs/campaigns/aurora/aurora6.md) its picture, widescreen,
sound and settings, with their limits.
[Aurora VII](../docs/campaigns/aurora/aurora7.md) draws the game's words in full
resolution and gave the menus the look of the original's.
[randomizer/](randomizer/) is the Randomizer, a module beside the stock game:
[Entropy I](../docs/campaigns/entropy/entropy1.md). [archipelago/](archipelago/) joins its
runs with other players' games: [guide](../docs/archipelago.md),
[Nexus I](../docs/campaigns/nexus/nexus1.md). [soul/](soul/) loads
characters from [packages](../docs/soul.md), for the Randomizer and for the story
with another fighter. [28 of them](../docs/soul-characters.md) come out of an owner's
Mortal Kombat Trilogy image.

Use `--campaign` for the full recording or `--temple` for the old regression with `--verify` or `--replay`. A scripted ROM run
without a mode retains Aurora II solo behavior. `--duel` runs Aurora III.

Night Signal remains the media-free timing demo, now behind
`--night-signal`. No cartridge data or period tools are needed to build, run
CTest or execute that path.
See also [placement rules](rules/README.md) and [character authoring](characters/README.md).

## Build

For repeated edits use the [incremental build and test guide](../docs/engineering/iteration.md).
After configuration, `cmake --build "$b" --parallel 4 --target check-player`
rebuilds the prerequisites and runs that CTest in build directory `$b`.
Retain the full build and CTest commands below for integration.

Use CMake 3.24+, C11, C++17 and Python 3.9+ at configure time. For the component
suite use Python 3.11+. The first configure downloads hash-checked SDL
3.4.22 (zlib), Dear ImGui 1.93.1 (MIT), NanoSVG (zlib) and Mbed TLS 3.6.8
(used under its Apache 2.0 licence) sources. CMake records the
commits and archive hashes. To build offline, pass the matching unpacked
trees via `-DFETCHCONTENT_SOURCE_DIR_SDL3=...`,
`-DFETCHCONTENT_SOURCE_DIR_IMGUI=...`,
`-DFETCHCONTENT_SOURCE_DIR_NANOSVG=...` and
`-DFETCHCONTENT_SOURCE_DIR_MBEDTLS=...`. The optional
`-DBYWARD_SYSTEM_SDL=ON` uses installed SDL3 3.4 headers and libraries.
In that mode the SDL shared library and notices are the packager's responsibility.

For the launch lines set `ROM` to an absolute path to your own image.
Omit `--rom` and its argument for the main menu. Use an empty
installation directory outside the source tree for personal files.

### Linux

On Debian or Ubuntu start with GCC/G++, CMake, Ninja, Python and the
following development and graphics packages. Substitute Clang and
`linux-clang` to exercise the second configuration. Run in a build
container on immutable systems. Run the installed directory on the host.

```sh
sudo apt-get install build-essential cmake ninja-build python3 libx11-dev libxext-dev \
  libxrandr-dev libxi-dev libxcursor-dev libxfixes-dev libxss-dev libxtst-dev \
  libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libudev-dev libdbus-1-dev \
  libegl-dev libgl-dev libvulkan1 libasound2-dev libpulse-dev libpipewire-0.3-dev
cd absolute-zero
python3 -m pip install -r ../byward/lift/requirements.txt  # in a virtual environment
cmake --preset linux-gcc -DBYWARD_LIFT=ON
cmake --build ../build/absolute-zero/linux-gcc --parallel 4
ctest --parallel 4 --no-tests=error --test-dir ../build/absolute-zero/linux-gcc --output-on-failure
cmake --install ../build/absolute-zero/linux-gcc --prefix ../build/absolute-zero/installed
../build/absolute-zero/installed/absolute-zero --check-audio
../build/absolute-zero/installed/absolute-zero --rom "$ROM"
```

Without the D-Bus headers SDL leaves out the desktop's file dialog and
Browse falls back to the list inside the program.

Use the system Vulkan driver for your GPU. On a headless Linux test
machine use Mesa Vulkan drivers and `xvfb-run -a`, or try
`SDL_VIDEODRIVER=offscreen` if the driver supports a headless surface.

### Windows x64

Install VS 2022 with desktop C++ support, LLVM/ClangCL, the Windows SDK,
Python and CMake. Run in an x64 developer PowerShell from the repository root.

```powershell
Set-Location absolute-zero
cmake --preset windows
cmake --build ../build/absolute-zero/windows --config Release --parallel 4
ctest --parallel 4 --no-tests=error --test-dir ../build/absolute-zero/windows -C Release --output-on-failure
cmake --install ../build/absolute-zero/windows --config Release --prefix ../build/absolute-zero/installed
../build/absolute-zero/installed/absolute-zero.exe --rom "$env:ROM"
```

The program and its SDL library contain the C runtime, so the installed
folder runs on a machine without Visual Studio. ClangCL runs the
historical host fixtures because the floating-point probe uses a Clang
builtin. The shell itself uses portable C11 and C++17.

### Steam Deck

Use the Steam Deck AppImage or the Steam Runtime archive built in [CI](../.github/workflows/native.yml).
To rebuild, use that pinned x86-64 SDK and CMake version. Inside the SDK
substitute the `steamrt3` preset and `steamrt3` output directory in
the Linux commands. The package includes its SDL library. In Desktop Mode check
`./absolute-zero --replay`, then add the AppImage, or the program from the
extracted archive, as a non-Steam game. Use a standard gamepad layout and
run it directly. Check Gaming Mode scaling and inputs on the device.
Leave Proton disabled for this test.

### Packages

[CI](../.github/workflows/native.yml) builds, starts and uploads every
package. Open a run of *Native checks* and scroll to its artifacts.
GitHub asks for an account and wraps each one in a ZIP.

| Artifact | Contents | Built on |
|---|---|---|
| `Absolute-Zero-Linux-x86_64-AppImage` | the AppImage and the source of its runtime | Ubuntu 22.04, needs glibc 2.34 |
| `Absolute-Zero-SteamDeck-x86_64-AppImage` | the same for Steam Deck | Steam Linux Runtime 3 SDK, glibc 2.31 |
| `Absolute-Zero-Windows-x64` | the program, ready to extract | Windows Server 2022, ClangCL |
| `absolute-zero-steamrt3-x64`, `absolute-zero-linux-x64-*` | the same folders as `.tar.gz` | as named |

[contents.py](package/contents.py) lists the files a package may hold and
stops at any other, so a ROM or save that lies in the folder cannot be
published. To pack an installed Linux build yourself, with `mksquashfs`
(`squashfs-tools`) available, run from the repository root:

```sh
python3 absolute-zero/package/appimage.py build/absolute-zero/installed \
  build/absolute-zero/linux-gcc/make_icon Absolute-Zero-x86_64.AppImage
```

The packer downloads the pinned AppImage runtime and checks its digest.
That small program in front of the package is MIT and contains libfuse
(LGPL 2.1). The packer adds [its notices](package/licenses/AppImage-runtime.txt),
and `--source AppImage-runtime-source.tar` writes the matching source.
Publish that file next to every AppImage, as CI does. Equal inputs give an identical file. The icons are drawn from
[the official mark](assets/Absolute-Zero.svg) during the build.

## Verify

### Installation and player files

The interactive launcher installs private resources once. For automation,
`--install "$ROM"` and `--install-trilogy "$DONOR"` populate the SDL profile.
Use a disposable profile for development. For direct play or verification
`--rom` accepts either the clean cartridge or a verified `mythologies.azr`.
The native YAML editor links the pinned MIT LibYAML 0.2.5 parser. No Python
or Archipelago installation is needed at play time.

From the repository root, after building the test targets, use the following
private checks. Supply a clean Trilogy USA Rev. 2 image as DONOR. The first
test uses temporary copies, migrates a profile, removes both copies and
launches fresh processes. The second reads an existing full roster. For the
last check use a Python environment with Archipelago's generator dependencies.

```sh
b=build/absolute-zero/linux-gcc
python3 absolute-zero/tests/installation.py "$b" "$ROM" "$DONOR"
python3 absolute-zero/tests/strides.py "$b/takes" "$ROM" "$HOME/.local/share/AbsoluteZero/characters"
python3 absolute-zero/archipelago/tests/player_files.py "$AP_ROOT" "$b/player_files"
```

### Training and fighter ownership

Start with [the player guide](RUN.md#training) and the
[Gemini I native roster and handoff](../docs/campaigns/gemini/gemini1.md).
Use clean imports from the installed roster. The quick run covers the
two Jax inputs, failed commands, recovery, combos, item limits and a
Temple rival. Add `--sweep` for the native and imported roster matrix.
The [stabilization audit](../docs/campaigns/gemini/stabilization.md)
adds controls, contact, audio, recoil, the wider room and recovery.
Run the short command during development. Add `--full` for all 18
playable bodies and 19 targets, including Staff Monk. Set `JOBS` to
limit concurrent probes (default four).

```sh
python3 absolute-zero/tests/gemini.py "$b/probe" "$ROM" "$PROFILE/characters" --sweep
python3 absolute-zero/tests/native_combat.py "$b/probe" "$ROM"
```

Set `PROFILE` to the disposable installation folder containing the two
resource packs and the 28 original imports. The installation test above
runs `installed_test training` and `installed_test watch-training` in
separate processes. To repeat those commands manually, run them in that
folder. The first writes `training.azclip`. For a private cross-build check
run the following in a fresh process on each target using its own matching
installation. The reader verifies all visible ticks without a window.

```sh
"$b/absolute-zero" --verify-clip "$PROFILE/training.azclip" "$PROFILE"
```

### Two local players

See [the controls and rules](RUN.md#local-versus) and the
[arena recovery and Gemini III handoff](../docs/campaigns/gemini/arenas.md).
The installation suite also runs `installed_test local`, `versus`,
`interactions` and `traverse`. The first two write private `local.azclip` and
`versus0.azclip` through `versus2.azclip` in the disposable profile.
Use the same cold verifier as above. The latter two exercise installed
environmental contacts, falls, audio requests and roster traversal. For just the command probes run
`gemini.py` without flags. To add the seeded local combat sweep use

```sh
python3 absolute-zero/tests/gemini.py "$b/probe" "$ROM" "$PROFILE/characters" --local-sweep
```

### Instant replay

See [player controls and local storage](RUN.md#instant-replay) and the
[format, compatibility and test notes](../docs/campaigns/sentinel/sentinel2.md).
The `--replay` and `--verify` reference routes retain their own inputs and
digests. The interactive viewer starts in **Extras → Replays**.

`frontend_test` covers migrations, browsing and malformed recordings.
Each host also reads synthetic Story files for simulations 1 and 2 with a
known fighter digest, hue, timestamp and pad, then must reproduce every byte.
`platform_test` exercises the editable virtual pad and keyboard map. The
private `installation.py` command above also needs `instant_test`. It records
and watches after a clean restart. The `sentinel.py` command below runs three
Jax strings and exercises overlapping writes. Keep test clips, previews and
profiles local. The gallery only reads installed packages by roster identity.

To repeat the [cross-build comparison](../docs/campaigns/sentinel/sentinel2.md#replay-exchange),
use a **disposable** working directory per build with installed
`mythologies.azr` and `trilogy.azr`. Run `installed_test play` there. Save
the four `check*.azclip` files separately, copy the other build's four
into their place and run `installed_test watch 144` in a fresh process.
For files recorded before Prometheus IV, use `installed_test watch-v1 144`
to assert that the imported fighter uses the original pools.
This checks each visible tick at a simulated presentation rate, including
the final check printed for each file. Reverse the exchange at a different
rate. Omit the rate to sample once per simulation tick. Never run these
drivers in a player's profile or attach their outputs to CI.

### Memory and allocation checks

With the same private build and roster, run the real actor reset, free
lists, wait, scheduler and exit paths in both modes. These disposable
tests exhaust the lists on purpose. The ordinary game keeps its stock
pools. See [Prometheus IV](../docs/campaigns/prometheus/prometheus4.md).

```sh
BYWARD_LIFT_VERIFY=strict "$b/capacity" "$ROM" "$cast/jax"
BYWARD_LIFT=off BYWARD_THREADS=off "$b/capacity" "$ROM" "$cast/jax"
"$b/probe" "$ROM" --tape 37376 --memory 1
"$b/probe" "$ROM" --seed A --stage 0 --retry 3 --character "$cast/jax" \
    --rival "$cast/scorpion" --run 240:0,20:8000,300:0,3440:2000 \
    --heal 60 --memory 1 --digests 1
```

Compare the last run's `tick` lines with a second run adding
`--fill-sprites 1`. This builds two oversized bodies in memory by filling
the unused sprite slots. The addresses and raw memory hash will differ.
For the local rewind control, run the ordinary pair twice with
`BYWARD_THREADS=off`, first with `--rewind 0` and then `--rewind 7`.
Compare the tick lines, final memory hash and combat notes. The hash
includes the core and mapped bytes. It is a same-build diagnostic.
Peak lists are sampled after each tick and can miss shorter bursts.
The `characters` and `byward_regions` tests need no media.

### Failure diagnostics and private reproduction

See [Report a problem](RUN.md#report-a-problem) for the player path. From
the repository root with the desktop tests built, set `b` to the build
directory and `cast` to a disposable extracted roster. Use fresh local
images and keep all output private.

```sh
"$b/soul" extract "$DONOR" "$cast"
python3 absolute-zero/tests/disarm.py "$b/probe" "$ROM" "$cast"
python3 absolute-zero/tests/sentinel.py "$b" "$ROM" "$cast"
python3 absolute-zero/tests/reproduce.py "$REPORT" "$b/probe" "$ROM" --roster "$cast"
```

The third line deliberately aborts a **child** on Linux with core dumps
disabled. Use an available SDL video driver with Vulkan. The last line
reads an existing controlled failure. Add `--incident crash` for an
unexpected termination. For Randomizer supply the matching private
`--seed`, `--options` and starting `--lives` (1–10, default 5).
See [Sentinel I](../docs/campaigns/sentinel/sentinel1.md) for the limits
and the Temple and Fortress input sequences. The probe reports
which pre-step digest first disagrees and returns a failure if a guest
error recurs.

### Campaign private regression

From the repository root, after building with the lift enabled, use a
clean USA Rev. 0 image. The quick trace check uses pinned digests. Append
`--oracle` to regenerate the independent Sigma VI trace with its Python
dependencies. The profile command expects committed `byward/` and `absolute-zero/` trees.

```sh
build/absolute-zero/installed/absolute-zero --campaign --rom "$ROM" --verify
build/absolute-zero/installed/absolute-zero --tour --rom "$ROM" --fps 0
python3 absolute-zero/tests/launch.py build/absolute-zero/linux-gcc/launch_test --installed build/absolute-zero/installed/absolute-zero --rom "$ROM"
build/absolute-zero/linux-gcc/campaign_paths "$ROM"
build/absolute-zero/linux-gcc/live_sounds "$ROM"
build/absolute-zero/linux-gcc/text_looks "$ROM" 3600
python3 absolute-zero/tests/campaign_run.py build/absolute-zero/linux-gcc/campaign_trace "$ROM"
BYWARD_LIFT_VERIFY=strict build/absolute-zero/linux-gcc/lift_compare "$ROM" --campaign
BYWARD_LIFT_VERIFY=strict build/absolute-zero/linux-gcc/lift_compare "$ROM" --assembly
build/absolute-zero/linux-gcc/lockstep "$ROM"
build/absolute-zero/linux-gcc/lockstep "$ROM" --stage=3 --retry=2 --seed=7 --steps=4000
build/absolute-zero/linux-gcc/lockstep "$ROM" --entered --stage=4 --turn --seed=21 --steps=900
build/absolute-zero/linux-gcc/lockstep "$ROM" --shared --stage=11 --seed=11 --steps=15600
python3 tools/temple_execution.py "$ROM" --campaign
```

`campaign_paths` plays every placement, crosses every stage boundary in live
play with its story pages and runs the ending to its end. `live_sounds` plays
the same placements on random input and fails when copies of an endless sound
pile up or when Polar Blast leaves one behind. `text_looks` draws every stage and
the credits with all three kinds of text and fails when anything but the letters
differs. `lockstep --entered` enters a
stage through its save menu and story, `--turn` turns the pages at once.
`--at STEP --capture FILE.png` with `--stage`, `--campaign --replay` or
`--temple --replay` draws one step without showing a window, and
`--set KEY=VALUE` chooses how. Keep these pictures private.

The media-free launch CTest checks CLI modes, SDL file creation,
replacement and failed writes in a temporary directory. The optional
installed check above also runs the reference tour under an isolated
Linux XDG data root and checks the existing save's identity, timestamp
and contents. Explicit `--temple` retains Aurora IV in live play.

### Temple private regression

From the repository root with the Linux build above and the local ROM.
The independent trace comparison uses the Sigma V lab's Python dependencies.
The compiled executables need no Python at run time.

```sh
build/absolute-zero/installed/absolute-zero --temple --rom "$ROM" --verify
build/absolute-zero/installed/absolute-zero --temple --rom "$ROM" --replay --fps 144
build/absolute-zero/linux-gcc/stage_paths "$ROM"
build/absolute-zero/linux-gcc/temple_live "$ROM"
python3 absolute-zero/tests/temple_run.py build/absolute-zero/linux-gcc/stage_trace "$ROM" --retries
BYWARD_LIFT_VERIFY=strict build/absolute-zero/linux-gcc/lift_compare "$ROM"
python3 tools/temple_execution.py "$ROM"
```

The stage runs [lifted recovered C](lift/README.md) when the build found
`pycparser` (`python3 -m pip install -r byward/lift/requirements.txt`);
`cmake -DBYWARD_LIFT=ON` makes that a requirement. `lift_compare` reruns each
lifted call on the original instructions and must report 0 mismatches.
`lockstep` runs an original and a native machine side by side, with nothing
passed between them, and compares [memory outside stacks](lift/README.md#paired-machines)
after every step, including code that waits.
Repeat any of the commands above with `BYWARD_LIFT=off` and
`BYWARD_THREADS=off` to see the interpreter alone; the outputs must be identical.

The live driver sends virtual keyboard and gamepad transitions at four
synthetic presentation rates. It expects `2c02fb00` at step 4,381 and
tests restart. Replay continues to step 4,461 and reports `b1087c80`.

### Practice regression

Run `absolute-zero --rom <path> --duel --verify` locally to see every recovered address
entered during the script and its call count. Use `--replay` in place of
`--verify` to exercise the GPU path. These checks are private. Never add
a ROM or captures to CI, Git or the install directory used for packaging.

The core and rules can run without downloading dependencies using
`cmake --preset core` from this directory. Build and run CTest against
`../build/absolute-zero/core`. To reproduce the independent native checks on Linux
after installing, use these commands from the repository root.

```sh
python3 tests/host/components/run.py gcc
python3 tests/host/components/run.py clang
python3 absolute-zero/tests/window.py build/absolute-zero/installed/absolute-zero build/captures
python3 absolute-zero/tests/pacing.py build/absolute-zero/installed/absolute-zero --sweep build/pacing
python3 absolute-zero/tests/pacing.py build/pacing/cap-144.csv
```

For Windows use `python -X utf8 tests/host/components/run.py clang-cl`
and the installed .exe in the window and pacing commands. Capture tests
exercise the GPU transfer path and introduce stalls. The separate sweep
has no screenshots. Read the reported cadence as CPU submission intervals.
It cannot establish scanout or physical latency.

### Optional comparison with the original instructions

After the Linux build, from the repository root, use the existing research
environment with Unicorn 2.1.4. This separate private test needs neither
a console compiler nor a GPU.

```sh
python3 absolute-zero/tests/stock.py build/absolute-zero/linux-gcc/player_trace "$ROM"
build/absolute-zero/linux-gcc/encounter_test "$ROM"
python3 absolute-zero/tests/contacts.py build/absolute-zero/linux-gcc/encounter_test "$ROM"
```

For Visual Studio the driver is `build/absolute-zero/windows/Release/player_trace.exe`.
The test passes the authenticated image through an in-memory pipe, then
compares 20 fields at all 931 snapshots with execution of the cartridge's
MIPS code. It also requires a deliberate missing floor refresh to diverge
at tick 158. The two sides share a bounded scheduling and floor policy.
The optional encounter driver runs four 20,000-tick stress sequences.
The contact comparison pipes numeric preconditions to stock 8002BADC
for 8,214 independent trials, including a separate duel and solo-input
tape. It checks the return, target health and reaction installation. The
guest receives native transforms and button state. This is a component
comparison. Unicorn is a test dependency only. The separate full-stage
runtime includes its own bounded instruction interpreter.

### Sound

[wess_render](tools/wess_render.c) works on the bank without the game. It
refuses any image but the clean one and never writes over a file, so neither
the image nor an earlier render can be lost. Keep the WAV files on your machine.

```sh
R=build/absolute-zero/linux-gcc/wess_render
$R --rom "$ROM" --verify                          # bank, decoder and loop states
$R --rom "$ROM" --list                            # 590 events, music marked
$R --rom "$ROM" --event 536 --seconds 30 --wav music.wav
$R --rom "$ROM" --sfx 12 --pan 40 --wav hit.wav   # gameplay sound descriptor 12
$R --rom "$ROM" --event 536 --seconds 30 --play   # SDL3 default device
```

Output is 16-bit stereo at 22,047 Hz, the NTSC rate the game's
`osAiSetFrequency(22050)` call produces. SDL3 converts it for the device.

The probe below runs the stock boot, bank load, event load and player tick from
the image in private memory and records every synthesizer call. The engine's
sequencer must print identical lines.

```sh
pip install -r requirements-research.txt
python3 tools/run_trace.py native_audio "$ROM" --native "$R"                  # 7 cases
python3 tools/run_trace.py native_audio "$ROM" --native "$R" --all --ticks 1440
python3 tools/run_trace.py native_audio "$ROM" --native "$R" --all --sfx --ticks 720
python3 tools/run_trace.py native_audio "$ROM" --native "$R" --scripts 200    # random requests
python3 tools/native_audio_reuse.py
```

## Ownership

Whatever another game could use belongs to [Byward](../byward/README.md). What
knows MKMSZ is here. [architecture.md](../docs/architecture.md#the-three-parts)
has the whole picture.

* `game/` is MKMSZ as a guest of the engine: `stage.c` has its memory map, boot,
  frame loop, services and saves, `bridge.c` the typed C bridge, `sound.c` the
  sound requests, `pulse.c` the rhythm of the Rumble Pak, and `cartridge.c` the
  one supported image. `queue.c` turns the draw queue into quads for the
  engine's scene, `scenery.c` walks the scenery again for pictures wider than
  the console's, and `visual.c` holds the older snapshots of `--temple`. `guest.h` is private to this folder
  and to the checks that look inside. The application sees `stage.h`, `sound.h`
  and `visual.h`.
* `lift/` holds the [rules for the lifter](lift/README.md) and the programs that
  derive them.
* `practice/` runs recovered bodies as ordinary host C, without a machine, for
  `--solo` and `--duel`. `project.py` selects them by manifest name and writes
  reviewable includes to the build tree. `player.c` owns the solo path and
  shared hooks, `encounter.inc` the sparring policy, `process.c` the dispatcher,
  pools and palettes, `media.c` decodes the banks and `temple.c` builds the
  scene. The host types in `host.h` have no target layout guarantees. Keep
  changes there and in explicit projections, never in matching code for host
  use.
* `app/` is the program. `main.c` owns the window and pacing. `play.c` drives
  the game and `training.c` the practice modes in fixed steps on a `Session`,
  and `controls.c` binds actions. `frontend.c` holds the menus as a state
  machine without SDL video, and `shell.c` connects it to events, dialogs, the
  profile and the game. `settings.c` has the one table of options that the main
  menu, the pause menu and `settings.ini` share: a new option is a row there.
  `rom.c` explains a refused image. `clip.c` owns the instant replay codec
  and writer, `gallery.c` the index and navigation, `preview.c` the local
  thumbnail and `viewer.c` the isolated transport and presentation clock.
* `app/*_draw.cpp` draw a const `Frame` (`picture.h`) on the engine's `Canvas`.
  They touch neither the game nor the GPU.
* `rules/` is an independent library for placement consumers, and `characters/`
  the character format. Neither includes an SDL header.
* `package/` packs an installed build, `tools/` draws the icons and renders
  sound, `tests/` holds the checks. Projections do not confer independent unit
  verification.
