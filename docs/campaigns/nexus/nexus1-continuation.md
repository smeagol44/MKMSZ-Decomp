# Nexus I continuation

Working notes for whoever picks the campaign up. [The report](nexus1.md) has results and limits. Draft pull request 208, branch
`claude/project-thread-0pd5ar`.

## Where things are

| File in `absolute-zero/archipelago` | |
|---|---|
| `world/mkmsz` | The Python world. `data.py` has the tables |
| `client.c` | The protocol, without a socket: texts in, texts out. Everything a server says is checked here |
| `seat.c` | One session: rules, inventory, what was exchanged. Reads and writes `session.txt` |
| `link.c` | A client on a socket: comes back by itself, keeps the names of other games |
| `lobby.c` | What the menus and a stage see: sessions on disk, receiving, sending, deaths, messages |
| `tests/bot.c` | The client's own code as a player without a picture. `multiworld.py` steers it |

In `randomizer`: `plan.c` deals a multiworld's plan, `run.c` has `Share` (what only a multiworld has), `drawn.c` the pictures, `hub.c` the
screens from `HUB_NET` on, `desk.c` (`desk_poll`, `serve_net`) puts it together.

## Decisions

- The game's name in the network is `Mortal Kombat Mythologies - Sub-Zero`. A colon would break unquoted YAML.
- Location id = place in `randomizer/world.c` + 1. Item id = reward + 1, then 41 single powers, 51 stage access, 71 traps. **They never change**: running multiworlds depend on them.
- Clears are always locations, so that a session can be rebuilt from the server.
- `format` in the slot data is 1. A client refuses a higher one with a sentence. Raise it only when an old client would play wrongly.
- A session belongs to a multiworld, not to an address: its folder's name has a digest of the room's name, team, slot, options and what lies where (`name_folder` in `seat.c`). Whatever goes in there must never change during a multiworld.
- `Progress.cleared` decides about the goal, not the places of the clears. Bit 7 in the data storage is Shinnok.

## Learned on the way

- A player without health falls only where his process goes on after a move. One who stands there waits for input for ever: `fall` in `run.c` starts his process again with request 1.
- The game reads pictures in rows of whole words (width rounded up to 4).
- The menus are refreshed before a request of the same picture is served. A screen that waits for something has to know that nobody has started yet.
- The places of the clears are in another order than `world_stages`. `clear_place` and `world_stage` translate.
- 127.1 is the own computer but doesn't look like it to `wire_near`. `multiworld.py` takes it for a server far away. Windows doesn't know such an address, so the engine's own test uses `WireOptions.distant`.
- A test player for a multiworld has to send its places again after a server's restart, or the multiworld stands still and the client looks guilty.
- `Generate.py` and `MultiServer.py` ask questions on the console when something is missing. `SKIP_REQUIREMENTS_UPDATE=1` and a closed standard input prevent that.

## Commands

```sh
python3 absolute-zero/archipelago/tests/check_catalog.py                       # the world's tables against the application's
python3 absolute-zero/archipelago/pack.py mkmsz.apworld
# With the Python of an Archipelago checkout that has its requirements:
python absolute-zero/archipelago/tests/check_world.py ARCHIPELAGO --seeds 200  # also links the world into it
python absolute-zero/archipelago/tests/multiworld.py ARCHIPELAGO build/absolute-zero/linux-gcc/archipelago_bot --seeds 3
# Private, with your own image: every pickup of eight stages in random multiworlds
build/absolute-zero/linux-gcc/randomizer_sweep "$ROM" network 0 12
```
