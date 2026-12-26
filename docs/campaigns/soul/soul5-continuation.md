# SOUL V continuation

Working notes for whoever picks the campaign up. Branch `claude/project-thread-h6timr`, pull request 210. The [report](soul5.md) has results. The order of the tools is in the notes of
[SOUL IV](soul4-continuation.md#work-on-a-move), whose records are history now: write new ones to `soul5/`.

## State

Done, waiting for review and for somebody who plays it. What differs is in [differences.json](../../../absolute-zero/soul/fighters/differences.json), one line for each move, and for what isn't a move in the
[report](soul5.md#what-stays-this-games).

```sh
cd tools/trilogy
T=../../build/absolute-zero/core/takes D=../../docs/campaigns/soul/soul5
python3 compare.py $T MKMSZ.z64 PACKAGES WORK --receipt $D/takes.tsv --ordinary $D/ordinary.tsv
python3 compare.py $T MKMSZ.z64 PACKAGES WORK --table --basics     # the same with blows, walking and combos, to read
python3 control.py $T MKMSZ.z64 PACKAGES WORK                       # are spoiled moves rejected
python3 ../../absolute-zero/soul/fighters/matrix.py                 # the table of characters
```

`"by_hand": true` in [drafts.json](../../../tools/trilogy/drafts.json) keeps the drafter away from a move that was written by hand: Kano's Rising Cannonball, Rain's Lightning, Cyber Smoke's Spear.

## If the import's output changes after a release

Raise `revision` in `fighters/roster.py` and every `soul.json` (4 now). Packages since SOUL IV know their own files. Only those of SOUL III need `earlier_files.inc`: a picture that a new version makes differently has to be on that list,
or SOUL III's own counts as the player's. `soul numbers` leaves pictures out. `upgrade.py` tells it by *still needs entries in*. Run it from the tools of SOUL II (`f86fa00`), III (`c89414d`) and IV (`2901b2c`).

## Learned on the way

- **Units.** A `motion` counts `x` and `y` for a tick, and a step has two. `probe --state` prints places in half dots. A combo opens within 40 dots.
- The Trilogy lets two fighters be 243 dots apart at most. What a scene shows beyond that says nothing. Mythologies finds enemies for `aim` within 160 dots.
- Mythologies slows and pushes bodies that are close (`separation`). It did so in the middle of moves, which looked like a dozen different mistakes.
  Its pause is one countdown for the player and all enemies, so renew it step by step and never for a guessed time: `apart` in `act.c`, and `ACT_FLIGHT` for somebody who flies.
- Some stages take a downward speed above `0x180000` for a fall into a pit and kill the player. The game also removes enemies far below its view, and finds no walls for somebody who is below the floor.
- After a change of moves or reactions run `roster_play around` too. The recorded scenes have one enemy in the open and showed none of this.
- `probe --foe STEP:NUMBER:AWAY` puts an enemy beside the player. A tape has to walk a little before the first command, or no move begins.
- The floor is lost for somebody who is more than 32 dots above it. Ask for it with `ground_of`.
- An enemy who jumps is lower here at the same time. Compare a blow at him with the same jump, not with its end.
- A strike's box begins at its far edge (`x`), and its width goes back from there.
- `run_rate` paced enemies' running too, until it was asked for the player alone.
- Where a walk ends depends on who walks. Tests put the player beside the enemy (`probe --put`) or have everybody walk at the game's own pace (`takes`).
- The word in the game's table of walks is pace and speed together.
- The original's combos have a rhythm of about 11 ticks. A string pressed at another one often drops there too, which looks like a mistake here.
- A phase of a combo with a pace shows each picture for so many ticks. One that stays longer than its neighbors is written twice.
- `recover` in a combo is the way back of a string that was broken off.
- The attack voice of Cyrax, Sektor and Cyber Smoke is only a swing, which the game plays anyway. They have none now.
- Two pictures in the robots' balance are x-rays, 1 and 4.
- The Square Wave Punch passes over somebody who stands, in the original too. *Starts* without damage in [moves.tsv](soul5/moves.tsv) is right for Sonya.
- Some of the original's commands aren't what the lists on the web say. `commands.json` has what works.
- A layered sound that contains a shout isn't one of the shouts. The comparison took it for one and blamed Kung Lao and Stryker.

## What would help next

1. Somebody plays it. The [manual test](soul5-playtest.md) begins with what changed for everybody.
2. An enemy who fights back in a recording. All scenes have one who stands, guards, ducks or jumps.
3. Blows in the air after passing an enemy hit nobody here. The Trilogy turns the fighter around. That would be a change of this game's controls, so the owner decides.
