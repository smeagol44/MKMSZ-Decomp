# Archipelago

[Archipelago](https://archipelago.gg) shuffles the items of several games into each other, and everybody plays the own
game to find what the others need. Absolute Zero takes part as **Mortal Kombat Mythologies - Sub-Zero**. The client is
built in: whoever plays needs no emulator, no other program and no Python.

[Player files](#player-files) · [Install](#install) · [Generate](#generate) · [Host](#host) · [Connect](#connect) · [Play](#play) · [Options](#options) ·
[When something goes wrong](#when-something-goes-wrong) · [Try it with several players](campaigns/nexus/nexus1-playtest.md)

## Player files

Choose **Extras → Archipelago** to create a player file inside Absolute Zero.
You need only the game. Python and Archipelago are needed on the generator
side. **Play → Archipelago** still handles the actual connection.

1. Enter a name of up to 16 characters. Use the name as generated when connecting.
2. Select **Apply preset** to start over with defaults, **First time**,
   **Locked stages** or **The long way**. These are the APWorld presets.
   The editable examples below have their own names and additional choices.
   You can also choose **Import YAML** or drop a file on this page.
3. Edit **Game settings**, **Traps and DeathLink** and **Shared options**.
   Move left or right on a choice or number. Select a row to type or paste.
   For example, set item hints to `[Fortress Access]`, starting inventory to
   `{Potion: 2}` or difficulty to `{easy: 3, medium: 1}`.
4. **Export YAML** validates the draft and saves a new, numbered file.
   Use **Open player folder** and send just that file to the host. The folder
   is `Archipelago` under the [application data folder](../absolute-zero/RUN.md).
   Reimport it to resume editing. Export before leaving the application.

An invalid import leaves your current draft intact. Comments and formatting
are discarded. Choose a single UTF-8 player document up to 64 KiB, with
ordinary mappings, sequences and scalars. The editor accepts the Launcher's
generated templates including player-number variables. Use explicit item
and location names or lists for planned placements in your own world.
Tell the host to enable item plando. The generator checks availability,
shared item pools, conflicts with other players and whether the seed can be
completed. See [format limits and verification](campaigns/atlas/atlas5.md).

## Install

| Who | Needs |
|---|---|
| Everybody who plays this game | [Absolute Zero](../absolute-zero/RUN.md) with an own image of the game (Nintendo 64, USA Rev. 0) |
| Whoever generates the multiworld | [Archipelago](https://github.com/ArchipelagoMW/Archipelago/releases) 0.6.7 or later, and `mkmsz.apworld` |
| Players of other games | What those games need. Nothing of this one |

Double-click `mkmsz.apworld`, or choose **Install APWorld** in the Archipelago Launcher, and start the Launcher again.
The file is an artifact of the [*Archipelago* checks](../.github/workflows/archipelago.yml) and is made from this
repository with one command, which needs nothing but Python:

```sh
python3 absolute-zero/archipelago/pack.py mkmsz.apworld
```

## Generate

1. Collect one [player file](#player-files) per slot. The Archipelago Launcher
   also offers **Options Creator** and **Generate Template Options**.
   These [three examples](../absolute-zero/archipelago/examples) can be imported directly.

   | File | For whom |
   |---|---|
   | [first-time.yaml](../absolute-zero/archipelago/examples/first-time.yaml) | All stages open, weaker opponents, many lives |
   | [locked-stages.yaml](../absolute-zero/archipelago/examples/locked-stages.yaml) | Stages and single powers have to be found |
   | [long-way.yaml](../absolute-zero/archipelago/examples/long-way.yaml) | All stages to clear, one open at the start, traps |

2. The files of all players go into the folder `Players` of one Archipelago installation. That one needs the `.apworld`
   files of all games that don't come with Archipelago.
3. **Generate** in the Launcher writes `output/AP_….zip`. There is no patch file for this game.

## Host

**On the website.** Open [archipelago.gg/uploads](https://archipelago.gg/uploads), upload the zip and create a room. The
room's page shows the address, such as `archipelago.gg:38281`. The website can't *generate* games that don't come with
Archipelago, but it hosts them.

**On an own computer.** **Host** in the Launcher and the zip, or without a window:

```sh
python MultiServer.py output/AP_….zip            # from Archipelago's source
python MultiServer.py --password secret output/AP_….zip
```

On the same computer the address is `localhost:38281`. In the same network it is that computer's, such as
`192.168.1.20:38281`. Over the internet the port has to be forwarded.

## Connect

**Play**, **Archipelago**, **New connection**:

| Row | What to enter |
|---|---|
| **Server** | The address of the room. Without a port it is 38281. Paste with Ctrl+V |
| **Slot name** | The name from the YAML file. Capital letters count |
| **Password** | Of the room, if it has one. Not that of an account |

Before a password or anything else of yours goes out, the connection is set up, and the menu says *encrypted* or *not encrypted*. A server far away gets
nothing without encryption unless you agree: if it offers none, which is common for a room that somebody hosts at home, the menu asks
first. A room on your own computer or in your home network may go without. `wss://` before the address allows only encryption, `ws://` none.

Enter on a row begins to type and Enter again goes to the next row. On a Steam Deck the on-screen keyboard is Steam + X.

From then on the multiworld is a *session* with its own save. **Continue** opens the one that was played last,
**Sessions** lists all of them and can delete one. If the room comes back with another port, change **Server address** under
**Multiworld** on the stage map. On another computer, connect again: what you had found and got comes from the server.

## Play

The stage map is that of the Randomizer. *Locked* is a stage whose access item hasn't come yet. A line under the map says what the
goal is. Find items with Interact, clear stages, and win the final battle.

- **Another player's item** looks like a ring of six colored balls. Bright and glowing: somebody needs it. Pale: somebody can use it. Your
  own look like themselves, traps like an extra life, and an access item like a doorway.
- **Messages** at the bottom of the picture name what you found and for whom, what came and from whom, and what others write. They can be
  switched off in **Settings**.
- **Full pockets.** The four boxes hold a limited number of items. What doesn't fit waits and comes in as soon as something is used. Keys, powers, lives and
  stage access need no room.
- **Offline.** *Offline* under the minimap means that the server can't be reached. Play on. What you find is written down
  and sent when the connection is back, which it tries by itself. What comes from others has to wait.
- **After the last life** you are back at the map with new lives, and keep everything.

**Multiworld**, on the stage map:

| Row | |
|---|---|
| **Hints** | Where your missing items are, and what others look for here. **Ask for a hint** spends hint points on an item of your choice. A hint can be marked as needed, not urgent or better not |
| **Messages** | What the server said. **Say** writes to everybody, and takes the server's commands, such as `!missing` or `!help` |
| **DeathLink** | If you lose a life, so does everybody else who has it on, and the other way round. The YAML file decides how it begins |
| **Server address** | A room that moved |
| **Release**, **Collect** | Sends all that is left in your world to its owners, or fetches all that is left of yours, if the room's rules allow it. Asked twice |

Two or more people can play **the same slot** together, each at an own computer. What one finds counts for all.

[Characters](../absolute-zero/RUN.md#other-fighters) from S.O.U.L. can play, and Scorpion's stand-in, colors and other controls work as
in the Randomizer. They belong to **Archipelago** alone and change nothing for others.

## Options

In the YAML file. A session keeps those it was generated with.

| Option | Values, default in bold | |
|---|---|---|
| `goal` | **`fortress`**, `all_stages` | Win the final battle, or also clear the seven other stages yourself, in any order. That somebody else collects a stage's reward doesn't clear it |
| `required_powers` | 0–9, **7** | Powers that open the way to the final battle |
| `stage_access` | **`open`**, `items` | All stages are open, or each has an item that opens it |
| `starting_stages` | 1–7, **2** | How many are open at the start, with `items`. Never Fortress |
| `powers` | **`progressive`**, `individual`, `experience` | The next power each time, single ones by name, or as in the original from experience |
| `shuffled_power_order` | **`false`** | |
| `shuffled_enemies` | **`false`** | Other opponents in the stages |
| `difficulty` | `very_easy`, `easy`, **`medium`**, `hard`, `very_hard` | |
| `lives` | 1–10, **5** | For each continue |
| `continues` | 0–5, **3** | |
| `keep_health` | **`true`** | From stage to stage |
| `trap_chance` | 0–100, **0** | Percent of filler items that are traps |
| `trap_weights` | **10** each | Reversed controls for 20 seconds, half of the health, all of the ice |
| `death_link` | **`false`** | |
| `death_link_amnesty` | 1–20, **1** | Lives lost before others notice |

Archipelago's own options work too: `progression_balancing`, `accessibility`, `local_items`, `non_local_items`, `start_inventory`,
`start_inventory_from_pool`, `start_hints`, `exclude_locations`, `priority_locations`, `item_links`, `plando_items`. Items have the groups
`Keys`, `Crystals`, `Powers`, `Stage Access`, `Consumables`, `Traps` and one for the keys of each stage.

## When something goes wrong

| What it says | What to do |
|---|---|
| *Nobody in this multiworld has the name …* | Slot names are case-sensitive. The room's page lists them |
| *… plays another game in this multiworld* | That slot is somebody else's |
| *The password is wrong* | The room's password, which its host gave it. Not that of an account |
| The server can't be reached | Rooms on the website sleep after two hours without activity. Open the room's page to wake it, and look at the port |
| *Another multiworld … is running at this address now* | Correct the address under **Server address**, or use **New connection**. The session stays as it is |
| *The server doesn't answer like one of Archipelago's* | Something else runs at that address, or the port is wrong |
| *This server offers no encrypted connection* | Whoever hosts it can say whether that is so. With **Go on without encryption** others on the way could read what is sent, the password too |
| *The session can't be saved* | Make space, or look at the folder's permissions. It tries again every two seconds and when you leave. You are told before anything is given up |
| *The certificate of … can't be trusted* | Check date and time of the computer. A room on your own computer needs no certificate |
| *This multiworld was made with a newer mkmsz.apworld* | Update Absolute Zero |
| *Damaged session* | The file is left as it is. Connect again under **New connection** to get back from the server what it knows |

Sessions are in `archipelago` in the [folder with saves and settings](../absolute-zero/RUN.md#save-and-continue), one folder each, as plain text.

### Limits

- **The room's password is in the session's file, readable**, so that **Continue** needs no typing. Give rooms a password that you use nowhere else.
- In your home network the client may speak without encryption and doesn't ask, only says so.
- If the server is set back to an older save, items that it handed out since then stay with you. They don't come twice.
- A server that starts the same seed over again, with nothing found, counts as the same multiworld: your session goes on, and
  sends again what it had found.
- Names and messages in other than Latin letters can't be shown.
- The tracker inside Archipelago's Text Client shows items and hints. There is no map for PopTracker.
