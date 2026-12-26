# Atlas V · Installation and user experience

Branch `atlas/v-installation`, based on `3168ea8` (SOUL V and v0.7.1).
[PR 211](https://github.com/smeagol44/MKMSZ-Decomp/pull/211) for Mark. No release, tag or merge.

- Added a distinct Back action, including mouse rows and pause. USA Rev 0 uses 0x1fc for undoing password confirmation but shares 0x1fd for both exits and selections on other screens. This is a deliberate choice of the former convention.
- Quiet SOUL run and step callbacks preserve random draws and package files. Stock Temple run/walk probes had no repeating step requests. Frontend test passed.
- AZR1 installs, loads and migrates both resource sets. Options can reinstall and SOUL can pick the installed bank or another file. For private checks use --install / --install-trilogy and --rom <profile>/mythologies.azr --campaign --verify. First installed replay passed 37,376 ticks, 0 mismatches, digest 7dc16d36. Verify a true cold start without source access separately.
- Native player YAML codec uses a pinned MIT LibYAML parser. Player file tests and Archipelago 0.6.8 Generate.py passed with eight slots (defaults, three web presets, three examples, advanced). World checks passed with 100 fills.
- Extras → Archipelago now covers all 16 world options (including the pool), 11 inherited fields, player identity, presets and import/export. Four menu captures inspected. Extended generator case checks the local plando at Temple elevator. Native advanced checks reject unknown items, bad replacement types and unsupported plans.
- Pending private offline and edited fighter migration test, stock audio audit, broad regressions, tracker, documentation and evaluation packages.

Resume from this branch with `AGENTS.md`, `absolute-zero/README.md`, Nexus I and SOUL V. Use a disposable SDL profile for migration tests. Never commit ROMs, generated resources, player files or captures.
