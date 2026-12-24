# WESS

The sound driver that Midway used on the Nintendo 64, as a C11 library with a
mixer for the host's output device on top. No cartridge data is compiled in.
[Delta XIII](../../docs/campaigns/delta/delta13.md) has the evidence behind it.

| File | Role |
|---|---|
| [wess.h](../include/byward/wess.h) | Bank, decoder, synthesizer calls, sequencer, renderer |
| [bank.c](bank.c) | Reads the SN64 control module, SSEQ events, pan table and sound descriptors of an image into native records. A `WessLayout` says where they are |
| [vadpcm.c](vadpcm.c) | VADPCM decoder for the bank's order-2 waveforms |
| [sequencer.c](sequencer.c) | The driver above the synthesizer, one function per matched routine |
| [numerics.c](numerics.c) | The driver's arithmetic, bit for bit |
| [synth.c](synth.c) | Host renderer in place of libultra's synthesizer and the RSP |
| [wav.c](wav.c) | WAV writer that never replaces an existing file |
| [mixer.c](mixer.c), [mixer.h](../include/byward/mixer.h) | Queue from the simulation to the audio device, or to a drain without one. Part of `byward_desktop` |

The numbers in the comments are the addresses of the routines in Mortal Kombat
Mythologies: Sub-Zero. The bank reader is not a validated parser for arbitrary
files. Check an image by its digest first. The layout checks catch mistakes,
not hostile input.

`byward_wess_audio` and `byward_mixer` test it on a synthetic image.
Absolute Zero compares the arithmetic with
[the matched C](../../absolute-zero/tests/audio_numerics.c) and the
synthesizer calls with [the stock driver](../../absolute-zero/README.md#sound).

## Limits

* `wess_synth_apply` decodes a waveform the first time it starts, which
  allocates. Call `wess_synth_prepare` before any real-time use, as the mixer
  does.
* The driver's pause, resume and full console queue remain open.
* The renderer reproduces the stock parameter handling but not the RSP's
  four-tap resampling filter or its envelope rounding. Its gain has not been
  compared with an emulator capture.
* When every synthesizer unit is busy, the stock synthesizer delays a new
  voice by 512 samples while it fades the old one. The renderer starts it
  at once.
* Voices, tracks and slots are compile-time constants in `wess.h`.
