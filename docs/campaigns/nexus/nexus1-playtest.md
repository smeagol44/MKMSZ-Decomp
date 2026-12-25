# Playing Archipelago with several players: a test

What the automatic checks can't tell: how it feels, on real devices, over a real network. One person can do part 1 alone with two
computers, or with one computer and Archipelago's Text Client. Words like **Generate** are explained in [the guide](../../archipelago.md).

## Before

1. Take the three packages and `mkmsz.apworld` from the same run of the checks.
2. Copy [locked-stages.yaml](../../../absolute-zero/archipelago/examples/locked-stages.yaml) twice, with the names `Anna` and `Ben`, and set
   `death_link: true` in both. For a third player take another game that comes with Archipelago. *APQuest* is the smallest and is played
   in the Launcher.
3. Generate with **Spoiler** on: the spoiler says where everything lies, so that a test can go straight to it.
4. Host the zip, with a password.

## Part 1: half an hour

| | Do | Should happen |
|---|---|---|
| 1 | Anna connects with a wrong slot name, then with a wrong password | Each time a sentence that says what is wrong, and that row is chosen |
| 2 | Anna and Ben connect | *Encrypted* or *not encrypted* is there while it connects. If the server is outside the home network and has no TLS, a question comes first. Then the stage map with two open stages. In **Multiworld** all players are listed |
| 3 | Anna takes something that belongs to Ben | Anna reads what it is and for whom. Ben, in a stage or on the map, reads what came and from whom, and has it |
| 4 | Ben gets an access item | The stage opens on his map at once |
| 5 | Ben gets a key while he stands at its door | It opens now, without entering the stage again |
| 6 | Anna loses a life | So does Ben, once. Anna doesn't lose a second one through it |
| 7 | Pull Anna's network cable, or switch off Wi-Fi. She takes two items | *Offline* under the minimap, and she can go on |
| 8 | Connect it again | *Online again* within a minute. Ben gets both, once |
| 9 | End Anna's program the hard way during a stage and start it again. **Continue** | All that she had is there. Items that came meanwhile, too |
| 10 | Stop the server and start it again with the same zip | Both come back by themselves. Nothing is missing or there twice |
| 11 | Fill Ben's boxes, then send him more: `/send Ben Herbs` in the server's window | What doesn't fit waits. It comes when he uses something |
| 12 | Ask for a hint in **Hints**. Write in **Messages** | The others see both |
| 13 | Anna connects from a second computer with the same slot | Both play the same world. What one takes is gone for the other |

## Part 2: a whole multiworld

Play it to the end, with at least one other game. Look for these:

- Is there a moment in which nobody has anything to do although the spoiler's *Playthrough* says otherwise?
- Does the final battle open with the right number of powers? Is *You have reached your goal* there afterwards, and does the server say it?
- Can one still play, and find items for others, after that?
- Are messages long enough on the screen, and readable on a Steam Deck?
- With an imported fighter: are all the powers that came really there?

## On each device

| Device | Look at |
|---|---|
| Steam Deck, Gaming Mode | Typing an address with Steam + X. Sleep and wake in a stage: *Offline*, then *Online again* |
| Windows | The firewall doesn't ask, since the program only calls out. A room on archipelago.gg, which needs a certificate |
| Linux | The same with the AppImage |

## When something is wrong

Keep the server's log, the spoiler, and the session's folder: `archipelago` in the
[folder with saves](../../../absolute-zero/RUN.md#save-and-continue). **Take the password out of `session.txt` before you send it.**
Say what the program showed and what the server knew: `!missing` in **Messages** lists what it thinks is still to be found.

An item that is missing or there twice is the worst fault. To see which side is wrong, connect Archipelago's Text Client to the same slot: it lists what the server sent.
