# Omega VIII · WESS sequence routines

## Lists and variable-length quantities

Nine complete resident functions add 992 bytes with IDO -O2. This resolves
the [single-entry hold](../02/omega2-audio-boot.md) at 800888F0. Its two
callers now have independent boundary evidence. Live game calls to the
list and range-free entry points remain unknown.

The comparison uses the N64 Trilogy archive's `SEG/GAMECODE/WESSLIB.O`
(SHA-256 `9994a3c059e535b2fd8fa1c739208cc10bfdb6ff4353c76bb45d6da4cbe7153b`).
Use its procedure extents from `.mdebug`, checked against the linked
executable, rather than the distance to the next exported name.
Each full body below had one N64 match across the nine CPU windows
when masking only the relocated operand fields at the stated number
of instructions. The two VLQ bodies match without masks. The second
column is a Trilogy address, not an original MKMSZ symbol. Each
independent C reconstruction matches the unmasked USA Rev. 0 bytes.

| MKMSZ interval, exclusive end | Trilogy | Bytes | Relocations | MKMSZ direct calls in order |
|---|---|---:|---:|---|
| 800847E0–80084804 | 8008EA50 | 36 | 1 | 8007DDAC |
| 80084828–80084860 | 8008EA98 | 56 | 2 | 8007DDAC twice, second conditional |
| 800848B4–80084924 | 8008EB24 | 112 | 0 | None |
| 80084924–800849A4 | 8008EB94 | 128 | 0 | None |
| 800888F0–80088970 | 80092B50 | 128 | 5 | 80087FFC |
| 80088970–800889E8 | 80092BD0 | 120 | 3 | 800887A8 |
| 800889E8–80088A94 | 80092C48 | 172 | 5 | 80088028, 80088864, 80088098 |
| 80088A94–80088B08 | 80092CF4 | 116 | 3 | 800888F0 |
| 80088C3C–80088CB8 | 80092E9C | 124 | 3 | 800888F0 |

* The validation wrappers flank the known 80084804 check in the same
  order as Trilogy. Each spills two unused argument words. The project
  models those as opaque integers, with no C result required. The last
  validation's v0 survives at machine level. The Trilogy fade names do
  not imply an implemented volume change.
* The unsigned encoder and length helper sit between the known decoder
  and driver initialization. They reverse seven-bit groups on the stack.
  Five bytes suffice for 32-bit values. The 12-byte local arrays model
  available frame space and preserve the exact buffer offsets. Their
  original declared lengths are unknown.
* The signed list elements, −1 sentinel and 32-bit range arguments in
  Trilogy's `SEQLOAD.H` agree with MKMSZ's halfword loads, comparisons,
  stride and register use. Keep the loader's established integer address
  convention. Assume aligned terminated lists, nonnegative counts,
  representable index and size arithmetic, and valid modules and buffers.
  The nonempty list test before moving the cursor matters to IDO. An
  empty list still balances an open, unlike the existing empty range path.
* Freeing one valid loaded entry clears its track pointer at +C and
  returns one. It does not release heap storage. Both aggregate calls
  return whether they attempted an element, even if all were invalid
  or already cleared. The two eight-byte alignment gaps after 80088B08
  and 80088CB8 earn no credit.

Run these commands using the private ROM. The stock probe exercises
10 list scenarios, 8 validation cases and 95 VLQ round trips. It keeps
the size checks, index validation, open count, free logic and byte
decoder real. Only the low-level 800880EC event read is stubbed, at
24 bytes per request. This tests call order and cursor movement without
assuming a successful DMA or actual playback.

```sh
python3 tools/run_trace.py wess_lists "$ROM"
python3 tools/trial.py "$ROM" audio_800847E0 audio_80084804 audio_80084828 \
  audio_80084860 audio_800848B4 audio_80084924 audio_800887A8 audio_80088864 \
  audio_800888F0 audio_80088970 audio_800889E8 audio_80088A94 audio_80088C3C
```

## Sequence tick and voice mute

Two more resident functions add 1,340 bytes. The WESS procedure records
place the tick with the delta reader in one compilation unit and mute with
the pause-record writer in another. The relocation-aware bodies are unique
in the mapped MKMSZ ranges, with all non-relocated fields equal.

| MKMSZ | Trilogy | Bytes | Relocations | Same-unit callee, MKMSZ | MKMSZ direct caller |
|---|---|---:|---:|---|---|
| 80085C8C–80086024 | 8008FEFC | 920 | 79 | 80084860 at 80085E5C and 80085EFC | 80083DA4 |
| 80086B34–80086CD8 | 80090D94 | 420 | 39 | 80086188 at 80086C54 | 80086AC8 |

With only declarations visible, the interpreter emitted 936 bytes.
The [Omega VII trial](../07/omega7-audio.md) at 80086B34 emitted 440. Making
one real helper visible to IDO in each case prevents pointer reloads
across the direct call. Mute also uses index plus slot base, in that
order. See the [IDO context checks](../../../engineering/ido-bss.md). Both attached helpers
and both independent builds of them match their pre-existing digests.
No loads or stores with displacements CA60–CA6F or CD30–CD3F appeared
elsewhere in mapped code. The static address scan with
`workpkg.tail_references` found no references to either 800B range.
This supports private BSS ownership, with no claim about arbitrary
runtime aliasing.

* The [clock](../../../../src/n64/resident/audio/wess/wess_tick_service.c) calls the interpreter after draining
  the queue. The high half of accumulated step advances both elapsed
  counters. Stop at the limit before testing for due commands. The
  remaining count includes paused active tracks. Use the actual table
  view for [commands 7–35](../02/omega2-events.md), preserving the different
  post-call flag and delta behavior. The fallback invokes command 29.
  This requires valid tracks and streams and makes no progress guarantee
  for malformed input. The slot-19 marker callback remains in assembly.
* At 80086000 the caller passes the first track pointer to slot 2 of
  that track's driver, even if no tracks were active. Both 800849E4 and
  80086954 ignore the argument. The [module loader](../../../../src/n64/resident/audio/wess/wess_load_bank.c)
  zeroes the region before setting up tracks. The boot setting adds 15 to
  the initial 25, yielding 40 records. [Setup](../../../../src/n64/resident/audio/wess/wess_initialize_track.c)
  writes driver 1 when starting a track. Both driver slots are valid.
* Driver 1 slot 6 at 800A81B8 also names the mute entry. Every active
  voice of the selected track counts toward the limit, including one
  already releasing or marked. Only unmarked, non-releasing voices with
  a pause buffer reach the [record writer](../../../../src/n64/resident/audio/wess/wess_capture_note.c).
  The existing mask, 32-entry bound, release call and decrements remain.

The stock probe uses actual dispatch tables, handlers and delta decoder,
including a label jump followed by another command in the same tick.
It exercises both drivers, idle and paused tracks, insufficient elapsed
time, a reached limit and an invalid opcode. The mute scenarios keep the
record writer and release path real, stubbing only two lower synthesizer
calls. These are synthetic records, not a playback test.

```sh
python3 tools/run_trace.py wess_engine "$ROM"
python3 tools/trial.py "$ROM" audio_clock audio_80085C8C audio_80084860 \
  audio_80086A9C audio_80086B34 audio_80086188 audio_800877D8
```

## Pitch and the IDO assembler

The Trilogy N64 `MAKE/MAKEDEFS` explicitly passes `-Wab,-r4300_mul` to the
assembler. The hardware profile in that makefile also mentions MIPS II.
The WESS object examined here is MIPS I. Keep the established IDO 5.3,
MIPS I and -O2 settings. Apply only the multiply option to the two
[listed functions](../../../../config/ido_r4300_mul.tsv). Their counterpart
procedure records are both in `n64cmd.c`.

| MKMSZ | Trilogy | Bytes | Relocations | Entry evidence |
|---|---|---:|---:|---|
| 800862E0–80086344 | 80090550 | 100 | 6 | Direct calls 800865E8 and 80086EFC |
| 80086D04–80086FA8 | 80090F64 | 676 | 46 | Driver 1, command 9 at 800A81C4, called at 80085E30 |

* The [ratio helper](../../../../src/n64/resident/audio/wess/wess_pitch_ratio.c) in isolation emits only
  96 bytes with the default assembler. The extra option gives the stock
  NOP at 80086320 between the two multiplications and the corresponding
  branch displacements. The static single-precision constants at 800B3D44
  and 800B3D48 round to the positive and negative one-cent factors. Retain
  the final product with the output-rate factor in 800A8200. The integer
  magnitude uses unsigned subtraction and the original signed shift.
* [Command 9](../../../../src/n64/resident/audio/wess/wess_change_pitch.c) retains the helper as verified
  compiler context, with the same assembler option for both. The local
  double is loaded only after the nonzero scan test. Its value at 800B3D60
  is 0.0122. Use the signed high or low depth, truncate the product and
  include key difference and fine adjustment. Preserve the unsigned
  32-bit waveform word and IDO's conversion to a signed argument. The
  second call at 80086F30 passes the ratio in a2 to 80089930.
  The private fields occupy 800BCD44–800BCD5B. The only other mapped
  memory operations with matching displacements use 802ECD44. The
  static address scan found no other reference to the block.
* The [bank initializer](../../../../src/n64/resident/audio/wess/wess_initialize_voice_driver.c) copies waveform +C to
  +14. The probe checks all 598 signed source words (−1,755 to 644)
  and all 740 subpatches (base key 36–95, fine 0–85, depths 0–12).
  For a full byte key and signed halfword command, the adjustment's
  absolute value is at most 4,797. The resulting signed cents lie within
  −16,137 to 27,341, excluding INT_MIN. This bound applies to the verified
  bank with valid voice pointers. It does not depend on the exact set of
  playable notes. No general guarantee for other banks is intended.

The stock probe checks 18 direct ratios against independently rounded
single-precision products. It exercises 15 driver commands with a repeat
of each, retaining the helper and observing the arguments to the stubbed
synthesizer update. The per-function assembler test uses a synthetic sum
of squares. No constants or alignment bytes enter coverage.

```sh
python3 tools/run_trace.py wess_pitch "$ROM"
python3 tools/trial.py "$ROM" audio_800862E0 audio_80086D04 audio_80089930 audio_scale
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_ido*.py'
```

## Voice start

[80086344–80086688](../../../../src/n64/resident/audio/wess/wess_start_voice.c) adds 836 bytes with
ordinary standalone IDO -O2. The Trilogy `TriggerN64Voice` procedure at
800905B4 in `n64cmd.c` spans 820 bytes. It fails a relocation-masked
comparison. The three calls in order, the 80-byte track and 28-byte
voice strides and the pan, pitch and timing inputs identify the common
operation. The intermediate ratio helper is independently matched above.

| Operation | MKMSZ site → destination | Trilogy site → destination |
|---|---|---|
| Allocate voice | 800865A0 → 800895D0 | 80090800 → 80096098 |
| Convert pitch | 800865E8 → 800862E0 | 80090848 → 80090550 |
| Queue start | 80086670 → 80089830 | 800908D0 → 800961E0 |

Two differences affect playback. Both Trilogy volume paths add five to
the selected master byte before multiplication and shift the product
right by 14. MKMSZ uses the byte directly and shifts by 13. Both then
scale by subpatch +12. Trilogy stores a fixed priority of 100. MKMSZ
takes the priority set by [the caller](../../../../src/n64/resident/audio/wess/wess_bind_voice.c)
at 800876AC and limits it to 127. Retain the stock nonnegative test
even though the priority load is unsigned.

The static storage spans 800BCCFC–800BCD1B. No mapped memory operation
outside this routine used any of the corresponding low displacements.
The configuration record at 800BCD0C is passed in a2. Its high and low
address instructions at 800863E0 and 80086484 are separated by 41
instruction positions, beyond a short nearby-pair scan. The
[explicit placement check](../../../engineering/ido-bss.md) covers this reference in addition
to the direct stores. 800895D0 reads the two halfwords and byte, then
overwrites a2 with the signed priority before calling 800896F8.
It does not retain the configuration pointer. The binding result in v0
is ignored. The [start update](../02/omega2-synth-updates.md) checks the
binding and reads the low halfword of volume from the stack.

The synthetic probe enters at 80087614 and runs the stock allocation,
ratio, timing and filter code without stubs. It checks 16 starts across
free selection, replacement, unavailable voices and unavailable start
updates. Replacement has three update records available. The unchecked
first allocation in the replacement branch of 800895D0 stays outside
this promotion. No resource-exhaustion guarantee is inferred.

```sh
python3 tools/run_trace.py wess_start "$ROM"
python3 tools/trial.py "$ROM" audio_80087614 audio_80086344 audio_800862E0 \
  audio_80089830 audio_800896F8 audio_8009151C
```
