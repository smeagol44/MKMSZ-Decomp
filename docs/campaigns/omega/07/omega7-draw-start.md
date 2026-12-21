# Omega VII · Draw buffer setup

[8001B928–8001BC18](../../../../src/n64/resident/render/draw_start.c) adds 752 resident bytes at GCC
2.7.2 -O2 with no register bindings. The closed, unshared extent lies
between matched 8001B57C and set_actor_channels. Fifty-four call sites in
matched functions include the consecutive calls at 8000D2D8 and 8000D2E0.
They supply no arguments or result use. The return at 8001BC10 and its
delay slot end exactly at the next entry.

* [800008E4](../../../../src/n64/resident/render/display_lists.c) supplies the command pointer and
  volatile slot selector. Retry on nonzero is preserved. The cursor
  advances in 0x58-byte nodes with a slot stride of 0x157C0 (1,000 nodes).
  The final loop clears 1,024 bucket heads and their texture selectors at
  802D0E40, stopping before the global at 802E6E40. This is separate from
  the storage selected at 800C2950.
* At 8001BB04 the matrix pointer occupies a0. 80089D20 reads float bits
  from a1–a3 and sp+0x10 through +0x1C, storing a 4×4 float matrix.
  After the third row changes sign, 80089FA0 reads it through a0 and
  emits packed words through a1. 8008A130 builds an identity matrix
  locally and uses only the incoming a0 destination. None of these
  callees receives coverage here.
* For the KSEG0 labels used here, adding the top bit modulo 2^32 produces
  the physical offset. Subtraction produced extra frame slots on this
  compiler. Keep setup and cursor resets ordered as in the source to
  reproduce the scheduling. This is a target-specific static match.
  It requires neither display-list assets nor an SDK source import.

```sh
python3 tools/trial.py "$ROM" draw_start
```
