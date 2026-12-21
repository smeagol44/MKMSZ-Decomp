# Omega XIII · Beneath the Surface

The campaign adds **20 exact functions and 16,436 matching bytes** to
[merged intake 58437a9](https://github.com/smeagol44/MKMSZ-Decomp/commit/58437a9aad0a67f63048abaf2215ee307a144664).
The proposed total is **88.8613%**, 9,248 bytes short of the first
instruction-aligned 90% target. No previous match was withdrawn.
[PR #156](https://github.com/smeagol44/MKMSZ-Decomp/pull/156) needs
independent technical review, particularly of the 11 gameplay bodies
using the [N64 access contract](../12/omega12-low-access.md).

The most useful result is a way to decide when an apparent owner is
still meaningful. During one effect, the controller that started it,
the actor now in that controller's slot and the owner of the underlying
texture can all change independently. We can now test the differences
at specific waits, in both a normal continuation and an interrupted one.

## Accounting

| Measure | Merged intake | Proposal | Change |
|---|---:|---:|---:|
| Exact / maintained functions | 2,233 / 2,233 | 2,253 / 2,253 | +20 exact |
| Exact bytes of 811,908 | 705,036 | 721,472 | +16,436 |
| Matching coverage | 86.8369% | 88.8613% | +2.0244 pp |
| Descriptive / address-derived names | 900 / 1,333 | 1,018 / 1,235 | +118 / −98 |
| Established | 826 | 947 | +121 |
| Partial | 188 | 196 | +8 |
| Unclassified | 1,219 | 1,110 | −109 |
| Established bytes | 275,352 | 323,632 | +48,280 |
| Partial bytes | 72,808 | 80,796 | +7,988 |
| Unclassified bytes | 356,876 | 317,044 | −39,832 |
| Types / fields / signatures | 74 / 342 / 134 | 92 / 431 / 215 | +188 facts |

The 98 renames cover 33,880 previously matched bytes. All new names are
descriptive. Among existing matches, 94 moved from unclassified to
established, 15 to partial and eight from partial to established.
Of the new bodies, 19 are established and one is partial. Established
and partial now cover 44.86% and 11.20% of matching bytes respectively.
These measures have different denominators from binary coverage.
See the [review standard](../../../semantics.md), [rename proofs](../../../../config/semantic-renames.tsv),
[semantic history](../../../../tracker/records/semantic-history.tsv) and
[matching history](../../../progress-history.tsv).

### What entered the ROM

All entries are global unless labeled Fire. Addresses are N64 USA Rev. 0.
Counts are whole, exclusive intervals in the [manifest](../../../../config/functions.tsv).
Linked vectors, external SDK bytes and experimental C receive no credit.

| Entries | Count | Bytes | Evidence and question resolved |
|---|---:|---:|---|
| 80061700 | 1 | 2,116 | [Model grid](omega13-model.md) · who is sampled at cleanup and how 128 nodes are drawn |
| 800604CC | 1 | 912 | [Contact burst](omega13-lifetime.md) · the successor store and the child's debit |
| 80045774, 80045C10, 800476C0, 80048228 | 4 | 2,736 | [Projectile transfer](omega13-lifetime.md) · installation, lifetime after detach and same-pass reuse |
| 80040D08 | 1 | 740 | [Kind-12 defeat](omega13-ice.md) · staggered spawns and inherited arguments |
| 8004FA74 | 1 | 752 | [Contact reaction](omega13-contact-effects.md) · independently bounded, caller still unknown |
| 8003B340 | 1 | 1,828 | [Earth and Fortress hazards](omega13-hazards.md) · paired playback and hit state |
| Fire 802EEF98, 802EF538 | 2 | 2,456 | [Player](omega13-audio.md) and [opponent](omega13-stages.md) wall scans, shared geometry and sound lifetime |
| 8008B430, 8008CFD0, 8008D160, 8008D2F0 | 4 | 2,308 | [SI pulse setup](omega13-audio.md) · requests, retries and scheduling |
| 8008CB60, 8008CED0, 8008C260 | 3 | 1,724 | [Controller Pak](omega13-audio.md) · port state, ID handling and banked transfers |
| 800936D4, 80093AA0 | 2 | 864 | [PIF packers](omega13-blocks.md) · two callers share a 64-byte buffer |

The nine independent library candidates occupy 4,896 bytes disjoint from
all three SDK catalogs. Neighboring verified routines supply names and
entry evidence. Library provenance remains provisional for these nine.
No donor source was imported. For 8004FA74 the evidence includes the
ordered calls of **three** adjacent N64 and PS1 bodies, independent
extents, four paired executions and 32 N64 pressure cases. There is no
known static invocation of the middle N64 body. Its purpose remains partial.

## Contracts with consequences beyond the matched bodies

### Separate the slot, the occupant and the resource

* **Late lookup.** [80061700](omega13-model.md) retains a controller
  address through 60 waits. It samples the actor then present, including
  its kind. In forced reuse, a kind-11 replacement survives and a kind-10
  replacement can be removed. The inherited actor word is a different
  observation. The source needs a readable actor pointer at cleanup.
  A retained pool address alone cannot guarantee that property.
* **Actual successor.** [800604CC](omega13-lifetime.md) reads the current
  next link after cloning. An old successor may receive the write on
  failure. Even a successful child can exit without debiting the counter
  if it lacks an actor. With forced replacement a child debited the new
  occupant from seven to six. This explains the wait without adding a
  synthetic completion or assigning responsibility to the wrong process.
* **Snapshot plus live reference.** [Ice Clone](omega13-ice.md) particles
  retain a position while a later child can read facing through a released
  actor link and then acquire that very slot. [Disarm and projectile
  traces](omega13-lifetime.md) distinguish a posted restart from an entry
  already run. Controller +648 requires a separate publication after
  the request. Controller, actor and texture shortages each defeated it
  in the 80045A0C fixture.
* **Opposite reset order.** At [Temple → Wind](omega13-stages.md) the
  cache had cleared while the actor was listed and the backing slots
  were busy. In a [conditional nested quit](omega13-companions.md#isolating-a-live-resource-owner)
  the actor pool reset first, then title initialization freed slots
  while a cache reference remained. The helper never executed its own
  release. On ordinary rejoin in the control it finished and released
  exactly once. This uses one real effect entry, 31 synthetic sleepers
  and supplied input ordering. The eight stage handoffs stop at next
  loader entry. Neither observation proves a lasting resource leak.
  [XI's ordinary-input evidence](../11/omega11-lifetime.md) remains distinct.

### Follow the value that selects the response

[Damage](omega13-damage.md) is in/out state. Keeping the same halfword
across hits can compound reductions or retain zero. At difficulty 2,
Formula can change 8 to 4 or 4 to 2. Only 4 selects one particular Earth
reaction, even when health reaches zero. The throw path instead reads
its amount before damage. One declaration now serves 35 caller files
and the implementation. Changing two caller-side signed calculations
broke the compiler comparison, so the signed load and spike arithmetic
remain explicit.

[Paired animation](omega13-animation.md) gives the two participants
different roles for +718. Advancing a partner can temporarily borrow
its cursor and actor context. Swapping list order alone changed the
victim's release dispatch from pass 39 to 40. [Wind movement](omega13-path.md)
also shows why a failed call is insufficient evidence of unchanged
state. An unsuccessful path attachment can commit both parameter words.
The [floor and companion](omega13-companions.md) tests connect that wider
movement work to model placement. A span query tests the outer endpoints,
while the [secondary sprite sampler](omega13-lifetime.md) uses a different
selection rule over the same 184-byte rows.

The [contact projections](omega13-collision.md) read a shared six-word
region with a part index, four extents and a facing-dependent X bias.
The index selects a 0x48-byte pose. Earth, Bridge, Fortress and the
shared reader use their own active tables and scales. The source audit
found a scalar/array disagreement at 800A4C80. Resolving it through
the consumer and two independent strides preserved all 25 functions
in the directly edited C units. Another discovery was a direction
inherited from stack storage when the XY normalizer writes nothing.
A clean-room host port would need to model those inputs explicitly.
In three synthetic reversal tests frame 1 wrapped to the stream limit
and the decoder read into the neighboring stream inside the backing
file. Natural velocities producing that timing remain unverified.

[Sound and accessory probes](omega13-audio.md) checked 564 descriptor
rows, 18 track setups and 130 attenuation cases. In the banked Pak
fixture a 64-block read tried 24 mirror writes, with injected mirror
errors ignored. A recursive probe can retain stale port status.
These are stock routines with supplied device responses. They do not
establish hardware timing, corruption frequency or audible output.

## Independent review required

The [site catalog](../../../../config/target_access.tsv) adds eight units containing
11 new bodies and five units with edits to already exact code. The new
bodies account for **11,540 bytes**, 18 volatile and 12 delay-slot
expressions. The existing five affected bodies span 2,768 bytes and add
19 volatile and two delay-slot expressions with zero new credit.
The 14 delay stores follow 13 calls and one conditional branch. The
volatile set includes five reads. Verify each effective address, width,
value, order, failure path and absence of unsupported follow-on use
against the linked instruction. The site documents above give the
individual probes. A writable low page and a protected one test different
outcomes. Neither predicts actual hardware behavior. No checks were
added to rescue a failed allocation.

Without the new bodies requiring that review, the arithmetic subtotal
would be 2,242 functions and 709,932 bytes. This is a sensitivity
calculation only. The full proposed build is the one tested.

## Withheld work and stopping decision

Five isolated GCC reconstructions now match **6,856 bytes**. Each
remains outside the manifest and has a separate repeatable command.

| Scope and entry | Bytes | Evidence still needed |
|---|---:|---|
| [Global 800304C0](omega13-animation.md) | 2,520 | Tokens 11 and 16 can proceed past a failed actor allocation to copies, insertion and companion accesses. Prove capacity at those sites or account for the full continuation. |
| [Earth 802EF3F0](omega13-stages.md) | 2,036 | Slot 6 feeds insertion and animation at a delayed encounter gate. The startup free count cannot bound that demand. |
| [Earth 802ED05C and 802ED364](omega13-stages.md) | 1,864 | Failed child cleanup can read IDs through zero. Deliberately seeded low memory caused release of the live parent's resources. |
| [Temple 802EF6DC](omega13-stages.md) | 436 | A writable first store proceeds to insertion with a zero actor. A separate two-holder fixture also demonstrated reuse of a freed palette handle. |

The [9,520-byte strike routine](omega13-collision.md) improved from
9,496 to 9,512 compiled bytes and from 201 to 178 aligned instruction
edits. It now matches both Y reload pairs with the correct registers
and retains 108 ordered calls. The eight-byte length difference is a
poor measure of the remaining work. The lifetime of vertex addresses,
a second source-pointer load and callback exits still differ. A local
exit fix made the combined code too long. [Ice Clone](omega13-ice.md)
still differs at two instructions. Local binding fixed the reload but
displaced both multiply-high results and their consumers. Experiments
with bound lifetimes and volatile spills did not improve the trade.

The fresh [disjoint audit](../../../../tools/gap_audit.py) places 8,112 bytes
in the anchored and contract-review groups combined, below the 9,248
needed. Those groups are an investigative ordering, with no guarantee
of admissibility. Held roots account for 35,324 exclusive flow bytes.
Flow can omit detached tails and shared instructions. Use the reviewed
trial extents for individual comparisons. For example, 8003B340
required checking 13 words beyond its preliminary flow extent.

Further flag or register permutations now have a lower expected return
than tracking which live instance can reach a particular use. Five
exact withheld trials, unbounded WESS selector shifts and failed
post-wait publication are concrete reasons to stop this batch here.

## Verification and provenance

The [integration checkpoint](https://github.com/smeagol44/MKMSZ-Decomp/commit/20275565e116cedceb79bdb331a1b2aa0a2e9ab4)
has tree `e9dffbc6a74d1695accc82cd96350afe9e87f35e`. The private
comparisons use these production inputs. Subsequent changes concern
the conditional inventory replay, reports and tracker receipts.
The [build instructions](../../../targets.md) identify the compiler inputs.
The [canonical Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/tree/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki)
and [Ghidra export](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv)
guided entry selection and record interpretation. Historical Midway
comparisons in [Omega VIII](../08/omega8.md) supply context. No fresh symbol
transfer from a donor, cross-platform address assumption or new PS1
disc rebuild is claimed. The private unpacked PS1 ZIP has SHA-256
`932790e05011acd0560ac490fa6a6930d17e6781d09e2965beb672a6bab576b2`.

* All three 16 MiB ROMs passed byte comparison with the stock USA Rev. 0
  image, SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  Mixed and external SDK reports agree, SHA-256
  `52f922e2734c0cc9320f6f22810a673a147eb1b972d6af346501f3b35abfaaf8`.
  All 2,233 scoped intake rows and all 1,960 pinned rows survived.
  Intake report SHA-256 `df180e122570b95643f57baa9bc9faaf430f192462dcc4b347141e0ed0579d0a`.
  The external library checkout was `e24c836796df4bf520ff8b11a5c9d2cea3a66cbd`.
* Census, switch catalog, label vectors, selector checks, subsystem
  assignments, register inventory, prior audit and dashboard passed.
  The subsystem check caught seven unassigned additions before submission.
  All 33 target-access units recompiled exactly, with 22 site probes
  plus the low-access handler check. The ten conditional contact traces,
  partner replay, frame loop and synthetic Lua 5.4 controller-pool
  tests passed. These are bounded observations. No new full-system boot,
  hardware run or naturally occurring nested quit is claimed.
* All 3,332 paired inventory and 65,536 animation period cases passed,
  along with ten PS1 analysis and correspondence tests. The 31 changed
  or new trace scripts and the three supplementary controls below passed.
  They overlap other checks. Counting them as independent scenarios
  would overstate the evidence.
* All 291 tests passed locally and in the [media-free workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50789732348).
  The [tracker workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50789732538)
  validated the proposed desktop and mobile views. Existing controls
  represent these results separately. We refreshed both histories, the
  review inventory, [receipts](../../../../tracker/records/evidence.json), census
  and dashboard without adding an aggregate completion score.
* GCC 14.2.0 and pycparser 3.00 report 99 signature groups for review
  (formerly 112), 54 of 1,577 object groups (formerly 56 of 1,565), 22
  unresolved object names and seven duplicate groups. No new declaration
  conflict survives. The host checks reject 18 of 1,288 units at 32 bits
  and 979 at 64 bits. Strict alignment warnings rose from 428 to 457 at
  32 bits. Target storage, retained stack values, big-endian halfwords,
  o32 pointers and slot reuse need explicit modeling on a host.

### Repeat the cumulative checks

Use a clean worktree, preserving the intake compiler and source audit
reports outside it. Set the private inputs per [targets](../../../targets.md).
The Lua fixture ran locally through the Lua 5.4 shared library.

```sh
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$INTAKE"
python3 tools/verify_growth.py "$OMEGA6_REPORT" --omega6
make asm ROM="$ROM"
python3 tools/selector_contract.py "$ROM"
python3 tools/switch_data.py "$ROM" | cmp - config/switches.tsv
python3 tools/switch_scan.py "$ROM"
python3 tools/gap_audit.py "$ROM" --goal 90
python3 tools/coverage_map.py "$ROM"
make quality AUDIT_BASE="$INTAKE_AUDIT"
make target-access ROM="$ROM" PS1="$PS1_ZIP"
python3 tools/run_trace.py partner_reload "$ROM"
python3 tools/run_trace.py contact_commands "$ROM" --compare
make behavior ROM="$ROM" PS1="$PS1_ZIP"
make ps1-test
make test
lua5.4 tests/bizhawk/controller_pool_test.lua
python3 tools/semantics.py
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
```

For the additional controls and changed probes, use the original merge
base and this PR tip. Run this in Bash from a checkout of the proposed tree.

```bash
set -e
export PYTHONPATH=tools
for probe in $(git diff --diff-filter=AM --name-only 58437a9 HEAD -- 'tools/traces/*/trace_*.py') \
             tools/traces/platform/trace_frame_loop.py tools/traces/stages/trace_fire_freeze.py tools/traces/platform/trace_save_stride.py
do
    case "$probe" in
        *contact_effects.py|*save_stride.py) python3 "$probe" "$ROM" "$PS1_ZIP" ;;
        *contact_bounds.py|*fire_freeze.py) python3 "$probe" "$ROM" --compare ;;
        *) python3 "$probe" "$ROM" ;;
    esac
done
```

## Recommendation for Omega XIV

Start with the [compiler loop dump](omega13-collision.md#excluded-strike-reconstruction)
for 8002BADC. Compare the address of vertex 7 and the live translation
base across both loops before register allocation. Reject any local
improvement that changes the paired transform or clone ordering. That
single body could cross 90% if both the compiler and access evidence
close.

In parallel, measure peak live **actor** demand at animation commands
11 and 16 and the delayed Earth encounter. Tag allocation generations
and record the chain of custody through the first subsequent wait.
Include interruptions, helper actors, borrowed bounds and unreleased
slots. A trace that disproves a proposed bound is useful even if it
adds no coverage. Prioritize these observations over another blind
permutation sweep. See the [handoff](../../../omega-handoff.md) for the first
checks and the [roadmap](../../../roadmap.md) for separate runtime questions.
