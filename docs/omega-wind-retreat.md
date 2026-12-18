# Omega · Wind retreat

Wind 802F3CBC–802F3EEC adds 560 matching bytes. The incoming call at
802F3FB8 in 802F3EEC passes the same velocity pointer and target used by
the adjacent animation helpers. The census at b2a03e3 shows a single
closed range with zero shared bytes. The new typed declaration in the
caller describes that incoming pointer.

Keep the magnitude of the player's velocity in both the assignment
and the lower-bound test. GCC 2.7.2 reuses the value and copies it in
the sign branch's delay slot. Testing the new speed instead loses
one word. Separate calls for left and right let GCC merge the common
tail. The mid-loop action uses strict distance and height limits and
returns immediately after 802F5534.

## Facing helper call shape

Wind 802F360C reads the current actor from the controller and ignores
incoming a0. The five caller sites fall into two groups.

| Actor explicitly passed | No actor setup |
| --- | --- |
| 802F3894, 802F3EA0, 802F45B8 | 802F3AE4, 802F3F4C |

The new common header uses the pre-C23 unspecified-argument declaration.
This represents the observed o32 calls with the period toolchain.
No portable general-purpose variadic calling convention is inferred.
Giving the two remaining sites an explicit actor changes one word
of 802F38E8 and 23 words of 802F3EEC. Omitting the argument at
802F3EA0 loses the stock copy in its delay slot. The helper definition
and all existing function hashes stay unchanged.

```sh
make census
awk '$3 ~ /^(wind_b|wind_wp_802f360c|wind_wp_802f3858|wind_wp_802f3eec|wind_attacks|wind_retreat)$/ {print $1,$2,$3}' config/functions.tsv |
while read -r start end unit; do
    python3 tools/workbench.py check overlay_wind "$start" "$end" "src/$unit.c" || exit 1
done
```
