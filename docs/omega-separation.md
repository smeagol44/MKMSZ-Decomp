# Omega · Resident actor separation

| Entry | Exclusive end | Bytes | Root |
|---|---|---:|---|
| 8004DBF0 | 8004DFF0 | 1,024 | Nine class 0x17 launches in process_entries.tsv, including 8000E6E0 and 80012BFC |
| 8004E058 | 8004E0BC | 100 | Direct calls at 8004DD6C and 8004DDBC |

Both baseline b2a03e3 flow extents are contiguous, closed and unshared,
with no external transfer into either interior. The loop's reachable 980
bytes end in a jump back to 8004DC1C. Its 44-byte detached epilogue at
8004DFC4 restores ra and s6 through s0, releases the 0x38-byte frame and
returns. All 11 words pass the workpkg epilogue test. Its reference
scan found no separate entry at the delay word or in the tail. The
occupied-range check found no overlap and the next function at 8004DFF0.
The helper ends before the following zero word.

The loop checks classes 2 and 3, with separate null tests for the
controller and its actor. The maintained 8004DFF0 writes vertical bounds
to +0x70C and +0x710. The caller trims the bottom by 43 and uses signed
low halves. The new helper overwrites +0x704 and +0x708 with absolute
pixel gaps in Y then X order. Its a2 is assigned at 8004E068 before any
read. Both calls pass actors in a0 and a1.

The existing 8004DBC0 applies two motion words to +0x14, while 8004DBDC
only writes the other actor. The disjoint vertical case deliberately
falls through to the latter after already applying both. The handled
count survives the second class lookup. Horizontal gaps below 72 select
the close push. From 72 through 74 a moving player can stop or share
motion, depending on direction and the other actor's +0x58 word.
Action 0x610 receives full speed instead of a signed half.

Keeping a separate call in each facing arm lets GCC 2.7.2 combine them
after scheduling. A single source call at the join moved the increment
into the wrong delay slot. In the helper the conditional absolute
difference must precede the signed 16-bit conversion.

```sh
make census
python3 tools/workbench.py check global 8004DBF0 8004DFF0 src/n64/resident/combat/actor_separation.c --dir build/check-4db
python3 tools/workbench.py check global 8004E058 8004E0BC src/n64/resident/combat/actor_separation.c --dir build/check-4e0
```
