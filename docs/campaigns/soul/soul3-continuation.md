# SOUL III continuation

Working notes for whoever picks the campaign up. Branch `claude/project-thread-oe9lw5`, pull request 205. The
[report](soul3.md) has causes and results, the [investigation](../../soul-instances.md) the plan. Notes of
[SOUL I](soul1-continuation.md) and [II](soul2-continuation.md) still hold.

## Next

Stage 2 of the [roadmap](../../soul-instances.md#roadmap): `Fighter` with its own `Cast` and notes, and an owner in place of the player in `act.c`.
Check it with `roster_play moves`, which has to give the same table.

## If the import's output changes

Raise `revision` in `fighters/roster.py` and in the `soul.json` of every template, so that installed characters are offered an update, and add the digests of what the last released version wrote to
`earlier.inc`. Otherwise an untouched package counts as changed by its owner and is never renewed. [upgrade.py](../../../absolute-zero/tests/upgrade.py) notices.

## Places to test

| What | Where |
|---|---|
| Rope | Temple, x -3451 y 1923 |
| Ledge | Wind, x 1809 y 29 |
| Post to balance on | Temple, x 940 |
| Scorpion | Temple, `--retry 3` |
| Spikes | Earth |

`probe --poses` prints which sprite each fighter shows, `--rival` puts a stand-in into Temple, `--heal` keeps both alive, `--weak` prepares a
defeat, `--everywhere` makes all enemies the stand-in, `--rewind` goes back in time.

## Learned on the way

- The game plays some scripts backwards until a 0, picking up among them. A script needs one before it too.
- When blocking ends, the game starts two pictures before the end of the script. With one picture that is already outside, so two 0 stand before each.
- Both games draw fighters at the same scale. A fighter that looks wrong in size stands at the wrong height.
- Rope pictures have a second actor with a small place in the texture memory.
- Five instructions pick a picture of a fall by its number in the script, for every body in the game.
- Temple's opening loads the player's file for Scorpion in five places. Changing only two of them crashes it.
- Names of the fighters 4 and 25 in the research's handbook are wrong. 4 is Johnny Cage, 25 is Baraka.
- The spikes in Earth use a picture out of the pickup's file.
- Code that waits is recovered C on host stacks. A copy of the machine is complete only with `BYWARD_THREADS=off`.
- `byward/canvas.h` is the renderer's. The picture tools are `byward/cutout.h`.
- A run that ends in `continue_panel_run` lost its last life. Use `--heal`.
