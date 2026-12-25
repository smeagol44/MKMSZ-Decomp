# SOUL I continuation

Working notes for whoever picks the campaign up. Branch
`claude/project-thread-3t2bsm`, pull request 202. The [report](soul1.md) has the
design and the results, [soul.md](../../soul.md) the format.

## Decided

- Byward reads packages and knows no game. The vocabulary is a table that the game passes.
- A move's state is guest memory only. Never keep a pointer or a counter on the host
  between two steps.
- A step names the game function to call and gives control back. It never waits inside a host call.
- An import never replaces an installed character.
- Characters have their own menu, Extras → S.O.U.L. Story and Randomizer only choose who plays.
- Templates and the example are embedded in the program, so packages hold no extra files.

## State

All of it is in the build and tested. Open: an editor, more fighters, real devices.

## Private checks

Keep every output outside the repository.

```sh
B=build/absolute-zero/linux-gcc
$B/soul extract MKT.z64 FOLDER          # the four fighters
$B/soul check FOLDER/*
$B/probe MKMSZ.z64 --stage 0 --seed abc --options powers --character FOLDER/reptile \
  --run 200:0,320:2000,4:0,2:2000,1:0,2:2000,1:0,3:90,150:0 --state 533,560,600   # his fast forceball
$B/characters FOLDER/*                  # what CTest does with the example
```

To compare with the compiled fighters build `156ea5e`, main before
this campaign, in a worktree. Its `probe` takes `--fighter N --donor MKT.z64` in place of `--character`.
`absolute-zero/tests/parity.py` replays the inputs in [soul1/](soul1/) in both and plays by
chance. The [report](soul1.md#against-the-compiled-fighters) says how and what may differ.

## Learned on the way

- The reaction table has six entries that wait without end and that nothing of the game uses:
  `0x2B`, `0x23`, `0x4C`, `0x4E`, `0x53`, `0x54`. `0x0D` looks the same but is how two kinds of
  enemies hold the player.
- `strike_test_volumes` also asks if a wall lies between the two actors, by their *previous*
  positions. Set `+0x38` when an actor is placed.
- At the start of the story Scorpion stands in the *player's* body, with the second palette of
  the player's file (`0x458D0`). An imported character needs both palettes.
- An actor above a hole has the ground `0x7D0000`. Take the enemy's when the player goes to him.
- The first inputs right after a stage opens don't start special moves. Test after 200 steps,
  and look for the action `603` (`60b` in the air, `504` for the air throw): an input that
  starts nothing is equal in every version.
- The old importer's pictures of Cyber Smoke have blank columns and rows that the game measures.
- Random tapes find what tests of single moves don't. Compare both versions every five steps
  and explain the first difference before anything else.
