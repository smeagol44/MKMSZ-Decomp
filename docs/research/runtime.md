# Manual lifecycle protocol

**Awaiting owner authorization.** One exception is on record: headless N64 runs for [Prism II's cadence measurements](../campaigns/prism/prism2-runtime.md) only, allowed on 2026-12-21. Use one clean image. The exact mixed image has identical bytes, including the original code at every nonmatching address. Replaying one against the other adds no independent evidence of C semantics. Synthetic execution also cannot establish stage transitions.

## Minimum capture

1. Run `make verify census` offline. Record revision, image hash, save state at power-on, emulator/core settings, memory size, difficulty and input route. Disable cheats, rewind and run-ahead. Keep saves, movies, debugger dumps and states outside git.
2. In Earth, with inventory space, record one ordinary item before pickup, after award, on death, after retry, at unload and on reentry after visiting another stage. Repeat at capacity. Use the same dispatch boundary (80028610 before list mutation) and log stage, PC, caller, VI and hit number. Watch writes to the collected word, including DMA. Record inventory separately.
3. Export raw physical RDRAM (4 or 8 MiB). Use `resident` during transitions. The inspector checks scoped reset identity, link validity, cycles and live/free overlap. Add `--order word-reversed` for byte-reversed words.

```sh
python3 tools/checkpoint.py earth /tmp/before.ram > /tmp/before.json
python3 tools/checkpoint.py earth /tmp/reentry.ram > /tmp/reentry.json
diff -u /tmp/before.json /tmp/reentry.json
python3 tools/checkpoint.py resident /tmp/unload.ram
```

A change between checkpoints is an observation. Determine which instruction or DMA caused it. Multiple captures in a single invocation test equality at a synchronized point, useful for reproducing an anomaly. For nonmatching C, compare a separately linked trial under an authorized fixture against stock with the same entry state. Include side effects and callback order. Never insert an oversized trial into the stock layout.

## Required routes

| Route | Capture points and observations |
|---|---|
| Earth | Run both list lengths. Record the manager's controller +6F4 count and +6F8 records pointer. Collect one ordinary item with room, then approach it again. Repeat at capacity. Capture after death, checkpoint retry, pause/quit and a fresh stage entry. |
| Temple | Observe the independent map process at 802EEC54, with room and with all ten slots occupied. Log item 13 insertion attempts and map actor removal separately. |
| Fire | Trigger a reusable kind-4 record twice, follow the spawned child and track texture and palette ownership. Compare with a one-shot item. |
| Prison and Fortress | Capture before reveal, after the reveal write, after collection and after reentry. Track parameter bit 8000 for Prison index 2 and Fortress indices 0–2. |
| Amulet | At 800490CC compare an expired window, a successful grounded interaction and full inventory. Record item 23 hex, the flag, request 16 hex, action 30C hex and the transfer to 8004903C. |
| Wind, Water and Bridge | Repeat the ordinary item route through unload into another stage and reload. Record reset entry hits even if the replay never collected an item. |

For each stage, use [the reset manifest](../../config/resets.tsv). The zero-based record address is `base + 0x30*i`. Watch parameter +14, callback +18 and collected +2C (hex offsets). Capture the award call at 800393CC and return at 800393D4, keeping its resolved target and scope. Distinguish a reset call from overlay DMA overwriting a record. Log whether and when the collected word changes and whether inventory survives independently. Do not assume the randomizer's persistence policy.

## Scheduler checks

Watch current 802ECE20, active head 80111EAC, free head 80111DC8 and halfword count 802C1A86. Controller stride is 720 hex from 800EED80. Trace clone 8002830C, wait 80028794, switch 8007CAF8, resume 8007CA9C and exit 80028564. Sample the saved PC at +8, stack at +C, class +6D8 and signed countdown +6DA. Record mode 802ECE2C and extra ticks 802ECD44 before the dispatch clears them. Check that sleeping children resume once, that exit recycles the node, and that the previous node's successor runs. At a stable point compare the count with live length and account for isolated lists before declaring a leak. Recheck after several unload/reload cycles. Preserve an explicit unobserved status for routes or modes the movie did not exercise.
