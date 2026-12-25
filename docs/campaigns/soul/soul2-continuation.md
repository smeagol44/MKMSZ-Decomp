# SOUL II continuation

Working notes for whoever picks the campaign up. Branch `claude/project-thread-o63i64`,
pull request 204. The [report](soul2.md) has design and results. The decisions and traps of
[SOUL I](soul1-continuation.md) still hold.

## State

28 characters are in and tested. Open: playtests and balance, Shang Tsung's morphs, the two
bosses, an editor. The new menus of pull request 203 were tried together with this branch: they merge
without a conflict and need no change here. Once they are on main, merge main and check: an old story save in its slot
with its character, the double at the start of the story with a body of 31 colors, `upgrade.py`, and
the four older fighters against main.

## Work on a fighter

```sh
cd absolute-zero/soul/fighters
python3 roster.py RANDOMIZER MKMSZ.z64 MKT.z64 kabal   # writes from plans/kabal.json. Without names: all
python3 matrix.py                                     # writes docs/soul-characters.md
cmake --build ../../../build/absolute-zero/linux-gcc   # templates are embedded
soul extract MKT.z64 FOLDER kabal && soul check FOLDER/kabal
```

* `RANDOMIZER` is a checkout of MKMSZ-Randomizer, for its readers of the image.
* `roster.py` overwrites `animations.json`, `art.json`, `effects.json`, `sounds.json`, `import.json` and
  the generated parts of `character.json`. Moves, projectiles and reactions are written by hand, and it leaves them alone.
* Sektor, Reptile, Rayden and Cyber Smoke come from `recipe.py` and have no plan.
* `roster_play.py ... moves` and `combos` write the records in [soul2/](soul2/) that `matrix.py` shows. Renew them after a change of a move.
* `matrix.py --check` fails if the page is old. Notes and missing moves are in its table.

## Learned on the way

- Combos open if an enemy is within `0x50` units, on the ground and in front. Otherwise the same button
  starts the plain chain of punches. A test has to walk up first.
- The game takes the first combo option that fits. One without a direction hides all behind it.
- The game's jump counts x away from the enemy.
- Commands of two buttons never start in the air.
- An actor with the flag `0x100` can't be touched. `shield` uses it.
- Reactions `0x28` and `0x34` of the game read data of their own enemies and crash without it.
- An air throw needs both `air-reach` and `air-hold`. Scripts of the ninjas are `1:10`,
  those of the robots `1:6/1` and `1:6/0`, Jax's Backbreaker `1:5/0`.
- A projectile's place counts from the pose that is shown while it is thrown.
- Temple's light is warm. Judge colors on another stage.
- Motaro's and Shao Kahn's banks have another packing. The reader of the fighters gives noise.
- A move that starts nothing looks good in every comparison. Look for the action `603`, `60b` in
  the air or `504` for the air throw.
