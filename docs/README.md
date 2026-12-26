# Absolute Zero documentation

Start with [how to build](targets.md), the [technical handoff](omega-handoff.md)
and the [roadmap](roadmap.md). Use the [architecture](architecture.md)
to find implementation owners. [Current direction](current-approach.md)
and the [advisor handoff](advisor-handoff.md) explain target decisions.
Read historical results against their tested revision.

| Question | Where to look |
|---|---|
| What counts as matching? | [Reconstruction](engineering/reconstruction.md), [engineering review](engineering.md), [trial procedure](engineering/unit-trials.md) |
| Why must a file compile alone? | [IDO storage](engineering/ido-bss.md), [register constraints](register-constraints.md), [held boundaries](research/held-boundaries.md) |
| What verification is necessary? | [Risk-based development and review](engineering/verification.md) · [Mark review procedure](mark-handoff.md) · [CI reference](engineering/ci.md) |
| How is the PC version built? | [Byward Engine](../byward/README.md), [Absolute Zero](../absolute-zero/README.md), [who depends on whom](architecture.md#the-three-parts) |
| How is evidence recorded? | [Semantic review](semantics.md), [tracker contract](tracker.md), [milestones](progress-history.tsv) |
| What do we know about other engines? | [Source register](research/sources.md), [Midway](research/midway.md), [archives](research/midway-archive.md), [contracts](research/midway-contracts.md), [ports](research/ports.md) |
| Where are runtime results? | [Runtime notes](research/runtime.md), [probe catalog](../tools/traces/README.md), [PS1 research](../ps1/README.md) |

## Campaign archive

Reports and their supporting investigations live together. Filenames retain
their campaign prefixes so a repository search for an older citation still
works. Run commands from the repository root unless a report says otherwise.
Reports before Atlas III call the PC code `native/` and its options `AURORA_*`.
Their links lead to where each file is now, and [this table](campaigns/atlas/atlas3.md#where-everything-went)
translates their commands.

| Series | Starting points |
|---|---|
| Omega I–VI | [I](campaigns/omega/01/omega.md) · [II](campaigns/omega/02/omega2.md) · [III validation](campaigns/omega/03/omega3-validation.md) · [IV](campaigns/omega/04/omega4.md) · [V](campaigns/omega/05/omega5.md) · [VI](campaigns/omega/06/omega6.md) |
| Omega VII–XIII | [VII](campaigns/omega/07/omega7.md) · [VIII](campaigns/omega/08/omega8.md) · [IX](campaigns/omega/09/omega9.md) · [X](campaigns/omega/10/omega10.md) · [XI](campaigns/omega/11/omega11.md) · [XII](campaigns/omega/12/omega12.md) · [XIII](campaigns/omega/13/omega13.md) |
| Omega XIV | [Road to 90%](campaigns/omega/14/omega14.md) · [Collision](campaigns/omega/14/omega14-collision.md) · [Actor demand](campaigns/omega/14/omega14-actors.md) |
| Omega XV | [Breaking the seven](campaigns/omega/15/omega15.md) · [Collision source form](campaigns/omega/15/omega15-collision.md) · [Other recovered functions](campaigns/omega/15/omega15-shared.md) |
| Omega XVI | [The last seven overlay functions](campaigns/omega/16/omega16.md) |
| Omega XVII | [Endgame](campaigns/omega/17/omega17.md) · [Audio](campaigns/omega/17/omega17-audio.md) · [Game functions](campaigns/omega/17/omega17-game.md) · [Library](campaigns/omega/17/omega17-library.md) · [Empty entries and zeros](campaigns/omega/17/omega17-entries.md) |
| Omega XVIII | [The Nintendo library from external sources](campaigns/omega/18/omega18.md) |
| Aurora | [I, first native foundations](campaigns/aurora/aurora1.md) · [II, first native execution](campaigns/aurora/aurora2.md) · [III, interacting fighters](campaigns/aurora/aurora3.md) · [IV, Temple](campaigns/aurora/aurora4.md) · [V, Beyond Temple](campaigns/aurora/aurora5.md) · [VI, the definitive experience](campaigns/aurora/aurora6.md) · [VII, crystal clear](campaigns/aurora/aurora7.md) · [Build and test](../absolute-zero/README.md) |
| Atlas | [I, source organization and verification](campaigns/atlas/atlas1.md) · [II, application identity and packages](campaigns/atlas/atlas2.md) · [III, engine separation](campaigns/atlas/atlas3.md) · [IV, releases](releases.md) · [V, installation and player files](campaigns/atlas/atlas5.md) |
| Gemini | [I, independent fighters, native roster and Training](campaigns/gemini/gemini1.md) · [Combat stabilization and native moves](campaigns/gemini/stabilization.md) · [II, local Training and Versus](campaigns/gemini/gemini2.md) · [Arena fidelity and co-op handoff](campaigns/gemini/arenas.md) |
| Sentinel | [I, disarm reactions, local diagnostics and failure reproduction](campaigns/sentinel/sentinel1.md) · [II, instant replay and local gallery](campaigns/sentinel/sentinel2.md) |
| Sigma | [Enemy decisions](campaigns/sigma/sigma.md) · [II, character systems](campaigns/sigma/sigma2.md) · [Character catalog](campaigns/sigma/sigma2-catalog.md) · [III, Fire reference overlay](campaigns/sigma/sigma3.md) · [Fire catalog](campaigns/sigma/sigma3-fire-catalog.md) · [IV, combat and animation fidelity](campaigns/sigma/sigma4.md) · [V, Temple start to finish](campaigns/sigma/sigma5.md) · [Temple catalog](campaigns/sigma/sigma5-temple-catalog.md) · [VI, beyond Temple](campaigns/sigma/sigma6.md) · [VII, front end and full review coverage](campaigns/sigma/sigma7.md) · [VIII, names and readable source](campaigns/sigma/sigma8.md) |
| Delta | [Dispatch](campaigns/delta/delta-dispatch.md) · [II](campaigns/delta/delta2.md) · [III](campaigns/delta/delta3.md) · [IV](campaigns/delta/delta4.md) · [V](campaigns/delta/delta5.md) · [VI](campaigns/delta/delta6.md) · [VII](campaigns/delta/delta7.md) · [VIII](campaigns/delta/delta8.md) · [IX](campaigns/delta/delta9.md) · [X](campaigns/delta/delta10.md) · [XI, CI acceleration](campaigns/delta/delta11.md) · [XII, native frameworks](campaigns/delta/delta12.md) · [XIII, native audio](campaigns/delta/delta13.md) · [XIV, visual fidelity](campaigns/delta/delta14.md) |
| Prism | [PS1 foundations](campaigns/prism/prism1.md) · [Time and motion](campaigns/prism/prism2.md) · [Runtime procedure](campaigns/prism/prism2-runtime.md) · [Shared engine and platform seams](campaigns/prism/prism3.md) |
| Echo | [I, native audio research and handoff](campaigns/echo/echo1.md) · [Sagat’s report](campaigns/echo/echo1-original.md) · [Timing tests](../experiments/echo1/README.md) |
| Prometheus | [I, lifted recovered C in the native runtime](campaigns/prometheus/prometheus1.md) · [II, breaking free](campaigns/prometheus/prometheus2.md) · [III, independence](campaigns/prometheus/prometheus3.md) · [IV, memory and ownership](campaigns/prometheus/prometheus4.md) · [Lifter](../byward/lift/README.md) |
| Nexus | [I, Archipelago multiworlds](campaigns/nexus/nexus1.md) · [How to play them](archipelago.md) · [Test with several players](campaigns/nexus/nexus1-playtest.md) |
| Entropy | [I, the Randomizer and imported fighters](campaigns/entropy/entropy1.md) |
| SOUL | [I, characters as data](campaigns/soul/soul1.md) · [II, the Trilogy's roster](campaigns/soul/soul2.md) · [III, groundwork](campaigns/soul/soul3.md) · [IV, fidelity](campaigns/soul/soul4.md) · [V, fidelity of everything else](campaigns/soul/soul5.md) · [Playing them: what to look at](campaigns/soul/soul5-playtest.md) · [Who can do what](soul-characters.md) · [The format, and making a character](soul.md) · [Ropes, ledges and other made poses](soul-poses.md) · [Several fighters at once](soul-instances.md) |
| Earlier work | [Numbered tasks](campaigns/tasks/) · [Task 8B](campaigns/tasks/task8b/README.md) · [Task 13](campaigns/tasks/task13.md) |

- [Versioning and releases (Atlas IV)](releases.md) — owner-authorized publication only.
- [Build and verification (Atlas VI)](campaigns/atlas/atlas6.md) · [Development checks](engineering/iteration.md) · [CI](engineering/ci.md)
