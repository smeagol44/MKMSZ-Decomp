# Gemini I · Fighters and Training

Development branch based on `8efaa05` (#216 and #217). Resume from the
latest published commit on `gemini/fighter-training`. The native table
is the first checkpoint. Its entries are candidates pending gameplay tests.

The offline TCRF PlayStation article suggests combinations for Strong Monk,
Quan Chi and Sareena. On N64, `debug_select_character` writes a selection
at 800C1F64. [The test arena](../../../src/n64/resident/world/test_arena_create_opponent.c)
uses that selection to load a primary file, an optional extra and spawn an
**opponent**. The 25 rows at 8009AC0C independently identify the files and
kinds. The normal player constructor writes kind 4. [Sigma II](../sigma/sigma2.md)
found a shared player dispatcher, kind-specific combo tables and press
handlers only for kind 4. Test close-range inputs before claiming a chain.
Weapon files and Fujin lack common movement or attack slots. Reject partial
banks for unrestricted inputs. No campaign traversal claims.

Next checkpoints cover ownership and the same-package pair, controlled
Temple and item lifetimes, frontend and offline replay, then installed
compatibility and regression tests. Keep all clips and extracted files local.

The second checkpoint adds the two-sided dispatcher, scheduler, independent
opponent build and an isolated first room accessible via the private probe.
Run probe with the clean image, --training 4:1:0 --run 60:0,12:2000,2:10,80:0
to check a stationary Monk with original damage reactions. For two imported
fighters use 4:12:4 and both --character and --rival. Initial mixed and mirror
stress across 28 packages completed. Investigate Strong Monk's missing
animation and Staff Monk's weapon bank before finalizing the selection.
The menu, replay and installed acceptance are still outstanding.

Third checkpoint adds the Play entry, Training pause controls and replay
simulation 3. The P1 direction and press rings start at 1 (zero is the
write cursor). For the Jax mirror use the probe arguments above with
--run 40:0,8:8000,3:0,2:8000,1:0,2:2000,1:0,2:10,60:0 --state 65,67,78.
Both own shots at 65, both stagger at 67, neither owns a shot at 78.
--drop 60:5,108:13 with --run 66:0,10:2,36:0,10:2,48:0 takes Shield and
Earth Square through one reusable pickup manager. Both native sweep
failures now pass. Next verify cold playback and installed controls, extend
ownership and audio tests and report the actual roster limits.

Fourth checkpoint adds the installed training and watch-training test
processes, the shell test doubles and a session-local extended sound bank.
The voice slots of one playable package cannot fit two full sound sets.
Keep the original IDs for the first package and append events for the
second. The real-time and offline readers use the same layout. The cold
test reproduced all 450 visible checks, detected an altered item in the
prefix, and rejected an altered enemy digest. Muted playback needs no
sound sink. Remaining work includes independent control inputs, broader
combat tests, platform checks, documentation and packages.

Fifth checkpoint adds opponent-local command history and a second logical
input stream for the private probe. In a Jax mirror with two direction
sequences the fighters spent their own energy, emitted sound events 159
and 590 and launched both projectiles at once. Both lost 16 HP. Seven
native fighters also get a Training-only Run + High Punch entry to their
resident attacks. See native_technique. The frontend tour covers the new
pause view. Next verify combat, installed isolation, replay and packaging.

Sixth checkpoint covers the new private tests in tests/gemini.py and
installed_test, empty native strike records, Shinnok's extra process,
unsupported throw entries, independent normal records and replay checking
with a shipped executable. The extended 131-case stability run passed.
The integrated test also resets a held pair, observes a KO and fresh round,
switches 16 times with an item, then cold-reconstructs the inputs in memory.
Use --verify-clip FILE FOLDER on installed builds with a disposable copy
of the installed folder, without a renderer or live service. Remaining
work is final platform checks, packages and documentation.

Seventh checkpoint handles a player-only contact walk reached after
sustained pressure and keeps the knockback finisher private. Before the
latter fix, a native Sub-Zero combo against idle Jax left 112 health
instead of 115. All three opponents now leave 115 in the control.
The remaining tasks are final test results, architecture notes, review
handoff and media-free PR packages. The gameplay matrix is in
absolute-zero/tests/gemini.py. Use --sweep against the clean imports.
