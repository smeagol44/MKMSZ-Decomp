# Echo I timing tests

Original test code for Absolute Zero's audio research (Operation Echo I). Everything
here uses generated tones and clicks. It reads no game data, ROMs or recordings.

## Quick offline verification

See the [campaign handoff](../../docs/campaigns/echo/echo1.md) for provenance,
limitations and the decision for Aurora. From this directory on Linux with
a C11 compiler, Python 3 and NumPy installed in the active environment, run

```sh
python3 -I check.py
```

This compares event counts and maximum spacing errors against the 33 model
records and tests nine delay settings across three presentation rates.
It builds temporary copies and deletes temporary output after each case.
Optional `--rom /local/path/to/image.z64` checks the clean image digest and
header locally. Never upload the input. No SDL or miniaudio needed here.

The [summary](evidence/summary.md) and [raw metrics](evidence/runs.jsonl)
are the contributor baseline. The full upstream experiment below requires
additional dependencies. Use a dedicated output directory. It removes raw
output by default. The eight-channel harness is intended for disk testing.
Discard device metrics if bad_format is set. Check the supplied miniaudio
digest before compiling. No changes to the main build are needed.

## What it tests

A fake game loop runs a 30 Hz fixed-step simulation under an independently paced
render loop (30, 60 or 144 FPS). The simulation triggers the same scripted sound
sequence every run: clicks every 6 ticks, two overlapping tones every second,
three sounds on one tick, four clicks on consecutive ticks, and two pitch probes
(800 Hz, and 800 Hz raised 3 semitones = 951.36 Hz), all from 22,050 Hz source
samples resampled to 48 kHz. The run includes:

- a 250 ms render stall at 1.5 s (the sim catches up),
- a 600 ms render stall at 3.0 s (over the 10-tick catch-up cap, so the sim drops time),
- a 500 ms pause at 4.5 s (rendering continues, sim frozen).

Five ways of getting events from the sim to the audio device are compared:

| strategy | what it does |
|---|---|
| `immediate` | "play now": the voice starts at the start of the next mixed block |
| `push` | port-style: the game thread mixes exactly one tick (1600 frames) of audio per sim tick and queues it to SDL |
| `stamped_fixed` | event stamped with its tick, mapped to output frames with one anchor at startup, never corrected |
| `stamped_anchor` | as above, re-anchored by the sim at every discontinuity (dropped time, resume) |
| `stamped_clock` | event stamped with its sim-timeline wall time; the mixer maps wall time to output frames with a least-squares fit of its own (frame, wall time) history, plus a fixed 66.7 ms latency; pause and resume are stamped the same way |

Every voice writes a one-sample marker carrying its event id into marker channels
(ch2 to ch7), so the analysis reads exact start frames from the output itself.
The audible mix is ch0 and the pitch probes are isolated on ch1.

## Programs

- `build/echo_model <strategy> <fps> <device_ppm> <outdir>`: offline virtual-clock
  model. Real mixer and game-loop code, but frames, stalls and 10 ms device callbacks
  happen at computed times. `ECHO_JITTER=0.3` adds +/-30% frame-time jitter.
  `device_ppm` makes the modelled device clock slow (+) or fast (-).
- `build/echo_sdl <strategy> <fps> <outdir>`: same code with real threads, real sleeps
  and SDL3's audio pipeline. A post-mix callback copies every final device buffer to
  `<outdir>/out.f32` and timestamps it. With `SDL_AUDIO_DRIVER=disk` the device is
  SDL's disk driver (no sound card); otherwise it is the machine's default device.
- `build/echo_miniaudio`: checks whether miniaudio's engine starts scheduled sounds on
  the requested frame (offline engine, 480-frame pulls).
- `tools/analyze.py`, `tools/summarize.py`, `tools/cmp_disk.py`: analysis.
- `ECHO_TICKS=<n>` lengthens a run (the drift runs use 1800 ticks = 60 s).

## Dependencies (versions used for the included results)

- Ubuntu 24.04.5, GCC 13.3.0, GNU Make 4.3, Python 3.13.18, NumPy 2.5.3
- SDL 3.2.26, built from the official release tarball
  (https://github.com/libsdl-org/SDL/releases/tag/release-3.2.26), zlib license.
  On Linux it needs the ALSA/PulseAudio/PipeWire dev packages to reach a sound card;
  the included results used only the disk driver.
- miniaudio 0.11.26, single header, not shipped here. Fetch it with:
  `curl -L -o third_party/miniaudio.h https://raw.githubusercontent.com/mackron/miniaudio/0.11.26/miniaudio.h`
  (SHA-256 of the copy used: `6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e`).
  License: public domain (Unlicense) or MIT-0.

## Build and run

```
# SDL3 from source, if your distro has no libsdl3-dev
tar xzf SDL3-3.2.26.tar.gz && cd SDL3-3.2.26
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$HOME/sdl3
cmake --build build -j && cmake --install build && cd ..

export PKG_CONFIG_PATH=$HOME/sdl3/lib/pkgconfig LD_LIBRARY_PATH=$HOME/sdl3/lib
make all

ECHO_SDL_DRIVER=disk ./run_all.sh results     # headless, as in the included results
./run_all.sh results-device                     # default audio device (real sound card)
```

`run_all.sh` takes about 5 minutes (the SDL runs are real time). It writes
`summary.md` (tables), `summary.txt`, and per run `metrics.json`, `events.csv`,
`plays.csv`, `wallmap.csv`, `meta.json`. Raw audio is deleted after analysis
unless `KEEP_AUDIO=1`.

On Windows, build the three programs with any C11 compiler and SDL3's official
VC/MinGW packages; `run_all.sh` needs a POSIX shell (MSYS2 or Git Bash).

## Known limits

- On a real device, the post-mix capture needs the device opened with 8 channels.
  `meta.json` reports `bad_format: 1` if SDL opened fewer; then the marker channels
  are downmixed and the analysis is not valid for that run.
- The post-mix capture is the buffer SDL hands the driver. It does not include
  latency inside the OS audio stack or the hardware.
- SDL's disk driver paces itself with `SDL_Delay` and ran at about 46,700 frames/s
  here instead of 48,000. That is a property of the disk driver, a much larger
  clock error than real hardware usually has.
- "late" events (from the catch-up burst after a stall) are played as soon as possible
  in every strategy; no strategy can play them on time without more latency.
