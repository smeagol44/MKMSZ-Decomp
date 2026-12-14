# Full-system validation protocol

**Pending emulator work.** The automated traces use synthetic RAM. Neither a scene transition nor sustained game execution has been verified with them. This procedure tests the unmodified game and the exact mixed rebuild. Both use original code at every nonmatching site. Matching their behavior cannot establish correctness of experimental C.

## Capture protocol

1. Run `make traces`. Record both SHA-256 values, git revision, emulator and core versions, CPU mode, video and audio plugins, memory size, region and initial save hash. Use the same settings for each replay. Disable cheats, patches, randomizer features, rewind and run-ahead. Start both recordings from power-on with independent copies of the same save. Record the input movie, difficulty, stage route, VI count and checkpoint labels locally.
2. Use a debugger with read-only breakpoints and a raw RDRAM export. For an ordinary capture stop at the same occurrence of the first instruction of `controller_dispatch` (80028610), before list mutation. Count hits from stage entry. For exceptions, record PC, active stage, occurrence, caller RA, VI count and current controller. Capture 4 or 8 MiB of physical RDRAM starting at address zero. Keep movies, saves, raw dumps and emulator states outside git. A savestate container cannot be used directly.
3. Use the stock and mixed images with the same movie. Run the comparison at each checkpoint. The tool checks resident code and the requested stage's reset function against reviewed SHA-256 values. It refuses misidentified overlays, invalid pool links, cycles and live/free overlap. Use `resident` when the overlay is absent or changing. A stage reset address alone cannot identify a stage. For a dump with bytes reversed inside each 32-bit word, add `--order word-reversed`.

```sh
python3 tools/checkpoint.py earth /tmp/original-earth-before.ram /tmp/mixed-earth-before.ram
python3 tools/checkpoint.py earth /tmp/original-earth-after.ram /tmp/mixed-earth-after.ram
python3 tools/checkpoint.py resident /tmp/original-exit.ram /tmp/mixed-exit.ram
```

4. The first capture produces JSON. A subsequent difference in any selected field exits nonzero with the changed fields. Compare the before and after JSON separately to measure persistence. Verify visible sprites, collection sound, inventory display, input and frame progression in the replay. A matching snapshot covers only sampled state. Stop on the first unexplained difference. Recheck synchronization and reproduce with a fresh power-on before attributing it to engine behavior.

## Required routes

| Route | Capture points and observations |
|---|---|
| Earth | Run both list lengths. Record the manager's controller +6F4 count and +6F8 records pointer. Collect one ordinary item with room, then approach it again. Repeat at capacity. Capture after death, checkpoint retry, pause/quit and a fresh stage entry. |
| Temple | Observe the independent map process at 802EEC54, with room and with all ten slots occupied. Log item 13 insertion attempts and map actor removal separately. |
| Fire | Trigger a reusable kind-4 record twice, follow the spawned child and track texture and palette ownership. Compare with a one-shot item. |
| Prison and Fortress | Capture before reveal, after the reveal write, after collection and after reentry. Track parameter bit 8000 for Prison index 2 and Fortress indices 0–2. |
| Amulet | At 800490CC compare an expired window, a successful grounded interaction and full inventory. Record item 23 hex, the flag, request 16 hex, action 30C hex and the transfer to 8004903C. |
| Wind, Water and Bridge | Repeat the ordinary item route through unload into another stage and reload. Record reset entry hits even if the replay never collected an item. |

For each stage, use [the reset manifest](../config/resets.tsv). The zero-based record address is `base + 0x30*i`. Watch parameter +14, callback +18 and collected +2C (hex offsets). Capture the award call at 800393CC and return at 800393D4, keeping its resolved target and scope. Distinguish a reset call from overlay DMA overwriting a record. Log whether and when the collected word changes and whether inventory survives independently. Do not assume the randomizer's persistence policy.

## Scheduler checks

Watch current 802ECE20, active head 80111EAC, free head 80111DC8 and halfword count 802C1A86. Controller stride is 720 hex from 800EED80. Trace clone 8002830C, wait 80028794, switch 8007CAF8, resume 8007CA9C and exit 80028564. Sample the saved PC at +8, stack at +C, class +6D8 and signed countdown +6DA. Record mode 802ECE2C and extra ticks 802ECD44 before the dispatch clears them. Check that sleeping children resume once, that exit recycles the node, and that the previous node's successor runs. At a stable point compare the count with live length and account for isolated lists before declaring a leak. Recheck after several unload/reload cycles. Preserve an explicit unobserved status for routes or modes the movie did not exercise.
