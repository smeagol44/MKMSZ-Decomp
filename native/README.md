# Absolute Zero

[Play](RUN.md) with your own clean USA Rev. 0 big-endian cartridge image. A
plain launch opens the application: the ROM screen the first time, then the
main menu, the Byward Engine splash and the campaign. `--rom PATH` or a
positional path goes straight into the campaign as before. The game runs
[recovered C natively](lift/README.md) with a MIPS interpreter for code that
has none and for process bodies whose leftover registers only it keeps exact,
and integrates the stock scene and HUD draw queues, local saves and the WESS
player. [Atlas II](../docs/campaigns/atlas/atlas2.md) describes the
application and its packages, [Aurora V](../docs/campaigns/aurora/aurora5.md)
the five-stage reference run, live play and limitations.

Use `--campaign` for the full recording or `--temple` for the old regression with `--verify` or `--replay`. A scripted ROM run
without a mode retains Aurora II solo behavior. `--duel` runs Aurora III.

Night Signal remains the media-free timing demo, now behind
`--night-signal`. No cartridge data or period tools are needed to build, run
CTest or execute that path. Aurora is the name of the development campaigns.
It survives in build folders, CMake options and environment variables.
See also [placement rules](rules/README.md) and [character authoring](characters/README.md).

## Build

Use CMake 3.24+, C11, C++17 and Python 3.9+ at configure time. For the component
suite use Python 3.11+. The first configure downloads hash-checked SDL
3.4.22 (zlib), Dear ImGui 1.93.1 (MIT) and NanoSVG (zlib) sources. CMake records the
commits and archive hashes. To build offline, pass the matching unpacked
trees via `-DFETCHCONTENT_SOURCE_DIR_SDL3=...`,
`-DFETCHCONTENT_SOURCE_DIR_IMGUI=...` and
`-DFETCHCONTENT_SOURCE_DIR_NANOSVG=...`. The optional
`-DAURORA_SYSTEM_SDL=ON` uses installed SDL3 3.4 headers and libraries.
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
cd native
python3 -m pip install -r lift/requirements.txt  # in a virtual environment
cmake --preset linux-gcc -DAURORA_LIFT=ON
cmake --build ../build/aurora-linux-gcc --parallel 4
ctest --test-dir ../build/aurora-linux-gcc --output-on-failure
cmake --install ../build/aurora-linux-gcc --prefix ../build/aurora-installed
../build/aurora-installed/absolute-zero --check-audio
../build/aurora-installed/absolute-zero --rom "$ROM"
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
Set-Location native
cmake --preset windows
cmake --build ../build/aurora-windows --config Release --parallel 4
ctest --test-dir ../build/aurora-windows -C Release --output-on-failure
cmake --install ../build/aurora-windows --config Release --prefix ../build/aurora-installed
../build/aurora-installed/absolute-zero.exe --rom "$env:ROM"
```

The program and its SDL library contain the C runtime, so the installed
folder runs on a machine without Visual Studio. ClangCL runs the
historical host fixtures because the floating-point probe uses a Clang
builtin. The shell itself uses portable C11 and C++17.

### Steam Deck

Use the Steam Deck AppImage or the Steam Runtime archive built in [CI](../.github/workflows/aurora.yml).
To rebuild, use that pinned x86-64 SDK and CMake version. Inside the SDK
substitute the `steamrt3` preset and `aurora-steamrt3` output directory in
the Linux commands. The package includes its SDL library. In Desktop Mode check
`./absolute-zero --replay`, then add the AppImage, or the program from the
extracted archive, as a non-Steam game. Use a standard gamepad layout and
run it directly. Check Gaming Mode scaling and inputs on the device.
Leave Proton disabled for this test.

### Packages

[CI](../.github/workflows/aurora.yml) builds, starts and uploads every
package. Open a run of *Aurora native checks* and scroll to its artifacts.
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
python3 native/package/appimage.py build/aurora-installed \
  build/aurora-linux-gcc/make_icon Absolute-Zero-x86_64.AppImage
```

The packer downloads the pinned AppImage runtime and checks its digest.
That small program in front of the package is MIT and contains libfuse
(LGPL 2.1). The packer adds [its notices](package/licenses/AppImage-runtime.txt),
and `--source AppImage-runtime-source.tar` writes the matching source.
Publish that file next to every AppImage, as CI does. Equal inputs give an identical file. The icons are drawn from
[the official mark](assets/Absolute-Zero.svg) during the build.

## Verify

### Campaign private regression

From the repository root, after building with the lift enabled, use a
clean USA Rev. 0 image. The quick trace check uses pinned digests. Append
`--oracle` to regenerate the independent Sigma VI trace with its Python
dependencies. The profile command expects a committed native tree.

```sh
build/aurora-installed/absolute-zero --campaign --rom "$ROM" --verify
build/aurora-installed/absolute-zero --tour --rom "$ROM" --fps 0
python3 native/tests/launch.py build/aurora-linux-gcc/launch_test --installed build/aurora-installed/absolute-zero --rom "$ROM"
build/aurora-linux-gcc/temple/campaign_paths "$ROM"
python3 native/tests/campaign_run.py build/aurora-linux-gcc/temple/campaign_trace "$ROM"
AURORA_LIFT_VERIFY=strict build/aurora-linux-gcc/lift/lift_compare "$ROM" --campaign
AURORA_LIFT_VERIFY=strict build/aurora-linux-gcc/lift/lift_compare "$ROM" --assembly
build/aurora-linux-gcc/lift/lockstep "$ROM"
build/aurora-linux-gcc/lift/lockstep "$ROM" --stage=3 --retry=2 --seed=7 --steps=4000
python3 tools/temple_execution.py "$ROM" --campaign
```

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
build/aurora-installed/absolute-zero --temple --rom "$ROM" --verify
build/aurora-installed/absolute-zero --temple --rom "$ROM" --replay --fps 144
build/aurora-linux-gcc/temple/stage_paths "$ROM"
build/aurora-linux-gcc/temple_live "$ROM"
python3 native/tests/temple_run.py build/aurora-linux-gcc/temple/stage_trace "$ROM" --retries
AURORA_LIFT_VERIFY=strict build/aurora-linux-gcc/lift/lift_compare "$ROM"
python3 tools/temple_execution.py "$ROM"
```

The stage runs [lifted recovered C](lift/README.md) when the build found
`pycparser` (`python3 -m pip install -r native/lift/requirements.txt`);
`cmake -DAURORA_LIFT=ON` makes that a requirement. `lift_compare` reruns each
lifted call on the original instructions and must report 0 mismatches.
`lockstep` runs an original and a native machine side by side, with nothing
passed between them, and compares [memory outside stacks](lift/README.md#comparison-mode)
after every step, including code that waits.
`AURORA_LIFT=fast` runs process bodies natively too. It takes values recorded
on the reference campaign, so [other routes can differ](lift/README.md#the-fast-mode).
Repeat any of the commands above with `AURORA_LIFT=off` and
`AURORA_THREADS=off` to see the interpreter alone; the outputs must be identical.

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
`../build/aurora-core`. To reproduce the independent native checks on Linux
after installing, use these commands from the repository root.

```sh
python3 native/tests/components.py gcc
python3 native/tests/components.py clang
python3 native/tests/window.py build/aurora-installed/absolute-zero build/captures
python3 native/tests/pacing.py build/aurora-installed/absolute-zero --sweep build/pacing
python3 native/tests/pacing.py build/pacing/cap-144.csv
```

For Windows use `python -X utf8 native/tests/components.py clang-cl`
and the installed .exe in the window and pacing commands. Capture tests
exercise the GPU transfer path and introduce stalls. The separate sweep
has no screenshots. Read the reported cadence as CPU submission intervals.
It cannot establish scanout or physical latency.

### Optional comparison with the original instructions

After the Linux build, from the repository root, use the existing research
environment with Unicorn 2.1.4. This separate private test needs neither
a console compiler nor a GPU.

```sh
python3 native/tests/stock.py build/aurora-linux-gcc/player/player_trace "$ROM"
build/aurora-linux-gcc/encounter_test "$ROM"
python3 native/tests/contacts.py build/aurora-linux-gcc/encounter_test "$ROM"
```

For Visual Studio the driver is `build/aurora-windows/player/Release/player_trace.exe`.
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

## Ownership

* `temple/` owns the stage address space, typed C bridge, service boundary,
  sound messages and visual snapshots. `app/play.c` drives a fixed step and
  `app/music.c` renders audio independently. The `audio/` bank and native
  sequencer consume only local data. Keep this path separate from practice.

* `core/` owns integer time, state and input. `rules/` is an independent
  library for placement consumers. Neither includes an SDL header.
* `app/frontend.c` holds the menus as a state machine without SDL video, and
  `frontend_draw.cpp` draws it. `shell.c` connects it to events, dialogs,
  the profile and the game. `settings.c` has the one table of options that
  the main menu, the pause menu and `settings.ini` share: a new option is a
  row there. `rom.c` explains a refused image, `art.c` rasterizes the marks.
* `app/main.c` owns the window and pacing. `platform.c` handles SDL events. A const `Frame` crosses `render.h`. The demo draws into
  `Canvas`. Only `sdl_gpu.cpp` owns GPU resources and ImGui integration.
* `player/project.py` selects matching global C definitions by manifest
  name and emits reviewable includes in the build tree. `player/engine.c`
  owns the solo path and shared hooks. `player/encounter.inc` owns the
  sparring policy. `process.c` owns the dispatcher, pools and palettes.
  `media.c` authenticates and decodes the banks, `temple.c` builds the
  scene, `app/stacks.c` supplies exclusive stacks and `app/training.c`
  hands snapshots to the renderer. The host
  types in `player/host.h` have no target layout guarantees. Keep changes
  there and in explicit projections, never in matching code for host use.
* `tests/` also checks unmodified production units in separate
  processes. Projections do not confer independent unit verification.
  No native dependency enters a historical build.
