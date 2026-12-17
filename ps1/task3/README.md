# PS1 Task 3 — whole-function correspondence triage

## Status and scope

Evaluated merged PRs #57–59 at N64 main `940faa76e2f44db1fcee92a089827bda4b6028b6`.
Stock N64 USA Rev 0 and PS1 SLUS-00476 EXE plus all eight stage overlays
were read locally and digest-checked. No N64 source, placement catalog, build
script, or progress denominator changed. This is research evidence, not
matching C, and no function is promoted by the results.

Sources:

- [Canonical PS1 research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/PS1-Research.md)
  (blob `ccbfa10263daf0be202c65377f52c2b4d10bea7a`) and
  [N64–PS1 comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/N64-PS1-Comparison.md)
  (blob `2c3f86a5051d88e2e07721d94a485b4fd9f91371`).
  Both retrieved as ordinary repository Markdown, not as Wiki URLs.
- [MythologyKombat](https://github.com/PAumedes/MythologyKombat/tree/a7bda2c663ef870153a14c389b6d0b03aa59ae26),
  checked with the existing `tools/ports.py` profile: 21 EXE word checks, 8
  overlay digests, 1,177 resident seeds (1,175 overlap JAL/entry roots), 443
  guessed and 10 confirmed symbol records. These are external hints, not
  automatic labels. The existing stock pickup transfer check also passed.
- Existing N64 static census, verified C extent catalog, canonical Wiki
  pairs, and Task 1 oracle panel. The shared pickup grammar and actor
  relationships are evidence of lineage, not permission to transfer addresses,
  memory layouts, resource IDs, signatures or ABI.

## Results

The current census contains 1,632 matching and two maintained nonmatching
functions in `config/functions.tsv`; 1,715 reviewed extents in census also
include SDK/context entries. **No match count or matched bytes have changed.**

| Metric | Count |
|---|---:|
| N64 eligible whole-function competition population | 2,123 |
| PS1 exact Ghidra entries (resident + scoped stages) | 1,767 |
| PS1 eligible contiguous, fully disassembled bodies | 1,704 |
| Reciprocal whole-function leads above discovery gate | 429 |
| Of these, verified N64 C extent on N64 side | 367 |
| Secondary inferred links from verified N64 C extents | 147 |
| Existing 100 panel rows with exact PS1 entry | 40 |
| Existing panel rows independently recovered by whole-body ranking | 26 |
| New proposed expansion rows (no old scoped endpoint repeated) | 93 |
| Unresolved, non-held N64 candidates >512 bytes | 45 |

The panel audit covers all 100 rows: resident 35/68 exact; stages 5/32 exact.
All 15 oracles have entries after explicitly applying Task 2's
`seed-verified` pass (three were seeded; not independent discovery).
Five oracle rows pass unguided reciprocal ranking; short similar getter
bodies and the cross-platform text helpers demonstrate false negatives.
Of the 85 non-oracles, 25 have exact PS1 entries and 21 meet the same-pair
reciprocal filter. One old hint instead ranks a different whole-function
counterpart; the original panel is retained unchanged. The 60 non-exact
entries are not certified missing functions: some may be interiors or
undiscovered entries. The extension is **93 evidence-bearing candidate pairs**,
including 86 with verified N64 C extents and seven unresolved N64 entries.
Neither a verified N64 implementation nor a PS1 exact function entry proves
cross-platform semantic equivalence.

### Ranked opportunities

| Gate | Functions | N64 opportunity bytes |
|---|---:|---:|
| Anchor-supported (independent Task 1/Wiki call relationships) | 3 | 3,880 |
| Context-supported (two or more inferred matched-C callee links) | 5 | 3,792 |
| Structural (needs call/semantic confirmation) | 19 | 20,052 |
| Exploratory (lower signal or disagreement) | 18 | 25,832 |
| Total | 45 | 53,556 |

Recommended first review: eight call-supported opportunities, 7,672 bounded
N64 bytes. None are guaranteed recoverable/matching bytes. The 27 stronger
rows represent 27,724 bytes of *opportunity*, not progress. The exploratory
rows are retained separately at the bottom of the backlog for future evidence.

| N64 scope / entry | PS1 scope / entry | N64 bytes | Shape | Supporting evidence |
|---|---|---:|---:|---|
| fire / 802EEF98 | fire / 80133500 | 1,416 | .9667 | 2/2 anchored call occurrences, branch order .9583 |
| earth / 802ED7A4 | earth / 80131A04 | 880 | .9110 | 6/6 anchored occurrences, 3 distinct bound getters |
| bridge / 802EF1AC | bridge / 80133500 | 1,584 | .8638 | 2/2 anchored occurrences, branch order .9744 |
| global / 80004390 | resident / 80016CA4 | 536 | 1.0000 | 3/3 distinct matched-C context links; field similarity only .1562 |
| global / 80055800 | resident / 8006032C | 792 | .9684 | 4/4 context links; literal Dice .9811 |
| global / 80047E10 | resident / 800706A0 | 876 | .9227 | 2/2 context links; 33 direct calls on each side |
| global / 80044CB4 | resident / 8006D1B4 | 728 | .8757 | 2/2 context links; ordered branch direction agreement 1.0 |
| global / 8003CFF4 | resident / 80064D34 | 860 | .8689 | 2/2 context links; ordered branch direction agreement 1.0 |

Fire and Bridge deliberately have the same PS1 numeric address in different
images. Do not collapse them. Their verified N64 actor bound getters and
PS1 oracle calls (Fire: top/bottom; Earth: bottom/left/right; Bridge:
left/right) support an actor-bounds-related role, not a complete semantic
name for any caller. The other five have only inferred PS1 callee links,
not independent PS1 prototypes. Review the matched N64 C units named in
`config/functions.tsv` while requesting scoped PS1 output locally.

### Practical validation and held blockers

`validation.tsv` checks the eight call-supported leads, two next structural
leads, two largest remaining structural examples and two held diagnostics.
All 14 completed Ghidra decompilation; raw direct-call target sets and Ghidra
call-reference target sets agree in all 14. No C text, instructions, raw
binary data or project is stored in the report. This verifies that the
analysis is usable, not that the recovered C or signatures are correct.
All database signatures were DEFAULT and zero parameters. High-function
inference sometimes finds parameters (e.g. Bridge five, 80025ED4 four);
these are not verified ABI contracts.

- **80025ED4 → resident 80035C4C** (3,228 bytes): novel structural lead;
  .8786 shape, .9870 literal Dice, .7873 field Dice, .9412 branch order,
  11 direct calls on each side. Ghidra yields 136 high-function blocks and
  four inferred parameters. Use the local CFG to segment the large N64
  routine before solver/permutation work. No seeded caller relationship
  corroborates this pair yet. This is a large opportunity, not a match.
- **80035578 → resident 80048084** (1,980 bytes): .8901 shape, .9762
  branch order, 66 vs 64 direct calls, 55 decompiler blocks; field Dice
  only .0204. Control-flow hypotheses may be useful, but copying data
  offsets would be unjustified.
- **800786C0 → resident 8004F8D8** (856 bytes, held by Task 11):
  .9709 shape, .7500 field Dice, identical ordered branch direction and
  three call occurrences on each side. Ghidra completes (22 blocks, four
  inferred parameters), making the PS1 loop a useful structural
  comparison. The Wiki explicitly distinguishes PS1 memory-card and N64
  save layouts. No evidence here proves the N64 initial retained s3 value
  or reachability of an unhandled ID. Keep in assembly.
- **8005EF5C → resident 8007C7A8** (1,036 bytes, held):
  .8120 shape, .9213 literal Dice, .3692 field Dice; 14 vs 12 calls.
  Two secondary links correspond to N64 `actor_alloc` and
  `actor_from_selector` from verified C. Ghidra completes (36 blocks,
  six inferred parameters), useful for resource/actor call relationships.
  This does not prove allocator exhaustion is impossible or resolve the
  N64 null-result store to +0x708. Keep in assembly. No exact reconstruction
  is proposed for either held address.

The two held diagnostics deliberately build on Task 1's
[synthetic-state experiments](../README.md#immediate-n64-evidence), not
replace them. Those 24 paired save-dispatch checks already observed
retention and transfer of incoming s3, and the earlier allocator checks
observed zero returns and different low-address stores under a modeled
cleanup. The new result is whole-function/Ghidra and call-context
corroboration. The prior 8006D204 / resident 8008D22C lead had only two of
three agreeing call targets; it did not pass this whole-body reciprocal
gate and remains held. Do not downgrade the existing behavioral evidence
or use the new filter as a refutation.

These checks establish actionable input to the reconstruction process,
not instruction-level or runtime equivalence. No blocker was declared
resolved solely on the basis of decompiler output.

## Reproduce

From the repository root, following [the Task 2 setup](../ghidra/README.md),
install Ghidra 12.1.2, the pinned PSX loader and bundled PyGhidra 3.1.0 with
JDK 21; export `GHIDRA_INSTALL_DIR`, `JAVA_HOME`, and activate the private
PyGhidra venv. Install the existing research dependencies in that venv.
Use a fresh ignored `build/` work directory and the same unmodified
unpacked ISO ZIP supplied for Task 1.

```sh
python -m pip install rapidfuzz==3.14.3 rabbitizer==1.16.2 pyelftools==0.33
git clone https://github.com/PAumedes/MythologyKombat "$MYTH"
git -C "$MYTH" checkout a7bda2c663ef870153a14c389b6d0b03aa59ae26
W=build/ps1-task3
python ps1/ghidra/psx_analysis.py --work "$W" prepare "$PS1_ZIP" --scope all
for scope in resident bridge earth fire fortress prison temple water wind; do
  python ps1/ghidra/psx_analysis.py --work "$W" analyze "$scope"
done
python ps1/ghidra/psx_analysis.py --work "$W" seed-verified resident ps1/panel.tsv
python ps1/correspondences.py "$N64_ROM" --work "$W" --myth "$MYTH" \
  --scopes resident bridge earth fire fortress prison temple water wind --validate 10
python -m unittest discover -s ps1 -p test_correspondences.py -v
```

`$MYTH`, `$PS1_ZIP`, `$N64_ROM` are caller-supplied local paths. Tooling
uses the existing `prepare`, `analyze` and PyGhidra API; it does not
re-import projects unnecessarily. The census regenerates ignored
`build/entries.tsv` and `build/flow.tsv`. A digest or analysis identity
mismatch fails closed. Compare metadata to the committed snapshot;
Ghidra auto-analysis behavior, current census and future manifest changes
may alter the population. Address order is deterministic within a scope;
the committed snapshot was generated on the pinned main above.

To inspect a single lead, use the existing local-only API:

```sh
python ps1/ghidra/psx_analysis.py --work "$W" query earth 0x80131A04
python ps1/ghidra/psx_analysis.py --work "$W" graph earth 0x80131A04 --depth 2
```

Never redirect local decompiled output/disassembly to tracked paths.
Only the reviewed address/metric tables belong in Git.

## Gates, files and limitations

- The N64 denominator for ranking is **the live census**, not the frozen
  Task 5 frontier. Maintained catalog entries compete using their verified
  extents; remaining entries must be direct/documented or confirmed,
  contiguous, closed and unshared, and within the correct CPU region.
  Any overlap with a maintained, SDK or context extent excludes a row
  from the unresolved backlog. This is a conservative static boundary,
  not a runtime proof. PS1 requires exact Ghidra body entry, a contiguous
  file-backed interval excluding stage table bytes, and full instructions.
- Opcode edit similarity ignores nops/register allocation, folds likely
  branches and uses only the function body, unlike first-return windows.
  Reciprocal best requires shape >= .78 and bidirectional margin >= .035.
  Short/ambiguous bodies may fail. Ranking is independently scoped
  game-image to game-image. It cannot detect merged/split/inlined bodies.
- Literal and field scores are multiset Dice measurements; field keys
  combine access opcode and displacement, excluding stack/GP. Literal keys
  ignore common small constants, upper address halves and frame arithmetic.
  Blank scores mean no evidence. They do not identify a structure or prove
  offset equivalence. Flow Dice measures kinds/direction of transfers;
  branch-order score measures ordered branch/jump direction tokens, not
  exact CFG isomorphism or instruction placement.
- Anchored call occurrences use the existing oracle and Wiki pairs.
  The secondary context pool uses reciprocal shape >= .90, margin >= .10,
  flow >= .85, literal or field >= .75, no anchored-call disagreement,
  and a verified N64 C extent. The pool is frozen before scoring context
  so unresolved candidates cannot mutually validate one another. These
  PS1 endpoints remain inferred. Links enumerate distinct scoped callees;
  count of anchored occurrences may exceed distinct links. `myth_hint`
  records an external entry hint, not correctness.
- Call-supported tier requires shape >= .85, margin >= .06, flow >= .75,
  literal >= .70 or field >= .65, and either complete anchored call
  agreement (at least one occurrence) or complete secondary agreement
  (at least two distinct callees), with no anchored disagreement.
  Structural tier lowers flow to .70 and literal/field to .65/.60,
  and requires no anchored disagreement. Other reciprocal rows are
  exploratory. These are heuristic gates, not probabilities.
- `panel-audit.tsv`: original 100 rows, current body/status and blind
  reciprocal result. No previous panel row is altered.
- `expansion.tsv`: proposed 93 new pairs with good evidence, including
  matched-C calibration links and new supported unresolved leads;
  minimum N64 extent 128 bytes. Neither endpoint may already occur in
  the original panel (using platform-specific scoped identities, including
  when a proposed counterpart differs); disagreements stay in the panel
  audit. Numeric VAs may be reused by different overlay scopes.
  `matched_c_context` marks membership
  in the inferred secondary pool. `large-backlog.tsv`: unresolved
  non-held >512-byte rows in evidence/shape order; no overlapping
  opportunity byte claims. `held-backlog.tsv` retains the >512-byte
  unresolved reserved leads with `held=True` for their owners, outside
  opportunity totals. `validation.tsv`: local decompiler result
  metadata only. Full exploratory `whole-pairs.tsv` is generated under
  ignored work, not committed.
- At baseline the only visible open PR was #22 (held WESS/IDO review).
  The script keeps that interval and known Astra/Opus/Duet addresses
  excluded (`HOLD`, `HOLD_RANGES`); the two Task 11 diagnostics are explicitly held.
  Following [Mark's PR #60 review](https://github.com/smeagol44/MKMSZ-Decomp/pull/60#issuecomment-7818222554),
  Opus's global interval `80056A8C–80056D50` (708 bytes) is reserved per
  [PR #35](https://github.com/smeagol44/MKMSZ-Decomp/pull/35#issuecomment-7799707749).
  The structural lead to PS1 resident `800617AC` remains in the held
  ledger with its original evidence; it is not an open assignment.
  An overlapping candidate extent is also held even if its entry changes.
  This is not a claim that private/unpublished assignments are visible.
  Mark should recheck work ownership and latest manifest **before
  allocating** these leads; none were assigned or implemented here.
- No emulator proof or exact compiler trial was performed, and the
  three stock N64 builds were not rerun: the patch is isolated to new
  PS1 analysis files/documentation. Seven synthetic tests and the
  digest-gated full local analysis passed. No N64 match, compiler,
  linker, or build file was touched. No proprietary media, generated
  disassembly or reconstructed C is included.
