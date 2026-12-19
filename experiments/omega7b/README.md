# Omega VII · Second-wave trials outside production

The [production ledger](../../docs/omega7.md) counts none of these
experiments. Use the matching toolchains with a private USA Rev. 0 ROM
and run from the repository root. Do not use an isolated comparison
to infer a safe C contract.

## Two isolated matches

* [80003700](wake.c), GCC 2.7.2 -O2, 684 bytes. Matched restarts
  at 8002F530 and 80071E90 select this process. After the two-tick wait,
  800038B0 reads from player controller +6E0 and 800038B8 reads the
  resulting actor +2C. The test at 80003900 comes **after** those reads.
  A zero controller would issue a load at 000006E0. The unsigned address
  calculation and volatile access retain the instruction order but do
  not establish a valid C access. Publication in 8002ECF4 alone cannot
  prove lifetime across every wait or every route. Prove that lifetime
  and the moving-record range before considering promotion. No claim of
  a real null controller, trap or hang.
* [80084C44](notify.c), IDO -O2, 292 bytes. Accessing the record key as
  a byte at +1 resolves the equality branch operand order. The private
  static layout is a trial only. 8007F7D0 can write a callback argument,
  but a producer of an active record with a known callable target is
  still missing. The record view and the indirect signature remain
  hypotheses. Identify an installation path and verify the target ABI.
  The [check](check_notify.py) uses temporary output and a process-local
  static layout. It changes no manifest.

```sh
python3 tools/workbench.py --rom "$ROM" check global 80003700 800039AC experiments/omega7b/wake.c
PYTHONPATH=tools python3 experiments/omega7b/check_notify.py "$ROM"
```

## Clipped scene faces

[8001ACF4](clipped.c) emits 1,240 bytes, the expected length, with
30 differing words and 29 instruction edits. Compare t5 and t8
lifetimes for the corner pointer and color stride before changing the
depth accumulation. Independently check the signed texture index,
asset biases and table extent. The scene header comes from the alternate
emitter in batch 8. The following diagnostic should exit nonzero.

```sh
python3 tools/workbench.py --rom "$ROM" check global 8001ACF4 8001B1CC experiments/omega7b/clipped.c --debug --diff
```

## Other decisions

* The first selector stores at 800564C4, 800620E0, 8005E2A0 and
  Temple 802EF768 still need allocation success evidence. Keep the
  existing actor and clone holds.
* 8006D004 depends on publication through 8005EF5C. The resource
  failure paths at 8005EFC8 and 8005F090 do not establish it.
  800167D8 and 80044598 lack a final successful lookup guarantee.
* At 800460EC, the 80045EFC body calls 800328FC with a0 left by
  the wait. Recover the incoming register contract before declaring
  an actor. The stack changes within 8003C5CC also need independent
  return-value and stack evidence.
* For 80053028, determine whether selector 4 can coexist with actor
  kind 29. The corresponding table word 00010101 cannot serve as
  a normal callback target. Keep this open separately from both
  held shift-count functions.
