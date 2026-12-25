# Nexus I: Beyond realms

Mortal Kombat Mythologies: Sub-Zero is a game for [Archipelago](https://github.com/ArchipelagoMW/Archipelago) now: a world for the
generator, and a client inside Absolute Zero that speaks to the server itself. Branched from `5fbcea85` (Aurora VII).

[How to play it](../../archipelago.md) · [Testing it with several players](nexus1-playtest.md) · [Working notes](nexus1-continuation.md)

## What there is

| Part | Where |
|---|---|
| The world: items, locations, rules, options, web page | [archipelago/world/mkmsz](../../../absolute-zero/archipelago/world/mkmsz) |
| `mkmsz.apworld`, packed without an Archipelago installation | [pack.py](../../../absolute-zero/archipelago/pack.py) |
| Example YAML files | [examples](../../../absolute-zero/archipelago/examples) |
| Websocket and TLS, for any game | [byward/net](../../../byward/net), [wire.h](../../../byward/include/byward/wire.h) |
| Protocol, sessions, connection | [archipelago](../../../absolute-zero/archipelago): `client`, `seat`, `link`, `lobby` |
| Play and menus | the [Randomizer](../../../absolute-zero/randomizer), which learned to live with things that aren't its own |

## How it works

**The Randomizer is the game underneath.** Its 92 places, 21 keys and crystals, powers, consumables and rules of what can be reached are
the world's items, locations and access rules. [check_catalog.py](../../../absolute-zero/archipelago/tests/check_catalog.py)
compares the two tables, name by name and rule by rule, so that neither side can drift.

**The multiworld deals, the application plays.** The generator puts everything into its places. The application asks the
server what lies where, builds an ordinary plan from it, and marks what belongs to somebody else. There is no patch file: the options
travel as slot data, and the player's image is only read, as before.

**An item comes exactly once.** The server numbers what it sends. A session holds the number of items taken in, and writes it to
disk together with the inventory in one step ([seat.c](../../../absolute-zero/archipelago/seat.c)). After any interruption the client asks for the rest, never more. Places go the
other way: what was found is part of the session, and whatever the server doesn't confirm is sent again. Sending twice is harmless.

**A connection never gets less secure by itself.** Without a scheme a public address means TLS or nothing. Only the player can allow a
connection without it, after a question that says what it means, and nothing of his goes out before. A local server may go without, and the menu says which it is before the login.

**A session belongs to one multiworld.** It is known by the room's name, team, slot, the slot's seed and options, and what lies where. The same multiworld on another port goes on.
Another one, even under the same name, is refused before anything is exchanged, and begins as a session of its own.

**A stage counts as cleared when the player has cleared it.** The server's list of places says less, because `!collect` empties the others' places. The
stages and the victory over Shinnok are also kept in the server's data storage (`mkmsz_cleared_TEAM_SLOT`), so that a second computer knows them.

**Full pockets hold up nothing but themselves.** A consumable without room waits in the session. Keys, powers, lives and access pass by it.

**Only the lobby touches the network.** It runs once per picture and never waits. The socket has a thread of its own. The simulation doesn't know of either: an
item enters between two steps, at a moment when the player could have picked it up himself.

**The engine stays without a game.** `byward_net` opens a websocket to an address and hands over texts. It knows nothing of
Archipelago, and [boundaries.py](../../../tools/boundaries.py) checks it.

### Conventions of Archipelago

Item and location ids are fixed and small, names say what lies there in the original, and item and location groups, option groups, presets, a web
page and a setup guide exist. The protocol is that of 0.6.8: compressed frames, `wss` for a public address, `ws` and then `wss` for a local one, data packages kept by checksum, `items_handling` 7,
`DeathLink` as a tag, hints through the data storage with their status, `!release` and `!collect` by the room's permissions, the goal as a client status. Nothing was
submitted upstream and nobody there was contacted.

### New third-party code

Mbed TLS 3.6.8 (Apache 2.0 or GPL 2.0 or later, used under **Apache 2.0**), pinned by hash like the others and linked into the program. Its notice is in every
package. The certificates come from Windows or from the Linux distribution's list; none are shipped. Archipelago itself (MIT) is needed only to
generate, host and test, and isn't part of any package.

## Checks

| What | Result |
|---|---|
| World: unit tests and Archipelago's own generic tests | 34 and 485 subtests; `test/general` 372 passed and one failure that other worlds' missing modules cause |
| Solvability: random options, alone, with others of the same game and with six other games | 660 multiworlds filled, all beatable, every location reachable |
| Whole multiworlds: `Generate.py`, `MultiServer.py`, the client's own code for 1 to 3 players, APQuest and ChecksFinder beside it | 20 seeds with random options, in 8 situations each: undisturbed, connections cut and programs ended at any moment, server restarts, password and TLS, DeathLink, the same slot twice, release and collect, refusals. 12 more seeds in a ninth: killed in the middle, another multiworld with the same name at the same address, then its own at another one. At the end every world held exactly what the multiworld meant it to have |
| The real stages | 36 random multiworlds, every pickup of all eight stages taken in the running game, with items, traps and shared deaths coming in meanwhile. Afterwards inventory, keys, powers and lives as expected |
| Connections, against a small server of the test's own | Trusted TLS and local plain connections work. A wrong host name, a certificate that nobody knows and a public server without TLS get nothing: not even the request for a websocket reaches the last one |
| A disk that fails | A find and a gift that couldn't be written, an unfinished stage left, a restart, all items sent again twice: found once, received once, not cleared |
| The application in a window on a real server, beside APQuest | Refusal, connection, stage access, items both ways, the server gone and back, DeathLink, the goal, release and collect, a session made again from the server alone, an imported fighter |
| Nonsense from the server: cut, damaged and made-up messages, 200 random orders of delivery | Nothing breaks |
| Address and undefined behavior sanitizers | Clean in the tests, in a whole multiworld in all 8 situations, and in the eight stages with the interpreter. The lifted code of the original itself shifts negative numbers, as before |
| The offline Randomizer | Output of the private sweep equal to that of `main`, byte by byte, for nine seeds |
| Together with [SOUL IV](../soul/soul4.md), merged into this branch without a conflict | All 33 tests, the world against the generator (30 more multiworlds), two whole multiworlds in all nine situations, two more in the real stages, the offline Randomizer against the new `main` for nine seeds, the original game's digests |
| The original game | Digests `7dc16d36`, `b1087c80`, `6d82f43a`, `f33831c0`, 0 mismatches |

[CI](../../../.github/workflows/archipelago.yml) repeats the first three against the real Archipelago 0.6.8 whenever this code changes, and checks a public certificate on
Linux and Windows.

Four faults showed up only in the window or in the real stages and are fixed: the menu gave up before the first try to connect, pictures of other players' items were
slanted, a shared death didn't take a player who stood still, and a goal reached on another computer wasn't known. The first technical review found four more: a failed save was taken for written, a multiworld generated again under the same name
would have inherited a session, a failed TLS connection fell back to none, and stages that somebody else collected counted for the goal.

## Limits

- **Nobody has played a whole multiworld by hand yet**, and nobody has tried a Steam Deck, a gamepad or a real network. In the window test the final victory was set by the
  test. Its place in the ending is the Randomizer's and was not changed.
- **archipelago.gg was not reached** from the build machine. TLS was tested with a local server and with another public one.
- What a player meets is in [the guide](../../archipelago.md#limits): the room's password is readable in the session's file, a server set back to an older save can't take
  items back, names in other than Latin letters aren't shown.
- Logic asks for keys and access only, not for skill. *Medium* expects a player to clear any stage without powers, as the Randomizer does.
- The apworld is a custom one. For official support it still needs a maintainer who answers there, and its own review.

## Next

1. The [test with several players](nexus1-playtest.md) on real devices.
2. A tracker pack for PopTracker, from the same tables.
3. Traps and options that players ask for. A new one is a row in `data.py` and in `world.c`, and `check_catalog.py` says what is missing.
4. If the owner wants official support: a request to Archipelago with this folder.
