# Sentinel I · Diagnostics and reliability

Working branch `sentinel/diagnostics` from merged `3ac6807` (v0.7.2).
Read AGENTS.md, docs/architecture.md, SOUL V and Atlas V. Keep private cartridges, local banks, user profiles, captures and failure artifacts outside Git. One PR for Mark. No release or merge.

- Confirmed base and no conflicting open PRs. Intake and private build in progress. No root cause established yet.
- Start with absolute-zero/tests/roster_play.py and takes.c, all three Jax strings in Story and Randomizer. Track the first failing tick including weapon, reaction and owner state. Preserve strict failures.
- Next add bounded local diagnostics and safe export, fault history, crash reports, regression evidence, device builds and tracker updates. No player replay feature or multiplayer.
