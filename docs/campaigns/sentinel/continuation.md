# Sentinel I · Diagnostics and reliability

Working branch `sentinel/diagnostics` from merged `3ac6807` (v0.7.2).
Read AGENTS.md, docs/architecture.md, SOUL V and Atlas V. Keep private cartridges, local banks, user profiles, captures and failure artifacts outside Git. One PR for Mark. No release or merge.

- PR #212. Private reproducer: build probe and soul, use soul extract on a private Rev. 2 donor into a temporary roster. Run python3 absolute-zero/tests/disarm.py BUILD/probe MKMSZ.z64 ROSTER.
- Baseline v0.7.2 fails 12 of 22 cases at 8001BDA0 from 80030E44. Jax 1 and 3 in both modes at Temple checkpoint 2 (input only, one-based attempts 386 and 396). Also Jade, also Water. Verified 80055364 requests primary slot 30, absent (-1) on kinds 2 and 5, present on Prison kind 21. Keep the valid path.
- In SOUL only, at 80055364, use original monk_drop_weapon for these two banks with absent slot 30. Continue original launch. 22/22 now pass, including debris retirement, landing, and a separate corrupt descriptor negative control.
- All 28 combo runs and 29 stride/audio runs pass. Byward desktop now rotates 32 KiB logs, records controlled errors and lightweight fatal dumps separately and exports a single report through Options or --export-diagnostics. Linux child abort, restart, rotation, ownership, privacy and failed renderer startup tested.
- Corrected probe setup: story flag only requests story pages within Randomizer. New tale goes through randomizer_tell. Same 12 failures with v0.7.2 act.c, all 22 pass with fix. Session now publishes pre-step history, controller facts and controlled stops. Linked new private sentinel_test with v0.7.2 act.c and no intentional corruption: recorded a real Jax stop; tests/reproduce.py fed it through a matching probe and reproduced all 386 input/digest pairs and the exact address. Real Linux Vulkan app SIGABRT/restart worked. Next extend duration and integrated tests, finish checks, docs, tracker and packages.
