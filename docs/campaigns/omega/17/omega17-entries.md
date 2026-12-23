# Entries without a caller, and the zeros

## Empty returns

52 places in the resident code hold a single return, and nothing refers to them.
51 are bare and 8002E0FC returns 0x4000. They now sit in
[stubs.c](../../../../src/n64/multi_scope/stubs.c) as separate functions of eight bytes,
next to the called stubs of the same runs.

**Why each is a function.** The words before it end a finished return and the
words after it start another function. GCC 2.7.2 emits one return for each
function, so neither neighbor can own it. This is the rule that Omega XI and
[Omega XVI](../16/omega16.md#two-entries-without-a-reference) already used.

[empty_entries.py](../../../../tools/empty_entries.py) checks every entry of
[the list](../../../../config/empty_entries.tsv) against the image and, with
the archive, against PS1:

| What PS1 has between the counterparts of the same two functions | Entries |
| --- | ---: |
| The same number of equal returns | 26 |
| Working routines in the same places. These are the no-op versions of sound calls | 10 |
| Nothing comparable. Only the N64 boundaries are known | 16 |

In the second group five called stubs fix the order: their PS1 counterparts,
found earlier from their callers, are routines 2, 5, 6, 8 and 12 of a family of
twelve, and they are stubs 2, 5, 6, 8 and 12 of the N64 run.

All 52 ledger rows are **partial**. The purpose and the arguments are unknown,
and no name from PS1 was carried over.

```sh
python3 tools/empty_entries.py "$ROM" --ps1 "$PS1_ZIP"
```

## A double helper

[synth_scale_by_power](../../../../src/n64/resident/audio/80091/audio_800919D0.c)
at 800919D0 multiplies a double by a power of two. It sits between two matched
functions of the synthesizer and does the opposite of the one before it. No
caller was found, so its row is partial too.

## Zeros

1,216 mapped bytes are zero and belong to no function. The
[audit](../../../../tools/gap_audit.py) now separates them:

| Zeros | Bytes |
| --- | ---: |
| Up to three words before a 16-byte boundary, where the next object file starts | 1,104 |
| One word after a finished return at 80026CF8, 80031204 and 8007CA60 | 12 |
| 25 words at 8008EAEC between two of the library's interrupt routines | 100 |

The last two rows are **not explained**. Compiling the neighbors of the first
two in one file, with and without debug lines, did not produce the extra word.
None of these bytes is counted as matching C.
