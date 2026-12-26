# Sentinel II · Instant replay

Base 5ed51fe, branch `sentinel/instant-replay`. Follow AGENTS.md and Atlas VII. Keep all game data and captures private. No merge or release.

- Recording and isolated watch_open / watch_reach are wired to real stages. Prefix advances WESS offline before device connection. Local tests/sentinel.c good + fresh review reproduced Jax at 60/144/240 Hz and rejected changed/missing characters and drift. tests/installation.py passed after removing local copies of both sources, including fresh viewer and unchanged files in four modes.
- Next add F6/right stick and pause action, async completion notices, Extras gallery and player control loop. Cover migrations, malformed files, deletion, performance and window tests. Finish docs, tracker, CI packages and review.
