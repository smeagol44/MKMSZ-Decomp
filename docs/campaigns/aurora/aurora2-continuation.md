# Aurora II · continuation

Review [#171](https://github.com/smeagol44/MKMSZ-Decomp/pull/171)
against merged `3c0c3a9`. Mark reviews independently. Leave merging
to the owner. [Report](aurora2.md) · [Calls](aurora2-calls.tsv) ·
[Build](../../../absolute-zero/README.md) · [Run](../../../absolute-zero/RUN.md).

* `24a3ca0` authenticates and decodes the fighter. `0fdc1a0` runs the
  recovered player. `a411d62` connects the application and live input.
* `ad6dbd5` adds Temple, projection and wall contact. `70a7f2b` adds
  drop-to-play and the mixed event route. Use the packages from
  [51009540978](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51009540978).
* `f388861` adds the separate private MIPS comparison. With your own
  clean image, run `--rom "$ROM" --verify` and `--rom "$ROM" --replay`.
  Expect 110 resident entries, 930 ticks, 289 decodes, 72 strike queries,
  10 side contacts and f33831c0. The reference matched 931 snapshots
  across 20 fields. Missing floor refresh diverges at tick 158.
* Preserve the media-free a7755c63 replay and keep all media and private
  captures out of Git and CI. All three N64 builds and reports preserved
  2,255 matches and 723,444 bytes. No matching inputs changed.
* Windows with local media and physical Linux and Deck checks remain.
  The next gameplay question is contact and ordering with a second actor.
  Floor refresh, scheduling, empty-target combat and silence are host
  assumptions. Keep separate from Delta IX and Prism III.
