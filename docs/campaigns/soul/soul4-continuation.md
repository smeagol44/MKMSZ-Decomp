# SOUL IV continuation

Working notes for whoever picks the campaign up. Branch `claude/project-thread-baapbx`, pull request 207. The [report](soul4.md) has method and results. Notes of
[SOUL I](soul1-continuation.md), [II](soul2-continuation.md) and [III](soul3-continuation.md) still hold.

## State

Done, waiting for review and for somebody who plays it. Open differences are in
[differences.json](../../../absolute-zero/soul/fighters/differences.json), one line for each move.

## Work on a move

Everything below needs both images, a checkout of MKMSZ-Randomizer (`RANDOMIZER`) and a private folder for recordings (`WORK`). [lab.py](../../../tools/trilogy/lab.py) names the packages of the emulator.

```sh
cd tools/trilogy
python3 record.py MKT.z64 WORK --fighter kabal                  # the original
python3 drafter.py --help                                         # writes moves, projectiles, reactions, art and sounds
python3 normals.py RANDOMIZER WORK kabal                        # reach, kicks and stance, after drafter.py
cmake --build ../../build/absolute-zero/core                    # templates are embedded
build/absolute-zero/core/soul extract MKT.z64 PACKAGES kabal
python3 compare.py TAKES MKMSZ.z64 PACKAGES WORK kabal saw/hit  # both side by side, step by step
python3 compare.py TAKES MKMSZ.z64 PACKAGES WORK --table        # what differs, all fighters
python3 control.py TAKES MKMSZ.z64 PACKAGES WORK                # are spoiled moves rejected
```

* `TAKES` is `build/absolute-zero/core/takes`. The order of the writers is `roster.py`, `poses.py`, `drafter.py`, `normals.py`.
* [drafts.json](../../../tools/trilogy/drafts.json) has what a recording can't say: which take to use, and corrections. Change it there and not in the written files.
* After a change: `compare.py --receipt docs/campaigns/soul/soul4/takes.tsv`, `roster_play moves` and `combos` into `soul4/*.tsv`, `differences.json`, then `matrix.py`.

## If the import's output changes after a release

Raise `revision` in `fighters/roster.py` and every `soul.json`, and add the last release's digests to `earlier.inc` and the numbers of its files to `earlier_files.inc`
(`soul numbers PACKAGE...`, for an unchanged import of it). Packages record these numbers themselves since this version, so the list is only for SOUL III.

## Learned on the way

- 60 ticks in a second there, 30 steps here. A speed for a tick counts twice in a step, gravity four times.
- The game tests nine points of a strike's box. One wider than 60 dots misses enemies between them, and one that begins more than 48 dots ahead of its width misses near ones.
- A strike in the Trilogy hits a broad body, here a narrow one. `REACH` in compare.py is the difference.
- Input takes the same time in both games, one step after the last press.
- The table of ordinary strikes at `0x800AF484`, row 4, is read by the player alone. Enemies have others.
- In the air the ground is far below, so whatever asks for the ground's height needs `ground_of`.
- Two of Rayden's sounds are one recording, three half tones apart.
- An old package may name reactions and pictures that the new one doesn't have. An update has to bring along those that the owner's files name, and no more, or the limits are exceeded.
- `roster_play` once expected the game's own action for a throw in the air and reported five new ones as not started.
- A take named *hit* proves nothing if the original's blow misses in it. Rayden's Shocker was like that: the first punch, which begins the holding, had pushed the enemy out of reach, both games
  showed the same pictures, and the drafted move had lost its blow. `roster_play moves` told it by *starts, does no damage*. Look at that column after every draft.
