# Omega · Resident actions and life transition

| Entry | Exclusive end | Bytes | Incoming site |
|---|---|---:|---|
| 8003354C | 80033880 | 820 | 80049C0C direct call |
| 80035D34 | 80035F38 | 516 | 8003B138 and four overlay calls |
| 8003DB74 | 8003DE58 | 740 | 8003DAC4 class 0x800 clone |

All three b2a03e3 ranges are contiguous with no shared bytes, open
edges or external transfer to the interior. All checks are static.

## Uppercut

The player action uses animation 11 and strike selector 8, as recorded
in Player-Actions-and-Special-Moves. At a nonzero 802909E0 it saves
the pending controller before clearing the global. It installs 80056780
on that controller. The installed process reads the current controller
and overwrites all four incoming argument registers before use. The
x adjustment uses a single player X load and a facing-dependent offset.
The delayed sound process 800334F4 consumes the duration in +0x6F4 and
sound ID in +0x6F8. Neither class 0x15 clone result is dereferenced.

## Alternate failure

The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies the state 0x16 and 0x1B carrier-valid paths. The routine
takes a word and keeps its signed low half across calls. Expressing
that conversion once recovers the register copy next to the scheduler
mode check. The class 0x101 lookup short-circuits the audio test.
The zero-lives path delegates to 80035578, while the other path retains
the lives write at 80035F04. Clone returns are unused.

## Rising strike

The existing 8003DA84 launches the process up to three times. Its
address alias now names the matched function. This parent passes its
own controller in +0x6F4, clears +0x6F8 before the first two launches
and tests the latter for 1. The child preserves that parent address
before repurposing +0x6F4 for X. Its texture output is required by the
90 by 126 dimensions in 80046F74, which terminates the process on
failed actor or texture allocation. On a hit in either loop the child
signals its parent before cleanup. The second counter increments before
the one-tick wait, placing the increment in the original branch slot.

```sh
make census
python3 tools/workbench.py check global 8003354C 80033880 src/n64/resident/combat/uppercut.c --dir build/check-3354C
python3 tools/workbench.py check global 80035D34 80035F38 src/n64/resident/unclassified/8003/life_transition.c --dir build/check-35D34
python3 tools/workbench.py check global 8003DB74 8003DE58 src/n64/resident/combat/rising_strike.c --dir build/check-3DB74
python3 tools/workbench.py check global 8003DA84 8003DB74 src/n64/resident/unclassified/8003/segment_wp_8003da84.c --dir build/check-3DA84
```
