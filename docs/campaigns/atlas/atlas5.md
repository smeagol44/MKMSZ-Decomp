# Atlas V · Installation and user experience

PR [#211](https://github.com/smeagol44/MKMSZ-Decomp/pull/211) on
`3168ea8` (SOUL V and v0.7.1). This is a proposed application update for
independent review. There is no release or change to either historical target.

[Run and upgrade](../../../absolute-zero/RUN.md) ·
[Build and test](../../../absolute-zero/README.md#installation-and-player-files) ·
[Player files](../../archipelago.md#player-files) · [Characters](../../soul.md)

## Installation

Start the application normally. Select a clean big-endian USA Rev. 0
Mythologies image once. Trilogy USA Rev. 2 is optional and accepts all three
cartridge byte orders. Use **Options → Install Trilogy** or import a character
directly from the donor. A successful first import also attempts to install the
voice and fighter bank. **From ROM** remains independent of the bank.
**From installed Trilogy** handles later imports. Options can regenerate
either set from an original. Keep the originals as private backups.

The application owns [the reader and installer](../../../absolute-zero/app/resources.c).
The original cartridge is opened read-only, authenticated in full and closed.
The writer prepares a sibling temporary file, closes it and verifies it through a
fresh read before renaming it over the active name. A short write or failed
check leaves the previous installation alone. Abandoned temporary names are
ignored. Keep enough free space for both the previous and next versions.

The usual SDL profile is `~/.local/share/AbsoluteZero/` on Linux and Deck,
or `%APPDATA%\AbsoluteZero\` on Windows. All extracted data stays private.

| File | v1 records | Local size in this run | Used by |
|---|---:|---:|---|
| `mythologies.azr` | 148 | 14,621,583 bytes | Menu art and sounds, Story, Randomizer, Archipelago, SOUL play, practice and replay |
| `trilogy.azr` | 8 | 8,477,836 bytes | Fighter extraction, updates, palettes, effects, sample data and donor voice routing |

### What the archive contains

The eight-byte identifier is `AZR1GAME` or `AZR1CAST`. Each record contains
three little-endian 32-bit words for ID, expanded length and stored length,
then its payload. A zero stored length selects the verbatim representation.
Otherwise the existing Byward deflate codec must produce the exact length.
The executable fixes the required records, order and address bounds. Reject
bad headers, lengths, overlapping game files, missing or trailing data and
a wrong SHA-256 of the expanded view. The expected hashes are in the
executable. The clean-image check remains separate and accepts only stock
data for new installs.

The game keeps three resident spans, two WESS spans and 143 files in ID
order, including all eight overlays. Omit cartridge headers, bootstrap,
RSP code and data, and trailing padding. Recreate the empty tail used by
Randomizer in memory. A zero-initialized 16 MiB address view keeps guest
offsets stable. Much of the original payload is necessary because the
engine still reads scene files and compressed textures, samples and
tables by offset, and the interpreter can fetch instructions. The donor
view has only the selected fighter and sound banks. It omits the Trilogy
game program and stages. Neither archive is a playable console image.

### Upgrade and recovery

- Prefer a verified installed set at launch. Try the remembered source on
  missing or invalid resources. A nearby `MKMSZ.z64` or the picker can recover
  the main game. Reinstall a missing optional bank in Options. Changing the
  original file while a good set exists has no effect until reinstall.
- Old paths remain recovery hints. Existing settings, saves, Archipelago
  sessions and locally edited packages stay in place. Normal SOUL revision
  and merge protections still govern character updates. The sound policy
  does not require reimport.
- If installation is unwritable, a verified original can still serve the
  current session. Keep the source available until the installation succeeds.
  A future archive version must keep a v1 reader or migrate before switching
  names. Unknown versions currently require recovery from a valid source.
- `--install FILE` and `--install-trilogy FILE` prepare the profile and exit.
  A direct `--rom FILE` bypasses the launcher and still needs the specified
  file. It can be a game archive. Remove old ROM arguments from desktop and
  Steam shortcuts for normal installed play. N64 builds, reference traces,
  standalone extraction and other research tools retain their raw inputs.

## Archipelago

**Extras → Archipelago** edits the draft. **Play → Archipelago** has the hint
and handles connections. The live client uses the host's generated rules.
Options include the 16 MKMSZ fields (including inventory from the pool),
11 shared fields, name and description. Trap weights have separate rows.
Choose Defaults or any of the three web presets. The examples in the
repository are separate player files with their own additional settings.

[The native editor](../../../absolute-zero/archipelago/player_yaml.cpp)
uses a vocabulary generated from the world data and the pinned MIT LibYAML
0.2.5 reader. The executable needs neither Python nor a generator. Import
builds a temporary draft. Unsupported keys and invalid values fail before
replacement. Export checks conflicts and writes a new numbered file under
`Archipelago/`. Export before quitting. No edits are applied to a running slot.

Single-game UTF-8 documents are bounded at 64 KiB with 4,095 bytes per
editable value, 8,192 nodes and nesting depth 12. Use flow lists and maps
for structured editing. Simple options also support weighted choices and
random ranges where applicable. Templates retain generator and world
version requirements. Comments and whitespace do not round-trip. Anchors,
tags, aliases, meta files, linked option scripts, cross-world plando and
multi-document YAML are outside this editor. Item plando supports explicit
local placements and needs host permission. Name collisions, cross-player
constraints, pool sufficiency and solvability still belong to generation.

### Generator evidence

[The generator test](../../../absolute-zero/archipelago/tests/player_files.py)
runs the same codec as the UI. With Archipelago 0.6.8 at `54803be` and
the repository APWorld, Generate.py completed seed argument 1701 with
12 players. They cover defaults, three presets, the three supplied examples,
four fresh Launcher templates and an advanced player. Checked the resulting
slot data, both members of the Frost item link and a forced local Potion at
Temple elevator. Invalid item names, list-valued link replacements, malformed
weights, unknown options and failed imports have negative controls.
The world suite also filled 100 multiworlds. Live device connections are a
separate [multiplayer check](../nexus/nexus1-playtest.md).

## Sound policy

The [recovered password screen](../../../src/n64/resident/ui/password_screen.c)
uses descriptor `0x1fc` when undoing confirmation and `0x1fd` for acceptance.
These resolve to WESS events 560 and 561 in the local game bank. Several
[pad menus](../../../src/n64/resident/ui/pad_menus.c) and the original pause
menu actually share the accept effect on exit. We deliberately use the
password undo convention consistently for Back, including explicit rows,
mouse, keyboard, gamepad and pause. Move retains the cursor effect. The
private check decodes the two actions and confirms different PCM.

Quiet movement is an intentional enhancement. The stock run request for
actor kind 10 uses descriptor `0x17d`. Only its play event 391 is suppressed
at the live mixer boundary. Original scheduling, randomness and reference
accounting continue. SOUL marks walking and running animation sounds and
step callbacks in compiled moves. It still selects the variant before
suppressing playback. An effect authored directly into one of these stride
positions is quiet as well. Dedicated attack, landing and environment paths
are unchanged.

## Private verification

| Check | Observation |
|---|---|
| Linux, SDL offscreen, Vulkan llvmpipe | 35 native tests passed. Inspected all four editor pages. The device used dummy audio for signal checks. |
| [Cold installation](../../../absolute-zero/tests/installation.py) | Wrong images rejected, single-byte game damage and truncated donor detected and repaired. Both disposable originals unlinked. New shell process used installed game and bank. Save fixtures, settings and edited Cyrax move survived. Checked 7,185 character files, comparing the other 27 packages against direct extraction. |
| [Live input](../../../absolute-zero/tests/installed.c) | 840 ticks each with movement, run and punch input. Story `68f9fc86`, Cyrax `52d2dcc1`, Randomizer and offline Archipelago `ef73ae1e`. Checked donor sample replacement and Toasty event routing. Offline seat uses supplied client rules, without a server. |
| Older numeric selection | Private shell test with the real donor found the full roster alongside the example. Cyber Smoke, seed and run survived relaunch with a missing donor path. |
| [Movement sound probes](../../../absolute-zero/tests/strides.py) | Stock and all 28 imported fighters had quiet walk and run probes with positive controls for punches and landings. |
| Replay | Solo `f33831c0`, duel `6d82f43a`, Temple `b1087c80`, campaign `7dc16d36`. Direct verification and offscreen presentation agreed. The 37,376-step campaign reached Prison with zero missing textures, mismatches or unproven calls. WESS verification ended with zero drops, delayed or pending requests. |
| Live Temple | At 60, 120, 144 and 240 Hz the recorded input reached exit step 4,381, digest `2c02fb00`. |
| Stock comparisons | 931 snapshots × 20 fields, four 20,000-tick stress runs and 8,214 strike trials passed, including divergence controls. |
| Strict lift comparison | Temple 261,259 and campaign 5,576,706 compared calls, zero mismatches. Assembly comparison 1,937,576 cases, zero mismatches. |

The [native jobs](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51893583255)
on code head `6f3da12` passed GCC, Clang, Windows ClangCL, Linux AppImage
and Steam Runtime checks. Both AppImages passed the private installation
script on Linux x86-64, including a GPU frame, solo, duel and campaign
verification from installed resources. Both reported PipeWire, PulseAudio
and ALSA. Windows CI exercised the media-free window and replays. The
[Archipelago jobs](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51893583245)
passed, including the native exports, APWorld tests, 100 fills and live local
server runs. Private images never went to CI. The headless shell driver
and the packaged GPU executable are distinct parts of the private test.

Both packages also ran the isolated save-file regression. The Linux
AppImage took a clean image and the Deck AppImage the installed archive.
Each preserved the existing save's identity, bytes and modification time
through the complete tour.

### Execution receipts

Reproduce the [paired measurements](../../../tracker/README.md#temple-execution)
from `6f3da12`. Both traces agree between normal execution, interpreter-only
control and checked native execution. The 37,376-step campaign also matches
the independent Sigma VI digest. The five-stage measurement counted
87,622,376 lifted C calls, 1,515,760 assembly calls and 5,677,099 bridge
calls. No interpreter instruction fetches remained in the measured native
route. Unvisited code can still use the interpreter. These totals measure
the reference policy and do not establish timing or coverage of a live run.

The original build inputs, matching code, symbol identities and coverage
denominator are unchanged. No fresh console rebuild is claimed.

## Device checks and handoff

Use the [evaluation packages from Native checks](https://github.com/smeagol44/MKMSZ-Decomp/pull/211/checks).
Use a backup of your user folder for an upgrade trial. For a clean install,
choose the two images, quit, move the originals outside the launch and
remembered paths, then launch normally. Try Story, a SOUL fighter, the
Randomizer and a generated slot. Check that Continue, imported edits, donor
voices and controls survive. In Extras import a player file, change its name,
export twice and check that the files are separate. Confirm Back with both
an explicit menu row and the cancel button, listen for quiet strides and
audible combat, and test both reinstall actions with the originals restored.

Check Windows graphics, path handling, Deck Gaming Mode and keyboard entry,
physical controllers, speakers and real display timing on the target devices.
A generated test seed and an offline client are separate from a hosted run
by several human players. Do not publish game resources, player files,
captures or donor packages.
