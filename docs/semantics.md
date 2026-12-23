# Reading the matching code

A match says which bytes the compiler reproduces. A review says what a
function does, how we know, and where that claim stops. The two ledgers
share a scoped start address. The [tracker](tracker.md) exports the review
beside the corresponding tile. No semantic result grants binary credit.

## Review standard

* **Established** requires a specific purpose, relevant inputs, outputs or
  effects and the important conditions under which the claim holds.
  Static evidence can suffice, for example a complete list operation with
  a verified caller and layout. State the limits of any probe.
* **Partial** requires a concrete operation and an explicit unresolved
  purpose, contract or assumption. Keep the numeric name when a useful
  description would imply more than the evidence supports.
* **Unclassified** is the default for each exact entry without a review.
  The intake has zero *recorded* reviews under this method. Plenty of
  prior work already documented behavior elsewhere.

Add one tab-separated file per coherent review under
`config/semantics/`. Use exactly these columns in order.

| Field | Evidence requirement |
|---|---|
| scope, start | Copy both from the exact row in config/functions.tsv. Equal VMAs in different banks remain separate. |
| class | established or partial |
| subsystem | Consistent human-readable grouping justified by the evidence. Unreviewed entries stay Unassigned. |
| evidence | Repository-relative report, probe or implementation path. Include the address, reasoning and any independent observations in the linked review. |
| contract | Observable behavior of this entry, including material preconditions |
| limits | Unresolved question or scope limit. Use a dash only for established entries with no further qualification. |

Do not infer class from a unit, filename, debug label, similarity or size.
A shared Midway implementation can guide investigation. Require target
evidence. Distinguish stock observations, synthetic setups, comparison
builds and interpretation. Never copy private archive material here.

The denominator for semantic function counts and bytes is the exact
manifest at that checkpoint. Add each half-open interval to just one
class. Partial bytes are reported separately and never discounted by
an invented weight. Subsystem rows are reviewed membership plus an
unassigned remainder, so they do not estimate whole-engine size.

## Naming and preservation

The spelling test covers a final underscore-delimited eight-hex-digit
address, including prefixed overlay labels. At ee878e8 the old bare
`func_` measure counted 1,973. Another 24 carry bank prefixes, leaving
111 descriptive names among 2,108 matches. No original MKMSZ function
symbols have been authenticated here. All descriptive names are treated
as project assignments. Require independent target symbol provenance
and extend the schema before claiming an original.

For a justified rename, change the definition, active declarations,
callers, manifest and digest **key**, and any current tools or compiler
profiles that depend on the spelling. Keep the unit, scope, extent, order,
compiler, flags and digest unchanged. Add the previous and new spellings
and existing SHA-256 to [the migration list](../config/semantic-renames.tsv).
Its only allowed transition is the exact scoped numeric label to
one descriptive name. The retained report comparison still checks every
other field and gives zero growth for the transition. Never reassign
the old identity or rewrite historical reports. Recheck the register
inventory and regenerate the README graphics when tooltips change.
`python3 tools/rename_function.py TABLE.tsv` (columns scope, start, name)
plans a batch, and `--apply` performs the mechanical part. It refuses
anything but an exact numeric label and an unused name. It only lists
mentions in tools, tests, experiments and docs for manual review.
The observed-function tables under [Sigma V](campaigns/sigma/sigma5/) and
[Sigma VI](campaigns/sigma/sigma6/) are compared with the manifest, so refresh
their names with their probes' `--write`.

### Correcting a name

A descriptive name that turned out wrong, or a library routine whose own name
became known, is replaced with `rename_function.py TABLE.tsv --correct`. The
table needs a fourth column, evidence. The migration row keeps the numeric
label and takes the new name. [semantic-corrections.tsv](../config/semantic-corrections.tsv)
keeps the name it replaced and the evidence, so older receipts still validate.

Routines of the Nintendo library use the library's names, on the evidence of
[sdk_overlap.tsv](../config/sdk_overlap.tsv). A `libc_` or `libultra_` prefix
marks a name that would collide with the host's own library.

### Globals and fields

[semantic-identifiers.tsv](../config/semantic-identifiers.tsv) lists each numeric
global or record field that received a name. Add the row, then run
`rename_identifiers.py --globals --apply` for globals. Edit a field in its
record's header and let the compiler find the uses, because the same offset
means something else in another record. `--port` brings files of an unmerged
branch to the current names. See [Sigma VIII](campaigns/sigma/sigma8.md#what-a-name-claims)
for what a name may claim.

### Functions without a caller

`entry_references.py "$ROM"` lists the functions that nothing in the stock image
[refers to](campaigns/sigma/sigma8/unreferenced.tsv). Such a function can still be
established when its body shows a complete purpose. State the missing reference
as its limit.

## Shared contracts

For a type, field or verified signature add a separate TSV under
`config/contracts/` with columns kind, identifier, source, evidence,
contract. Use type and a C type name, field and Type.member, or signature
and the function's current C name. Cite the declaring source (definition
unit for a signature) and document layout, access widths or caller and
callee evidence. The tracker counts distinct reviewed facts, including
previously recovered ones. There is no known denominator. The generator
checks identifiers and source membership for drift. It cannot verify C
layout or an ABI, which require independent review.

## Reproduction

Run `python3 tools/semantics.py --record "LABEL"` after a coherent change
to the manifest, review rows or migration list. Use the normal tracker
checks afterwards. The [semantic receipts](../tracker/records/semantic-history.tsv)
retain measured class sizes and naming counts at that revision. Each
input fingerprint hashes the manifest, migration table and sorted review
files, including paths and NUL separators. Recompute a past measurement
by checking out the revision that recorded it and running
`python3 tools/semantics.py`. The generator verifies the latest receipt,
checks historical partitions and rejects duplicate labels. It does not
replay historical source reviews. Never edit totals by hand.

Keep matching milestones in docs/progress-history.tsv. Do not add a
duplicate binary milestone for a semantic checkpoint. For source changes,
run the normal three ROM comparisons against a retained pre-change report,
the relevant stock probes, quality audits and tests. See [the tracker
checklist](tracker.md) for the remaining steps.
