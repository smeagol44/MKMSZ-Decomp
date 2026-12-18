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

## Geometry dispatch and collision

| Entry | End | Unit | Bytes | Direct call sites |
|---|---|---|---:|---|
| 80024BA8 | 80024F74 | stage_collision | 972 | 80013200, 8001322C |
| 80025498 | 800258FC | stage_collision | 1,124 | 80024EE0 |

The first site passes the live player. The other iterates classes 2 and
3 and passes each found controller's actor. Both sites pass -0x1000 and
0x1000 in a1 and a2. The routine ignores those words. If the search for
a non-player ends with a non-null controller for a different actor,
stock keeps that controller. The fall installation at 80024E90 tests
the full word at +0x6B0, combining the attachment and airborne halfwords.
The earlier release branch clears only the first halfword.

The [geometry layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and 80002C7C–80002D68 establish the block, floor and rope strides. The
last table's stride 0x270 comes from the dispatch. Preserve the prior
rope result when an attached actor reaches the floor scan. A floor
test overwrites that result. If no floor is enabled, the final index
can reach the count with a prior hit intact. Therefore the flags load
uses a target address. In the packed layout that address would be +0x90
of the first rope when the floor index equals the count. A positive
rope result requires an existing rope in this scan. This identifies
the read without claiming that a particular level reaches the edge case.

The block test receives the block, actor and controller. It calls
actor_top_fixed twice and uses the same width for the X and Z extents.
In the 0x8000 variant both previous coordinates must be strictly inside.
The other branches retain the attachment adjustment and 0x4000 bottom
test before choosing the closer side, with a left-side tie. The rope
paths at 80025CAC and 80025D4C install +0x644 before 80025DF8 sets
+0x6B0. The [release routine](../src/actor_lifecycle.c) clears both.
The bottom adjustment uses the global player's partner. Side contact
uses the passed controller's partner. Neither routine allocates a
controller or actor. 800258FC and 80025ED4 remain separate assembly
entries with no credit here.

## Player contact launch

Global 8004F468–8004F6A0 adds 568 bytes in contact_reactions.
The maintained callers [8006E578](../src/segment_wp_8006e578.c) and
[8006EA34](../src/segment_wp_8006ea34.c) install this entry through
8002E078 at 8006E65C and 8006EB18. They set controller +0x718 to 0
and 1 respectively. [8006E82C](../src/scene_reactions.c) selects
the same entry in s5 on its airborne path. The existing D_8004F468
address alias remains valid.

The routine tests the low signed halfword, using one effect on zero
and four on nonzero. It checks exactly 1 for its sound and vertical
speed choices. Both clone results are discarded. The final controller
local is assigned on both paths. Binding it to v0 reproduces the eight
otherwise exchanged v0/v1 words. It is consumed before the next call
and never depends on an incoming register. Count this entry as
constrained C. The existing 8004F7F8 in the same unit still matches.
