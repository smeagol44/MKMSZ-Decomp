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
- Recomputed both three-way tracker receipts on `6f3da12`. Only their
  revision changed. Both installed AppImages preserved the existing save
  through the full tour. No production changes since that code head.
- Hand off the single PR for Mark's independent review. To resume, check
  its head jobs, any new review comments and the device checklist in the
  report. Real hardware, speaker checks and hosted player groups remain
  owner tests. Do not tag, release or merge.

Resume from this branch with `AGENTS.md`, `absolute-zero/README.md`, Nexus I and SOUL V. Use a disposable SDL profile for migration tests. Never commit ROMs, generated resources, player files or captures.
