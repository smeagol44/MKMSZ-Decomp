# Omega VIII · WESS sequence routines

## Lists and variable-length quantities

Nine complete resident functions add 992 bytes with IDO -O2. This resolves
the [single-entry hold](omega2-audio-boot.md) at 800888F0. Its two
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
python3 tools/trace_wess_lists.py "$ROM"
python3 tools/trial.py "$ROM" audio_800847E0 audio_80084804 audio_80084828 \
  audio_80084860 audio_800848B4 audio_80084924 audio_800887A8 audio_80088864 \
  audio_800888F0 audio_80088970 audio_800889E8 audio_80088A94 audio_80088C3C
```
