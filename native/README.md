# Aurora I · native shell

Night Signal is an original, interactive timing and rendering demonstration.
No ROM, disc, target toolchain or original game resources are used. See
[controls and package checks](RUN.md), [rules](rules/README.md) and
[character authoring](characters/README.md).

## Build

Use CMake 3.24+, C11, C++17 and Python 3.9+ for CTest. For the component
suite use Python 3.11+. The first configure downloads hash-checked SDL
3.4.22 (zlib) and Dear ImGui 1.93.1 (MIT) sources. CMake records the
commits and archive hashes. To build offline, pass the matching unpacked
trees via `-DFETCHCONTENT_SOURCE_DIR_SDL3=...` and
`-DFETCHCONTENT_SOURCE_DIR_IMGUI=...`. The optional
`-DAURORA_SYSTEM_SDL=ON` uses installed SDL3 3.4 headers and libraries.
In that mode the SDL shared library and notices are the packager's responsibility.

### Linux

On Debian or Ubuntu start with GCC/G++, CMake, Ninja, Python and the
following development and graphics packages. Substitute Clang and
`linux-clang` to exercise the second configuration. Run in a build
container on immutable systems. Run the installed directory on the host.

```sh
sudo apt-get install build-essential cmake ninja-build python3 libx11-dev libxext-dev \
  libxrandr-dev libxi-dev libxcursor-dev libxfixes-dev libxss-dev libxtst-dev \
  libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libudev-dev \
  libegl-dev libgl-dev libvulkan1
cd native
cmake --preset linux-gcc
cmake --build ../build/aurora-linux-gcc --parallel 4
ctest --test-dir ../build/aurora-linux-gcc --output-on-failure
cmake --install ../build/aurora-linux-gcc --prefix ../build/night-signal
../build/night-signal/aurora
```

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
cmake --install ../build/aurora-windows --config Release --prefix ../build/night-signal
../build/night-signal/aurora.exe
```

Use the x64 Visual C++ runtime on a machine without VS. ClangCL runs the
historical host fixtures because the floating-point probe uses a Clang
builtin. The shell itself uses portable C11 and C++17.

### Steam Deck

Use the Steam Runtime archive built in [CI](../.github/workflows/aurora.yml).
To rebuild, use that pinned x86-64 SDK and CMake version. Inside the SDK
substitute the `steamrt3` preset and `aurora-steamrt3` output directory in
the Linux commands. The package includes its SDL library. Extract to a
writable, executable directory in Desktop Mode. Check `./aurora --replay`,
then add the executable as a non-Steam game. Set the working directory to
the extracted folder, use a standard gamepad layout and run the Linux
binary directly. Check Gaming Mode scaling and inputs on the device.
Leave Proton disabled for this test.

## Verify

The core and rules can run without downloading dependencies using
`cmake --preset core` from this directory. Build and run CTest against
`../build/aurora-core`. To reproduce the independent native checks on Linux
after installing, use these commands from the repository root.

```sh
python3 native/tests/components.py gcc
python3 native/tests/components.py clang
python3 native/tests/window.py build/night-signal/aurora build/captures
python3 native/tests/pacing.py build/night-signal/aurora --sweep build/pacing
python3 native/tests/pacing.py build/pacing/cap-144.csv
```

For Windows use `python -X utf8 native/tests/components.py clang-cl`
and the installed .exe in the window and pacing commands. Capture tests
exercise the GPU transfer path and introduce stalls. The separate sweep
has no screenshots. Read the reported cadence as CPU submission intervals.
It cannot establish scanout or physical latency.

## Ownership

* `core/` owns integer time, state and input. `rules/` is an independent
  library for placement consumers. Neither includes an SDL header.
* `app/main.c` owns the window and pacing. `platform.c` handles SDL events
  and preferences. A const `Frame` crosses `render.h`. The demo draws into
  `Canvas`. Only `sdl_gpu.cpp` owns GPU resources and ImGui integration.
* `tests/` links selected unmodified production units **only** in separate
  verification processes. No N64 unit goes into the application, and no
  native dependency enters a historical build.
