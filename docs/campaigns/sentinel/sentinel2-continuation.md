# Sentinel II · Instant replay

Base 5ed51fe, branch `sentinel/instant-replay`. Follow AGENTS.md and Atlas VII. Keep all game data and captures private. No merge or release.

- Draft #215. Prior entry/tape, offline stage playback and 4-mode cold restoration are now joined by configurable F6 / right stick, old-binding migration, pause Save Replay, async writes and a local thumbnail sidecar. Shell, platform and frontend passed; live Jax button saved two overlapping files in ~2 ms apiece for snapshots. No gallery or interactive player yet.
- Next gallery, viewer controls, negative tests, performance, window verification, documentation, tracker and packages. Keep FORMAT and SIMULATION separate. No guest RAM layout, host stack or pointer identities in clips. Campaign save data is the existing persistent format.
