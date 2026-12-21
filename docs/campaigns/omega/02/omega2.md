# Absolute Zero · Operation Omega II

[First campaign](../01/omega.md) · [Technical coordination](https://github.com/smeagol44/MKMSZ-Decomp/issues/68) · [Dashboard data](../../../progress-history.tsv)

The last merged tree at intake was 98372be (#75). The target adds
15 points on the same disjoint 811,908 mapped CPU bytes. That means
121,786.2 bytes, rounded up to 121,788 at instruction granularity.
The first qualifying numerator is **565,732**. Each row describes a
branch snapshot. Only accepted changes count toward merged main.

| Snapshot | Added functions | Added bytes | Exact functions | Matching bytes | Coverage | Still needed |
|---|---:|---:|---:|---:|---:|---:|
| Main at #75 | 0 | 0 | 1,745 | 443,944 | 54.6791% | 121,788 |
| [#76](https://github.com/smeagol44/MKMSZ-Decomp/pull/76) [Audio](omega2-tracks.md) | 15 | 5,072 | 1,760 | 449,016 | 55.3038% | 116,716 |
| [#77](https://github.com/smeagol44/MKMSZ-Decomp/pull/77) Six stage banks | 9 | 10,060 | 1,769 | 459,076 | 56.5429% | 106,656 |
| [#78](https://github.com/smeagol44/MKMSZ-Decomp/pull/78) Resident graphics and actions | 9 | 9,760 | 1,778 | 468,836 | 57.7450% | 96,896 |
| [#79](https://github.com/smeagol44/MKMSZ-Decomp/pull/79) Contact and stage hazards | 7 | 7,484 | 1,785 | 476,320 | 58.6667% | 89,412 |
| [#80](https://github.com/smeagol44/MKMSZ-Decomp/pull/80) Audio queue and parameters | 18 | 2,728 | 1,803 | 479,048 | 59.0027% | 86,684 |
| [#81](https://github.com/smeagol44/MKMSZ-Decomp/pull/81) Startup and stage actions | 16 | 10,104 | 1,819 | 489,152 | 60.2472% | 76,580 |
| [#82](https://github.com/smeagol44/MKMSZ-Decomp/pull/82) Paths and commands | 8 | 7,496 | 1,827 | 496,648 | 61.1705% | 69,084 |
| [#83](https://github.com/smeagol44/MKMSZ-Decomp/pull/83) Bank loading | 9 | 4,056 | 1,836 | 500,704 | 61.6700% | 65,028 |
| [#84](https://github.com/smeagol44/MKMSZ-Decomp/pull/84) Sprite rendering and encounters | 7 | 9,264 | 1,843 | 509,968 | 62.8111% | 55,764 |
| [#85](https://github.com/smeagol44/MKMSZ-Decomp/pull/85) Switches, motion and Continue | 7 | 5,388 | 1,850 | 515,356 | 63.4747% | 50,376 |
| [#86](https://github.com/smeagol44/MKMSZ-Decomp/pull/86) Synthesis and sequence loading | 10 | 3,820 | 1,860 | 519,176 | 63.9452% | 46,556 |
| [#87](https://github.com/smeagol44/MKMSZ-Decomp/pull/87) Bridge attacks and Pause | 5 | 3,512 | 1,865 | 522,688 | 64.3777% | 43,044 |
| [#88](https://github.com/smeagol44/MKMSZ-Decomp/pull/88) Actor motion and Bridge triggers | 2 | 4,048 | 1,867 | 526,736 | 64.8763% | 38,996 |
| [#90](https://github.com/smeagol44/MKMSZ-Decomp/pull/90) Voice playback and private statics | 13 | 3,984 | 1,880 | 530,720 | 65.3670% | 35,012 |
| [#91](https://github.com/smeagol44/MKMSZ-Decomp/pull/91) Earth, Bridge and actor bounds | 5 | 4,840 | 1,885 | 535,560 | 65.9631% | 30,172 |
| [#92](https://github.com/smeagol44/MKMSZ-Decomp/pull/92) Track commands and initialization | 15 | 4,156 | 1,900 | 539,716 | 66.4750% | 26,016 |
| [#93](https://github.com/smeagol44/MKMSZ-Decomp/pull/93) Selector and stage opponents | 6 | 4,856 | 1,906 | 544,572 | 67.0731% | 21,160 |
| [#94](https://github.com/smeagol44/MKMSZ-Decomp/pull/94) Synth timing and voice updates | 17 | 1,760 | 1,923 | 546,332 | 67.2899% | 19,400 |
| [#95](https://github.com/smeagol44/MKMSZ-Decomp/pull/95) Save flow, decoder and audio frames | 12 | 7,076 | 1,935 | 553,408 | 68.1614% | 12,324 |
| [#96](https://github.com/smeagol44/MKMSZ-Decomp/pull/96) Pose, glyph and gate updates | 19 | 9,948 | 1,954 | 563,356 | 69.3867% | 2,376 |
| [#97](https://github.com/smeagol44/MKMSZ-Decomp/pull/97) Scene parsing and audio delay | 6 | 3,648 | 1,960 | 567,004 | 69.8360% | 0 |

## Checks

Use the [build setup](../../../../README.md#build) with a local verified USA Rev. 0
ROM and the pinned ultralib checkout. Run the following in separate,
clean checkouts of the starting revision and each snapshot. Use a
different directory for each concurrent job so the compiler, linker
and tests never share temporary paths.

```sh
make census
cmp config/census.json build/census.json
make test
make verify
python3 tools/progress.py --census
cp build/functions-O2.json ../mixed-report.json
make verify-sdk
cmp ../mixed-report.json build/functions-O2.json
python3 tools/progress_dashboard.py --check
# On 98372be only, save the comparison baseline outside the checkout.
cp ../mixed-report.json ../omega2-base.json
```

On each subsequent revision omit the last copy and run
`python3 tools/verify_growth.py ../omega2-base.json`. For the target
check add `--points 15`. Compare against the preceding report as well.
The original 1,747 rows include both assembly fallbacks. All existing
rows and digests must be preserved. Each of the three outputs must equal
the original SHA-256
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
Only exact C code enters the gain. The ROM checks establish binary
identity without running the game.

## Ownership and holds

The [previous holds](../01/omega.md#open-work) carry forward. Respect the
separate Opus work at 80025ED4 and 80056A8C and [the pending WESS
boundary review](https://github.com/smeagol44/MKMSZ-Decomp/pull/22).
The collision core at 8002BADC calls the controller allocator on two
paths and writes through the returned pointer. Its 9,520 bytes stay
outside the count pending the same [allocation proof](../../tasks/task13.md).

### Stage batch · #77

[Bridge](omega2-ice.md) adds 2,740 bytes, [Water and Temple](omega2-wave.md)
add 2,448 and [Fire and Wind](omega2-flame.md) add 1,876.
[Earth and the resident reaction](omega2-earth.md) add 2,996. The
Fire sequence uses the established single-function debug profile.
The change to 800627B0 accounts for its fifth argument. The moving
record view is shared with 800366B4. Both retain their earlier code.

### Rendering and actions · #78

The three [draw callbacks](omega2-resident.md) add 5,260 bytes. The
[page sequence and lighting](omega2-combat.md) add 1,424, the
[stage processes and inventory display](omega2-ice.md) add 1,880,
and the [Earth exit](omega2-earth.md) adds 1,196. The queue node
and cursor declarations now cover all three kinds and six prior
functions. Only the callbacks themselves contribute new bytes.

### Collision and contacts · #79

[Fire](omega2-flame.md) adds 3,428 bytes in two processes that
increment incoming registers. [Temple](omega2-wave.md) adds 1,392.
[Resident collision and contact](omega2-combat.md) add 2,664.
The two Fire functions and 8004F468 account for 3,996 constrained
bytes. The Fire counters retain their unknown initial phase. Both
are captured with zero-instruction constraints, as in
[the Wind process](../../tasks/task10-wind.md). The contact launch instead
binds an initialized local for the last call.

### Audio transport · #80

The [parameter and driver notes](omega2-parameters.md) identify 18
IDO functions totaling 2,728 bytes. The opcode 11 receiver and slot
walk match. The two routines containing variable shifts remain in
assembly, excluding 1,232 bytes. The unsigned division evidence
resolves the earlier 80083CC4 hold. No queue payload was expanded,
initialized or assumed safe to construct on the unresolved Fire path.

### Startup and actions · #81

The [Fortress startup](omega2-resident.md) adds 3,496 bytes.
[Audio initialization and sample DMA](omega2-audio-boot.md) add
2,656. [View and motion helpers](omega2-resident-motion.md) add
1,232. [Bridge contact and the inventory bar](omega2-ice.md) add
1,560. The [encounter walk](omega2-earth.md) adds 1,160 constrained
bytes. The incoming s1 value is left unspecified and captured in place.

### Paths and commands · #82

[Attachment and derivative sampling](omega2-combat.md) add 2,756 bytes.
The [enemy command interpreter and Fortress action](omega2-ice.md)
add 1,644 bytes. [Earth decision](omega2-earth.md) closes a 920-byte
gap from Omega I. The [two reaction loops](omega2-reactions.md) and
[Wind source process](omega2-wind-sources.md) account for all 2,176
constrained bytes in this checkpoint.

### Bank loading · #83

[SN64 loading and stream operations](omega2-audio-boot.md) account
for nine IDO functions and 4,056 bytes. The original duplicate load
inside 8007E31C is included in the function extent. The shared sequence
layouts now cover both the producer and the parameter handlers.

### Sprite rendering and encounters · #84

[Sprite projection, band emission and color scaling](omega2-resident.md)
add 5,160 bytes. The [Earth and Prison processes](omega2-earth.md)
add 4,104. The color scaler and both processes use explicit register
constraints (4,408 bytes). Three previous callers use the shared
renderer declarations.

### Switches, motion and Continue · #85

[Shinnok and contact](omega2-combat.md) and the
[save dispatcher](omega2-ice.md) add 1,972 bytes. Their two relocated
switch vectors move 56 bytes from binary passthrough to reconstructed
data. Neither contributes to the gain. [Motion](omega2-motion-inputs.md)
and the [Continue panel](omega2-continue.md) add 3,416 bytes.
The two motion inputs, 8002E538, the save predicate and the Continue
panel use register constraints (4,408 bytes).

### Synthesis and sequence loading · #86

The [boot and SSEQ evidence](omega2-audio-boot.md) accounts for ten
IDO entries and 3,820 bytes. The bounded initialization check covers
both refresh modes. The second skipped stack load uses the same
census checks as the bank loader with a distinct branch and frame
offset. Unreferenced after-return roots remain excluded.

### Bridge attacks and Pause · #87

[Two resident attacks and their class 0x15 process](omega2-earth.md)
add 1,988 bytes and establish the Bridge context for 8006D204.
The [pause callback](omega2-resident.md) adds 1,128 and
[actor placement](omega2-local-position.md) adds 396.
The first attack and actor placement are constrained (1,260 bytes).
No attack depends on a successful clone to store its result.

### Actor motion and Bridge triggers · #88

[Actor movement and drawing](omega2-resident.md) adds 3,388 constrained
bytes. The [Bridge scanner](omega2-ice.md) adds 660. The entire incoming
stack word at sp+98 is retained in 80017F80, including on paths where
the floor helper leaves it unwritten.

[Allocator follow-up](omega2-clone-stores.md) compares valid and empty
lists and write protection at eight original call sites. It also checks
the Sektor smoke reserve implementation. None of these held callers is
included in the gain.

### Voice playback and private statics · #90

The [second audio driver](omega2-voice.md) adds 3,984 bytes in 13
functions. The [private static placement rules](../../../engineering/ido-bss.md) check
the IDO object and its linked memory addresses. NOBITS storage and
section padding add no ROM bytes. The text and prior-digest checks
remain unchanged.

### Earth, Bridge and actor bounds · #91

[Encounter activation, contact responses and the Bridge pose exchange](omega2-earth.md)
add 4,052 bytes. [Actor culling](omega2-actor-culling.md) adds 788 bytes.
The Earth gate and the pose exchange account for 1,476 constrained bytes.

### Track commands and initialization · #92

[Fourteen first-driver callbacks](omega2-events.md) and
[the second driver initializer](omega2-voice.md) add 4,156 bytes.
The storage checks apply to seven additional IDO functions. None
of the unreferenced range-seek handlers enters the count.

### Selector and stage opponents · #93

The [character selector and loader](omega2-resident.md) add 1,140
bytes. [Stage 7 setup](omega2-combat.md) adds 1,488 and the
[Bridge attack](omega2-ice.md) adds 1,004. These four entries use
register constraints. The [Prison image process](omega2-prison.md)
resolves the third texture group, adding 428 bytes. The
[region check](omega2-earth.md) adds 796 using paired coordinate
locals.

### Synth timing and voice updates · #94

[Timing, arena and lists](omega2-synth.md) add 572 bytes and
[voice updates](omega2-synth-updates.md) add 1,188. All 17 are local
reconstructions. The assembler option is allowlisted per GCC unit,
with synthetic checks for swapped and unswapped branches. The external
SDK selection is unchanged.

### Save flow, decoder and audio frames · #95

[Retrace input](omega2-resident.md), the [stage save path](omega2-ice.md)
and the [fighter decoder](omega2-combat.md) contribute 4,016 constrained
bytes. The nine-slot save vector adds 36 bytes of reconstructed data
separately. [Uppercut particles](omega2-earth.md) add 780 bytes.
The [Prison camera callback](omega2-prison.md) adds 236.

[Paused voices](omega2-resume.md) add 580 bytes. The [synthesizer frame
and initialization](omega2-synth-frame.md) add 1,464 local bytes. The
subsystem report distinguishes these library candidates from the game
sequencer. No external code is credited.

### Pose, glyph and gate updates · #96

[Strike overlap and both packed pose directions](omega2-earth.md)
add 3,576 constrained bytes. The [view transform](omega2-combat.md)
and [two-pass glyph mapper](omega2-ice.md) add 2,136 bytes.
[Prison gates](omega2-prison.md) add 2,340 with a ten-frame package
bound. [Thirteen filter and command functions](omega2-synth-filters.md)
add 1,896 local bytes, including 468 with constraints.

### Scene parsing and audio delay · #97

The [scene and geometry parser](omega2-resident.md) contributes
2,080 constrained bytes. The documented static check covers all
17 stock scene inputs. [Five delay helpers](omega2-synth-delay.md)
add 1,568 local bytes. Their call sites are in the optional audio
path. The boot setup selects mode zero.

## Cumulative result for review

The stack adds **215 exact functions and 123,060 bytes** over #75,
a gain of **15.1569 percentage points**. The resulting 567,004 bytes
clear the instruction-aligned target by 1,272. The numerator includes
only matching implementations in the local mixed build. Both original
assembly fallbacks remain, totaling 648 bytes. The two #80 shift-count
holds (80080ADC and 80082B7C, 1,232 bytes) remain assembly-only.
The 14 production batches after #82 add 133 exact functions and 70,356
bytes over the corrected merged #82 baseline. The review-only #89 pilot
is not part of the integration.

| Location | New exact functions | New matching bytes |
|---|---:|---:|
| Resident | 195 | 102,112 |
| Bridge | 5 | 5,028 |
| Earth | 2 | 2,976 |
| Fire | 3 | 4,992 |
| Fortress | 1 | 428 |
| Prison | 2 | 2,576 |
| Temple | 3 | 1,740 |
| Water | 2 | 2,100 |
| Wind | 2 | 1,108 |
| **Total** | **215** | **123,060** |

### What transferred across functions

The 38 functions larger than 1 KiB contribute 63,488 bytes. The
largest is the 3,496-byte routine at 8001205C. Following the stage
callers, scene packages and draw callbacks provided bounds and
shared record layouts. The motion and combat group alone adds
31,324 resident bytes.

The compiler split is 123 GCC functions (96,008 bytes) and 92 IDO
functions (27,052 bytes). Following the two audio drivers and
checking private storage made the IDO batch possible. The GCC debug
profile covers six additions (8,756 bytes). The per-unit assembler
branch scheduling option covers 35 (6,552 bytes). These profile
counts overlap the subsystem totals. Across the campaign, 33 entries
use register or scheduling constraints (36,044 bytes). The other
182 add 87,016 bytes. The 39 locally reconstructed audio library
candidates account for 6,688 bytes. No external SDK bytes are added.

### Remaining evidence gaps

The [Bridge clone pilot](https://github.com/smeagol44/MKMSZ-Decomp/pull/89)
is independent of this stack. Its 1,192-byte comparison contributes
zero bytes here. [The synthetic exhaustion checks](omega2-clone-stores.md)
establish attempted stores on forced empty pools. Natural reachability
and a hang on hardware remain unconfirmed. Keep the Task 13 holds
in force pending review.

Other unpromoted leads include the frame loop at 80012E04, matrix
scheduling at 8002732C and the incoming s3 on unrecognized modes at
8001A60C. The synth pull starting at 80090FD0 still needs the
80091004 ownership split resolved. Recheck the effective base and
tree after each squash before taking the next PR.
