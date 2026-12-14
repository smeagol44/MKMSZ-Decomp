# Next assignments

## 1. Close the Amulet and resource dependencies

Read [Task 4](task4.md) and use the [runtime protocol](runtime.md). Preserve the 305 exact C hashes, particularly the 496-byte manager frame. Start at 800490CC. The separate resume pointer fixes the end of the function. Trace the reload of the player controller across the branch-likely at 80049134 and the two saved flags at 80049184. Compare with the original using the new block reports. Check the -fno-expensive-optimizations texture acquisition result at 8001C3CC. Solve its remaining index-register choice and test the whole resource unit before changing compiler settings.

Then tackle the descending induction variable at 80028280 and free-list ordering at 8002830C, followed by the strided list initializer at 80002488. Keep mask, child argument and null behavior. Submit the next coherent groups of the 78 exact drafts in build/bench/review.tsv after source review and independent comparison. One has a library signature. Reserve a new validation cohort before extending the compiler search.

## 2. Review entry candidates and unresolved transfers

Investigate the two Fortress interior labels, 380 shared bytes, 365 post-return proposals and three possible slot copies. Extend setup recovery past basic blocks only when all incoming values agree. Separate the known stock table destinations of 800393CC from other indirect calls. Identify whether PS1 Bridge refreshes its records by overlay reload.

## 3. Expand the reproducible build

Recover object boundaries, data relocations and jump tables. Extend contiguous linking while preserving per-function hashes. Use a second independent signature before identifying ambiguous SDK symbols. Investigate the resource package formats and RSP text tails separately from CPU progress.

## 4. Extend validation

Use owner-authorized runtime observations to resolve persistence and scheduler behavior. Exercise nonmatching C and native dependencies with synchronized inputs. Retain the host deque reference and add boundary cases for other reconstructed data structures.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C under src/. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per exploratory IDO unit. Contiguous exact IDO functions can share a source file when their linked symbol boundaries agree at O2. The ELF uses the first symbol name. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make census` and inspect changes to build/census.json against config/census.json. Update the snapshot only after explaining the differences. Run `make test verify`, `python tools/units.py` and `python tools/progress.py --census` and update the measurements. Reserve `make audit` and `make traces` for authorized emulation. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.
