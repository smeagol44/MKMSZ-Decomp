# WESS audio foundations

Operation Delta XIII adds a standalone C11 library for the game's audio and a
private demonstration tool. Aurora IV links the library into `aurora` for
Temple. The standalone tool remains private. No cartridge data is compiled in.
The [runtime](../app/music.c) buffers the game's sound messages. The
[campaign report](../../docs/campaigns/delta/delta13.md) has the evidence and
the integration plan for Aurora IV.

| File | Role |
|---|---|
| [wess.h](wess.h) | Public interface: bank, decoder, synthesizer calls, sequencer, renderer |
| [wess_bank.c](wess_bank.c) | Reads the SN64 control module, SSEQ events, pan table and the 564 gameplay sound descriptors from a supplied image into native records |
| [vadpcm.c](vadpcm.c) | VADPCM decoder for the bank's order-2 waveforms |
| [wess_sequencer.c](wess_sequencer.c) | The WESS N64 driver above the synthesizer, one function per matched resident routine |
| [wess_synth.c](wess_synth.c) | Host renderer that replaces libultra's synthesizer and the RSP |
| [project.py](project.py), [recovered.c](recovered.c) | Seven matching resident bodies compiled unchanged, with their constants |
| [wess_wav.c](wess_wav.c) | WAV writer that never replaces an existing file |
| [wess_render.c](wess_render.c) | Private tool: list, verify, trace, render WAV or play through SDL3 |

## Build and check

The library and its media-free test build with the rest of [native/](../README.md).
`ctest` runs `wess_audio`, which uses a synthetic image only.

```sh
cd native
cmake --preset linux-gcc
cmake --build ../build/aurora-linux-gcc --target wess_render wess_audio_test
ctest --test-dir ../build/aurora-linux-gcc -R wess_audio --output-on-failure
```

## Private demonstration

Use your own clean USA Rev. 0 big-endian image. The tool refuses any other
digest and opens the image read-only. A WAV path that already exists is
refused before anything is read, so the image or an earlier render can't be
overwritten. Keep the WAV files on your machine.

The bank reader is not a general or validated parser for arbitrary files.
It is supported only on the verified clean image, and its layout checks
catch mistakes, not hostile input. CTest checks both refusals.

```sh
R=build/aurora-linux-gcc/audio/wess_render
$R --rom "$ROM" --verify                          # bank, decoder and loop states
$R --rom "$ROM" --list                            # 590 events, music marked
$R --rom "$ROM" --event 536 --seconds 30 --wav music.wav
$R --rom "$ROM" --sfx 12 --pan 40 --wav hit.wav   # gameplay sound descriptor 12
$R --rom "$ROM" --event 536 --seconds 30 --play   # SDL3 default device
```

Output is 16-bit stereo at 22,047 Hz, the NTSC rate the game's
`osAiSetFrequency(22050)` call produces. SDL3 converts it for the device.

## Equivalence with the stock driver

The probe runs the stock boot, bank load, event load and player tick from
the image in private memory and records every synthesizer call. The native
sequencer must print identical lines.

```sh
pip install -r requirements-research.txt
python3 tools/run_trace.py native_audio "$ROM" --native "$R"                  # 7 cases
python3 tools/run_trace.py native_audio "$ROM" --native "$R" --all --ticks 1440
python3 tools/run_trace.py native_audio "$ROM" --native "$R" --all --sfx --ticks 720
python3 tools/native_audio_reuse.py
```

## Limits

* `wess_synth_apply` decodes a waveform the first time it starts, which
  allocates. Call `wess_synth_prepare` before any real-time use.
* Pause, resume, tag updates, master level messages and the other queued
  game messages are not implemented yet. Plain plays and gameplay sound
  descriptors are.
* The renderer reproduces the stock parameter handling but not the RSP's
  four-tap resampling filter or its envelope rounding. Its gain has not been
  compared with an emulator capture.
* When every synthesizer unit is busy, the stock synthesizer delays a new
  voice by 512 samples while it fades the old one. The renderer starts it
  at once.
