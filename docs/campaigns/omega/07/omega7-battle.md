# Omega VII · Resident counters

## 80062908–80062B7C · 628 bytes

At 80032DC8, [the matched caller](../../../../src/n64/resident/inventory/segment_wp_80032d28.c)
registers this no-argument process under type 0x4E using its existing
D_80062908 alias. It seeds controller +0x718 and +0x714 from unsigned
halfwords. The callback reads these through args[7] and args[6]. Neither
register arguments nor a return value are required. The contiguous
range abuts the matched 800627B0 and 80062B7C bodies. There are no open
edges, shared words or data, and the return at 80062B74 includes its
delay slot.

Keep four signed divisions by ten per row, even for zero. The renderer
gets a pointer past any initial blank places in each buffer. Four calls
to [80073E74](../../../../src/n64/resident/mixed/segment_8007_w4.c) precede each one-tick wait,
with the sheet address at stack +0x10. The X steps reverse at iterations
90 and 94 and the process ends after 150 iterations. The producer's
existing handling of allocation failure is unchanged and supplies no
evidence of a general guarantee.

Plain GCC -O2 matches with both digit-buffer pointers retained in locals.
Reusing the division temporaries for the X steps restores the saved
register assignments without fixed-register declarations.

```sh
python3 tools/trial.py "$ROM" counter_rows
```
