# Sentinel II · Instant replay

Base 5ed51fe, branch `sentinel/instant-replay`. Follow AGENTS.md and Atlas VII. Keep all game data and captures private. No merge or release.

- Draft #215. First code checkpoint builds the desktop, shell and Sentinel tests locally. Live plays now capture entry data, normalized pads, rolling state checks and inbound multiworld changes. Versioned file codec and async writer in app/clip.c. No UI yet, execution tests pending.
- Next implement isolated reconstruction with playback progress and offline mixer catch-up, then bind controls and pause, add Extras gallery, verify, measure, document and deliver CI test packages. See docs/soul-instances.md for why a session prefix is required with host stacks.
