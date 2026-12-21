# SN64 command dispatch

The first driver contributes 14 IDO functions and 3,448 bytes. The
[second initialization path](omega2-voice.md) contributes another
708 bytes. All addresses here are resident. Each complete body ends
at the next entry, has no shared words and reproduces its own digest.

## Entry and call evidence

The boot loader at 8007E31C calls through the first word of each
driver. 800A7FD0 contains pointers to 800A80F0 and 800A81A0. Check
the first table as 36 big-endian words, mapping VMA to file offset by
adding C00 to the low 24 bits. The second table has only 19 entries.
At 80085E30 the interpreter uses the track driver and commands 7–18.
At 80085EB4 commands 19–35 use 800A813C plus four times the command
minus 19. The fallback at 80085F38 selects 29. These JALRs pass a
track pointer in a0. The first table has the following entries.

| Index | Entry | Exclusive end | Observed operation |
|---:|---|---|---|
| 0 | 800849A4 | 800849DC | Set state, track and slot bases |
| 5 | 800849FC | 80084B78 | Stop a track and conditionally release its slot |
| 7 | 80084B80 | 80084BA8 | Keep the low byte in the field at +4 |
| 9 | 80084BB0 | 80084BD4 | Set the halfword at +6 |
| 25 | 8008510C | 800852A8 | Update rates and steps in a slot |
| 26 | 800852A8 | 80085460 | Save cursors and branch |
| 27 | 80085460 | 800855F0 | Branch without saving |
| 28 | 800855F0 | 80085728 | Restore cursors |
| 29 | 80085728 | 800859B8 | Stop selected tracks |
| 30 | 800859B8 | 80085A1C | Update one rate and step |
| 31 | 80085A1C | 80085AA4 | Save cursor and branch |
| 32 | 80085AA4 | 80085B10 | Branch without saving |
| 33 | 80085B10 | 80085B6C | Restore cursor and read delta |
| 34 | 80085B6C | 80085C84 | Restart or dispatch stop |

Inside 80085728 the two bit-5 paths call at 8008581C and 80085934.
80085B6C dispatches at 80085BF0 and 80085C5C. All four select word 5
of the track's driver (800849FC or 80086A9C for the first two).
Only one path in each pair sets bit 1 after that callback. The
functions preserve both copies of the scan and the stop order.
No indirect site was treated as a jump within the function.

## Data and lifetime

The 16-byte sequence row supplies a signed halfword count. Each
non-FF index consumes one track. Some callbacks modify the shared
slot counts, so the loop bounds and cursor placement matter. The
command operands use the low byte first. Labels are signed and
checked before indexing. The label position is a 32-bit displacement
from track +30. Both cursor saves use the byte at 800A80A0 + 26.
Only the single-track restore calls 80084860 before clearing the
delta. This reconstruction retains the engine's existing assumption
of well-formed command streams and balanced cursor operations.

Six functions use [checked private statics](../../../engineering/ido-bss.md). Direct
references were checked across the mapped CPU ranges using paired
high and low addresses, alongside the absolute-word and address
checks in `workpkg.tail_references`. Uses of each listed block were
confined to the indicated routine. This static check cannot exclude
an arbitrary runtime alias.

| Entry | First static | Last field | Last width |
|---|---|---|---:|
| 800849FC | 800BC9B8 | 800BC9C0 | 4 |
| 8008510C | 800BC9FC | 800BCA08 | 4 |
| 800852A8 | 800BCA0C | 800BCA20 | 4 |
| 80085460 | 800BCA24 | 800BCA38 | 4 |
| 800855F0 | 800BCA3C | 800BCA48 | 4 |
| 80085728 | 800BCA4C | 800BCA5C | 4 |

For 8008510C assign the remaining active count before the slot's
index pointer. This preserves the original load order without a
volatile qualifier. The two scalar mirrors at 800BC9C4 and 800BC9C6
are separately named linker symbols. The BSS bytes never enter the
matching numerator. No playback or whole-game run was performed.
