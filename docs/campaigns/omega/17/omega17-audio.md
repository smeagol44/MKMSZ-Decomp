# Four audio functions held since Omega II

| Entry | Bytes | Name | What had held it |
| --- | ---: | --- | --- |
| 80080ADC | 612 | [wess_update_track_params](../../../../src/n64/resident/audio/wess/wess_update_track_params.c) | A shift count not proven below 32 |
| 80082B7C | 620 | [wess_write_track_params](../../../../src/n64/resident/audio/wess/wess_write_track_params.c) | The same shift |
| 80083694 | 1,240 | [wess_create_edit_sequence](../../../../src/n64/resident/audio/wess/wess_create_edit_sequence.c) | Register allocation, and two unchecked limits |
| 80084C44 | 292 | [wess_notify_marker](../../../../src/n64/resident/audio/wess/wess_notify_marker.c) | No producer of an active record |

The names describe what the code does. They are not original symbols.
Exact bytes do not settle any question about use in play.

## The shift count

Both parameter routines test one bit of the track's mask, chosen by an
unsigned byte. No bound below 32 is proven for that byte: a skipped setup call in Fire can
leave an earlier value in it
([evidence](../02/omega2-parameters.md#selector-shifts-retained-in-assembly)).
In C a shift by 32 or more is undefined, and masking the count adds an
`andi` under both pinned compilers. The first review asked for a proof
of the bound or an exact, reviewed representation of the stock shift.

`TARGET_SHIFT_COUNT` in [target_access.h](../../../../src/n64/include/target_access.h)
is that representation. The owner [accepted it](https://github.com/smeagol44/MKMSZ-Decomp/pull/192#issuecomment-7997157259)
**for the four verified sites, only in the pinned N64 matching toolchain**. A
new site needs its own review.

* The two pinned compiler commands in `tools/native.py` define
  `TARGET_BARE_SHIFTS`. There the macro passes the count through. The
  claim rests on the linked word, an `sllv` or `srav` without a mask, whose
  count is the low five bits by the processor's definition.
* Every other compiler, native builds and host checks included, gets
  `count & 31`. That is defined C with the same result for all 256 values.

`wess_initialize_track` had the same bare shift in production with a
comment that asked for a valid count. It now uses the macro too.

## The edit space

Exact C for this routine and for the marker callback is accepted **for matching
only**. A native build must run both on the interpreter
([list](../../../../config/lift_holds.tsv)) until their runtime contracts, or
equal evidence of native safety, are established.

The creator was 32 edits away in Omega VIII. Two source facts settled it:
the search limit is the low byte of the track count held in a byte
variable, and the loop body is a nested `if` instead of an early
`continue`. IDO then gives the label capacity's address and the track
index their stock registers.

Both limits described in [Omega VIII](../08/omega8-edit-space.md) are
**kept**. The slot search runs to the track count, so with every slot in use
it reads past the slots. Nothing compares the requested track counts with
the 16-byte index list. Stock settings would write 24 bytes.

## The marker callback

The body has been known since Omega VII. The record's last word is
called with the key and a signed halfword, so the C casts it at the call and
the shared record keeps it opaque. No stock code activates a record,
and no value for that word is known.
