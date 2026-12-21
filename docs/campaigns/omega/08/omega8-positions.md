# Sequence position and timing

Six resident IDO -O2 functions in one contiguous unit add 2,352 bytes.
Entry evidence comes from the
Trilogy archive's WESSLIB.O, its linked ELF and independent inspection
of the N64 USA Rev. 0 program. No live use by the game is inferred.

| Stock entry | Stock end | Bytes | Trilogy procedure VA | Observed role |
|---|---|---:|---|---|
| 80082090 | 800821D0 | 320 | 8008CA20 | Reset selected tracks |
| 800821D0 | 80082404 | 564 | 8008CB60 | Seek from current state |
| 80082404 | 80082638 | 564 | 8008CD94 | Seek from stream start |
| 80082638 | 80082798 | 352 | 8008CFC8 | Advance by distance |
| 80082798 | 800828F0 | 344 | 8008D128 | Set position |
| 800828F0 | 800829C0 | 208 | 8008D280 | Maximum selected position |

The six wesshand.c procedure extents agree in order and length, with
a unique relocation-aware match for each. In particular the 564-byte
functions are distinct. 80082734 calls the relative one with the sum
of track +28 and the supplied distance, and 8008288C calls the
absolute one with a fixed target. The absolute routine makes one
additional call to 80084860. Both wrappers query 800828F0 **after**
leaving interrupt exclusion. 80082090 returns zero on all paths.
Each stock entry has its own frame and return with no shared code.
The indirect calls are returning driver and sequence commands at
the same [dispatch tables](../02/omega2-events.md) used by playback.

## Two similar scans

The relative routine starts at position + the high half of the
fraction accumulator + the pending delta. The absolute routine
takes the first delta from the stream. Position arithmetic wraps as
an unsigned word. A target equal to the next event stops before the
command. A later target can encounter command 34 first, in which
case position stops there with no remaining delta.

Both scans skip note commands 17 and 18 while consuming their
lengths. Other driver commands update the track. Commands 19–35
except 34 go through 800A813C. On a taken branch, the scan clears
bit 1 and reuses its local delta. Only the relative scan also
refreshes the output cursor from the new command pointer. Keep
both loops explicit to retain this difference. The command-29
fallback has the same cursor distinction.

The stock ABI puts the decoder's delta word at sp+54 in both
0x60-byte frames and the advance wrapper's output word at sp+5C
in a 0x68-byte frame. The unused declarations recover those frame
layouts. Saving the cursor after advancing the command pointer,
then passing the field itself to the decoder, preserves the
allocation of the saved and argument registers.

The entry conditions are valid handles for active operations,
properly provisioned index arrays and tracks, and well-formed
streams and driver tables. The code retains the FF skip and both
index and selected-track counts. A malformed stream or cycle need
not terminate. This work does not establish safe use of opcode 19
or its callback and does not change the two selector holds.

## Reproduction

```sh
python3 tools/trial.py "$ROM" audio_positions audio_80081760 audio_80084860 \
  audio_80084B78 audio_80084B80 audio_80085AA4 audio_80085C84
python3 tools/run_trace.py track_position "$ROM"
```

The stock test covers 24 track scans and eight handle operations,
including exact boundaries, a multi-byte delta, callback and note
dispatch, taken and untaken event advancement, the FF sentinel,
early count exhaustion and invalid handles. It uses driver 0 and
synthetic streams. Only the handle tests stub interrupt exclusion.
