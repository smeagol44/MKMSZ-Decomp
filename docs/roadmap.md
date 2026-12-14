# Next assignments

## 1. Audit one full pickup path and the CPU denominator

Start at resident 80038ACC. The PS1 control is 8005499C, a missed matcher anchor. Build scope-aware control-flow traversal seeded by direct calls, known Ghidra entries and data references. Handle branch-likely annulment, indirect callbacks, multiple returns and tail calls. Record reachable instructions, candidate jump tables, undecoded ranges and conflicting owners separately. Avoid treating every stack adjustment as a function.

Use the six matched callbacks, inventory insertion and five stage callbacks as controls. Verify the 30 hex record stride and selector lookup on both sides. Compare calls and memory effects before naming a field. Close one resident translation unit with the unchanged full-ROM check, then apply that procedure to the eight stage scopes. Publish a reviewed function denominator only after auditing missed indirect targets, overlapping entries and library ownership.

## 2. Expand the reproducible build

Recover object boundaries, compiler groups, relocatable data references and jump tables. Replace the local per-function linker step with translation-unit linking where emitted layouts permit it. Retain scoped symbols and compare final relocations. Test older SDK variants against the three unmatched library probes. Verify the RSP text tails and audio data extent. Investigate package internals and add lossless decoders independently from the CPU progress metrics.

## 3. Extend validation

Use deterministic traces for actor state, pickup side effects and event ordering. Audit PS1 false positives with call-graph and data-flow constraints. Preserve branch delays and hardware differences. Test actual full-system behavior before adopting any nonmatching or portability work.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C under src/. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per IDO unit. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make test verify` and update the measurements. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.
