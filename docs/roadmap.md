# Next assignments

## 1. Close the manager and its scheduler boundary

Begin with [Task 2](task2.md). Compare the O2 stack frame, five working arrays, inlined tick paths and register lifetimes of 80038ACC against the original 2,712 bytes. Keep the 595 manager comparisons passing while reducing the linked word edit distance. Trace the actual actor descriptor bind at 8001BDA0 and context transfer at 8007CAF8. Replace one stub at a time. Compare an extended Earth list, Fire script reuse and a full-inventory Temple Map in a full-system emulator through unload and reload. Check which writes survive. Avoid importing randomizer persistence.

## 2. Review entry candidates and unresolved transfers

Start with the two Fortress discrepancies, 800963F8 and the shared exception tail. Record observed targets at the 140 indirect call edges with a scope and call site. Audit the 372 post-return roots against data references, compiler output and traces. Check for embedded data and callable code outside the mapped windows. Preserve discontiguous spans, alias entries and uncertainty. Extend PS1 verification to the three enemy functions, holding back a larger blind panel.

## 3. Expand the reproducible build

Recover object boundaries, compiler groups, relocatable data references and jump tables. Replace the local per-function linker step with translation-unit linking where emitted layouts permit it. Retain scoped symbols and compare final relocations. Test older SDK variants against the three unmatched library probes. Verify the RSP text tails and audio data extent. Investigate package internals and add lossless decoders independently from the CPU progress metrics.

## 4. Extend validation

Use deterministic traces for actor state, pickup side effects and event ordering. Audit PS1 false positives with call-graph and data-flow constraints. Preserve branch delays and hardware differences. Test actual full-system behavior before adopting any nonmatching or portability work.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C under src/. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per IDO unit. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make census` and inspect changes to build/census.json against config/census.json. Update the snapshot only after explaining the differences. Run `make test audit` and update the measurements. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.
