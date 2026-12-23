# Omega XII · Audio output and voice ownership

## The carry advances even if the FIFO is full

[The canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Function-Registry.md)
identifies 8008A500 and the ignored return. The descriptive name
`ai_pcm_enqueue` follows the [Ghidra metadata](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv).
[The task builder](../../../../src/n64/resident/audio/audio_build_task.c) passes the previous frame's
sample pointer and its byte length at 8007D4E8. 8008A500–8008A598 is a
single 152-byte extent with zero shared bytes. It ends with a return
and stack restore, followed by eight padding bytes.

[The enqueue routine](../../../../src/n64/resident/libultra/io/osAiSetNextBuffer.c) reads the old byte at
800A8220. If set, it subtracts 8192 from the address to translate.
Independently, an **unadjusted** end address congruent to 8192 modulo
16384 sets the next byte. Every other end clears it. At 8008A550 the
new byte is already visible. If 80092E90 sees AI status bit 31 set, the
result is −1 and the change survives. Otherwise 8008FAC0 translates
the adjusted address and stores go to AI address then length. The
result is zero. No retry or queue correction was added.

The [resident I/O probe](../../../../tools/traces/platform/trace_resident_io.py) exercises eight
synthetic transfers. They include consecutive boundary ends, both sides
of the boundary and both FIFO states. It checks the new byte at the
busy helper and the order of status read, address translation and device
writes. This runs stock code against RAM registers. It does not test
audio playback, device timing or the cause of an audible artifact.

This independently reconstructed library candidate uses the existing
GCC assembler swap profile. Neither SDK helper contributes any bytes.
The probe rejects overlap with every SDK catalog.

```sh
python3 tools/trial.py "$ROM" audio_8007D4A8 io_8008A500
python3 tools/run_trace.py resident_io "$ROM"
```

## Who can steal a physical voice?

[Omega VIII](../08/omega8-audio.md) kept 800895D0 in assembly because the
generic synthesizer's replacement arm needs one update record even when
the update pool is empty. The bound comes from the **caller**, independent
of the update count. The [allocator](../../../../src/n64/resident/libultra/audio/alSynAllocVoice.c) occupies
800895D0–800896F8, 296 bytes with zero shared ownership. Its two indirect
calls at 80089678 and 800896B8 use the filter pointer read at 8008962C.
[Graph setup](../../../../src/n64/resident/libultra/audio/alSynNew.c) installs 8009151C at +8 of each
unit's final filter, then publishes that filter at unit +0x0C. Mode 3
appends the supplied [update](../../../../src/n64/resident/libultra/audio/alEnvmixerParam.c). A separate
[non-stock configuration](../../../../tools/traces/audio/trace_wess_start.py) exercises that
arm with three updates, including the subsequent start.

The only direct allocation request at 800865A0 passes synth storage,
an indexed 28-byte slot and a [five-byte configuration payload](../../../../src/n64/resident/audio/wess/wess_start_voice.c).
The binder storage and synth pool have **the same count** as the WESS
voice table. Display setup calls [audio setup](../../../../src/n64/resident/audio/audio_driver_start.c)
at 800008B8. It raises the voice setting by eight to 32 before either
initialization. 8007CCEC and 8007CEE0 use 800A800C for the graph and
zeroed slots at the base held in 800BA460. 8007E31C zeroes the bank
workspace and assigns indices 0–31 once. 80086688 copies the same
setting to the scan bound at 800BCA80. The boot graph starts with every
physical unit available. Its update pool has 72 records.

Consider completed operations on this initialized graph, with intact
lists, valid tracks and serialized WESS processing. Each active WESS
voice owns the slot at its index and **one distinct, zero-delay active
unit**. All remaining units are pending or available.

* [The selector](../../../../src/n64/resident/audio/wess/wess_select_voice.c) starts a free WESS voice or
  retires its chosen victim before rebinding. 80087614 sets the active
  bit immediately before calling the start path, so the new owner is
  still owed one unit on entry to allocation. The only two bind sites
  are 80087BAC and 80087CF4. Both regular notes and captured replay go
  through this selector.
* Thus fewer than 32 units are already bound at each such request.
  [Physical selection](../../../../src/n64/resident/libultra/audio/_allocatePVoice.c) takes pending first and
  available second. It returns a unit through the out pointer and a
  **zero** replacement flag. The caller clears the delay at 800896C8
  and links the slot and unit in both directions. The later start
  message can fail without undoing this binding.
* On [retirement](../../../../src/n64/resident/audio/wess/wess_retire_voice.c), stop may fail to queue.
  [Release](../../../../src/n64/resident/libultra/audio/alSynFreeVoice.c) still moves the zero-delay unit to
  pending immediately and clears the slot. Only the delayed route
  would need another update. Poll expiry and replacement are the only
  observed retirement callers. Collection merely moves pending units
  to available. Only the generic steal arm would first set a nonzero
  delay, so it cannot bootstrap itself through these transitions.

The scan checks direct transfers, aligned pointer words and nearby
address constructions into the listed functions, including the WESS
driver table. It cannot exclude arbitrary computed targets or damaged
state. A different synth caller with a full pool still needs a valid
first update for a steal. The second allocation remains guarded. Neither
a guard nor a reserve has been added to the game.

## Stressing both selection routes

[The ownership probe](../../../../tools/traces/audio/trace_voice_pool.py) runs the original
program from 800012EC through bank setup at 80001438. The blocking ROM
service copies from the supplied image, AI rate returns 22,050 and the
interrupt mask service returns zero. The probe then supplies track 0
with patch 0, key 60 and velocity 96 without mixer pulls. It checks the
partition of all 32 physical units, both binding directions, zero delay,
indices, counts and remaining update list after each note.

The first 32 notes each use one update. The next 20 use two apiece for
stop and start. At note 53 the update pool is already empty. The same
retire, defer, allocate and clear-delay sequence continues through note
96. Muting and immediately replaying all 32 captured notes repeats that
sequence another 32 times. Key release and advancing the synthetic clock
beyond every release deadline retire all 32 via the poller. Collection
returns all of them to available. No audio output, timing distribution
or in-game frequency is inferred from this synthetic workload.

```sh
python3 tools/trial.py "$ROM" audio_80086344 audio_800895D0 audio_800896F8 \
  audio_80089530 audio_800876C4 audio_80087AD8 audio_80087D14
python3 tools/run_trace.py voice_pool "$ROM"
python3 tools/run_trace.py wess_start "$ROM"
```

## Other audio leads

The [two selector shifts](../02/omega2-parameters.md) still have no bounded
producer contract. IDO -O2 kept the extra ANDI even when testing a
five-bit unsigned bitfield within the selector byte. Unsigned shift-pair
extraction emitted both shifts. These forms give no reason to change
either hold. The [edit-space creator](../08/omega8-edit-space.md) also retains
its independent caller and capacity issues.
