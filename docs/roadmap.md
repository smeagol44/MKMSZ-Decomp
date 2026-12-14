# Next assignments

## 1. Close the pickup interaction and scheduler boundary

Read [Task 3](task3.md). At 80038ACC isolate the first divergent basic block in the scanning and post-selection loops. Recover the 496-byte frame by tracing individual SP-relative uses and saved-register lifetimes. The current GCC frame is 488 bytes. Keep 595 manager comparisons and 192 resource cases passing. Resolve the saved flag and player reload at 800490CC. Complete the allocator and controller pool matches. Exercise all three paths with [synchronized full-system captures](runtime.md) across death and stage changes.

## 2. Review entry candidates and unresolved transfers

Keep the earlier Fortress entry addresses with their process creation sites. Investigate the 380-byte shared exception tail, 368 post-return roots and three candidate delay-slot copies. Record targets conditional on stage and caller at the 140 indirect call sites. Verify the Bridge PS1 initializer independently. Seek evidence for embedded data and code outside current windows.

## 3. Expand the reproducible build

Recover object boundaries, compiler groups, relocatable data references and jump tables. Replace the local per-function linker step with translation-unit linking where emitted layouts permit it. Retain scoped symbols and compare final relocations. Test older SDK variants against the three unmatched library probes. Verify the RSP text tails and audio data extent. Investigate package internals and add lossless decoders independently from the CPU progress metrics.

## 4. Extend validation

Use deterministic traces for actor state, pickup side effects and event ordering. Audit PS1 false positives with call-graph and data-flow constraints. Preserve branch delays and hardware differences. Test actual full-system behavior before adopting any nonmatching or portability work.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C under src/. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per exploratory IDO unit. Contiguous exact IDO functions can share a source file when their linked symbol boundaries agree at O2. The ELF uses the first symbol name. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make census` and inspect changes to build/census.json against config/census.json. Update the snapshot only after explaining the differences. Run `make test audit` and update the measurements. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.
