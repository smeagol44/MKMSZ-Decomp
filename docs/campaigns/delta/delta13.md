# Operation Delta XIII · Native audio foundations

Echo I ([report](../echo/echo1.md)) chose SDL3 and a timestamped event queue
for Aurora's audio, but left the format unconfirmed and played no game
sound. This campaign builds the layers between the image and the device and
measures them against the original code. The base is merged `main` at
`051e64e` (Sigma IV, [#179](https://github.com/smeagol44/MKMSZ-Decomp/pull/179)).
No file under `src/`, `config/`, `asm/` or `ps1/` changes, and no function,
byte, manifest row, layout or ROM build input changes. The new library is
[`native/audio/`](../../../byward/audio/README.md). It is not linked into the
`aurora` application. Runtime integration is left to Aurora IV.

## Result

1. **The format is WESS, and a native reader covers all of it.** The boot
   routine at 800012EC loads an SN64 version 2 control module from 947C80
   and an SSEQ event table from 976D40. The library reads 683 patches,
   740 subpatches, 598 waveforms, 60 loops, 598 predictor books, 590 events
   (555 sound effects and 35 music events, 882 tracks) and the 564 gameplay
   sound descriptors at 800A1730 into native records (§1).
2. **The samples are VADPCM, and the decoder is exact on the game's own
   check values.** Every loop record stores the decoder output of the frame
   that contains its loop start. All 60 equal the native decoder's output
   bit for bit. The bank decodes to 6,503,920 samples, 295 seconds at
   22,050 Hz (§2).
3. **The native sequencer makes the same synthesizer calls as the stock
   driver.** The stock boot, bank load, event load and player tick run from
   the image in private memory, with eight synthesizer entry points
   recorded. For all 590 events over 1,440 ticks (12 s) the 32,458 stock
   calls and the native calls are identical, including every float pitch
   ratio. So are all 564 gameplay sound descriptors through the stock
   `sfx_play_panned` (5,374 calls), and four cases that run up to three
   music events and two effects together for 7,200 ticks (60 s), which
   exhausts tracks and steals voices (50,722 calls) (§3).
4. **A working demonstration plays original audio from the owner's image.**
   `wess_render` renders any event or gameplay sound to a WAV file at
   22,047 Hz or plays it through SDL3. Thirty seconds of a 14-track music
   event render in 0.5 s on one core. It accepts only the verified clean
   image and never writes over an existing file. Nothing from the image is
   committed (§4).
5. **Reuse is high above the synthesizer and low below it.** Thirty driver
   routines are mirrored one function per matched routine and verified by
   the oracle. Seven pure routines compile unchanged from matching C. The
   matched synthesizer itself is replaced: it builds RSP command lists from
   32-bit structures and needs a microcode (§5).
6. **Aurora IV has a short list of blockers left**: the queued game
   messages (pause, resume, tag updates, master levels), the RSP gain and
   filter calibration against an emulator capture, and the real-device
   checks Echo I already named (§6, §7).

## 1. The audio data

| Image range | Contents | Reader check |
|---|---|---|
| 947C80–947CB8 | SN64 header, version 2, body size 0x2F088, counts and strides (683×4, 740×20, 598×24) | magic, version, strides, uncompressed body |
| 947CB8–976D40 | Patches, subpatches, waveforms, loop header, 60 loops of 48 bytes, 598 books of 264 bytes | each array ends where the next begins; the body ends exactly at the SSEQ table |
| 976D40–9B0650 | SSEQ header, 590 sixteen-byte entries, 882 tracks | label targets inside their streams, valid patches, track extents inside events |
| 9B0650–D2DA50 | Sample data | every waveform inside the block |
| A2330 (800A1730) | 564 gameplay sound descriptors | every sequence a valid event |
| A9DA0 (800A91A0) | 128-entry equal-power pan table | read at run time |

Every book is order 2. Waveform byte lengths are rounded up to an even
count, so a length is nine times the frame count plus at most one.
The track headers, labels and sample words are big-endian. Command
operands are little-endian bytes, so the streams need no conversion.

The stock streams use only nine opcodes: patch (7), pitch bend (9), level
(12), pan (13), note on and off (17, 18), track jump (32), end of track (34)
and label marker (35). The marker handler held in assembly at 80084C44
(opcode 19) is never reached by stock data. Neither are calls, returns,
tempo changes, gates or counters. The stock configuration allocates no
return stack, gates or counters.

The boot configuration matters for the renderer. It selects no auxiliary
effect, so control byte 15 has no audible result. The decay flag at
800A8030 is zero, so a voice holds its attack level until it is released.
Ending a track fades its voices over 250 ms (800A81F8). The driver has 26
slots, 40 tracks and 32 voices.

## 2. Decoding

[`vadpcm.c`](../../../byward/audio/vadpcm.c) is written from the public
description of the format: a header byte with scale exponent and predictor,
sixteen signed nibbles, and two groups of eight predicted from the previous
two outputs. The loop records give an independent check. For a loop starting
at sample S the stored 16 samples are the output for S rounded down to 16,
through S rounded down plus 15. For loops starting mid-frame (30 of 60) the
match fixes the frame convention as well as the arithmetic. It also means a
linear decode followed by a jump back to S plays exactly what the stock
loop state would.

```sh
wess_render --rom "$ROM" --verify
# patches 683 subpatches 740 waves 598 loops 60 books 598 events 590 (35 music) tracks 882
# decoded 6503920 samples (295.0 s at 22050 Hz), 757 clipped, 60/60 loop states match, 0 failures
```

## 3. Sequencer equivalence

[`trace_native_audio.py`](../../../tools/traces/audio/trace_native_audio.py)
runs stock code unmodified under the repository's unicorn harness. Four
dependencies are modeled: cartridge DMA (8007CC04), the AI rate call
(8008A3D0, answering 22,047), cache invalidation and the interrupt mask.
For gameplay sounds `random_spread` answers zero and the native caller
passes zero. The recorded entries are allocate (800895D0), start (80089830),
rate (80089930), ramp (800899C0), stop (800897B0), release (80089530),
priority (80089B10) and control byte (80089A80). Each line carries the tick,
the voice and the stock arguments, with the start pitch as its float bits.
The probe snapshots memory after boot, so every case starts from the same
state.

| Case | Ticks | Stock calls | Identical |
|---|---:|---:|---|
| All 590 events, one at a time | 1,440 | 32,458 | 590 of 590 |
| All 564 gameplay descriptors, pan 40 | 720 | 5,374 | 564 of 564 |
| Events 536, 565, 583, 1 and 7 together | 7,200 | 21,844 | yes |
| Events 528 and 543 together | 7,200 | 12,397 | yes |
| Events 563, 584 and 586 together | 7,200 | 15,403 | yes |
| Event 526 alone | 7,200 | 1,078 | yes |

The timing model follows the stock code exactly. The player callback
returns 8,333 µs, which the synthesizer converts to 184 samples at
22,047 Hz, so the driver ticks at 119.8 Hz. Each tick adds 0x85555/65536 ms
to the millisecond clock used for releases. A track advances by
tempo × 65536 × pulses per beat / 60 / 120 in 16.16 pulses per tick.
Every update a tick produces takes effect at that tick's sample.

The driver logic lives in
[`wess_sequencer.c`](../../../byward/audio/sequencer.c). Each function
names the matched routine it mirrors and keeps its scan order, integer
widths and argument values, including the unsigned waveform tuning word,
the truncated pitch-bend product, `(short)` levels and the 1 ms level ramp.
Two differences are deliberate: stream reads are bounded for untrusted
data, and the call and return opcodes get an eight-entry stack where the
stock configuration has none.

## 4. Demonstration

[`wess_render`](../../../absolute-zero/tools/wess_render.c) refuses any image but
the clean one by its SHA-256, refuses an output path that already exists,
predecodes every waveform and runs the sequencer and renderer tick by tick.
The bank reader is supported only on that verified image. It is not a
validated parser for arbitrary input, and its layout checks catch mistakes,
not hostile files. Two CTests check the refusals with a dummy file.

```sh
R=build/aurora-linux-gcc/audio/wess_render
$R --rom "$ROM" --event 536 --seconds 30 --wav music.wav
$R --rom "$ROM" --sfx 12 --pan 40 --wav hit.wav
$R --rom "$ROM" --event 536 --play
```

The renderer in [`wess_synth.c`](../../../byward/audio/synth.c)
reproduces the matched voice and rate filters' parameter handling: squared
levels, the image's pan table for left, right and dry gains, exponential
ramps built by the projected `synth_build_ramp` and advanced every eight
samples, settled levels on each update as `synth_pull_voice` computes them,
and a rate quantized to 1/32768 and limited to 1.99996. The SDL3 path was
run here through SDL's disk driver only. A 30 s render of event 536 peaks
at full scale and saturates 1,028 of its 1.3 million samples.

## 5. Reuse of recovered code

`python3 tools/native_audio_reuse.py` measures the split.

| Layer | Matched functions | Bytes | Mirrored by address | Projected unchanged |
|---|---:|---:|---:|---:|
| Platform glue: DMA, frames, boot settings | 17 | 4,408 | 0 | 0 |
| WESS sequencer and drivers | 260 | 42,040 | 30 | 3 |
| Software synthesizer | 61 | 16,564 | 3 | 4 |

* **Projected unchanged** by [`project.py`](../../../absolute-zero/tests/project_audio.py):
  `wess_decode_delta`, `wess_compute_track_step`, `wess_pitch_ratio`,
  `synth_samples_for_usec`, `synth_aligned_samples_for_usec`,
  `synth_build_ramp` and `synth_advance_level`. Each resolves to one
  matching definition. Their rodata constants are supplied as derivable
  values: one-cent factors, powers of two, ln 2 and six-decimal log2 of the
  bin centres (17 + 2i)/32.
* **Mirrored**: the driver routines from note on to voice retirement, the
  track interpreter, slot claim and track setup, end of track and jumps.
  The oracle, not reading, establishes their equivalence.
* **Not reusable as compiled code.** Of 278 audio units, 72 fail to parse
  for a 64-bit host because their production headers assert 32-bit layouts.
  Six units keep stream addresses in 32-bit integers for labels and returns.
  The bank structures hold N64 addresses and big-endian words loaded raw.
  The synthesizer emits RSP audio commands, so running it would need a
  microcode implementation. Delta XII's i386 route would avoid the layouts
  but not the microcode.
* **Still in assembly** in the WESS range: 80080ADC and 80082B7C (parameter
  selectors and tag updates), 80083694 (edit space), 80084C44 (opcode 19)
  and 72 bytes at 80088CB8. None is reached by plain plays or gameplay
  sounds. Tag updates are used by Fire.

## 6. Guidance for Aurora IV

1. **Load once from the image Aurora already has.** Call `wess_bank_load`
   on the bytes behind `--rom`. Nothing new needs to be shipped.
2. **Prepare everything before the callback starts.** Call
   `wess_synth_prepare` at load time. Otherwise the first start of each
   waveform allocates and decodes inside the real-time callback. The
   callback must not allocate, decode, take locks or touch files.
3. **Run the driver on the audio clock, as the original does.** Open an
   SDL3 audio stream at 22,047 Hz stereo. In its callback call `wess_tick`
   and render 184 frames per tick. SDL converts the rate. This keeps tempo,
   releases and ramps tied to output samples rather than render frames,
   which is Echo I's clock-mapped strategy taken one step further. Keep the
   bounded command queue, PCM generation and timing receipts as separate
   pieces with separate checks.
4. **Hook the gameplay sound call.** The Aurora III player currently stubs
   `gameplay_sfx_wrapper` (`native/player/engine.c`). Post its descriptor,
   pan and the two spreads from the simulation's own generator into a
   single-producer queue stamped with the tick end time, and drain it into
   `wess_play_sfx` inside the callback. Echo I's timestamp mapping decides
   which callback tick receives each command.
5. **Add the queued game messages next.** The stock game reaches the driver
   through message opcodes 0–14 drained at each tick (stop all, stop, sound
   and music levels, track change, note, pause and resume, stop tag, tag
   update, ramps). Their senders are matched C. Mirror them with the same
   oracle before music changes and pausing go live.
6. **Keep the equivalence probe in the loop.** Run `native_audio --all` and
   `--all --sfx` privately whenever the sequencer changes. The media-free
   `wess_audio` CTest covers the synthetic path in CI.
7. **Calibrate the renderer before calling it faithful.** Compare a render
   with an emulator capture of the same event (Echo I, experiment 2) for
   level, onset and spectrum, then decide whether to reproduce the RSP
   resampler and envelope rounding.

## 7. Limitations

* The renderer stands in for the RSP. Its four-point cubic interpolation,
  floating-point gains and per-group ramp timing were not compared with
  hardware or an emulator, and its overall gain is unverified.
* When all 32 synthesizer units are busy the stock synthesizer delays a new
  voice by 512 samples while fading the old one. The renderer starts it at
  once. Synthesizer unit priority is not modeled.
* Queued game messages, pause and resume, tag updates and the four held
  routines are not implemented.
* The equivalence covers calls into the synthesizer under the oracle's
  modeled conditions. It says nothing about PCM or device fidelity. The
  oracle stubs the synthesizer, so allocation always succeeds there and in
  the native sequencer.
* No physical device, latency, stereo placement or Steam Deck run was made.
  SDL3 playback was exercised only through the disk driver.

## Verification

| Check | Result |
|---|---|
| `ctest` with `-DAURORA_APP=OFF` (GCC 13.3, Ninja) | 10 of 10, including `wess_audio` and the two refusal checks |
| `wess_render` with the pinned SDL 3.4.22, disk driver | played event audio to the disk file |
| Audio sources with GCC 13.3 and Clang 18.1, `-Wall -Wextra -Wpedantic` | no warnings |
| `native_audio --all --ticks 1440` and `--all --sfx --ticks 720` | 590 of 590 and 564 of 564 identical |
| `wess_render --verify` | 60 of 60 loop states, no failures |
| Three ROM builds | not run: no source, manifest, layout or build input changed |

Tracker: no metric impact. A behaviour evidence row was left out because
the owner asked this campaign to avoid tracker edits. Suggested wording:
"Audio driver · native ↔ stock WESS: 590 events and 564 gameplay sounds
make identical synthesizer calls".

## Provenance

Measured on 22 December 2026 on Ubuntu 24.04 x86-64 with GCC 13.3.0,
Clang 18.1.3, CMake 3.28, Python 3.13, NumPy 2.3 and unicorn 2.1.4. The
clean USA Rev. 0 image (SHA-256 `9c18254a…ffc6`) was read locally and read
only. No image, sample, decoded audio, recording, WAV file or microcode is
committed. Requested by Smeag.
