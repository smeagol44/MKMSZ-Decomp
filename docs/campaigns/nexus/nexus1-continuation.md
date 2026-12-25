# Nexus I continuation

Working notes for whoever picks the campaign up. Branch `claude/project-thread-0pd5ar`. Goal: Mortal Kombat Mythologies: Sub-Zero as a
complete [Archipelago](https://github.com/ArchipelagoMW/Archipelago) game, with the client inside Absolute Zero.

## State

| Part | Where | State |
|---|---|---|
| World for the generator | `absolute-zero/archipelago/world/mkmsz` | done, tested against 0.6.8 |
| Packing | `absolute-zero/archipelago/pack.py` | done |
| Websocket and TLS | `byward/net` | next |
| Protocol, sessions, menus | `absolute-zero/archipelago` | planned |

## Decisions

- The game's name in the network is `Mortal Kombat Mythologies - Sub-Zero`. A colon would break unquoted YAML.
- Location id = place in `randomizer/world.c` + 1. Item id = reward + 1, then 41 single powers, 51 stage access, 71 traps. Clears are always
  locations, so that a session can be rebuilt from the server.
- The seed's options travel as slot data. There is no patch file.

## Commands

```sh
python3 absolute-zero/archipelago/tests/check_catalog.py                     # the world's tables against the application's
python3 absolute-zero/archipelago/tests/check_world.py ARCHIPELAGO --seeds 200 # in an environment with Archipelago's requirements
python3 absolute-zero/archipelago/pack.py mkmsz.apworld
```
