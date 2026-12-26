# Sentinel II · Instant replay

Base 5ed51fe, branch `sentinel/instant-replay`. Follow AGENTS.md and Atlas VII. Keep all game data and captures private. No merge or release.

- Integrated #215. F6/right stick + pause, async writes, previews and Extras player implemented. Tested the actual Vulkan gallery, confirmation, timed playback pause, quit and completion. Extended mode checks include multiworld item, checks, clears and death, a real -1 continue screen, Temple exit, restart and negative file tests. ROM-free restart in tests/installation.py and Jax diagnostics passed locally. No merge/release.
- Remaining: finish integrated checks and record measurements, verify native CI artifacts (one earlier Ubuntu cache download got 403), update docs/tracker and mark ready for Mark. Respect split format/simulation versions and persistent save adapter. Independent of guest RAM and host pointers.
