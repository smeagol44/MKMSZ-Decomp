# Task 8B · Large-function and gameplay recovery (in progress)

Baseline: merged PR #9 (4ef42ec). 887 of 891 C functions match (124,300 bytes). All three builds reproduce the original ROM.

## Target ownership

[ownership.tsv](ownership.tsv) lists every target this task claims. It holds 332 entries, each a root in the scoped census (`build/entries.tsv`):

* Every unmatched GCC root of at least 512 bytes in resident code below 8007C620 (the IDO audio library starts at 8007CBD0) and in the eight overlays. These come from `make census` (`build/entries.tsv`).
* The four remaining nonmatches: 8007C620, 8006A594, actor_list_insert (80024650) and wess_tick_service (80083D38).

That makes 328 large roots plus the four nonmatches. 8006A594 is also larger than 512 bytes. It is listed once, under W7. An earlier version listed it under W4 as well.

Each claimed root has one prologue. None contains another census root. Entries noted `jump table` (23) or `open edges` (3) are lower priority. They need rodata placement or extra boundary evidence first.

Functions smaller than 512 bytes are not claimed. They stay with the independent small and medium batches. Automated draft recovery, IDO promotion and general pipeline work are also out of scope. Workers W1–W6 split the gameplay targets by address range or overlay. W7 takes the four time-boxed nonmatches.

| Worker | Targets | Bytes |
|---|---|---:|
| W1 | global below 80020000 | 61,696 |
| W2 | global 80020000–8003FFFF | 76,708 |
| W3 | global 80040000–8005FFFF | 50,092 |
| W4 | global 80060000–8007C61F | 71,216 |
| W5 | earth, wind and water overlays | 77,652 |
| W6 | temple, fortress, prison, fire and bridge overlays | 75,668 |
| W7 | the four nonmatches | 1,452 |

Claimed targets that are still unmatched at the end of the task are released.

## Workbench

`tools/workbench.py draft SCOPE START END` writes an m2c draft that uses the project vocabulary, folds restarts and adds known labels. `check SCOPE START END FILE --diff` compiles one file with the project GCC flags, links it at the stock address and diffs the result against the ROM. It does not need a manifest row. Both commands write only under `build/workbench/`.
