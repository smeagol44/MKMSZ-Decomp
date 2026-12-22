# Delta IX platform identities

`platform_identities.tsv` names target routines that recovered C calls and
that are platform code rather than game code: libultra and C library routines
the SDK manifests do not list yet, interrupt routines of the audio library and
compiler runtime helpers. `tools/dependency_core.py` classifies references to
them as platform or runtime blockers instead of reverse engineering.

Each row names a structural rule of `tools/platform_identity.py`. Check every
row against your own ROM with:

```sh
python3 tools/platform_identity.py --rom baserom.z64 --scan
```

The check prints names, addresses and verdicts only. No ROM byte or
instruction listing is stored here or written by the tool. The `host` column
says how a native build replaces the routine; it is a proposal, not an
implementation. See [Delta IX](../../docs/campaigns/delta/delta9.md#11-providers-by-address-and-identity).
