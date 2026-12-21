# Task 8C handoff: what is left after the final round

Task 8C (small and medium functions under 512 bytes) ended on 16 December 2026 with a final round that stopped when further worker rounds stopped finding matches or evidence, within the promotional credit allowance. Main at `ee6a0dc` has 1,604 exact functions and 332,176 bytes (40.91% of 811,908 mapped CPU bytes). PR #38 adds three held functions whose entries the final round traced, for 1,607 if merged. No unattempted eligible pool was found in this campaign. Everything below needs either new entry evidence, a compiler or policy decision, or a function of 512 bytes or more.

All addresses are hexadecimal VMAs. Overlay addresses are in the shared stage window at 802ECE30. "Exact" means a source in the campaign state compiles byte for byte. No ROM data, assembly or extracted assets are reproduced here.

## Evidence standard used

This campaign admitted a function only with an incoming transfer to its exact entry: a direct `jal`, or a traced data flow that ends in a `jalr` or in a known entry-taking routine. For overlay addresses, the active overlay also had to be shown. That was the test used for these batches, not the only route into main: independent, scoped boundary evidence can also come from a verified loader, a documented entry, or credible cross-build corroboration. An `after_return` position, a code start right after `jr ra`, is a hint only. Mark held 42 such functions in PRs #34 and #36.

Known entry-taking routines: `controller_clone_alloc` (8002830C, a1), `install_action` (80032CD4, a1), `func_80049D14` (a1), `func_80005FB8` and `func_80005F1C` (they call their argument), the RESTART sequence (+0x8 and +0x6F0, then `func_8007CB84`), `func_8004A0E0` (calls rec+8 of 0x2C records), osCreateThread (8008ECD0), and the jalr table at 800A1170.

### Mechanisms found in the final round

* **Particle process parameter block.** Code stores a record pointer to the parent's +0x6F4 in the delay slot of `jal controller_clone_alloc` with a1 = 80039564. The allocator copies +0x6F4 (80028394/98). The child loads it into s1 at 800395A8 and calls rec+0x7C (80039A50), rec+0x74 (80039A78) and rec+0x78 (80039AD4). Record stride 0x80. This covers resident record 800A1458 and stage records in the temple and wind data.
* **Camera-zone dispatch.** Fortress 802F0978, prison 802F1E44 and earth 802F0018 set s5 to a stage table (fortress 802F174C, prison 802F26A8, earth 802F5DA8). They walk the 0x3C-byte zone records at *801114F4, derive an index from the zone flags, and call `lw (s5+4k); jalr` at 802F0B64, 802F2010 and 802F01DC.
* **Level index.** 8009A910 is the level index. The spawner at 800161F0 jumps through 800AA330. Each level entry loads its overlay to 802ECE30 through 80065D64. Level to overlay: 0 temple (8000E0E0), 1 wind, 2 water, 3 earth, 4 prison, 5 fire, 8 bridge, 9 fortress. No load was seen for levels 7, 10 and 11. Overlay file ids 9B..A2 are bridge, earth, fire, fortress, prison, temple, water, wind.

## Proven in the final round (PR #38)

| Function | Bytes | Evidence |
|---|---|---|
| 8005662C | 128 | +0x78 of resident record 800A1458, particle process jalr 80039AD4. The record is set up by 80056780, which is itself installed by `install_action` at 80033648 |
| temple 802F174C | 200 | +0x7C of record 802F19DC, passed at 802EDE04..18, jalr 80039A50 |
| 8003A370 | 328 | +0x78 of wind records 802F6324 and 802F64A4 (802ED3CC, 802ED420), jalr 80039AD4 |


## Leads for Astra (automation, pipeline and boundary evidence)

These are leads, not assignments.

### Exact sources still held (39 from batches 23 to 25, plus 3 older)

**No code reference (33).** A ROM-wide sweep found no `jal` or `j`, no pointer word, and no `lui`/`addiu` pair within 64 instructions for any of these. A loose search of the MKT Rev 2 ROM found no ported copy either. A negative scan leaves these entries unproven. It does not show that they are dead code, and other boundary evidence (a verified loader, a documented entry, cross-build corroboration) could still admit them. The 33 are the 32 keys held as `after_return` only plus 80026BC8, which follows held 80026B70.

* Tail after an infinite loop (the boundary is ambiguous; the code could be the dead tail of the previous function): 80034550, 80061F44, 8005DDC4, 80061F6C, 8005DDF8, 80063388.
* Others: 8002B0D4, 800087F0, 8000877C, 8004D18C, 80034C60, 80034BD0, 80064970, 80008A8C, 80049E10, 80026BC8 (follows held 80026B70), 80027EC0, 80027F3C, 8002B234, 8002EBE0, 80028084, earth 802F3F6C, 8003ACB0, 80034D80, 8004A7B0, 8004CF80, 8005F54C, 80001D3C, 8005DA5C, 8005DC10, 8005ACA0.
* 800649A0 and 80009420 also have one pointer-shaped word each, but only inside asset files 40 and 8E. These are treated as coincidences.

**Leads with a gap (6, plus the 3 older holds).**

| Function | Bytes | Lead | Missing |
|---|---|---|---|
| prison 802F1D58 | 236 | entry proven: slot 7 of the prison zone table 802F26A8, jalr 802F2010 (Mark verified) | resident process 8006D204 writes halfwords to 802F1E40 and 802F1E42, inside this function in the prison bank. It is cloned at 8006F10C in 8006EEEC when s0 == 9. In the bridge bank those addresses are data (halfwords 0 and −120), in fortress, fire and temple they are past the loaded file, and in prison, water, wind and earth they are code. Cite the loader or gating that rules out prison. Also no zone record was decoded to show flag bit 11 set |
| 8003AEE8 | 284 | entry proven: slot 4 of all three zone tables (fortress 802F174C, prison 802F26A8, earth 802F5DA8), jalr 802F0B64 / 802F2010 / 802F01DC | the exact source declares field_801114EC, field_802ECE1A and field_80111E24 `volatile`, while src/n64/multi_scope/stage_triggers.c declares them plain. Needs a non-volatile form or one agreed canonical declaration |
| temple 802EEF28 | 348 | a1 of `controller_clone_alloc` at 8000E6B0..B8, inside level-0 entry func_8000E0E0, which loads the temple overlay at 8000E200 | the temple load is skipped when flag 802E72C8 is set (written at 8000E3D8, 8000EA84, 80010274, 80012574). Show it is cleared on level change. Also a dead-epilogue tail |
| earth 802F535C | 380 | a1 of `controller_clone_alloc` at 8004E1A4..B4 in func_8004E12C, a move handler in tables 800A1190 (index 0x18) and 800A1290 (index 0x1B) | show those move ids occur only in the earth level |
| 8006C0D0 | 428 | {fn, arg} pair in prison data at 802F23F0, next to [802F111C,0] and [8001BC98,4] | no reader of 802F23C0..802F23FC was found |
| 80007D08 | 164 | stores its own address to saved_entry | an incoming transfer (Mark, #36) |
| wind 802EDC70, wind 802EDDF8, earth 802F1ED8 | | resident `lui`/`addiu` names an address in their tails | active-overlay evidence (Mark, #21/#23) |

### Near-matches under 512 bytes (best sources in campaign state)

| Function | Bytes | Edits | Entry | What still differs |
|---|---|---|---|---|
| 8004E728 | 444 | 4 | proven: s5 = 8004E728 at 8005F90C, stored to +0x6F0 and passed through func_8002E078 to `install_action` (8002E0D4) | g_current_controller is loaded after actor->x, and `move s2,0` lands in the wrong call delay slot. Moving `flag = 0` fixes the slot but swaps s1/s2 |
| fortress 802EFD2C | 108 | 6 | plausible: `jal` at 80056AF8 in func_80056A8C when the level index is nonzero (zero calls temple 802ECE5C) | the 729C pointer must stay in v1 across the join. No plain C form found. Also show controller states 0x12/0x1C occur only in level 9 |
| 800009AC | 156 | 14 with volatile | proven: `jal` at 8001B544 | needs three reloads of D_80291C00. GCC 2.7.2 keeps the cached value across stores to other globals. Merged src/n64/resident/render/display_lists.c already declares `extern volatile int D_80291C00`; reusing that canonical declaration is a policy question for Mark |
| 8003433C | 172 | 4 | none found | entry evidence first |
| fortress 802ED550 | 428 | 31 | none found | entry evidence first |

### Compiler blockers

* Issue #15: three matched functions need per-unit `cc1 -g` (debug-line nops). Parked 80024754 needs it; 80031208 is also parked.

## Leads for Opus (512 bytes or more)

These are leads, not assignments.

* **80039564** (3,456 B), the particle process. It is the consumer for the parameter-block mechanism and is a `controller_clone_alloc` a1 root. Decompiling it would document the 0x80-byte record (callbacks +0x74 test, +0x78 response, +0x7C).
* **80056780** (760 B). It builds record 800A1458 and clones 80039564 (800568EC..80056918). Its entry is installed with `install_action` at 80033648..54.
* **80056A8C** (708 B). Direct callers 80032A50 and 80054354. It chooses between temple 802ECE5C and fortress 802EFD2C by the level index.
* The level entries (8000E0E0, 8000F004, 8000F7D0, 8000E800, 8000FF28, 800108FC, 80011780, 8001205C) map levels to overlays. Proving which overlay is active for resident code mostly reduces to these.

## Approaches that did not work

* A wider `lui`/`addiu` window (64 instructions) and a ROM-wide pointer scan added no evidence for the 33 functions without a code reference.
* MKT Rev 2 comparison, with immediates and call targets masked and up to 20% of words different, found no copy of any held function. The shared Midway code is limited to the context routines in docs/research/midway.md.
* 800009AC without `volatile`: statement reordering, array or struct views, pointer-store barriers and `do {} while (0)` all keep a single load. Two extra symbols aliasing the same address reach 10 edits but are an aliasing hack and were not used.
* 8004E728 and 802EFD2C: about 25 more attempts on register allocation and load order this round, none better than the logged best.

## Where things are

Campaign state, attempt logs, worker reports and the evidence scripts (final_evidence.py, mkdis.py) are in the private campaign folder and are not committed, because they read the ROM. Each held key keeps its exact source as match.c.held.
