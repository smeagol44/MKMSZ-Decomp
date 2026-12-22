#!/bin/sh
# Echo I: build and run every experiment, then analyze. Usage: ./run_all.sh [outdir]
# Needs: C compiler, make, SDL3 (pkg-config sdl3), python3 with numpy,
#        third_party/miniaudio.h (see README). Takes about 5 minutes (SDL runs are real time).
# Set ECHO_SDL_DRIVER=disk for a headless run (SDL's disk driver, no sound card);
# leave it unset to use the machine's default audio device.
# Raw audio (out.f32, about 1.5 MB per second) is deleted after analysis unless KEEP_AUDIO=1.
set -e
OUT=${1:-build/results}
make all
mkdir -p "$OUT"
STRATS="immediate push stamped_fixed stamped_anchor stamped_clock"
FPSS="30 60 144"
if [ -n "$ECHO_SDL_DRIVER" ]; then export SDL_AUDIO_DRIVER="$ECHO_SDL_DRIVER"; fi
TAG=${ECHO_SDL_DRIVER:-default}
export SDL_AUDIO_DEVICE_SAMPLE_FRAMES=480

finish() {  # analyze one run, then drop its raw audio
  python3 -I tools/analyze.py "$1" >> "$OUT/summary.txt"
  [ "${KEEP_AUDIO:-0}" = 1 ] || rm -f "$1/out.f32" "$1/sdl_disk.raw"
}
: > "$OUT/summary.txt"

# 1. offline virtual-clock model, exact frame pacing and +/-30% frame-time jitter
for J in 0 0.3; do
  for S in $STRATS; do for F in $FPSS; do
    D="$OUT/model_j$J/${S}_$F"
    ECHO_JITTER=$J ./build/echo_model $S $F 0 "$D"; finish "$D"
  done; done
done

# 2. SDL3 audio pipeline with real threads and sleeps (7 s each)
for S in $STRATS; do for F in $FPSS; do
  D="$OUT/sdl_$TAG/${S}_$F"; mkdir -p "$D"
  SDL_AUDIO_DISK_OUTPUT_FILE="$D/sdl_disk.raw" ./build/echo_sdl $S $F "$D" 2>"$D/stderr.txt"
  if [ -f "$D/sdl_disk.raw" ]; then   # the disk driver's file should equal the post-mix copy
    python3 -I tools/cmp_disk.py "$D" > "$D/disk_vs_postmix.txt"
  fi
  finish "$D"
done; done

# 3. long runs (60 s of sim) for clock drift: SDL pipeline, and the model at +1000 ppm
for S in stamped_anchor stamped_clock push; do
  D="$OUT/drift_sdl_$TAG/${S}_60"; mkdir -p "$D"
  ECHO_TICKS=1800 SDL_AUDIO_DISK_OUTPUT_FILE="$D/sdl_disk.raw" ./build/echo_sdl $S 60 "$D" 2>"$D/stderr.txt"
  finish "$D"
  D="$OUT/drift_model_1000ppm/${S}_60"
  ECHO_TICKS=1800 ECHO_JITTER=0.3 ./build/echo_model $S 60 1000 "$D"; finish "$D"
done

# 4. miniaudio scheduled-start accuracy (offline engine)
./build/echo_miniaudio > "$OUT/miniaudio_default.txt"
ECHO_MA_NO_PITCH=1 ./build/echo_miniaudio > "$OUT/miniaudio_no_pitch.txt"

python3 -I tools/summarize.py "$OUT" > "$OUT/summary.md"
echo "done: $OUT/summary.md"
