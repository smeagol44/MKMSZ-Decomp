# Absolute Zero

## Play

You need your own clean image of Mortal Kombat Mythologies: Sub-Zero for
Nintendo 64, **USA Rev. 0**, as a big-endian `.z64` file of 16 MiB. The
program checks every byte before use and only ever reads the file. No ROM,
textures or other game media are included.

| System | Package | Start |
|---|---|---|
| Linux x86-64 | `Absolute-Zero-x86_64.AppImage` | Allow it to run (`chmod +x` or the file's properties), then open it |
| Steam Deck | `Absolute-Zero-SteamDeck-x86_64.AppImage` | The same in Desktop Mode, then add it to Steam as a non-Steam game. Leave Proton off |
| Windows x64 | `Absolute-Zero-Windows-x64.zip` | Extract the whole archive, then open `absolute-zero.exe` |
| Fallback for Linux and Deck | `absolute-zero-*.tar.gz` | Extract to a writable folder and run `absolute-zero` there. Keep the SDL library next to it |

A Vulkan driver is required on Linux. The Linux AppImage needs glibc 2.34 or
newer and the Steam Deck one 2.31, so try the latter on an older system.
Where FUSE is missing, start an AppImage with `--appimage-extract-and-run`.
The Windows program is not signed, so SmartScreen may ask first.

The first launch asks for the image. Drop it on the window or choose
**Browse**. With a gamepad, Browse opens a file list inside the program. An
image named `MKMSZ.z64` next to the program or AppImage is found without
asking. Wait for installation to finish. Once installed, you can move the
image and launch normally. Older installations upgrade automatically if
the remembered image is still available. Otherwise choose it once more.
If the program reports that it cannot save the installation, check free
space and write access to the folder below before moving your image.

| Main menu | What is in it |
|---|---|
| **Play** | [**Versus**](#local-versus), [**Training**](#training), **Story**, the original game, the **Randomizer**, and [**Archipelago**](#archipelago), the Randomizer together with others. Each has *Start* or *New run*, *Continue* when there is something to continue, *Character*, and *Settings* of its own |
| **Options** | What holds for the whole program: *Video*, *Audio*, *Controls*, *Gameplay* and installation |
| **Extras** | **Replays** for recent highlights, **S.O.U.L.** for characters and **Archipelago** for player YAML files |
| **Quit** | |

Use **Back** to return to the previous menu.

| Menus | Keyboard | Gamepad (Xbox labels) |
|---|---|---|
| Move, change a value | Arrows | D-pad or left stick |
| Choose | Enter or Space | A |
| Back | Escape | B |

You can also use the mouse for the shared menus. Each fighter uses their assigned controls on the selection screen.

| Campaign action | Keyboard | Gamepad (Xbox labels) |
|---|---|---|
| Walk, crouch, jump | Arrows | Left stick or D-pad |
| Directional jump | Up and a direction | Diagonal up |
| Run | Left Shift and direction | LB and direction |
| Turn around | C | LT / L2 |
| Guard | Space | RB |
| High / low punch | A / Z | X / A |
| High / low kick | S / X | Y / B |
| Interact / use selected item, confirm, next story page | D | RT / R2 |
| Inventory | I | Back / View |
| Pause | Escape | Start |
| Save Replay | F6 | Click the right stick |
| Quick Reset in Training | R | Click the left stick |
| Fullscreen | F11 | Pause, Options |
| Diagnostics | F1 | |
| Cycle frame rate limit, motion smoothing | F2, F3 | Pause, Options |

These are the defaults. **Options, Controls, Keys and buttons** gives every
action another key or button. One that is taken changes places with it.

Pause holds the game and its sound. The program starts Vulkan
first on Windows too. The reported D3D12 crash in duel mode is still open,
and `--gpu d3d12` exists for deliberate comparison.

## Two-player practice

Open **Play → Training**. Pause with Start or Escape. Set **Enemy behavior**
to **Player 2** (one step left from Static). Choose Character and Enemy,
then use left or right on **P1 device** and **P2 device**. Both players
can select Keyboard. On Steam Deck assign the built-in pad and the external
pad separately. To swap two pads, temporarily set one seat to Keyboard.
Start or Escape resumes. A disconnected pad pauses play. Reconnect and
select it again before resuming.

Both pads start with the normal layout. Change either layout in
**Controls**. P1 keeps the usual keys. P2 uses F/H to move, T/G to jump
or crouch, right Shift to run, Y to turn, N to block, U/J for punches,
O/K for kicks, L to use, P for inventory, B to reset and F7 for replay.
Some keyboards cannot report many keys together. Avoid overlapping keys.
Either player can pause, reset the room or save a clip.

Try a Sub-Zero mirror. Walk through a crossover, turn manually and try
one block against a jump kick. With Jax installed, try back, forward, HP
at the same time from range. Watch both energy bars. To report a problem
save a replay and note the build, fighters, settings, device assignments
and expected outcome. Keep clips private and leave game files out.

## Local Versus

1. Open **Play → Versus**. Assign **P1 device** and **P2 device** as
   [above](#two-player-practice). Try two pads, a keyboard and pad in
   either order, or a shared keyboard. Check the assignments after reconnecting.
2. For a first match choose **The Monastery**, **Rounds**, **Hazards → Off**
   and **Items → Off**. Other settings start at two wins, 60 seconds per
   round, 166 HP, normal damage and normal energy. The game remembers
   rules. **Restore match defaults** enables normal speed hazards and authentic impacts.
3. Open **Choose fighters**. Each player browses with left/right or skips
   five with up/down. Confirm with low punch and unlock with low kick.
   On default pads use A/B. P1 uses arrows and Z/X, P2 uses F/H, T/G
   and J/K. Backing out while unlocked returns to the lobby. The second
   confirmation starts the countdown. Release held buttons and wait for
   **Fight**. Blue marks P1 and amber marks P2, even after crossing over.
   Turn manually with LT, C or Y.
4. Pause to check either move list, change players or rules, or save a
   replay. At the result try **Rematch**, then **Choose fighters** or
   **Arena and rules**. Fight the same matchup with players swapped.

| Try next | What to watch for |
|---|---|
| The Monastery with hazards on | Step under an end pillar. Retreat as it starts to move or stay in the center of its path for a lethal crush. Try both ends at once. |
| The Floating Gardens with three stocks | Jump diagonally from near the edge toward the high platform. Face the rim as you descend to grab it. Once hanging, hold Up to climb or press Down to drop. Try catching opposite ends together. |
| The Foundry with a timed match | Watch the three hammer heads. Knock a rival under one as it swings down. Try **Damage only** and then turn hazards off. |
| Items every 4 seconds | Stand near the drop and press Use (RT, D or L). If both press together the nearer eligible player wins. At identical distances the item stays put. |

**Hazards** controls frequency in the Monastery and Foundry. Choose
**Off** to remove the mechanisms. With **Hazard impact → Authentic** a
direct crush kills even at full health. A glancing hit or **Damage only**
costs 16 HP (8 with armor) and can finish a wounded fighter.

In the Gardens, **Falling** controls the outcome of a missed recovery.
Try turning toward a ledge during a jump. If you fall too far to catch
one, listen for the scream before **Ring out** costs a life or **40 HP**
deducts health. After a return, release and press the direction again.

**Scoring.** In Rounds a double KO or equal HP at timeout repeats the
round. In Stocks, each KO costs a life. At timeout lives take priority,
then remaining health when neither fighter fell on the last tick.
In Timed, the most KOs wins. A tied final score can end in a draw.
In Stocks and Timed, both players return to their starting positions
after a KO. A survivor keeps health, energy and items. Temporary effects
expire. The timer stops during breaks.

**Items.** Each fighter carries three items. Cycle with Inventory
(View, I or P). Press Use away from the drop to activate the selection.
Herbs restore a third of starting health. Energy fills the meter. Armor
halves incoming combat damage and Fury boosts outgoing damage by half,
each for six game seconds. A new drop replaces the previous loose one.
In two-player Training use **Spawn item** to place one of the same four
items between the fighters. No campaign inventory is involved.

**Limits.** Versus gives fighters common health settings and lets bosses
take damage. Move reach, animation, throws and air attacks still vary.
Staff Monk is an automatic training opponent only. Test custom fighters
with their current installed packages. The arenas use installed scenery
and new layouts. They share the practice room's sound environment.
Physical pad combinations, Steam Input and native Windows play still
need hardware testing.

## Training

Choose **Play → Training**. You start as Sub-Zero in Temple with a stationary
Monk, infinite health on both sides, infinite energy and normal speed.
Walk right to close the gap. The normal attack, block, throw, recovery,
inventory and power controls apply. The session starts with all powers.
Experience stays in this room. It never changes your campaign, Randomizer
or Archipelago progress.

Press **Escape** or **Start** and use left or right to change a setting.
Resume applies your selections. Both lists include installed fighters.
Choose the same one twice for a mirror match. Native guest fighters are
exclusive to Training. **Move list** appears on the pause menu when
the selected character has standing specials. It includes tested close
combos where available. The list follows the Character selection.

**Standing specials**

Stand still, hold **Run** and tap the indicated attack. For the last
two columns hold toward the opponent as well. Forward changes sides
when you cross over. HP and LP mean high and low punch. HK and LK mean
high and low kick. These are new Training bindings for enemy routines.
An empty cell means there is no extra binding on that button.

| Fighter | HP | LP | HK | LK | Forward + HP | Forward + LP |
|---|---|---|---|---|---|---|
| Quan Chi | Flying shot | Burst | Thrown shot | Alignment | Vanish | Pulse |
| Shinnok | Descending shot | Trailing shot | Volley | | | |
| Sareena | Projectile | Dash | Kick pair | Retreating strike | Punch pair | Strike |
| Kia | Looping blade | Returning attack | | | | |
| Jataaka | Strike | Thrown shot | Leap | Double strike | | |
| Undead Scorpion | Spear | Teleport dive | | | | |
| Strong Monk | Power grab | Leaping slam | | | | |
| Guard | High shot | Low shot | | | | |
| Water God | Ground wave | High wave | Ground strike | Rising strikes | | |
| Fire God | Short flame | Advance | Uppercut | Relocate | | |

**First drills**

1. Select **Quan Chi**, leave Monk on Static and set Enemy health to
   Normal. From the starting gap try Run + LP. Burst pulls Monk past
   you and takes 18 of his 83 health. Quick Reset, then try Run + HK
   for a thrown shot. It takes 20. Back up about one extra body width
   for Run + LK. Alignment lifts a target about 250 units ahead. It
   can miss at point blank. Try forward + Run + HP to change sides,
   then forward + Run + LP to pull a nearby opponent in.
2. Try **Shinnok** and **Sareena**. Tap HP as fast as possible from
   the starting gap, release, jump and attack again. Try their Run
   commands against Block and Attack, then choose a mirror opponent.
3. With **Undead Scorpion** use Run + HP for the spear, then try
   Run + LP for a diving crossover. A blocked spear releases without
   the pull. With **Strong Monk** walk up close for the power grab.
4. For close combos release Run. Try Strong Monk's HP, HP, LP, LK,
   HK, Quan Chi's HP, HP, back + HP or Sareena's HK, HP, HP.
   For an imported Jax try back, forward, HP at range.

The starting distance stays short. Jump over Monk and run to the
right to use the longer floor. The camera widens, then follows you
if you leave a static target far behind. Use Follow to bring him
back into range, or Quick Reset to return to the starting positions.

Some native guests have limited air attacks or no safe ground throw.
A close low punch stays a punch for those fighters. Shinnok ignores
ordinary damage even on Normal. Staff Monk is an opponent only.

- **Static** leaves hit reactions and recovery intact. **Jump**, **Block**,
  **Follow** and **Attack** repeat a simple behavior when the opponent is free.
- **Normal** allows knockouts. Both fighters return after a short delay.
  **Recharge** restores a point every three simulation ticks while alive.
  **Infinite** restores health after damage. A frozen enemy shattered
  into fragments still ends the attempt and starts a new one.
- **Simulation speed** changes the number of ticks played each second to
  15, 30 or 60. The number of ticks in an input window stays the same.
- In solo Training, **Spawn item** places the selected item nearby. Use the normal interaction
  button to collect it. Collect or clear the eight floor items before placing
  more. Keys go in the inventory. The room has no stage exits.
- **Quick Reset** clears loose items and starts a fresh fight with the
  current settings. **Reset Training** restores Sub-Zero, Monk and
  normal speed (1×). The other speeds are ½× and 2×.
  Changing a fighter starts a fresh fight. The pause screen shows the last
  combo's hit count and XP on Resume when available.

## Instant replay

Press **F6** or **click the right stick** in Story, Training, Versus, Randomizer or Archipelago. P2 can also use **F7** in local play.
**Replay saved** confirms the write. **Pause → Save Replay** does the same
thing. You get up to 450 simulation ticks. That's 15 seconds at normal
speed, 30 at half speed or 7.5 at double speed. Training clips include
changes to fighters, rules, items and resets, and play at the recorded rates. Pausing costs no time. You can save overlapping clips. A new game,
manual restart or new stage chosen from the map starts a new recording.

Choose **Extras → Replays**. Move left or right through the cards, newest
first. Press Enter or A to choose **Play** or **Delete**. Deletion needs
a second choice and starts on **Cancel**. Move down to reach **Open Replays
Folder** and **Back**. During playback use Space or Start to pause and
resume, Escape or B to leave. The player returns to the same card at the end.

Clips stay in the `replays` subfolder beside your settings. There is no
automatic deletion. A long play session can take time to reconstruct.
Escape or B also works during preparation. Playback is offline and keeps
saves separate.

If a previous binding already uses a new default, it keeps that control.
Assign another in **Options → Controls → Keys and buttons** or save from pause.

### Watching a friend's replay

1. Both players open **Extras → Replays → Open Replays Folder**.
2. Send only the `.azclip` privately. Copy it into the other player's
   replay folder under an unused name. Keep the extension. The
   `.azclip.preview` thumbnail is optional and can stay on the sender's machine.
3. Return to **Replays** and choose **Play**. Cards sort by recording time.
   Reopen the gallery if the new file hasn't appeared.

Use the same game build when possible. Different builds work if the
viewer supports the clip's format and simulation. This build reads format 1
with simulations 1 through 10. Versus uses simulation 10 and saves the
match rules, arena, fighters and both logical pads. Current Training uses
simulation 9 and includes changes made in the room. Device IDs stay on
your computer. Earlier Training clips retain their recorded behavior in
simulations 3, 4 and 5, including the first two-player builds. The earlier
Versus and Training readers (6 and 7) preserve the old charge timing and
projectile reactions. Versus clips from simulations 6 and 8 use the
earlier arenas. Independent Temple opponents still use simulation 3. Keep every
character used since the beginning of the recording installed, including
ones you switched away from before the visible part of a clip.

Each player needs their own game installation, any required Trilogy
resources and the same versions of any recorded fighters. A matching name
alone isn't enough. If clean Windows and Linux imports disagree, update
the viewer to this build. It recognizes both original SOUL V import
variants without reimporting.
For modified fighters, keep your edits safe and use the recorded version.
For a damaged file, ask for a fresh copy. If playback goes out of sync,
try the exact recording build and report the step where it stopped.

Choose someone you trust. A clip can include save progress, earlier inputs
from the session, a seed, item placements and multiworld progress. Avoid
sharing it during a race. Keep game resources, profiles and clips out of
public reports.

## Options

The main menu and the pause menu have the same options, except that only
the main menu can install game resources. Changes show at once and are saved.

| Page | What it has |
|---|---|
| Video | **Picture** chooses between two complete looks. *Original* is the console's 240 lines in 4:3 at 30 pictures per second with its own texture filter. *Enhanced*, the default, is wide, sharp and smooth. Below it are the parts: fullscreen, aspect ratio, place of the status display, resolution, scaling, textures, antialiasing, [game text](#game-text), frame rate, V-Sync and smooth motion |
| Audio | Volume, separate music and effects, stereo or mono, sound in the background |
| Controls | Keys and buttons, stick threshold, vibration |
| Gameplay | Pause in the background |
| Reinstall Mythologies | Choose the original game image again to rebuild the local resources |
| Install Trilogy / Reinstall Trilogy | Optionally install or refresh the fighter and audio banks from your own Trilogy image |
| Export diagnostics | Save a local [failure report](#report-a-problem) and open its folder |

**Back** uses the game's undo sound. Repeating running and footstep sounds are muted by design. Combat and landings keep their effects.

Difficulty belongs to each mode and is in its *Settings*. No option changes how the
game plays. A wide picture shows more of the
stage to both sides, but fighters act, appear and leave as they do on the
console. *Scaling* matters only for a resolution below that of the window.
Vibration needs a gamepad with motors and follows the places where the
original used the Rumble Pak.

### Game text

*Enhanced* draws the game's words in the full resolution of the window, in the
shapes, places and colors of the original. *Original* shows its bitmaps.
*Accessible* uses one very legible typeface with a dark border, also in the menus.

To use fonts of your own, put TrueType or OpenType files into a folder `fonts` in
the [folder with saves and settings](#save-and-continue) and start again. Each
name replaces one typeface, as `.ttf` or `.otf`:

| Name | Where it appears |
|---|---|
| `roman` | Titles, stage names, credits |
| `italic` | Rows of the menus, lives |
| `block` | Inventory and messages |
| `plain` | Prompts and captions in a stage, explanations |
| `story` | Pages between the stages, lines under the titles of menus |
| `clear` | Everything, with *Accessible* |

The menus take their emblem, medallion and sounds from your image. Before you
have chosen one they are plain and silent.

## Story

**Start** begins the original game. Left and right on that row choose the
difficulty. Once there is a save, the row is called **New game** and **Continue**
stands above it with the stage that it leads to.

- **Character**: Sub-Zero, or anybody who is [installed](#other-fighters).
- **Settings**: difficulty, save slot, colors, other controls, minimap and
  messages. They are the story's own, apart from those of the Randomizer.

As long as Sub-Zero plays and the settings are as they came, this is exactly the
original game. The two save slots are two stories side by side, each with its own
character and settings. Slot 1 has the save of earlier versions. Slot 2 has that of
the story which used to be in the Randomizer, with the fighter and the settings
that it had there.

### First playthrough

The story shows before each stage. Its pages turn by themselves. Use or an attack
turns them sooner, Turn goes back. The credits can't be skipped, as in the original.

1. Wait through the opening encounter (about eight seconds). Go right.
   Guard, turn to face anyone behind you and jump past the falling columns.
   Jump to the overhead bar, then leave it to the right and drop to the
   lower floor. This descent is intentional.
2. Go left through the lower gates. Fight to earn XP. Once you unlock
   Ice Blast, tap down, forward, low punch in sequence. Forward depends
   on facing. Watch the blue meter. Open inventory while standing still,
   move up or down, use D or RT for herbs. After unlocking
   a power, use Run to switch pages and left/right to browse powers.
   Close with Inventory.
3. Wait for the gate and Scorpion's entrance. Win the fight. After the
   finish window, go to the far left, face left and use Interact at the
   map. Watch the shaft open.
4. Return right to the rope (near X −3456). Climb up for about 23 seconds
   and jump right at the top. Use D or RT to confirm
   each prompt. Continue through Wind, Earth, Water, Fire, Prison, Bridge
   and Fortress to the ending and the credits. Death uses the current
   retry point. Returning to the title ends this session and leads back to
   the main menu.

### Save and continue

When asked to save, confirm Yes with D or RT. To skip, press Down then
confirm. Confirm the following panel too. **Continue** then starts at the
latest stage save. Retry points within a level last only for the session.
After the end of a game the main menu returns.

| System | Folder with saves and settings |
|---|---|
| Linux and Deck | `~/.local/share/AbsoluteZero/` |
| Windows | `%APPDATA%\AbsoluteZero\` |

Keep `mythologies.azr` and optional `trilogy.azr` in this folder and private.
If verification fails, the program tries the previous image if available.
Otherwise select the game image on startup or use **Options** for Trilogy.
Reinstalling these resources leaves saves, settings and character files alone.

`campaign.sav` holds up to 14 records in the game's own format, `settings.ini`
is plain text, and so is `story.txt` with the story's character and settings. The
second save slot has both files in `randomizer`. Keep a backup of the save before you
experiment. Practice starts share it if you choose Yes. If the file is
damaged, the menu says so and leaves it alone.

Development builds up to Aurora V kept both in a folder named `Aurora`
inside this one. The first launch copies the save out of it once and never
changes the originals. If that fails, the story doesn't start and tries again each
time, so that a new save can't hide the old ones. Check free space and
permissions of the folder. A build from before that change does not see newer
saves.

## Report a problem

After a game stops or the program crashes, reopen it and go to **Options →
Export diagnostics** from the main menu. The application saves a single
`diagnostics.txt` and tries to show its folder. Read it before sharing.
Include what you were doing and roughly when. Nothing uploads automatically.

| System | Default report folder |
|---|---|
| Linux and Steam Deck | `~/.local/share/AbsoluteZero/diagnostics/` |
| Windows | `%APPDATA%\AbsoluteZero\diagnostics\` |

On Linux, a custom `XDG_DATA_HOME` replaces `~/.local/share`. If the window
won't open, close any other copies and run the executable or AppImage with
`--export-diagnostics`. This also works without either original image.

The report includes the build, platform, graphics driver type, event times,
game mode, stage, fighter and opponent state, and recent **game actions**.
Earlier actions may be included as button runs. No text typed in menus,
passwords, account names, server details, screenshots, saved games or game
resources are collected. Only share the report. Keep your other files private.

The newest gameplay error and crash are kept separately across restarts.
Check their timestamps, since either can be older than your last session.
A forced shutdown, full disk or a crash before logging starts can leave no
report. Logs rotate automatically. Close the program before removing the
`diagnostics` folder to clear the history. This leaves saves and settings intact.

## Randomizer

**Play**, **Randomizer** is a second way to play. All eight stages
are open from the start, and keys, powers and items lie somewhere else in every
seed. The story and its saves are not touched.

- **New run**: a seed (type one, or keep the one that is offered) and the
  rules. Everything you need can always be reached.
- **Continue** opens the stage map. It shows what you have found, which keys belong where and how
  many places are in reach. A run is written to disk as you play. Leave a stage
  at any time; it starts again when you return, without what you took.
- **Character** and **Settings**: another fighter, the rules of new runs, colors,
  other controls, minimap and messages. They can change between stages, but a run
  keeps the rules that it began with.
- **Spoiler list**, on the stage map, writes down where everything is.

Stand at an item and use Interact to take it. In the inventory, Run switches
pages: four boxes, the keys of this stage and the powers.

### Other fighters

Scorpion, Kitana, Liu Kang, Sektor and 24 more come from your own image of **Mortal
Kombat Trilogy for Nintendo 64, USA Rev. 2** (12 MiB, `.z64`, `.v64` or `.n64`).
Choose **Options → Install Trilogy** once. Then use **Extras → S.O.U.L. →
Import character → From installed Trilogy**. You can also use **From ROM**
at any time or drop your own image on the import screen. The first import
prepares the bank too, if the folder is writable. All 28 fighters
have packages in `characters`. The installed bank also supplies "Toasty!"
and other voices for Temple's opening. Both can be switched off.

**Manage characters** lists everybody who is installed, with his moves. Choose one to **import him again** or to **delete** him.
Your saves stay, and the menu says so if one needs a character that is gone. **Update characters**
appears when some were imported by an older version. Use it once after SOUL III: it corrects the moves of all fighters, and
uses the installed Trilogy bank or your image. What you changed is never overwritten: a changed character gets the corrected files and keeps yours,
and his old folder moves to `characters-kept`. Those from SOUL I or II that you changed, and those that you made, are left alone. If you delete or replace one yourself, the folder moves there too.

**Add an
example** writes a character to change, without any other game. **Import character**,
**From package** takes a `.soul` file from somebody else. [How to make one](https://github.com/smeagol44/MKMSZ-Decomp/blob/main/docs/soul.md#make-a-character).

Everybody who is installed can play in every mode. Choose under **Character** in
**Story**, **Randomizer** and **Archipelago**. If the chosen one is missing or damaged, the menu
says so and keeps the choice until you import him or pick another.

**Scorpion in Temple** chooses a replacement for the opening and the
fight. In new games the replacement can use its own attacks, combos and
specials. The encounter still controls story progression. Earlier replays
keep their recorded behavior.

Packages made from the image hold pictures and sounds of that game. Keep them to
yourself.

Tap directions quickly, one after another. Forward is where he looks. The
powers page of the inventory shows the same list.

[Everybody's moves and commands](https://github.com/smeagol44/MKMSZ-Decomp/blob/main/docs/soul-characters.md#moves)
are on one page. A move opens with the experience, or the Randomizer's pickup, of the power
that it stands for. **Manage characters** shows them for each fighter too.

Files are in the folder below, under `randomizer`: `run.txt`, the run before it,
`extras.txt` with its character and settings, and the spoiler list. Characters lie beside it, in `characters`.

## Archipelago

In **Extras → Archipelago**, enter your slot name, choose a preset or
**Import YAML**, then edit the options. Use left and right to cycle choices
or select a field to type or paste a value. **Export YAML** checks the
configuration and writes a new numbered file. **Open player folder** takes
you to `Archipelago` inside the folder above. Send the exported YAML to
the host before generation. Export before quitting to keep your edits.
You need neither Python nor Archipelago to prepare the file.

**Play**, **Archipelago** joins a multiworld: several players, each with a game of
their own, whose items lie in each other's games. [Archipelago](https://archipelago.gg)
is a free project that connects more than a hundred games this way.

1. Somebody generates a multiworld with `mkmsz.apworld` and hosts it.
   [The guide](https://github.com/smeagol44/MKMSZ-Decomp/blob/main/docs/archipelago.md) says how.
2. Choose **New connection** and enter the server, your slot name and the password, if there is one.
3. Play as in the Randomizer. Messages say what you found for others and what
   they found for you. **Multiworld**, on the stage map, has hints, messages and DeathLink.

Nothing else has to be installed. Every multiworld is a session with its own
save, apart from story and Randomizer. **Continue** also works while the server is away:
what you find is sent later. Sessions are in the folder `archipelago`, beside the other
saves. The room's password is in there, readable.

The program connects to the server that you enter, and to nothing else. It says whether
the connection is encrypted, and asks before it goes without to a server outside your own network.

## Command line

Everything below works without the menus. Use your own path. On Windows
substitute `.\absolute-zero.exe`, on Linux the AppImage or `./absolute-zero`.
`--help` lists the options.

```sh
./absolute-zero --rom "/path/to/MKMSZ.z64"
./absolute-zero --rom "/path/to/MKMSZ.z64" --continue
```

A start with `--rom`, or with the path alone, enters the campaign at the
Temple entrance or the latest save. It neither reads nor changes the
saved options. Here R restarts from the launch point, Start toggles the
diagnostics and Escape quits, as before. Use `--no-overlay` for a clean view and
`--mute` for silent play. `--set KEY=VALUE` takes any line of `settings.ini`
for this one start, for example `--set aspect=0 --set volume=50`.

### Jump to a stage

For a shorter session add `--checkpoint N`. Use 0 for the opening, 1 for
the upper level, 2 for the lower level, 3 for Scorpion, 4 after the fight
or 5 for the shaft. Use e.g. `--stage wind --checkpoint 2` to begin
elsewhere. Maximum checkpoint numbers are temple 5, wind 9, earth 8,
water 6, fire 5, prison 10, bridge 10 and fortress 9. On Water 4 move
left to get going. Direct starts give fresh inventory and preset XP.
`--stage ending` shows the ending and the credits.
For fresh play choose `--difficulty N` (0 through 4, default 2).
Try 0 for easier fights.

### Earlier practice modes

Use `--temple` to select the original Aurora IV live regression, with
its earlier drawing and audio policies and a stop at Wind. This accepts
`--checkpoint 0` through `--checkpoint 5` and `--difficulty 0` through
`--difficulty 4`. For normal play omit `--temple`. An explicit
`--stage temple` uses the new campaign and can progress to Wind and save.

Add `--duel` for the Aurora III sparring opponent or `--solo` for the
Aurora II movement room. Back exits practice. These modes retain their
own limited behavior and do not run the stage or its audio.

Try a jump past the opponent, turn, and attack as you land. Compare a
guarded kick with an unguarded one. Try losing a round, then win one.
Between rounds the release counter should advance by two, the live count
stay at two and the palette reference count return to four.

In solo mode try walking both ways, turning, running left into the wall and jumping
against it. Watch the X position stop and the wall count increase. Crouch
and try each attack, then try an attack just after takeoff. The action,
stream cursor, strike count and image should change. Check that releasing
the controls, disconnecting the pad or switching focus clears held input.
Check for missing surfaces, incorrect facing, animation hangs and clipping.
On Deck check both modes, scaling, suspend and resume.

## Check the recovered engine

Use your own path and substitute `.\absolute-zero.exe` in PowerShell.

For a quick visual pass use the accelerated, silent tour. The full
campaign replay lasts about 21 minutes and closes at Prison entry.
It uses the reference recording's sound randomness policy. In live play
audio shares the original random stream, so enemy decisions will vary.
Reference runs never read or change your campaign save. The separate
Temple regression stops at Wind. On Linux or Deck check that the audio
driver list includes ALSA, PulseAudio or PipeWire. Test actual sound
during play as well.

```sh
./absolute-zero --check-audio
./absolute-zero --rom "/path/to/MKMSZ.z64" --tour --fps 0
./absolute-zero --rom "/path/to/MKMSZ.z64" --campaign --verify
./absolute-zero --rom "/path/to/MKMSZ.z64" --campaign --replay --fps 144
./absolute-zero --rom "/path/to/MKMSZ.z64" --temple --verify
./absolute-zero --rom "/path/to/MKMSZ.z64" --temple --replay --fps 120
./absolute-zero --rom "/path/to/MKMSZ.z64" --duel --verify
./absolute-zero --rom "/path/to/MKMSZ.z64" --duel --replay --fps 60
./absolute-zero --rom "/path/to/MKMSZ.z64" --duel --replay --fps 144 --no-overlay
./absolute-zero --rom "/path/to/MKMSZ.z64" --solo --verify
```

Verification runs headless. The Temple check also exercises keyboard
and pad mappings and renders audio offline. The Temple window replay feeds the
reference inputs to the engine for about 149 seconds. Practice replays
last 31 seconds. Let them close on their own. For
backwards compatibility `--verify` and `--replay` without a mode select
solo when a ROM is supplied. The simulation receipts should agree at
different presentation rates. GPU output and scene call counts can vary.

| Mode | Ticks | Digest | Expected outcome |
|---|---:|---|---|
| Campaign | 37,376 | `7dc16d36` | Prison entry, 1,589 XP, zero missing texture bindings |
| Temple | 4,461 | `b1087c80` | Exit at step 4,381, zero sprite decode misses |
| Duel | 930 | `6d82f43a` | Round 3, score 1–1, hits 5/12, guards 1/1, 446 decodes, 1,200 handoffs |
| Solo | 930 | `f33831c0` | 72 strike checks, 10 wall contacts, 289 decodes |

On failure, send the OS, GPU and driver, refresh rate and limiter, input
device, build name, command (omit private paths), observed action/tick and
final console lines. Do not attach game data or screenshots to a public
report. `--at STEP --capture FILE.png` saves the picture of one step and
quits. CSV logging is available only in the separate media-free mode.

## Night Signal · device test

The timing demo needs no image. Start it with `./absolute-zero --night-signal`.
`--replay` and `--log` without an image select it too.

| Action | Keyboard | SDL gamepad |
|---|---|---|
| Move | Arrows | Left stick or D-pad |
| White flash, toggle beacon color | Hold Space | Hold A / south |
| Warp | X | X / west |
| Diagnostics | F1 | Start |
| Cycle presentation cap | F2 | Right shoulder |
| Toggle interpolation | F3 | Left shoulder |
| Fullscreen | F11 | Use the system window controls |
| Quit | Escape | Back |

The demo neither reads nor changes the saved options.

From a terminal, run the following in a writable directory. Substitute
`.\absolute-zero.exe` on Windows. Keep the PNG capture separate from timing runs.

```sh
./absolute-zero --replay --fps 60 --log 60.csv
./absolute-zero --replay --fps 120 --log 120.csv
./absolute-zero --replay --fps 144 --log 144.csv
./absolute-zero --replay --fps 240 --log 240.csv
./absolute-zero --replay --no-overlay --latest --capture signal.png
```

Each replay lasts three seconds. Expect 90 ticks, zero late inputs and
digest `a7755c63`. Check the reported submit rate separately. A target cap
does not guarantee that many frames reach the display. Try `--compact`
(640 × 360), or `--fps 0` to remove the cap. The default is 1280 × 720
with a 120 FPS cap. For live input with logging use `./absolute-zero --log live.csv`.
`--menu-tour FOLDER` writes a picture of every menu screen, also without an image.
With `--rom FILE` they show its emblem and medallion. `--size 1024x768` and other
sizes work for every start in a window.

## Device record

Record OS, GPU, driver, display refresh and frame limiter, input device,
connection, selected cap, fullscreen state and command. Move and flash,
warp across the scene, unplug and reconnect the pad while holding a
direction, resize, minimize and restore. Movement should stop on removal,
a warp should snap, and a held flash should be immediate on the latched
tick. Change settings without arguments, exit normally and reopen to check
persistence. On Deck also check Steam Input in Gaming Mode and resume from
sleep. Repeat with the overlay hidden.

For physical latency, center the beacon. Record the physical switch
indicator and the center of the display in one high-speed camera view
(preferably 240 FPS or faster). Use an LED synchronized with contact
closure where available. Count camera frames from closure to the first
white flash, then multiply by 1000 divided by camera FPS. Report the
device, method, camera rate, sample count, median, range and p95 over
at least 20 spaced presses. Flag any mechanical proxy or rolling-shutter
uncertainty. Keep keyboard and pad results separate. No pass threshold
is set. A CSV submission time alone cannot measure this.

## Build identity

Run `absolute-zero --version` (Windows: `absolute-zero.exe --version`) to report the semantic version, build kind and full source revision. The menu and diagnostic overlay display the build version. [Official releases and checksums](https://github.com/smeagol44/MKMSZ-Decomp/releases/latest) are separate from development and dry-run artifacts.
