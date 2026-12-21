# Controller decisions and action restarts

## A live indirect caller

The [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
and the corresponding Ghidra entry point to the PRIS armed-grunt aim selector.
The [N64 test](../../../../tools/traces/combat/trace_grunt_aim.py) resolves each of the twelve
combinations of four distance tables and kinds 0x15–0x17. It supplies the
one-based random result to stock 80007914 and stops at each indirect
destination. All lists reach **8000C6D8**. Only the first two lists for
kind 0x15 have a second choice. These lead to 80004E4C and 8000C958.

[The selector](../../../../src/n64/resident/ai/grunt_aim.c) shifts the signed horizontal difference
before checking which actor is farther right. At a separation of one
subpixel the run can therefore be one or zero. Zero or a magnitude of at
least 450 restarts at 8000C600. Within range, the numerator still has
eight fractional bits. Division truncates toward zero.

| Signed slope | Next action |
|---|---|
| Outside −511…511 | Skip restart, call 8000B830 |
| −511…−129 | 8000C688 |
| −128…128 | 8000C628 if the player test returns 0x8000 in its low half, otherwise 8000C600 |
| 129…511 | 8000C6B0 |

The probe covers 864 synthetic combinations, including fractional edges,
equality, both player-test results and four controller classes. Only
classes 2 and 3 append the prior entry. The new entry goes to +8 and
+6F0 and the two stack slots receive controller +620. These are
[restart](../../../../src/n64/include/restart.h) values. New children start at +628.
The probe stops before the jump and assumes room in the saved-entry
array. Positions are in ordinary stage range, not opposite signed-word
extremes. No projectile hit or AI frequency is inferred.

The four destinations lead through [wrappers](../../../../src/n64/resident/combat/action_sequences.c)
to 80043B18. That routine passes two words and the actor kind to the
0x806 child by **inheritance**, then copies fields from a 40-byte record
directly through the clone result at 80043BE0. It also writes through a
second clone result at 80043D54 under kind 0x18 and player action 0x610.
Neither allocation has a general success proof. The selector itself
performs no allocation.

## Independent boundaries for eleven decisions

The [previous holds](../../tasks/task8c-handoff.md) include 80007D08 despite its
self-reference. The apparent 80009420 literal inside an asset is still
excluded as evidence. We used the cross-build criterion from that
report, with both images authenticated by the existing loaders. We
found no live caller for these eleven. Each name is descriptive.
Each contract is partial. None is needed to establish another by
assuming that the new C runs correctly.

| N64 resident | PS1 executable | Independent check |
|---|---|---|
| 80007D08 | 8001A840 | Self-entry, action 0x309, stream 0/33, kind-indexed rate, wait/poll order, timer including long period |
| 800085F0, 80008604 | 8001B1DC, 8001B1F4 | Two distinct copies of the same getter in both layouts |
| 80008618 | 8001B20C | Facing bit conditionally copies the next word over the getter slot |
| 800086BC | 8001B2D8 | Second constant decision between signed phase test and height wrapper |
| 80008738 | 8001B364 | Same constant between height and 0x503 tests |
| 8000877C | 8001B3A8 | Linked controller halfword equals two |
| 800087F0 | 8001B41C | Related actor kind compared to low half of argument |
| 80008A8C | 8001B6BC | Absent, same or zero-action player returns the affirmative code |
| 80008E74 | 8001BAD0 | Empty return between the +698/+694 transfer and a fallback wrapper in both images |
| 80009420 | 8001C044 | Signed wrapped magnitude threshold 0x1E147. N64 calls its sampling helper twice. PS1 calls once. |

[The test](../../../../tools/traces/combat/trace_decision_pairs.py) checks all 15 consecutive
function boundaries from the repeated getters through the actor-kind
test, with PS1 load delays and separate controller offsets. The N64
census must show single closed ranges without shared bytes, interior
targets or open edges. Return placement alone does not identify a
function. In particular, the empty return sits between the same
two-word transfer and a call to the same fallback as the rate action on
each machine. We have no evidence that its return register is consumed.
The stream checks provide the selector, wait, poll and final transfer
as services and execute the rate logic in each image. Other comparisons
execute the predicates with synthetic records. For the magnitude test,
the sample at 80008650 copies the related actor's +18 word into arg0.
All three N64 users test the sign. The signed definition now agrees
with the two existing declarations. Negation wraps at INT_MIN.

```sh
make census
python3 tools/run_trace.py grunt_aim "$ROM"
python3 tools/run_trace.py decision_pairs "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" grunt_aim controller_decisions segment_wp_80008650 decision_ranges segment_wp_80009528
```
