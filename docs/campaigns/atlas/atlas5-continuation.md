# Atlas V · Installation and user experience

Branch `atlas/v-installation`, based on `3168ea8` (SOUL V and v0.7.1).
[PR 211](https://github.com/smeagol44/MKMSZ-Decomp/pull/211) for Mark. No release, tag or merge.

- Added a distinct Back action, including mouse rows and pause. USA Rev 0 uses 0x1fc for undoing password confirmation but shares 0x1fd for both exits and selections on other screens. This is a deliberate choice of the former convention.
- Quiet SOUL run and step callbacks preserve random draws and package files. Stock Temple run/walk probes had no repeating step requests. Frontend test passed.
- Pending installation and recovery, offline gameplay checks, Extras YAML editor, real generation, full regressions, docs, tracker and builds.

Resume from this branch with `AGENTS.md`, `absolute-zero/README.md`, Nexus I and SOUL V. Use a disposable SDL profile for migration tests. Never commit ROMs, generated resources, player files or captures.
