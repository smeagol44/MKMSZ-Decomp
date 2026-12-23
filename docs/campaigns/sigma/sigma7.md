# Operation Sigma VII · No Function Left Behind

*23 December 2026. Baseline e76312e8, after Sigma VI, Prometheus I and Aurora V.*

Every matching function now has a semantic review. The last 102 were all
resident: the front end, the save system, the second controller, the story
books, the developer menus and small helpers. No matched byte changed.

| Measure | Before | After |
|---|---:|---:|
| Unclassified matching functions | 102 (50,880 bytes) | **0** |
| Established | 1,913 (615,856 bytes) | 2,018 (669,692 bytes) |
| Partial | 262 (90,400 bytes) | 259 (87,444 bytes) |
| Descriptive names | 1,467 | 1,590 |
| Reviewed types, fields, signatures | 96, 455, 288 | 103, 480, 305 |

Review coverage is not full understanding. The 259 partial rows still name an
open question each. Four of the 102 are among them. Three more are empty
functions whose intended service is unknown, and they keep their numeric names.

## Method

The front end was played, not only read. The new
[front-end lab](../../../tools/traces/inventory/frontend_lab.py) runs one
original process at a time with a pad tape and records the text, pictures and
boxes of every frame. It models a sixteen-note accessory. The stock text on
each screen then says what the screen is for, which settles names that the
earlier campaigns had to leave as guesses.

| Probe | What it runs |
|---|---|
| `frontend_menus` | Boot screens, title, five option pages, all 12 passwords, the continue panel, saving, loading, erasing, six accessory messages and the note manager |
| `input_callbacks` | The 64 callback records of both pads, the button maps, a recorded tape and its playback |
| `story_panels` | Six story books with their 11 moving pages, and the credits |
| `resident_helpers` | List sorting, sounds, the screen flash, trigger boxes, distance removal, effect children, audio requests and the developer menus |

## What was found

### Front end

Boot shows one legal page and two logos. Holding START there opens a manager
for all notes on the Controller Pak. The title takes its settings and button
map from the newest save. After 900 idle frames it plays a recorded demo of
Wind or Bridge in turn.

There are 12 passwords. Eight start a stage, and four of those are refused below
the medium difficulty. The other four set 1,000 starting lives, show the
credits, set a damage switch or fill the starting inventory with one item.
[8007AA44](../../../src/n64/resident/save/save_show_password.c) had been described as the
label of the next stage. It shows that stage's password.

When the count on the continue panel runs out, the marked answer counts, and
it starts on YES. The earlier row said that a timeout returns to the title,
which was wrong. Two refusal texts appear when a run ends in Prison below medium
difficulty, or at the last Fortress retry point with less than 5,100 experience.

`title_menu_run` and `title_menu_choose_start` are the save menu **between
stages**, not the title menu. The migration rules allow one rename for each
function, so the names stay and the records say what they are. [Sigma VIII](sigma8.md)
has since renamed them to `stage_save_menu_run` and `stage_save_menu_ask`.

### Save image

The [save record](../../../src/n64/include/save_buffer.h) is now named except for
its unused tail. The image holds 14 saves, a running sequence number, a
checksum and one label counter for each stage. One word was a surprise:

* The scripted uppercut sets 8009A8CC when it ends the Temple boss.
* The save keeps it.
* Prison then loads fighter file 0x95, which the developer menu calls UNDEAD
  SCORP, and shows story book 9 instead of 8.

So how the player finishes the first boss changes a later opponent. This chain
was read in [uppercut.c](../../../src/n64/resident/combat/uppercut.c),
[stage_start.c](../../../src/n64/resident/world/stage_start.c) and
[prison_passage.c](../../../src/n64/overlays/prison/prison_passage.c). It was not played.

### Second controller

The callback table at 8009A9D4 has a complete set for a second pad. Its presses
also change the view scale 8009A94C and two other cells for which no reader was
found. Stock start-up asks for one port, so no original input is known to reach
them. They look like development controls, but nothing in the image says so.

### Story books and credits

A page with a negative time runs one of 11 picture routines. Nine were
unclassified. The probe records where each picture starts and stops. Button A
goes on and B goes back. The credits read the pad and ignore it.

### Developer menus

A stage menu and a fighter menu are complete in the image. The stage menu has
no recognized reference. The fighter table gives stock labels for 25 enemy
kinds and their files, published in
[test-characters.tsv](sigma7/test-characters.tsv). It agrees with the names in
the Randomizer Wiki.

### Behavior worth knowing in a port

* The screen flash 80062E08 fades for five frames, then its level wraps and
  the last two frames are bright.
* Distance removal gives action 0x502 a limit of 128,000 pixels. The 32-bit
  distance never gets there.
* `random_uniform(n)` returns 1 to n. The enemy voice draws from sounds 45 to 47.
* The controller page lets one action sit on two buttons while another has none.

## Corrected and upgraded rows

Seven partial rows are now established: the retrace input routine, the continue
panel, the password page, the raw pad word and three empty input callbacks. Seven
established rows have clearer or corrected contracts. Most partial rows left in
the resident engine have no known caller, so running them again would not
settle their purpose.

## Limits

* Drawing, sound, fades, file transfers and the accessory are replaced or
  modeled. The probes show what the code asks for, not what a console displays.
* The effect children, removal helpers and spawner ran on synthetic records.
  Eleven of the 102 have no recognized reference in the ROM image.
* The Fire God room, the ending and the demos were not played as a whole.
* The recording mode of the input routine works in the lab. Nothing in stock
  is known to start it.

## Verification

* The assembly, mixed and external SDK images equal the original ROM. All
  2,277 earlier matches are unchanged apart from 123 pinned renames.
* The Sigma V and VI reference tables carry the new names. The Temple function,
  campaign reference and campaign service tables were rebuilt by their probes.
  In `campaign-functions.tsv` only the names were replaced. Its 20 minute replay
  was not repeated.
* The native host build and its 12 tests pass.

## Next

1. Play the ending of Temple with and without the scripted uppercut and carry
   the save word into Prison.
2. Use the save fields and the between-stage flow for the native save screens.
3. The remaining partial rows with a live caller are mostly effects and
   reactions. They need a stage scenario, not another reading.
4. The seven overlay candidates belong to the matching campaign.

## Reproduce

```sh
python3 tools/run_trace.py frontend_menus "$ROM"           # about 12 seconds
python3 tools/run_trace.py input_callbacks "$ROM"
python3 tools/run_trace.py story_panels "$ROM"             # about 8 seconds on four cores
python3 tools/run_trace.py resident_helpers "$ROM" --check
python3 tools/semantics.py
```
