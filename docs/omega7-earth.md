# Omega VII · Stage processes

## Wind 802EDC70–802EDCEC · 124 bytes

[Wind setup](omega-wind-encounter.md) passes the process address as a1
at 802EDA5C with class 0x50. The next-door 802EDCEC is a separate
process passed at 802EDA4C. The matched 802EDA98 ends at the entry.
The first 104 bytes form one closed loop without shared bytes or external
interior transfers. The final 20 bytes starting at 802EDCD8 are the
compiler epilogue after the back edge. They restore ra and s0 from
sp+0x14 and sp+0x10, undo this exact 0x18 frame and return. The full
function matches including that unreachable return, with no padding.

The void process reads no argument. The signed direction byte is set
to ±1 by the existing Wind event code. With a pending direction, the
process sets the flag before installing 802EDA98 on the player, then
waits twice for two ticks before clearing the direction. Both paths wait
two more ticks. The structured infinite loop lets GCC 2.7.2 -O2 hold
the constant one in s0 without a register constraint. A backward goto
changed the saved registers and timing of constant materialization.

```sh
python3 tools/trial.py "$ROM" wind_action_trigger wind_encounter wind_wp_802eda98 wind_wp_802edcec
```
