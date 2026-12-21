# Omega XIII · Who owns the animation cursor?

## Reproduction and provenance

```sh
python3 tools/run_trace.py script_contracts "$ROM"
python3 tools/workbench.py --rom "$ROM" check global 800304C0 80030E98 \
  experiments/omega13/global_800304C0.c --ld experiments/omega13/animation.ld --diff
```

Use the research dependencies and pinned GCC 2.7.2. The first command
runs bounded stock instructions. The second compiles an independent
**excluded** interpreter, 2,520 bytes exact with its dispatch vector.
The compiler needed distinct controller snapshots for the first word,
placement and helper initialization, signed narrowing before passing Y,
and the original per-channel store order. This resolves the compiler
question only. Neither its text nor the switch words enter new coverage.

The starting points were the [fighter grammar](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Data-Structures-and-Encodings.md#fighter-animation-script-grammar),
[throw registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Function-Registry.md)
and [N64 annotations](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv).
All names are descriptive. Values below are hexadecimal except dispatch
indices and counts. No test establishes natural encounter timing.

## A throw across context switches

The dispatcher replay uses two allocated controllers, file 87 for both
actors and entry 8005B208. The two list orders differ only in which
controller is designated as caster. The harness supplies voice, pan and
palette reset results at 80064B00, 80064FA4 and 80034658. The dispatcher,
waits, context switches, animation, alignment, draw order and replacement
entries run from the ROM. Dispatch zero is the first pass. The probe
stops at the release callback or the return-to-control entry.

| Stage | Caster | Victim |
|---|---|---|
| 8005BC8C | Links both ways, selects primary 23, saves the target actor at +714 and its primary 26 cursor at +718 for this non-player target | Gets the reciprocal actor and controller links and flag 100 on its actor |
| 8005BB84 → 8005BEA0 | Sets action 504 and installs the hold | +718 gets the **action token** 504. Stack restarts at +620. 8005BBD8 waits at least once, then compares this word to the linked action |
| 800318E4 | Advances its own actor first. Lends +718 to the linked controller and passes +714 as the explicit actor for the second advance | Old +6E4 is restored before returning. The second result controls 80031108, even when the first stream terminated |
| 8005BB30 | Passes a process entry in a0, clears actor flag 100 and transfers the advanced +718 | Entry replacement discards the hold continuation. +6B2 becomes one and +6E4 receives the transferred cursor |

The player-target branch of 8005BC8C instead chooses a secondary slot
indexed by the caster kind. 8005BF44 always resolves through 802C194C
and restores that controller's original stream. The smaller 8005BE14
sets up the owner's secondary stream using **existing** links. It does
not build the reciprocal pair. Its caller contract remains partial.

The first hold dispatch is 0 if the victim follows the caster and 1 if
it precedes it. The six pair advances occur on passes 7, 15, 21, 27,
33 and 39. The first five each consume partner placement and a frame.
The sixth consumes a terminator. Release transfers file offset 9B4,
64 decimal bytes beyond 974. The victim runs 8005B8FC on pass **39 or
40** respectively. Changing the caster action to 505 before pass 8
instead sends the victim through the hold exit and 800328FC with the
original stream. It takes the supplied floor when it is below 30,000
decimal. This intervention models a changed token, not a demonstrated
in-game interruption.

In contrast, 8003115C borrows +63C and +718 *on the owner itself*.
The actor and stream stay replaced at the wait call. Normal return
restores them, but an entry replacement would skip that epilogue. The
test captures the wait boundary and normal return. It does not claim
that every such callback can be interrupted. 80031008 changes context
and keeps the other stream advanced, optionally selecting a primary
slot when its signed argument is nonnegative.

## Consumer differences

The same short synthetic stream starts with token 5, an ordinary frame,
a zero, and a further frame. The trace supplies descriptor binding and
wait results in this test. It executes the interpreter and all consumers.

| Consumer | Result |
|---|---|
| 80031070, delay 5 | Binds the token-5 frame (8001) without a wait. Requests 4 after the ordinary frame (4001) and returns on the low bits of 4002 |
| 800316AC, delay 5, count 4 | Compares the full low half to 2. All four steps request 5, including the consumed terminator. Count is a wrapping halfword |
| 80031108 | Waits after a second result of 8001 and stops on its low end bits. The delay goes through as a halfword |
| 8003174C | On expiry, reloads and tests the next word before entering either interpreter. Zero stays parked. Callback 1 inside a step can replace period and timer together |

8005578C sets action 620 and selects primary 25. With stock file 87 and
a synthetic caller, real binding and intercepted waits, its 16 steps bind
14 frames and consume two terminators. This is a concrete counterexample
to a single phase-end rule. The alternate bounds stream has its own
format and return codes. See [Omega V](../05/omega5.md) and the
[path placement checks](omega13-path.md).

## Actor argument, active actor and helper can differ

Commands 12 and 14 (decimal) align +648 and copy it to +714. During the
recursive call the explicit actor changes and the cursor is shared.
The controller's +6E0 can still designate the owner at the nested bind.
Command 12 continues the outer loop. Command 14 forces 4001, even when
the inner result was 8001. A helper with flag two uses descriptor-backed
facing refresh. The other path adjusts the upper halfwords of X and Y
using the alternate bounds layout. Callback eight (800289FC) requests
a class-100 process. Its child 80028A24 samples the inherited coordinates,
chooses secondary 8 or 9 and removes the actor and releases the texture
after two phases. Palette lifetime and exhaustion remain open.

| Decimal command in file 87 | Success | Forced empty actor pool |
|---|---|---|
| 11 at DB8, after the Ice phase terminator | 80034510 returns zero regardless of allocation. The helper is actually published through +6E0. The interpreter saves it at +714 and +648, restores the owner and inserts the helper | Both +6E0 and +714 are zero before 800309A0 attempts a halfword 24 at 9C |
| 16 at primary slot 29 | Publishes +650 and binds the companion before the owner. A second step reuses the actor and applies the Eye state | +650 is zero while the owner remains live. 80030BB0 attempts a byte from actor +A0 at A3 |

The probe uses a supplied palette result on success, then writable and
write-protected page-zero models on failure. It stops after the first
attempt. Command 11 later writes through the actor and uses its embedded
bounds. Command 16 repeatedly reloads the companion, calls list insertion
and accesses the **player** companion during the Eye branch. Those uses
are unresolved. An exact first store cannot justify them. No hardware
mapping, clean allocation bound or ordinary exhaustion is inferred.
Keep the experiment outside production under the
[existing access standard](../12/omega12-low-access.md).
