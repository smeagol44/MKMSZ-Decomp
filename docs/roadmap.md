# Next assignments

## 1. Recover allocator control flow

Read [Task 5](task5.md). Preserve the 396 reviewed hashes. Compare the three edits in experiments/clone.c against the compiler's first jump pass. Resolve the missing null path without editing generated code. Check the storage subobject traversal and candidate pointer lifetime in texture_release. Investigate the strided deque initializer and stack allocation of actor_list_insert. For the Amulet, use the existing mask study to seek a portable version with identical bytes.

## 2. Work from the live queue

Run `make scale-live`. Review calls and field use in the 8003FD30 process family and confirm the 8002ECC0 and 8005BE14 boundaries independently. Address the large-function failures in m2c type recovery, data placement and control flow before expanding the permutation budget. Both Task 4 and Task 5 cohorts are now historical. Reserve untouched families from newly established extents for future independent testing.

## 3. Improve the census and linking

Keep the two Fortress interior labels separate from their clone entry addresses. Investigate the 380-byte dispatch tail and the non-record indirect calls, 365 post-return proposals, alignment and possible copied delay slots. Extend context across predecessors only on agreement. Extend PFS ownership beyond the signature catalog with a separate review. Preserve unique translation-unit and overlay identities. Resolve object boundaries, jump tables and data relocations.

## 4. Extend validation

Use the [manual protocol](runtime.md) for scheduler and persistence questions. PS1 Bridge record refresh remains open. Use owner-authorized runtime observations only. Keep the host deque reference and add boundary cases for other data structures.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C under src/. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per exploratory IDO unit. Contiguous exact IDO functions can share a source file when their linked symbol boundaries agree at O2. The ELF uses the first symbol name. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make census` and inspect changes to build/census.json against config/census.json. Update the snapshot only after explaining the differences. Run `make test verify`, `python tools/units.py` and `python tools/progress.py --census` and update the measurements. Reserve `make audit` and `make traces` for authorized emulation. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.
