# Five held IDO leaves in the WESS region

At [238d6bb](https://github.com/smeagol44/MKMSZ-Decomp/commit/238d6bb6d3c8eac31b831e065db728dc9f1d7324), the [Task 8A ledger](../experiments/task8a_review.tsv#L151-L158) records these five exact, weak global drafts with no recorded pointer or store site. [Discovery](../tools/census.py#L441-L449) starts after a return and delay slot and skips zero words. It supplies no caller.

**C** means corroborated by cross-game layout. Each entry and exclusive end has a counterpart in both comparisons below. In MKMSZ itself, independent callability and the exact extent both remain **unknown** in every case. Keep all five on hold.

| Global entry | Exclusive end | Bytes | MKT entry | Doom 64 entry | Proposed role and next Doom 64 entry |
|---|---|---:|---|---|---|
| 80083670 C | 80083694 C | 36 | 8008EE10 | 80034D90 | Four edit settings, then create edit space at 80034DB4 |
| 80083EA4 C | 80083EB0 C | 12 | 8008F644 | 800355C4 | Driver count returns one, then data open at 800355D0 |
| 80083EB0 C | 80083EC0 C | 16 | 8008F650 | 800355D0 | Return a static file record, then data read at 800355E0 |
| 80083EC0 C | 80083ED8 C | 24 | 8008F660 | 800355E0 | Four unused arguments and zero result, then data close at 800355F8 |
| 80083ED8 C | 80083EE0 C | 8 | 8008F678 | 800355F8 | Empty close, then sequence table at 80035600 |

## What lines up

* Compare the 32 [frontier rows](../config/frontier_task5.tsv#L1849-L1880) from 80083600 through 80083ED8 with the [Trilogy Rev 2 map](https://github.com/kingzmanh/mortal-kombat-trilogy-n64-pc-native/blob/c0e489348ec54937fe8edc06c984f2a14dd6d6f0/recomp/mkt.syms.toml#L3410-L3443) from 8008EDA0. Every start shifts by +0xB7A0 and every byte count agrees, with the same four-byte gap before 80083B70. Only one of 3,737 resident rows begins this run of relative starts and sizes. The next start still agrees, but its size is 48 versus 416 bytes. The [splitter](https://github.com/kingzmanh/mortal-kombat-trilogy-n64-pc-native/blob/c0e489348ec54937fe8edc06c984f2a14dd6d6f0/tools/splitter.py#L46-L89) also uses returns, so these labels are generated proposals.
* Add 0x4E8E0 to the annotated starts in Doom 64's [wessedit.c](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessedit.c#L20-L59) and [wessarc.c](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.c#L45-L249). The [matched 80083600](../src/audio_80083600.c) tests two fields, passes the second to the [empty 80083C18](../src/audio_stubs.c), then clears both. This fits the conditional release in Doom 64. The [matched reader](../src/audio_80083E90.c) loads +4, consistent with the [file cursor](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.h#L406-L416). Its [empty successor](../src/audio_word_80083E9C.c) ends at 80083EA4 in the [manifest](../config/functions.tsv#L485-L487). This constrains the left edge only. Beyond the holds, the [512-entry queue](../src/audio_queue.c) at 800845D0 agrees with [80035CF0](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/funqueue.c#L52-L85).

## Bytes and aliases

Independent C probes with [IDO 5.3](../tools/bootstrap.sh#L13-L16) `-c -G 0 -non_shared -mips1 -O2 -nostdinc` gave the five sizes above. The four-word setter used four HI16/LO16 pairs and the address return used one. The zero-return probe spilled a0–a3. These are ABI clues only. No ROM was read.

[Task 6](../tools/review.py#L102-L107) counts whole-body digests among exact winners. In its [ledger](../experiments/task6_review.tsv#L577-L614), exactly two 12-byte rows have two copies and exactly 24 eight-byte rows have 24 copies. Thus 80083EA4 shares its bytes with [80083DE0](../src/audio_80083DE0.c), and 80083ED8 with 80083E9C and 22 others. The return-one and empty probes reproduce the [80083DE0](../config/matches.sha256#L911) and [80083E9C](../config/matches.sha256#L478) SHA-256 digests respectively. The empty probe also fits [n64sym's n_alSynFreeFX](https://github.com/shygoo/n64sym/blob/ccf4600f3389f1a84bde23339225cf372fdf7712/web/signatures.json#L21654-L21659) (8 bytes, both CRCs 319080883). That alias cannot establish SDK identity or a prototype.

## First local test

Prioritize **80083670**. The two release fields shift from Doom 64 by +0x4A6B0 in [MKMSZ](../config/symbols.ld#L839-L840). This predicts four distinct word stores from a0–a3 to 800A7FB0, 800A7FB4, 800A7FB8 and 800A7FBC, with the fourth in the return slot. With an authorized Rev 0 copy, inspect this and the address return using [resident offsets](../tools/layout.py#L8-L11) and GNU od.

```sh
python3 tools/census.py "$ROM" &&
od -Ax -tx4 --endian=big -j 0x84270 -N 36 "$ROM" &&
od -Ax -tx4 --endian=big -j 0x84AB0 -N 16 "$ROM"
```

Check the setup at 80083694 for reads of those fields. For 80083EB0 the two hooks at [800BA590](../config/symbols.ld#L483) and [800BA594](../config/symbols.ld#L843) predict a distinct BSS shift of +0x6380 and a returned address of 800BA588 for [data_fileref](https://github.com/Erick194/DOOM64-RE/blob/205d765a8e1fa129899cc8be9558358f3a8c6c76/doom64/wessarc.c#L186-L194). A mismatch challenges that interpretation. Before admission, check incoming transfers, interior joins and successor ownership independently in `build/flow.tsv`, `build/entries.tsv` and `build/ownership.tsv`.
