# Atlas V · Installation and user experience

Branch `atlas/v-installation`, based on `3168ea8` (SOUL V and v0.7.1).
[PR 211](https://github.com/smeagol44/MKMSZ-Decomp/pull/211) for Mark. No release, tag or merge.

Implementation is complete. See [Atlas V](atlas5.md) for archive layout,
option and sound decisions, limitations and the full receipt. Read
[the private check instructions](../../../absolute-zero/README.md#installation-and-player-files)
before reproducing the migration. Use clean local images and temporary profiles.

- Checkpoint `6f3da12` contains the runtime and player editor. All four workflows
  passed. Linux and Deck AppImages passed the private cold-install script on Linux.
  The APWorld and generator checked 12 players with linked items and plando.
- Private legacy shell coverage now includes all 28 fighters plus the existing
  example and a second startup with the old donor unavailable. Documentation,
  guidance, roadmap and tracker behavior evidence are in place.
- Closing work: compare the full campaign and Temple measurement receipts from
  `6f3da12`, verify the final build jobs and hand Mark the unmerged PR. Physical
  devices and a hosted player group remain owner checks.

Resume from this branch with `AGENTS.md`, `absolute-zero/README.md`, Nexus I and SOUL V. Use a disposable SDL profile for migration tests. Never commit ROMs, generated resources, player files or captures.
