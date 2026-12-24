# Fighter profile review

`ventus.json` is an original two-move example. From the repository root:

```sh
python3 absolute-zero/characters/fighter.py absolute-zero/characters/ventus.json
python3 absolute-zero/tests/fighter_test.py
```

The [Delta VII container](../../tools/aurora_character.py) owns source
identity, span validation, component parameters, and in-memory resolution.
The generated 4 KiB test pattern is its only donor here. The manifest
carries hashes and references, never a filename, callback address or
resource payload. Pass trusted local source paths after the manifest to
verify resources. Use `fighter.load` before resolution. The base validator
intentionally leaves target-specific tables opaque.

## Native binding

`targets.native.profile` selects `fighter/1`. All references are zero-based.
Every table is ordered, with at most 65,536 entries. The validator rejects
duplicate JSON properties and checks both the component layer and the
following native relationships.

| Table | Rule |
|---|---|
| animations, sounds | Resource IDs in bank order. Animation slots and sound indices must exist. Only sounds may be empty. |
| moves | The container programs. A special and a normal command may reuse components. |
| strikes | A move and program step must select a strike box. |
| combos | Both endpoints are moves. This profile describes edges only. |
| specials | A valid move, minimum tier, separate entry cost, and mandatory release-and-restore cleanup. |
| reactions, throws | Valid animation slots, including the paired slot, with explicit tick counts. |
| kinds | Dense rows starting at zero. Each supplies idle, move, strike, combo, special, reaction, throw and an independent enemy move. |

[The Sigma II design](../../docs/campaigns/sigma/sigma2.md#recommended-character-framework-interfaces)
motivates the complete-row and bounds checks. A future executor must test
eligibility without payment, charge at entry, release the action lock and
restore inputs even on interruption. This binding checks declarations only.
It does not verify gameplay, donor decoding, cancellation at runtime or
stock slot equivalence. A target that needs additional rows or no throws
needs a versioned profile decision. Keep real donor data local.
