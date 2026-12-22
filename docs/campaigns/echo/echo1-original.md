# Absolute Zero · Operation Echo I · Native audio research

Date: 2026-12-22. Public sources only. No ROM, game assets, extracted data or commercial recordings were used.

## Recommendation

**Recommended approach.** Keep SDL3 for the device (it is already in the project) and write a small custom mixer that runs inside SDL3's audio stream callback. The 30 Hz simulation never says "play now". It posts commands to a lock-free queue, and each command carries the time its tick ends on the simulation timeline. The mixer turns that time into an output frame through a model of the audio clock that it measures itself (a least-squares fit of output frames against wall time), plus a fixed latency of about 67 ms. Pause, resume and dropped simulation time are posted and stamped the same way. Music runs on the audio thread, driven by the sample clock, so the render rate cannot touch it. The sequencer and decoder are built only after the owner confirms the format privately (see "What the owner must check"): a clean reader for WESS modules if the check confirms WESS, and a VADPCM decoder written from public documentation or taken from the MPL-2.0 `vadpcm` library.

**Strongest alternative.** Use miniaudio's engine in place of the custom mixer: public domain or MIT-0, one header, with mixing, resampling, groups and sample-accurate scheduled starts. Run it without a device and pull it from the same SDL3 callback, so the timing design stays the same. The sequencer and VADPCM decoding are still yours to write. In my offline test it started 43 of 43 scheduled sounds exactly on the requested frame once pitch was disabled on unpitched sounds. With pitch enabled (the default), every sound started 1 frame late. It costs a 97,000-line dependency to replace roughly 300 lines of mixer.

**What would change my mind.**
- The private check shows the game does not use WESS (for example libultra's own sequence player with `.ctl`/`.tbl`/`.seq` banks). The mixer and timing plan stay the same, but the reader target changes.
- The owner needs output that matches N64 hardware sample for sample. Then the serious path is to run the game's own synthesis model: a WESS port driving an HLE of the N64 audio command lists (mupen64plus-rsp-hle, GPL-2.0). That carries license and decompiled-code questions.
- Runs on a real Linux, Windows or Steam Deck device show callback jitter or latency outside what a 67 ms schedule can absorb. That has not been tested yet.
- The main team adopts a framework whose own audio engine must own the device.

## Key measured findings

All numbers come from the attached test package. Each result says what produced it:

- **Model**: the offline virtual-clock model. Real mixer and game-loop code, with computed time.
- **SDL3-disk**: SDL 3.2.26 with real threads and sleeps, using SDL's *disk* audio driver. This is a real SDL pipeline but no sound card.
- **No result here comes from a real audio device.**

The scripted run is 7 s of simulation: overlapping sounds, a 250 ms render stall (the sim catches up), a 600 ms stall (over the 10-tick cap, so the sim drops time) and a 500 ms pause.

1. **Clock-mapped stamping held its timing at every FPS.** No event was duplicated in any of the 51 analyzed runs, and `stamped_clock` lost none in any run. In `stamped_clock`, steady-state spacing between consecutive events matched tick spacing exactly in the model (0.00 ms, at 30, 60 and 144 FPS, with and without ±30% frame jitter). On SDL3-disk the maximum error was 0.84 to 1.18 ms (RMS ≤ 0.44 ms) in the 7 s runs, and 1.84 ms over a 60 s run. Latency stayed between 62 and 70.5 ms in the 7 s runs (target 66.7 ms), and between 48 and 97 ms over 60 s.
2. **"Play now" timing depends on render FPS.** With ±30% frame jitter in the model, the worst spacing error for `immediate` was 33.3 ms at 30 FPS, 20 ms at 60 FPS and 10 ms at 144 FPS. On SDL3-disk, leaving out the pause hold below, it was 7.6 to 12.8 ms (read from the mixer's start log, since the raw audio was deleted after analysis). Strategies that pause "now" also have a second fault: when a sound was triggered in the same frame as the pause, it was held for the whole pause and played about 500 ms late, after the resume. That happened in `immediate` and `stamped_fixed` in the model without jitter at 30 and 60 FPS and in every SDL3-disk run, and in `stamped_anchor` in 8 of 9 short runs. It never happened in `stamped_clock`, which stamps the pause like a sound.
3. **Port-style pushing (one tick of audio per sim tick) adds latency after a stall and keeps it.** After the 250 ms stall, latency jumped from about 33 to 85 ms to about 300 to 330 ms in both the model and SDL3-disk, and stayed there until the pause drained the queue. Over 60 s on SDL3-disk it grew from 44 ms to 1.3 s, because that device consumed about 46,900 frames/s while the game produced 48,000.
4. **A fixed tick-to-frame mapping drifts when the device clock differs from the wall clock.** `stamped_anchor`: +60 ms/min in the model at a device clock 1000 ppm slow, and about +1.5 s/min on SDL3-disk (the disk driver ran 2 to 3% slow, at 46,500 to 46,900 frames/s). `stamped_clock` on the same 60 s runs: −0.00 ms/min in the model and about +11 ms/min on SDL3-disk.
5. **Pitch did not change with strategy or FPS.** The probe tones measured 800.00 Hz and 951.37 Hz (expected 951.364) in every run of every harness.
6. **Catch-up bursts are the one case nobody gets right.** After the 250 ms stall, ticks simulated late cannot be scheduled on time. Every strategy played them as soon as it could, bunched together: the worst pair in that burst was 166.7 ms off in `stamped_clock` and 133 to 223 ms off in `push`. Choosing a policy for this (play late, or drop sounds older than a threshold) is a design decision, not a timing bug.
7. **SDL's disk file matched the post-mix copy in 14 of 15 runs.** In one run (`push`, 60 FPS) the disk file held one extra 480-frame buffer. I infer that the device delivered one buffer before the post-mix callback was installed. That run's metrics use the post-mix copy and its own timestamps, so they are consistent.

Full tables: `results/summary.md` in the zip.

## Public evidence on WESS

### Specific to the N64 release of Mortal Kombat Mythologies: Sub-Zero

- The N64 manual credits "Music & Sound FX: Dan Forden". It says the game was converted by Avalanche Software, and lists Avalanche's programmers. It does not mention a sound system or WESS. Source: archive.org OCR text of the USA manual, https://archive.org/download/Nintendo64Manuals_201812/Mortal%20Kombat%20Mythologies%20-%20Sub-Zero%20%28USA%29_text.pdf
- Wikipedia says Midway developed the game and Avalanche Software developed the N64 version (US release December 11, 1997). It also says critics noted lower-quality audio than on the PlayStation. https://en.wikipedia.org/wiki/Mortal_Kombat_Mythologies:_Sub-Zero
- The Cutting Room Floor lists a "partial file list" in the ROM at 0x0B4B70 that includes "env.c" and "reverb.c". These names match libultra audio-library sources, which suggests libultra's synthesizer is linked; that is my reading, not the page's. The same list includes "sirawread.c", "pirawread.c" and other libultra OS files. Nothing there names WESS. https://tcrf.net/Mortal_Kombat_Mythologies:_Sub-Zero_(Nintendo_64)
- I found **no public source** that ties WESS to this release. The VGMTrans format list has no Midway or WESS N64 format: https://github.com/vgmtrans/vgmtrans

### Analogies (other Williams/Midway games, not this one)

- **Doom 64** used WESS, documented by the DOOM64-RE reverse-engineering project (https://github.com/Erick194/DOOM64-RE, labelled GPL-3.0: https://github.com/Erick194/DOOM64-RE/blob/main/LICENSE). Its source shows:
  - WESS on N64 drives libultra's synthesizer (`alAudioFrame`, `ALVoice`, `ALADPCMBook`), so samples are VADPCM.
  - Module data is split into `.wmd` (module), `.wsd` (sequences) and `.wdd` (sample data).
  - The module header is tagged `'SN64'` (0x534E3634) with core version 2.
  - Doom 64 sets `outputsamplerate = 22050` and `audioframerate = 30` (`wess_work` once per 30 Hz frame).
  - Patch maps carry root key, fine tune, note and pitch-step ranges, and ADSR times.
- The DOOM64-RE README says the original **Mortal Kombat Trilogy N64** `WESSLIB.o` can replace the rebuilt WESS code. That means MKT N64 shipped a compatible WESS build. Wikipedia credits MKT N64 to Leland Interactive Media, Williams Entertainment's San Diego division (https://en.wikipedia.org/wiki/Mortal_Kombat_Trilogy), which is not Avalanche. Note that the repository includes that commercial object file; it was not used here.
- On PlayStation, WESS appears in PSX Doom (PSXDOOM-RE https://github.com/Erick194/PSXDOOM-RE; PsyDoom https://github.com/BodbDearg/PsyDoom, GPL-3.0). That is relevant to the PS1 Mythologies, not the N64 one.

**Bottom line.** WESS on this N64 release is plausible (same publisher, same era, same audio staff lineage, libultra audio linked). It is not shown publicly, and the N64 port came from a different studio than the two N64 WESS titles I could confirm.

### What the owner must check privately, before choosing a decoder or sequencer

1. Search the ROM for the `SN64` tag (bytes `53 4E 36 34`) and read the two fields after it. A match with core version 2 means a Doom 64-style WESS module. Also look for any `wess` strings.
2. Find the audio microcode the game loads (standard `aspMain` or `n_aspMain`) and the libultra version strings. This decides which command-list semantics any exact emulation must follow.
3. Find the `osAiSetFrequency` argument (output rate) and how often the audio task is built per second.
4. If there is no WESS module, look for libultra bank files (`.ctl`/`.tbl`, `ALBankFile`) and compact MIDI sequences.
5. Confirm the sample format: VADPCM codebooks (order and predictor count) versus raw PCM, and loop points.
6. Check where WESS does pitch bends, ADSR and voice priority. These are the parts a custom engine must copy by ear or by reading the format.

## How existing projects compare

"Supplies" means what the project gives you, checked in its code or headers. "–" means it does not supply that part.

| Project | Sequence playback | Instrument / sample decoding | Mixing | Resampling | Device output | License (checked) | Fit |
|---|---|---|---|---|---|---|---|
| **SDL 3.2.26** | – | WAV loading only | Mixes multiple bound streams, no voice scheduling | `SDL_AudioStream` conversion; `SDL_SetAudioStreamFrequencyRatio` | Yes: Linux, Windows, Steam Deck | zlib, https://github.com/libsdl-org/SDL/blob/main/LICENSE.txt | Already a dependency. The device layer in the recommendation. |
| **SDL3_mixer 3.2.6** (stable since 3.2.0, March 2026) | – | Common file formats via decoders | Tracks, groups, gain, stereo | `MIX_SetTrackFrequencyRatio` | Via SDL3, or offline `MIX_CreateMixer` + `MIX_Generate` | zlib, https://github.com/libsdl-org/SDL_mixer/blob/main/LICENSE.txt | Its play options (`MIX_PROP_PLAY_START_FRAME_NUMBER` and the like) set a position *inside* the sound. I found no "start at mixer frame N" option in the header, so sample-accurate starts would need generation split at event boundaries. Not tested. |
| **miniaudio 0.11.26** | – | WAV/FLAC/MP3 decoders (disabled in the test) | Node graph engine, groups | Built in, per-sound pitch | Own backends, or none (`noDevice`) | Unlicense or MIT-0, https://github.com/mackron/miniaudio/blob/master/LICENSE | Strongest alternative. Measured exact scheduling (see findings). |
| **TinySoundFont** | MIDI via companion `tml.h` | SF2 instruments | Yes | Yes | – | MIT, https://github.com/schellingb/TinySoundFont/blob/main/LICENSE | Only if the music is converted to MIDI + SF2, which loses WESS-specific behavior. |
| **FluidSynth** | MIDI sequencer | SF2/SF3 | Yes | Yes | Own drivers | LGPL-2.1, https://github.com/FluidSynth/fluidsynth/blob/master/LICENSE | Doom64 EX uses fluidsynth-lite for Doom 64's music (https://github.com/svkaiser/Doom64EX, GPL-2.0). Heavier than needed, and LGPL. |
| **vadpcm (depp)** | – | VADPCM codec and format documentation | – | – | – | MPL-2.0, https://github.com/depp/vadpcm/blob/main/LICENSE.txt | Good source for the decoder. File-level copyleft only. |
| **libdragon** | – | VADPCM in `wav64_vadpcm.c` (RSP decode, plus a C reference decoder behind `VADPCM_REFERENCE_DECODER`) | N64 mixer (`mixer.c`, RSP) | Yes | N64 hardware only | Unlicense, https://github.com/DragonMinded/libdragon/blob/trunk/LICENSE.md | Readable reference. The code targets N64 hardware, not PC. |
| **mupen64plus-rsp-hle** | – | ADPCM inside the audio command lists | Command-list mixing (`alist_audio.c`, `alist_naudio.c`) | Yes | – | GPL-2.0, https://github.com/mupen64plus/mupen64plus-rsp-hle | Only for hardware-exact output under a WESS port. GPL. |
| **N64ModernRuntime / ultramodern** | – | – (runs the game's own code) | – | – | Callbacks you provide | GPL-3.0 (file `COPYING`), https://github.com/N64Recomp/N64ModernRuntime | Belongs to the recompilation route, not a native rewrite. |
| **DOOM64-RE WESS code** | WESS sequencer (`wessseq.c`, `wesstrak.c`) | WESS loaders, libultra wavetables | libultra synth (N64) | libultra (N64) | N64 | Labelled GPL-3.0, but it is decompiled from a commercial game | Best public description of WESS behavior. I suggest using it as a reference to read, not code to copy, and getting a legal view. |
| **Small custom mixer (this test)** | You write it | You write it (VADPCM about 100 lines) | About 150 lines | Linear interpolation, about 10 lines | SDL3 | Yours | Recommended, with the format work after the private checks. |

License files were read on 2026-12-22 for SDL, SDL_mixer, miniaudio, TinySoundFont, FluidSynth, libdragon, vadpcm, mupen64plus-rsp-hle, Doom64 EX and DOOM64-RE. N64ModernRuntime's license comes from its repository page.

## How gameplay events should reach the device

```
sim thread (30 Hz fixed step)                 audio thread (SDL3 stream callback)
---------------------------------             -----------------------------------------
tick N ends at T = base + (N+1)/30 s  --->    clock model: frame(t) = fit of (frames, wall time)
post PLAY {sound, pitch, T}           SPSC    target = frame(T + L), L = 66.7 ms
post PAUSE {T_now} / RESUME {T_now}   ring    voice starts exactly at target (block split)
base += dropped time / pause length           late (target in the past): start now, count it
                                              sequencer for music runs on frames, not ticks
```

- **The clocks meet in one place: the mixer's map from simulation time to output frame.** The simulation's timeline (`base + tick/30`, moved forward by dropped time and pauses) is the only time the game publishes. The mixer owns the conversion, because only it sees the device's real frame rate.
- **Render rate drops out.** Events are stamped with their tick's end time, not the time the frame happened to run. That is why the clock-mapped strategy matched across 30, 60 and 144 FPS.
- **Stalls.** The simulation catches up, and stamped events from the burst land in the past and are played late (finding 6). Beyond the catch-up cap, the dropped time leaves the timeline (`base += drop`), so later events are on time again without a re-anchor.
- **Pause.** Pause and resume are stamped like sounds. A sound triggered just before the pause still plays before it, and voices freeze on the exact stamped frame. Music should pause the same way.
- **Restart.** Flush the queue and voices, then reset `base` to the restart time. The clock model keeps running.
- **Pitch.** Pitch depends only on source rate ÷ output rate × note ratio, never on frame timing (finding 5). If the device opens at 44.1 kHz instead of 48 kHz, take the ratio from the actual device spec.
- **Drift.** The clock model absorbs the device's rate (finding 4). A fixed mapping drifts, slowly on real hardware and fast on the disk driver.

## Experiment

**Setup.** One scripted sequence, run under five strategies, at 30, 60 and 144 FPS:

- Model, without jitter and with ±30% frame jitter: 30 runs.
- SDL3-disk: 15 runs of 7 s.
- 60 s drift runs: 3 strategies on SDL3-disk and 3 in the model at 1000 ppm.
- miniaudio scheduling check: 2 runs.

**Ground truth.** Every voice writes a one-sample marker with its event id into marker channels at the frame where it starts. The analysis reads start frames from the device-side output (the post-mix copy for SDL), never from the mixer's own log. Wall time per output frame comes from a straight-line fit of post-mix timestamps.

**Metrics:**
- Lost and duplicated events.
- Spacing error between consecutive events in the same simulation segment, against their tick spacing. "Steady" excludes events from catch-up frames.
- Latency: device-side wall time minus the tick's end time.
- Latency drift.
- Probe pitch, by zero-crossing.

**Selected results.** All values in ms.

| strategy | Model ±30% jitter, 30 / 60 / 144 FPS: steady spacing max | SDL3-disk, 30 / 60 / 144 FPS: steady spacing max | SDL3-disk latency median [min, max] at 60 FPS | 60 s drift (SDL3-disk) |
|---|---|---|---|---|
| immediate | 33.3 / 20.0 / 10.0 | 500.5 / 499.3 / 510.9 (pause hold; 7.7 / 7.6 / 12.8 without it) | 4.8 [−2.2, 505.1] | not run |
| push | 13.3 / 3.3 / 3.3 | 5.5 / 6.3 / 5.4 | 82.2 [13.7, 345.9] | +1431 ms/min |
| stamped_fixed | 33.3 / 10.0 / 10.0 | 501.8 / 501.5 / 500.7 (pause hold; 35.8 / 8.2 / 7.9 without it) | 10.2 [−1.6, 499.9] | not run |
| stamped_anchor | 0.0 / 510.0 / 500.0 | 538.4 / 528.0 / 506.5 | 107.3 [68.3, 614.8] | +1515 ms/min |
| **stamped_clock** | **0.0 / 0.0 / 0.0** | **1.18 / 1.11 / 0.84** | **66.9 [64.1, 69.7]** | **+10.6 ms/min** |

Notes on the table:
- Negative latencies for `immediate` and `stamped_fixed` (down to −2.4 ms) are within the scatter of the post-mix timestamps around their fitted line.
- The ~500 ms rows are the pause hold from finding 2.
- `push` and `stamped_anchor` lost 3 and 9 events in the 60 s runs. All of them were still queued when the program stopped: they were due after the last output frame, because latency had grown to over a second.

**miniaudio 0.11.26, offline engine, 480-frame pulls:**
- Default flags: 0 of 43 future starts on the requested frame; all 43 were 1 frame late.
- With `MA_SOUND_FLAG_NO_PITCH`: 43 of 43 exact, including 3 on the same frame.
- Resampled sounds with pitch 1.5: 1 frame late.
- A start time already in the past played at the current engine time.

**Reproduce.** Unzip, read `README.md`, then run `ECHO_SDL_DRIVER=disk ./run_all.sh results` (about 5 minutes). The model is deterministic. SDL3-disk numbers vary a little from run to run.

## Shortest experiment for the team with its own media

1. **Real devices (no game media):** run `./run_all.sh` on the default device on one Linux desktop, one Windows machine and a Steam Deck. Check `bad_format` is 0. **Pass:** `stamped_clock` steady spacing max ≤ 2 ms, 0 lost or duplicated, latency within ±5 ms of 66.7 ms. **Reject or retune:** callback jitter pushes latency past about 60 ms either side, or events arrive late in steady play.
2. **Private, with the owner's local copy:** run the format checks above. Then decode one sound effect with a throwaway VADPCM reader, play it through the test mixer on three consecutive ticks at 30, 60 and 144 FPS with the 250 ms stall, and compare against an emulator capture of the same three hits. **Pass:** onsets 33.3 ms apart (±1 ms), and spectral peak within 0.5% of the emulator capture.

## Uncertainties

- WESS use in this N64 release is unverified (see above).
- No real sound card was tested. The SDL3 results come from the disk driver, whose clock ran 2 to 3% slow and whose timing is generated by `SDL_Delay`. Real hardware will have smaller clock error but different jitter.
- The post-mix timestamps do not include OS mixer or hardware latency.
- The clock model's window (256 callbacks, about 2.6 s on this driver) and the 66.7 ms latency were chosen once, not tuned. The 60 s run shows latency moving between 48 and 97 ms while the model settled.
- The test mixer uses linear interpolation. The N64 synthesizer's own interpolation and envelope shapes were not compared.
- Legal status of decompiled WESS code (DOOM64-RE) is a question for counsel, not something this research can settle.
- One page could not be read on the first try (N64ModernRuntime, a temporary fetch limit). The second fetch gave its license.

## Handoff for the native integration agent

**First implementation task.** Add an `audio` module to the native build:
- An SDL3 stream callback that renders a voice mixer (start from `src/echo_mixer.c` in the zip).
- A single-producer, single-consumer command queue.
- The wall-clock-to-frame clock model.
- Simulation hooks: `PlaySfx(sound, pitch, tick_end_time)`, `Pause(t)`, `Resume(t)`, and timeline moves on dropped time and restart.

Trigger a generated test tone on each existing gameplay event in the encounter (for example each attack). Show scheduled versus actual start frame per event in a Dear ImGui panel.

**Observable pass condition.** In the encounter, with the FPS cap at 30, 60 and 144 and a forced 250 ms stall:
- The panel shows 0 lost or duplicated events.
- Steady spacing error is ≤ 2 ms.
- Latency stays within ±5 ms of target over 60 s.
- A sound triggered on the frame of a pause plays before the pause, not after it.
- On the Steam Deck, the same holds with SDL's default driver.

**Private checks still needed (owner):**
- `SN64` module tag and its version.
- Audio microcode and libultra version.
- Output rate and audio frame rate.
- Bank and sample format (VADPCM codebooks, loops).
- Which effects WESS applies per voice (pitch bend, ADSR, priority).

Only after these: choose between a WESS reader and a libultra bank reader, and decide how exact the reproduction must be.
