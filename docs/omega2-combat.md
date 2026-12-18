# Omega II · Resident actions and stage geometry

Static observations against USA Rev. 0. The census at 98372be has one
closed, unshared range per entry below. No transfer from outside a range
enters its interior. Ends are exclusive. Reproduce with `make census` and
`python3 tools/trial.py "$ROM" UNIT` using the unit in each row.

| Entry | End | Unit | Bytes | Direct caller site |
|---|---|---|---:|---|
| 80024234 | 80024508 | page_sequence | 724 | 8000E028 |
| 80024F74 | 80025230 | stage_lighting | 700 | 800188C0 |

## Timed pages

Mode 2 in [8000E000](../src/segment_wp_8000e000.c) takes this path.
The three words at 8009F670 are sequence 0x227, count 21 and pointer
8009F574. The table at that address contains 21 twelve-byte pages,
each with duration 10, and a total of 125 lines. The row stride is
0x18. Both sites at 80024378 and 80024460 pass line fields in the
same order as the [scrolling panels](../src/scroll_panels.c). Keep the
table reloads while setting up the three stack arguments.

Both class 0x101 clone results are ignored. The first child increases
the halfwords at 800C1F80. The second decreases them. The parent redraws
during the timed interval and the second child's life. It waits without
drawing between those phases. A discarded unsigned halfword read at
80024318 samples 800BF2EE only during the timed loop.

## Actor lighting

The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies stage lighting. The [geometry table](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
gives table E's address, count and stride. The call at 800188C0 tests
the render bit 0x1000 and passes the actor in the delay slot.

The nearest Y row wins, with the earlier record retained on a tie.
Within the row an exact X is on the left. Missing endpoints use the
other point twice. A zero span becomes one. Preserve both shifts before
each sum, the twelve default 0x80 stores and the order of the stores.
The word-sized table address and two byte offsets recover the original
operand order on this 32-bit target.
