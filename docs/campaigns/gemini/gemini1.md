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
